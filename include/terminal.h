#ifndef TERMINAL_H
#define TERMINAL_H

#include "types.h"
#include "vga.h"

#define NB_SCREENS 4

void terminal_initialize(void);

/* Screens: each one keeps its own text, cursor, color and history */
void terminal_switch(size_t screen);
size_t terminal_current(void);

/* Move the view through the history of the current screen */
void terminal_scroll_up(size_t lines);
void terminal_scroll_down(size_t lines);

void terminal_setcolor(enum vga_color fg, enum vga_color bg);
uint8_t terminal_getrawcolor(void);
void terminal_setrawcolor(uint8_t color);

/* Understands '\n', '\r', '\t' and '\b' (erase the previous cell) */
void terminal_putchar(char c);
void terminal_write(const char *data, size_t size);
void terminal_writestring(const char *data);
void terminal_writecoloredstring(const char *data, enum vga_color fg, enum vga_color bg);

#endif
