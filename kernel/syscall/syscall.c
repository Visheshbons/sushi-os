#include <syscall/syscall.h>
#include <drivers/serial.h>
#include <arch/x86_64/gdt/gdt.h>
#include <sched/sched.h>
#include <drivers/timer.h>
#include <mm/mmap.h>
#include <stdint.h>

#define MSR_EFER  0xC0000080
#define MSR_STAR  0xC0000081
#define MSR_LSTAR 0xC0000082
#define MSR_SFMASK 0xC0000084

#define EFER_SCE  (1ULL << 0)

extern void syscall_entry(void);

// kernel stack used when entering from ring 3 via syscall (bootstrap / fallback)
static uint8_t syscall_kernel_stack[16384] __attribute__((aligned(16)));
uint64_t syscall_kernel_stack_top = 0;

static inline void wrmsr(uint32_t msr, uint64_t value) {
    uint32_t lo = (uint32_t)(value & 0xFFFFFFFF);
    uint32_t hi = (uint32_t)(value >> 32);
    asm volatile ("wrmsr" : : "c"(msr), "a"(lo), "d"(hi));
}

static inline uint64_t rdmsr(uint32_t msr) {
    uint32_t lo, hi;
    asm volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

static uint64_t sys_write(uint64_t fd, const char *buf, uint64_t len) {
    (void)fd; // for now: everything goes to serial
    if (!buf) return (uint64_t)-1;
    for (uint64_t i = 0; i < len; i++) {
        serial_putc(buf[i]);
    }
    return len;
}

static uint64_t sys_read(uint64_t fd, char *buf, uint64_t len) {
    (void)fd;
    (void)buf;
    (void)len;
    return 0;
}

static void sys_exit(uint64_t code) {
    sched_exit(code);
}

uint64_t syscall_dispatch(struct syscall_frame *frame) {
    uint64_t num = frame->rax;
    uint64_t arg1 = frame->rdi;
    uint64_t arg2 = frame->rsi;
    uint64_t arg3 = frame->rdx;
    uint64_t arg4 = frame->r10;
    (void)arg4;

    switch (num) {
        case SYSCALL_READ:
            return sys_read(arg1, (char *)arg2, arg3);
        case SYSCALL_WRITE:
            return sys_write(arg1, (const char *)arg2, arg3);
        case SYS_MMAP:
            return sys_mmap(arg1, arg2, arg3, arg4, frame->r8, frame->r9);
        case SYS_MUNMAP:
            return (uint64_t)sys_munmap(arg1, arg2);
        case SYS_BRK:
            return sys_brk(arg1);
        case SYS_GETPID:
            return sched_getpid();
        case SYS_YIELD:
            sched_yield();
            return 0;
        case SYS_SLEEP:
            // arg1 = milliseconds (approx, based on PIT Hz configured as 1000)
            sched_sleep_ticks(arg1);
            return 0;
        case SYSCALL_EXIT:
            sys_exit(arg1);
            return 0;
        default:
            serial_puts("[syscall] unknown syscall: ");
            serial_put_hex(num);
            serial_puts("\n");
            return (uint64_t)-1;
    }
}

void syscall_init(void) {
    syscall_kernel_stack_top = (uint64_t)syscall_kernel_stack + sizeof(syscall_kernel_stack);
    // keep TSS.rsp0 in sync (used when interrupts arrive from ring 3)
    tss_set_rsp0(syscall_kernel_stack_top);

    // Enable SYSCALL/SYSRET
    uint64_t efer = rdmsr(MSR_EFER);
    efer |= EFER_SCE;
    wrmsr(MSR_EFER, efer);

    // STAR: syscall CS/SS base in bits 47:32, sysret base in bits 63:48.
    // sysret base = GDT_USER_DATA - 8 = 0x10 (so +8 => 0x18, +16 => 0x20)
    uint64_t star = ((uint64_t)(GDT_USER_DATA - 8) << 48) | ((uint64_t)GDT_KERNEL_CODE << 32);
    wrmsr(MSR_STAR, star);

    // LSTAR: syscall entry point
    wrmsr(MSR_LSTAR, (uint64_t)syscall_entry);

    // SFMASK: clear IF (bit 9) on syscall entry
    wrmsr(MSR_SFMASK, (1ULL << 9));

    serial_puts("[syscall] syscall/sysret initialized (LSTAR set)\n");
}
