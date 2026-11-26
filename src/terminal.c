#include "terminal.h"
#include "string.h"

#define TERM_LINES 100 /* history of each screen, visible lines included */
#define TAB_WIDTH  4

/*
 * A screen holds its text in `lines`, taller than the display. VGA memory
 * shows a VGA_HEIGHT-line window of it: the page holding the cursor, or an
 * older one when the user scrolled back.
 */
struct screen
{
	uint16_t lines[TERM_LINES][VGA_WIDTH];
	size_t row;        /* cursor line, index in lines[] */
	size_t column;
	uint8_t color;
	size_t scrollback; /* how many lines the window sits above the cursor page */
};

static struct screen screens[NB_SCREENS];
static struct screen *term = &screens[0]; /* on display, receives all output */

/* First line of the page that holds the cursor */
static size_t page_top(const struct screen *s)
{
	if (s->row < VGA_HEIGHT)
		return 0;
	return s->row - (VGA_HEIGHT - 1);
}

static void clear_line(uint16_t *line, uint8_t color)
{
	for (size_t x = 0; x < VGA_WIDTH; x++)
		line[x] = vga_entry(' ', color);
}

static void screen_reset(struct screen *s)
{
	for (size_t y = 0; y < TERM_LINES; y++)
		clear_line(s->lines[y], s->color);
	s->row = 0;
	s->column = 0;
	s->scrollback = 0;
}

static void update_cursor(void)
{
	if (term->scrollback > 0)
	{
		/* the cursor's line is below the window */
		vga_cursor_hide();
		return;
	}
	vga_cursor_show();
	vga_cursor_move(term->column, term->row - page_top(term));
}

/* Copy the window of the current screen into VGA memory */
static void render(void)
{
	size_t top = page_top(term) - term->scrollback;

	for (size_t y = 0; y < VGA_HEIGHT; y++)
		vga_put_row(y, term->lines[top + y]);
	update_cursor();
}

static void set_scrollback(size_t lines)
{
	if (lines == term->scrollback)
		return;
	term->scrollback = lines;
	render();
}

static void newline(void)
{
	size_t old_top;

	term->column = 0;
	if (term->row + 1 == TERM_LINES)
	{
		/* history full: forget the oldest line */
		memmove(term->lines[0], term->lines[1], sizeof(term->lines) - sizeof(term->lines[0]));
		clear_line(term->lines[TERM_LINES - 1], term->color);
		render();
		return;
	}
	old_top = page_top(term);
	term->row++;
	if (page_top(term) != old_top)
		render(); /* the window follows the cursor: the screen scrolls */
}

static void put_cell(char c)
{
	uint16_t entry = vga_entry((unsigned char)c, term->color);

	term->lines[term->row][term->column] = entry;
	vga_put(term->column, term->row - page_top(term), entry);
	if (++term->column == VGA_WIDTH)
		newline();
}

static void backspace(void)
{
	size_t old_top = page_top(term);
	uint16_t blank = vga_entry(' ', term->color);

	if (term->column > 0)
		term->column--;
	else if (term->row > 0)
	{
		term->row--;
		term->column = VGA_WIDTH - 1;
	}
	else
		return;
	term->lines[term->row][term->column] = blank;
	if (page_top(term) != old_top)
		render();
	else
		vga_put(term->column, term->row - old_top, blank);
}

void terminal_initialize(void)
{
	vga_enable_bright_backgrounds();
	for (size_t i = 0; i < NB_SCREENS; i++)
	{
		screens[i].color = vga_entry_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
		screen_reset(&screens[i]);
	}
	term = &screens[0];
	render();
}

void terminal_switch(size_t screen)
{
	if (screen >= NB_SCREENS || &screens[screen] == term)
		return;
	term = &screens[screen];
	render();
}

size_t terminal_current(void)
{
	return (size_t)(term - screens);
}

void terminal_scroll_up(size_t lines)
{
	size_t oldest = page_top(term); /* scrolling further would pass line 0 */

	set_scrollback(term->scrollback + lines > oldest ? oldest : term->scrollback + lines);
}

void terminal_scroll_down(size_t lines)
{
	set_scrollback(lines < term->scrollback ? term->scrollback - lines : 0);
}

void terminal_setcolor(enum vga_color fg, enum vga_color bg)
{
	term->color = vga_entry_color(fg, bg);
}

uint8_t terminal_getrawcolor(void)
{
	return term->color;
}

void terminal_setrawcolor(uint8_t color)
{
	term->color = color;
}

void terminal_putchar(char c)
{
	/* new output always shows: leave the history */
	set_scrollback(0);
	if (c == '\n')
		newline();
	else if (c == '\r')
		term->column = 0;
	else if (c == '\b')
		backspace();
	else if (c == '\t')
	{
		do
			put_cell(' ');
		while (term->column % TAB_WIDTH != 0);
	}
	else
		put_cell(c);
	update_cursor();
}

void terminal_write(const char *data, size_t size)
{
	for (size_t i = 0; i < size; i++)
		terminal_putchar(data[i]);
}

void terminal_writestring(const char *data)
{
	terminal_write(data, strlen(data));
}

void terminal_writecoloredstring(const char *data, enum vga_color fg, enum vga_color bg)
{
	uint8_t prev_color = terminal_getrawcolor();

	terminal_setcolor(fg, bg);
	terminal_writestring(data);
	terminal_setrawcolor(prev_color);
}
