; isr.s -- Interrupt/exception entry stubs.
;
; The CPU jumps straight to whatever address is in the IDT when an
; interrupt fires -- there's no room to pass information about *which*
; interrupt it was. So we generate one tiny stub per interrupt number
; whose only job is to push that number (and, for exceptions that don't
; have one, a dummy error code) and then fall through to shared C-calling
; code. This is standard boilerplate; almost every hobby OS has some
; version of this file.

%macro ISR_NOERR 1
global isr%1
isr%1:
    cli
    push dword 0        ; dummy error code, so the stack shape is uniform
    push dword %1
    jmp isr_common_stub
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    cli
    push dword %1        ; CPU already pushed a real error code for us
    jmp isr_common_stub
%endmacro

%macro IRQ 2
global irq%1
irq%1:
    cli
    push dword 0
    push dword %2
    jmp irq_common_stub
%endmacro

; CPU exceptions 0-31. Most don't push an error code; 8, 10-14, and 17 do
; (this is fixed by the x86 architecture, not something we choose).
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_NOERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_NOERR 30
ISR_NOERR 31

; Hardware IRQs 0-15, remapped by the PIC to interrupt vectors 32-47 (see
; idt.c) so they don't collide with the CPU exceptions above.
IRQ 0, 32
IRQ 1, 33
IRQ 2, 34
IRQ 3, 35
IRQ 4, 36
IRQ 5, 37
IRQ 6, 38
IRQ 7, 39
IRQ 8, 40
IRQ 9, 41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44
IRQ 13, 45
IRQ 14, 46
IRQ 15, 47

extern isr_handler
extern irq_handler

; Common tail for CPU exceptions: save the rest of the register state,
; switch to kernel data segments (in case we interrupted user code later),
; call the C dispatcher with a pointer to the saved registers, then
; restore everything and return from the interrupt.
isr_common_stub:
    pusha
    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call isr_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8    ; clean up the error code and interrupt number we pushed
    sti
    iret

; Same idea, for hardware IRQs -- kept separate mainly so IRQ handling can
; be told apart from exception handling in the C dispatcher if needed.
irq_common_stub:
    pusha
    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call irq_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    sti
    iret
