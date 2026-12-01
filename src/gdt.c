/* gdt.c -- Global Descriptor Table setup.
 *
 * x86 protected mode requires a GDT describing memory "segments" before
 * it will let you do much of anything. Modern kernels (including this
 * one) don't actually use segmentation for memory protection -- that's
 * paging's job -- so we set up a "flat" model: one code and one data
 * segment, each covering the full 4GB address space, effectively
 * making segmentation a no-op we can otherwise ignore.
 */
#include "gdt.h"
#include "kernel.h"

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

#define GDT_ENTRIES 3
static struct gdt_entry gdt[GDT_ENTRIES];
static struct gdt_ptr   gdtp;

/* Implemented in gdt_flush.s: loads the GDTR via LGDT and reloads every
   segment register so the CPU actually starts using our new table. */
extern void gdt_flush(uint32_t gdtr_addr);

static void gdt_set_gate(int num, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t gran) {
    gdt[num].base_low    = base & 0xFFFF;
    gdt[num].base_middle  = (base >> 16) & 0xFF;
    gdt[num].base_high    = (base >> 24) & 0xFF;
    gdt[num].limit_low    = limit & 0xFFFF;
    gdt[num].granularity  = (limit >> 16) & 0x0F;
    gdt[num].granularity |= gran & 0xF0;
    gdt[num].access       = access;
}

void gdt_init(void) {
    gdtp.limit = (sizeof(struct gdt_entry) * GDT_ENTRIES) - 1;
    gdtp.base  = (uint32_t)&gdt;

    gdt_set_gate(0, 0, 0, 0, 0);                     /* null descriptor: required by the CPU */
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);       /* code: present, ring0, executable/readable */
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);       /* data: present, ring0, writable */

    gdt_flush((uint32_t)&gdtp);
}
