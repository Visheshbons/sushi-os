[bits 64]
global gdt_flush
global tss_flush

gdt_flush:
    lgdt [rdi]              ; load new GDT pointer passed in RDI

    ; reload data segment registers with Kernel Data selector (0x10)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; far return to reload CS with Kernel Code selector (0x08)
    pop rdi                 ; pop return address
    mov rax, 0x08           ; push new CS
    push rax
    push rdi                ; push return address back
    retfq

tss_flush:
    ltr di                  ; load task register with TSS selector (arg in DI)
    ret
