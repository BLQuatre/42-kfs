#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

/*
 * A key is its ASCII code when it has one, otherwise a value above 0xFF.
 * Letters and symbols already take Shift and Caps Lock into account.
 */
enum key
{
	KEY_NONE = 0,
	KEY_BACKSPACE = '\b',
	KEY_TAB = '\t',
	KEY_ENTER = '\n',
	KEY_ESCAPE = 0x1B,

	KEY_F1 = 0x100,
	KEY_F2,
	KEY_F3,
	KEY_F4,
	KEY_F5,
	KEY_F6,
	KEY_F7,
	KEY_F8,
	KEY_F9,
	KEY_F10,
	KEY_F11,
	KEY_F12,
	KEY_UP,
	KEY_DOWN,
	KEY_LEFT,
	KEY_RIGHT,
	KEY_HOME,
	KEY_END,
	KEY_PAGE_UP,
	KEY_PAGE_DOWN,
	KEY_INSERT,
	KEY_DELETE,
};

/* Modifiers active when the key was pressed */
#define KBD_MOD_SHIFT    (1 << 0)
#define KBD_MOD_CTRL     (1 << 1)
#define KBD_MOD_ALT      (1 << 2)
#define KBD_MOD_CAPSLOCK (1 << 3)

struct key_event
{
	uint16_t key;  /* enum key */
	uint8_t  mods; /* KBD_MOD_* */
};

/* Forget the bytes left in the controller by the BIOS and GRUB */
void keyboard_init(void);

/* Return true and fill `event` if a key was pressed; never waits */
bool keyboard_poll(struct key_event *event);

/* Wait for the next key press */
struct key_event keyboard_wait(void);

#endif
