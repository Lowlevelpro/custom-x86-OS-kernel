#ifndef GDT_H
#define GDT_H

/* Sets up a flat GDT: one code segment and one data segment, both
   spanning the entire 4GB address space. We're not using x86 segmentation
   for protection (paging will do that later); the GDT is just mandatory
   scaffolding the CPU insists on having in protected mode. */
void gdt_init(void);

#endif
