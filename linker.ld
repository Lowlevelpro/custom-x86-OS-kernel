/* linker.ld -- lays out our kernel binary in memory.
 *
 * Multiboot-loaded kernels traditionally start at 1MiB (0x100000): the
 * area below that is a minefield of legacy BIOS/VGA reserved regions,
 * so everyone just starts above it.
 */
ENTRY(_start)

SECTIONS
{
    . = 1M;

    /* Multiboot header must be near the start of the file, so its section
       comes first. */
    .multiboot : {
        *(.multiboot)
    }

    .text : {
        *(.text)
    }

    .rodata : {
        *(.rodata*)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(COMMON)
        *(.bss)
    }

    /* Symbol marking the end of the kernel image in memory. Our physical
       memory allocator uses this to know where free memory begins. */
    . = ALIGN(4096);
    kernel_end = .;
}
