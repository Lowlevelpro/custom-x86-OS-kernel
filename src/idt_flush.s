; idt_flush.s -- load the IDTR with LIDT, telling the CPU where our
; Interrupt Descriptor Table lives.
global idt_flush
idt_flush:
    mov eax, [esp+4]
    lidt [eax]
    ret
