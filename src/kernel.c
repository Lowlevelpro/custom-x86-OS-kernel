/* kernel.c -- kernel_main() is where GRUB's baton gets handed to us.
 *
 * This function runs once, in order, every piece of setup the rest of
 * the kernel depends on: segments (GDT), interrupts (IDT + PIC), the
 * heap, and our two device drivers, before finally starting the shell.
 * Ordering matters here -- e.g. the keyboard driver registers an IRQ
 * handler, so the IDT must already exist; interrupts must stay disabled
 * until every handler is registered, or a stray IRQ could jump into an
 * empty/garbage IDT entry.
 */
#include "kernel.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "timer.h"
#include "keyboard.h"
#include "memory.h"
#include "shell.h"

#define MULTIBOOT_MAGIC 0x2BADB002

/* Partial view of the Multiboot info structure -- we only care about the
   memory-size fields here. See the Multiboot spec for the full layout
   if you want to parse the memory map, modules, etc. */
struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper; /* KiB of memory above 1MiB, if flags bit 0 is set */
} __attribute__((packed));

/* Provided by linker.ld: the address right after our kernel's own code
   and data, i.e. the first byte of memory we're free to use for a heap. */
extern uint32_t kernel_end;

#define DEFAULT_HEAP_SIZE (1 * 1024 * 1024) /* 1 MiB, plenty for a toy shell */

void kernel_main(uint32_t magic, struct multiboot_info *mb_info) {
    vga_init();
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write("Booting myos...\n\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) {
        vga_set_color(VGA_WHITE, VGA_RED);
        vga_write("Warning: not booted by a Multiboot-compliant loader!\n");
        vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    }

    vga_write("[ ok ] GDT\n");
    gdt_init();

    vga_write("[ ok ] IDT + PIC remap\n");
    idt_init();

    vga_write("[ ok ] Timer (100 Hz)\n");
    timer_init(100);

    vga_write("[ ok ] Keyboard\n");
    keyboard_init();

    uint32_t heap_start = (uint32_t)&kernel_end;
    uint32_t heap_size = DEFAULT_HEAP_SIZE;
    if (mb_info && (mb_info->flags & 1)) {
        /* We know how much real memory exists above 1MiB; don't claim
           more heap than physically exists. */
        uint32_t available = mb_info->mem_upper * 1024;
        uint32_t used_below_heap = heap_start - 0x100000;
        if (available > used_below_heap && available - used_below_heap < heap_size) {
            heap_size = available - used_below_heap;
        }
    }
    memory_init(heap_start, heap_size);
    vga_write("[ ok ] Heap (");
    vga_write_dec(heap_size / 1024);
    vga_write(" KiB)\n\n");

    /* Only now that every handler is registered do we let interrupts
       actually fire. */
    __asm__ volatile ("sti");

    vga_set_color(VGA_LIGHT_MAGENTA, VGA_BLACK);
    vga_write("Welcome! Type 'help' to see available commands.\n\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    shell_run();

    /* shell_run() never returns, but just in case: */
    for (;;) __asm__ volatile ("hlt");
}
