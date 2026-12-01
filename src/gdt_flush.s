; gdt_flush.s -- load the GDTR and reload segment registers.
;
; Loading a new GDT with LGDT doesn't actually change anything by itself:
; the CPU caches segment descriptors in hidden registers, so we have to
; explicitly reload every segment register to force it to look at the
; new table. CS can only be reloaded via a far jump (you can't just MOV
; into it), which is why this needs to be assembly.

global gdt_flush
gdt_flush:
    mov eax, [esp+4]   ; the pointer to our gdt_ptr struct, passed as arg
    lgdt [eax]

    mov ax, 0x10       ; 0x10 = offset of our data segment in the GDT (entry 2)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jmp 0x08:.flush    ; 0x08 = offset of our code segment (entry 1); far
.flush:                ; jump forces CS to reload with the new selector
    ret
