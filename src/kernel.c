#include "printk.h"
#include "vga.h"

void kernel_bonus(void)
{
	terminal_writecoloredstring("This is a black text on light blue background\n", VGA_COLOR_BLACK, VGA_COLOR_LIGHT_BLUE);
	terminal_writecoloredstring("This is a red text on light gray background\n", VGA_COLOR_RED, VGA_COLOR_LIGHT_GREY);

	printk("%d %d %d %u %x %p %s %s %c %%\n", 0, -42, -2147483647 - 1, 4294967295u, 255, (void *)0xB8000, "ok", (char *)NULL, 'Z');
}

void kernel_main(void)
{
	terminal_initialize();

	terminal_writestring("42\n");

	// kernel_bonus();
}
