#ifndef PRINTK_H
#define PRINTK_H

/*
 * printf for the kernel, printing on the current screen.
 * Conversions: %c %s %d %i %u %x %X %p %%
 * Flags: '-' (align left), '0' (pad numbers with zeros), then a width.
 * Returns the number of characters printed.
 */
int printk(const char *format, ...) __attribute__((format(printf, 1, 2)));

#endif
