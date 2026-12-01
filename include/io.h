#ifndef IO_H
#define IO_H

#include "kernel.h"

/* Hardware on x86 is largely controlled through I/O ports rather than
   memory addresses -- the CPU has dedicated IN/OUT instructions for this.
   These tiny wrappers use inline assembly to issue them. */

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* A short delay by writing to an unused port (0x80 is conventionally used
   by BIOSes for POST codes, so writes to it are harmless and slow enough
   to give old hardware time to catch up after a real I/O operation). */
static inline void io_wait(void) {
    outb(0x80, 0);
}

#endif
