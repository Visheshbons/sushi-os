[bits 64]
global enter_ring3
global user_stub_start
global user_stub_end

; void enter_ring3(uint64_t user_rip, uint64_t user_rsp)
; (kept for manual use; scheduler now enters usermode via iret frame)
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
; Uses syscall ABI: write=1, getpid=39, yield=24, sleep=35(ms), exit=60.
user_stub_start:
    ; write greeting
    lea rsi, [rel .msg]
    mov rdi, 1
    mov rdx, .msg_end - .msg
    mov rax, 1              ; SYS_WRITE
    syscall

    ; getpid
    mov rax, 39             ; SYS_GETPID
    syscall
    ; (pid in rax, we don't format it here; kernel can log it if needed)

    ; yield
    mov rax, 24             ; SYS_YIELD
    syscall

    ; sleep 100ms
    mov rdi, 100
    mov rax, 35             ; SYS_SLEEP
    syscall

    ; write bye
    lea rsi, [rel .msg2]
    mov rdi, 1
    mov rdx, .msg2_end - .msg2
    mov rax, 1
    syscall

    xor rdi, rdi            ; exit code 0
    mov rax, 60             ; SYS_EXIT
    syscall

.hang:
    jmp .hang

.msg:
    db "[user] hello from ring 3 (pid via getpid, then yield+sleep)", 10
.msg_end:
.msg2:
    db "[user] bye from ring 3", 10
.msg2_end:

user_stub_end:
