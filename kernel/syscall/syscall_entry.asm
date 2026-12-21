[bits 64]
global syscall_entry
extern syscall_dispatch
extern syscall_kernel_stack_top

; On entry (from userspace via SYSCALL):
;   rax = syscall number
;   rdi, rsi, rdx, r10, r8, r9 = args (SysV/Linux convention)
;   rcx = return RIP, r11 = return RFLAGS
;   rsp = user stack
;
; We swap to a known kernel stack for the syscall handler. This is a minimal
; single-core setup (step 1). Proper per-process kernel stacks come in step 2.

syscall_entry:
    ; swap to kernel stack, save user rsp
    mov [rel user_rsp_tmp], rsp
    mov rsp, [rel syscall_kernel_stack_top]

    ; build syscall_frame (must match struct syscall_frame in syscall.h)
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

    mov rdi, rsp            ; pointer to syscall_frame
    call syscall_dispatch
    mov [rsp + 14*8], rax   ; return value -> saved rax slot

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

    ; restore user stack and return to ring 3
    mov rsp, [rel user_rsp_tmp]
    o64 sysret

section .bss
align 8
user_rsp_tmp: resq 1
