#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <arch/x86_64/interrupts/isr.h>

#define MAX_TASKS 16
#define TASK_NAME_MAX 32
#define KERNEL_STACK_SIZE 16384

typedef enum {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_SLEEPING,
    TASK_ZOMBIE
} task_state_t;

typedef struct {
    uint64_t pid;
    uint64_t ppid;
    task_state_t state;
    char name[TASK_NAME_MAX];

    // saved kernel stack pointer (points to an interrupt_frame on kernel stack)
    uint64_t rsp;
    uint8_t *kernel_stack;
    uint64_t kernel_stack_top;

    // address space (physical PML4 base)
    uint64_t cr3;

    // user-mode info
    bool user;
    uint64_t user_entry;
    uint64_t user_stack_top;  // initial top (high address)
    uint64_t user_stack_low;  // currently mapped low bound

    // simple user memory layout
    uint64_t brk_start;
    uint64_t brk_current;
    uint64_t mmap_next;       // grows down from below stack

    // scheduling
    uint64_t sleep_until_ticks;

    // placeholders for later (fd table, cwd)
    int cwd_fd;
} task_t;

void sched_init(void);
void sched_start(void);

/* Called from IRQ0 handler. Returns the rsp to resume (may be same or switched). */
uint64_t sched_tick(struct interrupt_frame *frame);

task_t *sched_current(void);
task_t *sched_get(uint64_t pid);

int sched_create_kernel_task(const char *name, void (*entry)(void));

/* Create a user process from an already-mapped user image.
 * entry/rsp are user virtual addresses; cr3_phys is the PML4 physical address. */
int sched_create_user_process(const char *name, uint64_t entry, uint64_t user_rsp, uint64_t cr3_phys,
                              uint64_t brk_start, uint64_t user_stack_low);

void sched_yield(void);
void sched_exit(uint64_t code);
void sched_sleep_ticks(uint64_t ticks);
uint64_t sched_getpid(void);

/* Update global syscall kernel stack/TSS rsp0 for current task. */
void sched_sync_kernel_stack(void);
