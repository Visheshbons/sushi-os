[bits 64]
extern exception_handler

%macro ISR_NOERRCODE 1
isr_stub_%1:
    push 0                  ; passed without error code
    push %1                 ; interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
isr_stub_%1:
    push %1                 ; other interrupt number, cpu should have pushed error code automatically
    jmp isr_common_stub
%endmacro

; CPU Exceptions 0-31
ISR_NOERRCODE 0             ; divide by zero
ISR_NOERRCODE 1             ; debug
ISR_NOERRCODE 2             ; non-maskable interrupt
ISR_NOERRCODE 3             ; breakpoint
ISR_NOERRCODE 4             ; overflow
ISR_NOERRCODE 5             ; bound range exceeded
ISR_NOERRCODE 6             ; invalid opcode
ISR_NOERRCODE 7             ; device not available
ISR_ERRCODE   8             ; double fault
ISR_NOERRCODE 9             ; coprocessor segment overrun
ISR_ERRCODE   10            ; invalid TSS (TSS stands for Task State Segment)
ISR_ERRCODE   11            ; segment not present
ISR_ERRCODE   12            ; stack-segment fault
ISR_ERRCODE   13            ; general protection fault
ISR_ERRCODE   14            ; page fault
ISR_NOERRCODE 15            ; reserved
ISR_NOERRCODE 16            ; x87 floating-point exception
ISR_ERRCODE   17            ; alignment check
ISR_NOERRCODE 18            ; machine check
ISR_NOERRCODE 19            ; SIMD floating-point exception
ISR_NOERRCODE 20            ; virtualization exception
ISR_ERRCODE   21            ; control protection exception
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28            ; hypervisor injection exception
ISR_ERRCODE   29            ; VMM communication exception
ISR_ERRCODE   30            ; security exception
ISR_NOERRCODE 31

isr_common_stub:
    ; save all general-purpose registers
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp            ; pass the pointer to struct interrupt_frame in RDI
    call exception_handler

    ; restore the registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16             ; ~nuke~ clean the pushed int_no and err_code
    iretq

global isr_stub_table
isr_stub_table:
%assign i 0
%rep 32
    dq isr_stub_%+i
%assign i i+1
%endrep