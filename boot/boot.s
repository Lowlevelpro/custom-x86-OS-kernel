; boot.s -- Multiboot-compliant entry point for our kernel.
; This is the very first code that runs. GRUB loads us according to the
; Multiboot spec, jumps here, and we set up a stack and hand off to C.

MBALIGN     equ  1 << 0            ; align loaded modules on page boundaries
MEMINFO     equ  1 << 1            ; provide memory map to us
FLAGS       equ  MBALIGN | MEMINFO
MAGIC       equ  0x1BADB002        ; multiboot magic number GRUB checks for
CHECKSUM    equ -(MAGIC + FLAGS)   ; must make (magic + flags + checksum) == 0

; The Multiboot header must appear early in the binary (first 8KB) so GRUB
; can find it before the CPU is even in the mode we'll run in.
section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

; Reserve space for our stack. We can't use the BIOS stack anymore once
; GRUB hands off control, so we build our own here in .bss (zero-initialized).
section .bss
align 16
stack_bottom:
    resb 16384                     ; 16 KiB kernel stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    ; GRUB leaves us in 32-bit protected mode already, with paging off and
    ; interrupts disabled. Point ESP at the top of our stack (it grows down).
    mov esp, stack_top

    ; GRUB passes a magic number in EAX and a pointer to the multiboot info
    ; structure in EBX. Push them as arguments for kernel_main(magic, info).
    push ebx
    push eax
    call kernel_main

    ; kernel_main should never return, but if it does, halt forever rather
    ; than execute garbage.
    cli
.hang:
    hlt
    jmp .hang
