#include "vga.h"
#include "io.h"

#define VGA_MEMORY 0xB8000

#define CRTC_INDEX        0x3D4
#define CRTC_DATA         0x3D5
#define CRTC_CURSOR_START 0x0A
#define CRTC_CURSOR_END   0x0B
#define CRTC_CURSOR_HIGH  0x0E
#define CRTC_CURSOR_LOW   0x0F
#define CURSOR_HIDDEN     0x20

#define AC_STATUS         0x3DA
#define AC_WRITE          0x3C0
#define AC_READ           0x3C1
#define AC_KEEP_DISPLAY   0x20
#define AC_MODE_CONTROL   0x10
#define AC_MODE_BLINK     0x08

#define CURSOR_TOP_SCANLINE    14
#define CURSOR_BOTTOM_SCANLINE 15

static volatile uint16_t *const vga_memory = (volatile uint16_t *)VGA_MEMORY;

static void crtc_write(uint8_t reg, uint8_t value)
{
	outb(CRTC_INDEX, reg);
	outb(CRTC_DATA, value);
}

void vga_enable_bright_backgrounds(void)
{
	uint8_t mode;

	inb(AC_STATUS);
	outb(AC_WRITE, AC_MODE_CONTROL | AC_KEEP_DISPLAY);
	mode = inb(AC_READ);
	outb(AC_WRITE, mode & ~AC_MODE_BLINK);
}

void vga_put(size_t x, size_t y, uint16_t entry)
{
	vga_memory[y * VGA_WIDTH + x] = entry;
}

void vga_put_row(size_t y, const uint16_t *cells)
{
	for (size_t x = 0; x < VGA_WIDTH; x++)
		vga_memory[y * VGA_WIDTH + x] = cells[x];
}

void vga_cursor_show(void)
{
	crtc_write(CRTC_CURSOR_START, CURSOR_TOP_SCANLINE);
	crtc_write(CRTC_CURSOR_END, CURSOR_BOTTOM_SCANLINE);
}

void vga_cursor_hide(void)
{
	crtc_write(CRTC_CURSOR_START, CURSOR_HIDDEN);
}

void vga_cursor_move(size_t x, size_t y)
{
	uint16_t cell = (uint16_t)(y * VGA_WIDTH + x);

	crtc_write(CRTC_CURSOR_LOW, (uint8_t)(cell & 0xFF));
	crtc_write(CRTC_CURSOR_HIGH, (uint8_t)(cell >> 8));
}
