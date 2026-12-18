#include "keyboard.h"
#include "io.h"

/* PS/2 controller (8042) */
#define PS2_DATA               0x60
#define PS2_STATUS             0x64
#define PS2_STATUS_OUTPUT_FULL 0x01 /* a byte waits in PS2_DATA */
#define PS2_STATUS_FROM_MOUSE  0x20 /* that byte comes from the mouse port */

/* Scancode set 1: the controller translates every keyboard to it */
#define SC_RELEASED 0x80 /* break code = make code | 0x80 */
#define SC_EXTENDED 0xE0 /* the next byte is an extended key */
#define SC_PAUSE    0xE1 /* Pause sends E1 1D 45 E1 9D C5 and no break code */
#define PAUSE_TAIL  5    /* bytes of the Pause sequence after E1 */

#define SC_LCTRL    0x1D /* E0 1D: right Ctrl */
#define SC_LSHIFT   0x2A
#define SC_RSHIFT   0x36
#define SC_LALT     0x38 /* E0 38: right Alt (AltGr) */
#define SC_CAPSLOCK 0x3A

#define KEYMAP_SIZE 0x59 /* make codes go up to F12, 0x58 */

/* One bit per physical modifier key: releasing one Shift keeps the other */
#define HELD_LSHIFT (1 << 0)
#define HELD_RSHIFT (1 << 1)
#define HELD_LCTRL  (1 << 2)
#define HELD_RCTRL  (1 << 3)
#define HELD_LALT   (1 << 4)
#define HELD_RALT   (1 << 5)
#define HELD_SHIFT  (HELD_LSHIFT | HELD_RSHIFT)
#define HELD_CTRL   (HELD_LCTRL | HELD_RCTRL)
#define HELD_ALT    (HELD_LALT | HELD_RALT)

/*
 * US QWERTY. A scancode names a key position, not a character: the layout
 * is entirely in these two tables.
 */
static const uint16_t keymap[KEYMAP_SIZE] = {
	[0x01] = KEY_ESCAPE,
	[0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
	[0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
	[0x0C] = '-', [0x0D] = '=', [0x0E] = KEY_BACKSPACE, [0x0F] = KEY_TAB,
	[0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
	[0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
	[0x1A] = '[', [0x1B] = ']', [0x1C] = KEY_ENTER,
	[0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
	[0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l', [0x27] = ';',
	[0x28] = '\'', [0x29] = '`', [0x2B] = '\\',
	[0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
	[0x31] = 'n', [0x32] = 'm', [0x33] = ',', [0x34] = '.', [0x35] = '/',
	[0x37] = '*', [0x39] = ' ',
	[0x3B] = KEY_F1, [0x3C] = KEY_F2, [0x3D] = KEY_F3, [0x3E] = KEY_F4,
	[0x3F] = KEY_F5, [0x40] = KEY_F6, [0x41] = KEY_F7, [0x42] = KEY_F8,
	[0x43] = KEY_F9, [0x44] = KEY_F10, [0x57] = KEY_F11, [0x58] = KEY_F12,
	/* keypad, read as if Num Lock were on */
	[0x47] = '7', [0x48] = '8', [0x49] = '9', [0x4A] = '-',
	[0x4B] = '4', [0x4C] = '5', [0x4D] = '6', [0x4E] = '+',
	[0x4F] = '1', [0x50] = '2', [0x51] = '3', [0x52] = '0', [0x53] = '.',
	[0x56] = '\\', /* extra key next to left Shift on 102-key keyboards */
};

/* Only the keys Shift changes; letters are handled with Caps Lock */
static const uint16_t keymap_shift[KEYMAP_SIZE] = {
	[0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
	[0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
	[0x0C] = '_', [0x0D] = '+', [0x1A] = '{', [0x1B] = '}',
	[0x27] = ':', [0x28] = '"', [0x29] = '~', [0x2B] = '|',
	[0x33] = '<', [0x34] = '>', [0x35] = '?', [0x56] = '|',
};

static uint8_t held;       /* HELD_* */
static bool caps_lock;
static bool extended;      /* the previous byte was SC_EXTENDED */
static uint8_t pause_skip; /* Pause bytes still to ignore */

/* HELD_* bit of a modifier key, 0 for any other key */
static uint8_t modifier_bit(uint8_t code, bool is_extended)
{
	switch (code)
	{
	case SC_LSHIFT:
		return is_extended ? 0 : HELD_LSHIFT; /* E0 2A: fake Shift of Print Screen */
	case SC_RSHIFT:
		return is_extended ? 0 : HELD_RSHIFT;
	case SC_LCTRL:
		return is_extended ? HELD_RCTRL : HELD_LCTRL;
	case SC_LALT:
		return is_extended ? HELD_RALT : HELD_LALT;
	default:
		return 0;
	}
}

static uint8_t modifiers(void)
{
	uint8_t mods = 0;

	if (held & HELD_SHIFT)
		mods |= KBD_MOD_SHIFT;
	if (held & HELD_CTRL)
		mods |= KBD_MOD_CTRL;
	if (held & HELD_ALT)
		mods |= KBD_MOD_ALT;
	if (caps_lock)
		mods |= KBD_MOD_CAPSLOCK;
	return mods;
}

static uint16_t translate(uint8_t code)
{
	bool shift = held & HELD_SHIFT;
	uint16_t key;

	if (code >= KEYMAP_SIZE)
		return KEY_NONE;
	key = keymap[code];
	if (key >= 'a' && key <= 'z')
		return shift != caps_lock ? key - 'a' + 'A' : key;
	if (shift && keymap_shift[code])
		return keymap_shift[code];
	return key;
}

static uint16_t translate_extended(uint8_t code)
{
	switch (code)
	{
	case 0x1C: return KEY_ENTER; /* keypad Enter */
	case 0x35: return '/';       /* keypad / */
	case 0x47: return KEY_HOME;
	case 0x48: return KEY_UP;
	case 0x49: return KEY_PAGE_UP;
	case 0x4B: return KEY_LEFT;
	case 0x4D: return KEY_RIGHT;
	case 0x4F: return KEY_END;
	case 0x50: return KEY_DOWN;
	case 0x51: return KEY_PAGE_DOWN;
	case 0x52: return KEY_INSERT;
	case 0x53: return KEY_DELETE;
	default:   return KEY_NONE;  /* Windows keys, Print Screen... */
	}
}

/* Feed one byte to the state machine; true when it completes a key press */
static bool decode(uint8_t scancode, struct key_event *event)
{
	bool is_extended = extended;
	bool released = scancode & SC_RELEASED;
	uint8_t code = scancode & ~SC_RELEASED;
	uint8_t bit;

	if (pause_skip > 0)
	{
		pause_skip--;
		return false;
	}
	if (scancode == SC_PAUSE)
	{
		pause_skip = PAUSE_TAIL;
		return false;
	}
	if (scancode == SC_EXTENDED)
	{
		extended = true;
		return false;
	}
	extended = false;

	bit = modifier_bit(code, is_extended);
	if (bit)
	{
		if (released)
			held &= ~bit;
		else
			held |= bit;
		return false;
	}
	if (released)
		return false;
	if (code == SC_CAPSLOCK && !is_extended)
	{
		caps_lock = !caps_lock;
		return false;
	}

	event->key = is_extended ? translate_extended(code) : translate(code);
	event->mods = modifiers();
	return event->key != KEY_NONE;
}

void keyboard_init(void)
{
	while (inb(PS2_STATUS) & PS2_STATUS_OUTPUT_FULL)
		inb(PS2_DATA);
	held = 0;
	caps_lock = false;
	extended = false;
	pause_skip = 0;
}

bool keyboard_poll(struct key_event *event)
{
	for (;;)
	{
		uint8_t status = inb(PS2_STATUS);
		uint8_t scancode;

		if (!(status & PS2_STATUS_OUTPUT_FULL))
			return false;
		/* reading the data port empties the buffer: always read it */
		scancode = inb(PS2_DATA);
		if (status & PS2_STATUS_FROM_MOUSE)
			continue;
		if (decode(scancode, event))
			return true;
	}
}

struct key_event keyboard_wait(void)
{
	struct key_event event;

	while (!keyboard_poll(&event))
		;
	return event;
}
