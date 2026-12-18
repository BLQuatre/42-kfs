#include "keyboard.h"
#include "printk.h"
#include "terminal.h"

#define PROMPT "kfs$ "
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

/* One prompt color per screen, so that a switch shows at a glance */
static const enum vga_color prompt_colors[] = {
	VGA_COLOR_LIGHT_GREEN,
	VGA_COLOR_LIGHT_CYAN,
	VGA_COLOR_LIGHT_MAGENTA,
	VGA_COLOR_LIGHT_BROWN,
};

/* Characters typed after the prompt; Backspace stops there */
static size_t input_length[NB_SCREENS];

static void print_prompt(void)
{
	enum vga_color color = prompt_colors[terminal_current() % ARRAY_SIZE(prompt_colors)];

	terminal_writecoloredstring(PROMPT, color, VGA_COLOR_BLACK);
}

static void print_welcome(size_t screen)
{
	terminal_switch(screen);
	if (screen == 0)
	{
		terminal_writecoloredstring("This is a black text on light blue background\n", VGA_COLOR_BLACK, VGA_COLOR_LIGHT_BLUE);
		terminal_writecoloredstring("This is a red text on light gray background\n", VGA_COLOR_RED, VGA_COLOR_LIGHT_GREY);
		printk("printk: [%d] [%5u] [%-5x|] [%04X] [%s] [%c] [%p] [%%]\n",
			   -42, 42u, 0x2a, 0x2a, "str", '!', (void *)0xB8000);
	}
	printk("Screen %d/%d\n", (int)screen + 1, NB_SCREENS);
	terminal_setcolor(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
	printk("Alt+F1..F%d or Alt+Left/Right: change screen\n", NB_SCREENS);
	printk("PageUp/PageDown, Shift+Up/Down: scroll\n\n");
	terminal_setcolor(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	print_prompt();
}

/* Screen and scroll shortcuts; true when the key was one of them */
static bool handle_shortcut(const struct key_event *ev)
{
	size_t current = terminal_current();

	if (ev->mods & KBD_MOD_ALT)
	{
		if (ev->key >= KEY_F1 && ev->key < KEY_F1 + NB_SCREENS)
			terminal_switch(ev->key - KEY_F1);
		else if (ev->key == KEY_LEFT)
			terminal_switch((current + NB_SCREENS - 1) % NB_SCREENS);
		else if (ev->key == KEY_RIGHT)
			terminal_switch((current + 1) % NB_SCREENS);
		else
			return false;
		return true;
	}
	if (ev->key == KEY_PAGE_UP)
		terminal_scroll_up(VGA_HEIGHT - 1);
	else if (ev->key == KEY_PAGE_DOWN)
		terminal_scroll_down(VGA_HEIGHT - 1);
	else if (ev->key == KEY_UP && (ev->mods & KBD_MOD_SHIFT))
		terminal_scroll_up(1);
	else if (ev->key == KEY_DOWN && (ev->mods & KBD_MOD_SHIFT))
		terminal_scroll_down(1);
	else
		return false;
	return true;
}

/* Echo the key on the current screen */
static void handle_input(const struct key_event *ev)
{
	size_t *length = &input_length[terminal_current()];

	if (ev->mods & (KBD_MOD_CTRL | KBD_MOD_ALT))
		return; /* no other Ctrl or Alt combination is bound */
	if (ev->key == KEY_ENTER)
	{
		terminal_putchar('\n');
		*length = 0;
		print_prompt();
	}
	else if (ev->key == KEY_BACKSPACE)
	{
		if (*length == 0)
			return;
		terminal_putchar('\b');
		(*length)--;
	}
	else if (ev->key >= ' ' && ev->key <= '~')
	{
		terminal_putchar((char)ev->key);
		(*length)++;
	}
}

void kernel_bonus(void)
{
	keyboard_init();
	/* last screen first, so that screen 1 is on display at the end */
	for (size_t screen = NB_SCREENS; screen-- > 0;)
		print_welcome(screen);
	for (;;)
	{
		struct key_event ev = keyboard_wait();

		if (!handle_shortcut(&ev))
			handle_input(&ev);
	}
}

void kernel_main(void)
{
	terminal_initialize();

	terminal_writestring("42\n");

	kernel_bonus();
}
