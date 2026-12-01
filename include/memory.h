#ifndef MEMORY_H
#define MEMORY_H

#include "kernel.h"

void memory_init(uint32_t heap_start, uint32_t heap_size);
void *kmalloc(size_t size);
void kfree(void *ptr);

/* Stats for the shell's "meminfo" command. */
uint32_t memory_total(void);
uint32_t memory_used(void);

#endif
