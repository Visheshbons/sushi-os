#pragma once
#include <stdint.h>

#define SYSCALL_READ  0
#define SYSCALL_WRITE 1
#define SYS_MMAP      9
#define SYS_MUNMAP    11
#define SYS_BRK       12
#define SYS_YIELD     24
#define SYS_SLEEP     35
#define SYS_GETPID    39
#define SYSCALL_EXIT  60

struct syscall_frame {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11; // rflags saved by syscall
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rbp;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx; // return RIP saved by syscall
    uint64_t rbx;
    uint64_t rax; // syscall number on entry, return value on exit
};

void syscall_init(void);
uint64_t syscall_dispatch(struct syscall_frame *frame);
