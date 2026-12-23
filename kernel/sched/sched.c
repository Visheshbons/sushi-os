#include <sched/sched.h>
#include <mm/heap.h>
#include <drivers/serial.h>
#include <drivers/timer.h>
#include <arch/x86_64/gdt/gdt.h>
#include <string.h>

static task_t tasks[MAX_TASKS];
static int current_task = 0;
static uint64_t next_pid = 1;
static bool scheduler_started = false;

extern uint64_t syscall_kernel_stack_top; // defined in syscall.c

static void task_set_name(task_t *t, const char *name) {
    size_t i = 0;
    if (!name) name = "?";
    while (name[i] && i < TASK_NAME_MAX - 1) {
        t->name[i] = name[i];
        i++;
    }
    t->name[i] = '\0';
}

task_t *sched_current(void) {
    return &tasks[current_task];
}

task_t *sched_get(uint64_t pid) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state != TASK_UNUSED && tasks[i].pid == pid) return &tasks[i];
    }
    return NULL;
}

void sched_sync_kernel_stack(void) {
    task_t *cur = sched_current();
    if (cur && cur->kernel_stack_top) {
        syscall_kernel_stack_top = cur->kernel_stack_top;
        tss_set_rsp0(cur->kernel_stack_top);
    }
}

void sched_init(void) {
    memset(tasks, 0, sizeof(tasks));

    // Task slot 0 represents the boot/kernel main thread.
    tasks[0].pid = next_pid++;
    tasks[0].ppid = 0;
    tasks[0].state = TASK_RUNNING;
    task_set_name(&tasks[0], "kernel");
    tasks[0].kernel_stack = NULL; // uses boot stack; we won't free it
    tasks[0].kernel_stack_top = 0;
    tasks[0].cr3 = 0; // filled by sched_start() / first tick
    tasks[0].user = false;
    tasks[0].sleep_until_ticks = 0;
    tasks[0].cwd_fd = -1;

    current_task = 0;
    serial_puts("[sched] scheduler initialized (kernel task pid=1)\n");
}

void sched_start(void) {
    // capture current CR3 as kernel address space
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    tasks[0].cr3 = cr3;
    scheduler_started = true;
    serial_puts("[sched] scheduler started\n");
}

static int find_free_slot(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_UNUSED) return i;
    }
    return -1;
}

static void task_trampoline_kernel(void (*entry)(void)) {
    entry();
    sched_exit(0);
}

// Build an initial interrupt_frame on the task's kernel stack so the first
// context switch can "return" into the entry point.
static uint64_t make_kernel_frame(task_t *t, void (*entry)(void)) {
    uint8_t *top = t->kernel_stack + KERNEL_STACK_SIZE;
    // align to 16
    uintptr_t sp = (uintptr_t)top;
    sp &= ~(uintptr_t)0xF;

    // place interrupt_frame at top of stack
    sp -= sizeof(struct interrupt_frame);
    struct interrupt_frame *f = (struct interrupt_frame *)sp;
    memset(f, 0, sizeof(*f));

    f->rdi = (uint64_t)entry;           // arg to trampoline
    f->rip = (uint64_t)task_trampoline_kernel; // start here
    f->cs = 0x08;                       // kernel code
    f->ss = 0x10;                       // kernel data
    f->rflags = 0x202;                  // IF=1
    f->rsp = (uint64_t)(top);           // stack pointer as seen by iret frame
    f->int_no = 0;
    f->err_code = 0;

    return (uint64_t)f;
}

int sched_create_kernel_task(const char *name, void (*entry)(void)) {
    int slot = find_free_slot();
    if (slot < 0) return -1;

    uint8_t *stack = (uint8_t *)kmalloc(KERNEL_STACK_SIZE);
    if (!stack) return -1;
    memset(stack, 0, KERNEL_STACK_SIZE);

    task_t *t = &tasks[slot];
    memset(t, 0, sizeof(*t));
    t->pid = next_pid++;
    t->ppid = sched_current()->pid;
    t->state = TASK_READY;
    task_set_name(t, name);
    t->kernel_stack = stack;
    t->kernel_stack_top = (uint64_t)stack + KERNEL_STACK_SIZE;
    t->rsp = make_kernel_frame(t, entry);

    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    t->cr3 = cr3;
    t->user = false;
    t->sleep_until_ticks = 0;
    t->cwd_fd = -1;

    serial_puts("[sched] created kernel task pid=");
    serial_put_hex(t->pid);
    serial_puts(" name=");
    serial_puts(t->name);
    serial_puts("\n");
    return (int)t->pid;
}

static void task_trampoline_user(void) {
    // shouldn't be called; user tasks start via iret frame directly
    sched_exit(0);
}

static uint64_t make_user_frame(task_t *t, uint64_t entry, uint64_t user_rsp) {
    uint8_t *top = t->kernel_stack + KERNEL_STACK_SIZE;
    uintptr_t sp = (uintptr_t)top;
    sp &= ~(uintptr_t)0xF;
    sp -= sizeof(struct interrupt_frame);
    struct interrupt_frame *f = (struct interrupt_frame *)sp;
    memset(f, 0, sizeof(*f));

    f->rip = entry;
    f->cs = 0x23;          // user code (GDT_USER_CODE | RPL3)
    f->ss = 0x1B;          // user data (GDT_USER_DATA | RPL3)
    f->rflags = 0x202;     // IF=1
    f->rsp = user_rsp;
    f->int_no = 0;
    f->err_code = 0;
    return (uint64_t)f;
}

int sched_create_user_process(const char *name, uint64_t entry, uint64_t user_rsp, uint64_t cr3_phys,
                              uint64_t brk_start, uint64_t user_stack_low) {
    int slot = find_free_slot();
    if (slot < 0) return -1;

    uint8_t *stack = (uint8_t *)kmalloc(KERNEL_STACK_SIZE);
    if (!stack) return -1;
    memset(stack, 0, KERNEL_STACK_SIZE);

    task_t *t = &tasks[slot];
    memset(t, 0, sizeof(*t));
    t->pid = next_pid++;
    t->ppid = sched_current()->pid;
    t->state = TASK_READY;
    task_set_name(t, name);
    t->kernel_stack = stack;
    t->kernel_stack_top = (uint64_t)stack + KERNEL_STACK_SIZE;
    t->rsp = make_user_frame(t, entry, user_rsp);
    t->cr3 = cr3_phys;
    t->user = true;
    t->user_entry = entry;
    t->user_stack_top = user_rsp;
    t->user_stack_low = user_stack_low;
    t->brk_start = brk_start;
    t->brk_current = brk_start;
    t->mmap_next = (user_stack_low - 0x100000ULL) & ~0xFFFULL; /* below stack */
    t->sleep_until_ticks = 0;
    t->cwd_fd = -1;
    (void)task_trampoline_user;

    serial_puts("[sched] created user process pid=");
    serial_put_hex(t->pid);
    serial_puts(" name=");
    serial_puts(t->name);
    serial_puts("\n");
    return (int)t->pid;
}

static void wake_sleepers(uint64_t now) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_SLEEPING && now >= tasks[i].sleep_until_ticks) {
            tasks[i].state = TASK_READY;
        }
    }
}

static int pick_next(int from) {
    for (int i = 1; i <= MAX_TASKS; i++) {
        int idx = (from + i) % MAX_TASKS;
        if (tasks[idx].state == TASK_READY) return idx;
    }
    // fall back to current if it's runnable
    if (tasks[from].state == TASK_RUNNING || tasks[from].state == TASK_READY) return from;
    // otherwise pick any runnable (including idle kernel task 0)
    for (int i = 0; i < MAX_TASKS; i++) {
        if (tasks[i].state == TASK_READY || tasks[i].state == TASK_RUNNING) return i;
    }
    return 0;
}

uint64_t sched_tick(struct interrupt_frame *frame) {
    if (!scheduler_started) {
        return (uint64_t)frame;
    }

    uint64_t now = timer_get_ticks();
    wake_sleepers(now);

    task_t *cur = &tasks[current_task];
    // save current context
    cur->rsp = (uint64_t)frame;
    if (cur->state == TASK_RUNNING) {
        cur->state = TASK_READY;
    }

    int next = pick_next(current_task);
    if (next < 0) next = 0;

    task_t *nxt = &tasks[next];
    nxt->state = TASK_RUNNING;
    current_task = next;

    // switch address space if needed
    if (nxt->cr3) {
        uint64_t cur_cr3;
        asm volatile ("mov %%cr3, %0" : "=r"(cur_cr3));
        if (cur_cr3 != nxt->cr3) {
            asm volatile ("mov %0, %%cr3" : : "r"(nxt->cr3) : "memory");
        }
    }

    // update TSS.RSP0 / syscall kernel stack for the incoming task
    if (nxt->kernel_stack_top) {
        syscall_kernel_stack_top = nxt->kernel_stack_top;
        tss_set_rsp0(nxt->kernel_stack_top);
    }

    return nxt->rsp;
}

void sched_yield(void) {
    task_t *cur = sched_current();
    cur->state = TASK_READY;
    // enable interrupts and wait for timer to preempt us
    asm volatile ("sti; hlt");
}

void sched_exit(uint64_t code) {
    task_t *cur = sched_current();
    serial_puts("[sched] task pid=");
    serial_put_hex(cur->pid);
    serial_puts(" exited with code ");
    serial_put_hex(code);
    serial_puts("\n");
    cur->state = TASK_ZOMBIE;
    // never return; wait for preemption
    for (;;) {
        asm volatile ("sti; hlt");
    }
}

void sched_sleep_ticks(uint64_t ticks) {
    task_t *cur = sched_current();
    cur->sleep_until_ticks = timer_get_ticks() + ticks;
    cur->state = TASK_SLEEPING;
    while (cur->state == TASK_SLEEPING) {
        asm volatile ("sti; hlt");
    }
}

uint64_t sched_getpid(void) {
    return sched_current()->pid;
}
