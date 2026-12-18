#include "printk.h"
#include "stdarg.h"
#include "string.h"
#include "terminal.h"

struct format
{
	bool left_align; /* '-' flag */
	bool zero_pad;   /* '0' flag, numbers only */
	size_t width;
};

static int emit(char c)
{
	terminal_putchar(c);
	return 1;
}

static int emit_repeat(char c, size_t count)
{
	for (size_t i = 0; i < count; i++)
		terminal_putchar(c);
	return (int)count;
}

/* Print `len` chars of `s` in a field of f->width, padded with `pad` */
static int emit_field(const char *s, size_t len, const struct format *f, char pad)
{
	size_t padding = f->width > len ? f->width - len : 0;
	int count = 0;

	if (!f->left_align)
		count += emit_repeat(pad, padding);
	for (size_t i = 0; i < len; i++)
		count += emit(s[i]);
	if (f->left_align)
		count += emit_repeat(' ', padding);
	return count;
}

static int emit_number(uint32_t value, unsigned int base, bool upper, bool negative,
					   const struct format *f)
{
	const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	char buf[11]; /* "-4294967295" */
	size_t start = sizeof(buf);
	struct format rest;

	do
	{
		buf[--start] = digits[value % base];
		value /= base;
	} while (value != 0);

	if (!f->zero_pad || f->left_align)
	{
		if (negative)
			buf[--start] = '-';
		return emit_field(buf + start, sizeof(buf) - start, f, ' ');
	}
	if (!negative)
		return emit_field(buf + start, sizeof(buf) - start, f, '0');
	/* the sign goes before the zeros: -0042, not 00-42 */
	rest = *f;
	if (rest.width > 0)
		rest.width--;
	return emit('-') + emit_field(buf + start, sizeof(buf) - start, &rest, '0');
}

int printk(const char *format, ...)
{
	va_list ap;
	int count = 0;

	va_start(ap, format);
	while (*format)
	{
		struct format f = {false, false, 0};

		if (*format != '%')
		{
			count += emit(*format++);
			continue;
		}
		format++;
		for (;; format++)
		{
			if (*format == '-')
				f.left_align = true;
			else if (*format == '0')
				f.zero_pad = true;
			else
				break;
		}
		while (*format >= '0' && *format <= '9')
			f.width = f.width * 10 + (size_t)(*format++ - '0');

		switch (*format)
		{
		case '\0':
			va_end(ap);
			return count;
		case 'c':
		{
			char c = (char)va_arg(ap, int);

			count += emit_field(&c, 1, &f, ' ');
			break;
		}
		case 's':
		{
			const char *s = va_arg(ap, const char *);

			if (!s)
				s = "(null)";
			count += emit_field(s, strlen(s), &f, ' ');
			break;
		}
		case 'd':
		case 'i':
		{
			int n = va_arg(ap, int);
			uint32_t magnitude = n < 0 ? 0u - (uint32_t)n : (uint32_t)n;

			count += emit_number(magnitude, 10, false, n < 0, &f);
			break;
		}
		case 'u':
			count += emit_number(va_arg(ap, unsigned int), 10, false, false, &f);
			break;
		case 'x':
		case 'X':
			count += emit_number(va_arg(ap, unsigned int), 16, *format == 'X', false, &f);
			break;
		case 'p':
			f.left_align = false;
			f.zero_pad = true;
			f.width = 8;
			count += emit('0') + emit('x');
			count += emit_number((uint32_t)(size_t)va_arg(ap, void *), 16, false, false, &f);
			break;
		case '%':
			count += emit('%');
			break;
		default: /* unknown conversion: print it as is */
			count += emit('%') + emit(*format);
			break;
		}
		format++;
	}
	va_end(ap);
	return count;
}
