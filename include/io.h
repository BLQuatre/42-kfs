#ifndef IO_H
#define IO_H

#include "types.h"

/*
 * x86 has two address spaces: memory, and 64K "I/O ports" that only the
 * in/out instructions reach. C cannot express those instructions, so they
 * are inlined here. `volatile` forbids the compiler to cache, merge or hoist
 * a port access: every call really talks to the hardware.
 */

static inline void outb(uint16_t port, uint8_t value)
{
	__asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
	uint8_t value;

	__asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
	return value;
}

#endif
