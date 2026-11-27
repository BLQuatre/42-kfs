#include "printk.h"
#include "types.h"
#include "vga.h"

static void put_unsigned(uint32_t n, uint32_t base)
{
	const char *digits = "0123456789abcdef";
	char buf[32];
	size_t i = sizeof(buf);

	do
	{
		buf[--i] = digits[n % base];
		n /= base;
	} while (n);
	terminal_write(buf + i, sizeof(buf) - i);
}

static void put_signed(int32_t n)
{
	uint32_t u = (uint32_t)n;

	if (n < 0)
	{
		terminal_putchar('-');
		u = -u;
	}
	put_unsigned(u, 10);
}

static void put_string(const char *s)
{
	terminal_writestring(s ? s : "(null)");
}

void vprintk(const char *fmt, va_list ap)
{
	for (; *fmt; fmt++)
	{
		if (*fmt != '%')
		{
			terminal_putchar(*fmt);
			continue;
		}
		fmt++;
		switch (*fmt)
		{
		case 'c':
			terminal_putchar((char)va_arg(ap, int));
			break;
		case 's':
			put_string(va_arg(ap, const char *));
			break;
		case 'd':
		case 'i':
			put_signed(va_arg(ap, int32_t));
			break;
		case 'u':
			put_unsigned(va_arg(ap, uint32_t), 10);
			break;
		case 'x':
			put_unsigned(va_arg(ap, uint32_t), 16);
			break;
		case 'p':
			terminal_writestring("0x");
			put_unsigned((uint32_t)va_arg(ap, void *), 16);
			break;
		case '%':
			terminal_putchar('%');
			break;
		case '\0':
			return;
		default:
			terminal_putchar('%');
			terminal_putchar(*fmt);
		}
	}
}

void printk(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vprintk(fmt, ap);
	va_end(ap);
}
