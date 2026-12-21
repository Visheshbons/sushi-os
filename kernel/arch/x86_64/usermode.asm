[bits 64]
global enter_ring3
global user_stub_start
global user_stub_end

; void enter_ring3(uint64_t user_rip, uint64_t user_rsp)
; Enters ring 3 via iretq. Arguments: rdi=user_rip, rsi=user_rsp
enter_ring3:
    cli
    mov ax, 0x1B            ; user data selector (GDT_USER_DATA | RPL3 = 0x18|3)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; build iretq frame: SS, RSP, RFLAGS, CS, RIP
    push 0x1B               ; SS
    push rsi                ; RSP (user stack)
    pushfq
    pop rax
    or rax, 0x200           ; ensure IF=1 in usermode
    push rax                ; RFLAGS
    push 0x23               ; CS (GDT_USER_CODE | RPL3 = 0x20|3)
    push rdi                ; RIP
    iretq

; A tiny userspace payload copied to a user-mapped page.
; Uses syscall (Linux-style numbers we chose): write=1, exit=60.
user_stub_start:
    lea rsi, [rel .msg]
    mov rdi, 1              ; fd = 1
    mov rdx, .msg_end - .msg
    mov rax, 1              ; SYS_WRITE
    syscall

    xor rdi, rdi            ; exit code 0
    mov rax, 60             ; SYS_EXIT
    syscall

.hang:
    jmp .hang

.msg:
    db "[user] hello from ring 3 via syscall!", 10
.msg_end:

user_stub_end:
