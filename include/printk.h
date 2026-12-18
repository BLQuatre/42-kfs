#ifndef PRINTK_H
#define PRINTK_H

int printk(const char *format, ...) __attribute__((format(printf, 1, 2)));

#endif
