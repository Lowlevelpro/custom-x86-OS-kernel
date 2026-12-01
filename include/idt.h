#ifndef IDT_H
#define IDT_H

#include "kernel.h"

/* Snapshot of CPU registers at the moment an interrupt fired. Built up by
   the assembly stubs in isr.s before they call into C -- the field order
   here must exactly match the order those stubs push things onto the
   stack, since we're just reinterpreting the stack as this struct. */
typedef struct {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
} registers_t;

typedef void (*isr_handler_t)(registers_t *regs);

void idt_init(void);

/* Register a C handler for a specific interrupt/IRQ number (0-47).
   Used by the PIT timer and PS/2 keyboard drivers to hook their IRQs. */
void idt_register_handler(uint8_t n, isr_handler_t handler);

#endif
