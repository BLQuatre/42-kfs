#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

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

#define KBD_MOD_SHIFT    (1 << 0)
#define KBD_MOD_CTRL     (1 << 1)
#define KBD_MOD_ALT      (1 << 2)
#define KBD_MOD_CAPSLOCK (1 << 3)

struct key_event
{
	uint16_t key;
	uint8_t  mods;
};

void keyboard_init(void);

bool keyboard_poll(struct key_event *event);

struct key_event keyboard_wait(void);

#endif
