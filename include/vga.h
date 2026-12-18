#ifndef VGA_H
#define VGA_H

#include "types.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

enum vga_color
{
	VGA_COLOR_BLACK = 0,
	VGA_COLOR_BLUE = 1,
	VGA_COLOR_GREEN = 2,
	VGA_COLOR_CYAN = 3,
	VGA_COLOR_RED = 4,
	VGA_COLOR_MAGENTA = 5,
	VGA_COLOR_BROWN = 6,
	VGA_COLOR_LIGHT_GREY = 7,
	VGA_COLOR_DARK_GREY = 8,
	VGA_COLOR_LIGHT_BLUE = 9,
	VGA_COLOR_LIGHT_GREEN = 10,
	VGA_COLOR_LIGHT_CYAN = 11,
	VGA_COLOR_LIGHT_RED = 12,
	VGA_COLOR_LIGHT_MAGENTA = 13,
	VGA_COLOR_LIGHT_BROWN = 14,
	VGA_COLOR_WHITE = 15,
};

/* Color byte: foreground in the low nibble, background in the high one */
static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg)
{
	return (uint8_t)(fg | bg << 4);
}

/* Cell of text memory: character in the low byte, color in the high one */
static inline uint16_t vga_entry(unsigned char c, uint8_t color)
{
	return (uint16_t)c | (uint16_t)color << 8;
}

/* Background colors 8-15 are bright instead of blinking */
void vga_enable_bright_backgrounds(void);

void vga_put(size_t x, size_t y, uint16_t entry);
void vga_put_row(size_t y, const uint16_t *cells);

/* Hardware cursor, the blinking underline drawn by the VGA card */
void vga_cursor_show(void);
void vga_cursor_hide(void);
void vga_cursor_move(size_t x, size_t y);

#endif
