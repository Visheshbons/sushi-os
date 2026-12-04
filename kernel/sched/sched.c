#include <sched/sched.h>
#include <drivers/serial.h>

#define MAX_TASKS 16

static task_t task_list[MAX_TASKS];
static int current_task_idx = 0;

void sched_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        task_list[i].active = false;
        task_list[i].id = i;
    }

    // task 0 is always the kernel so it is always active
    task_list[0].active = true;
    current_task_idx = 0;

    serial_puts("[Sched] Multitasking scheduler initialized.\n");
}

void sched_yield(void) {
    // todo: use a better scheduling algorithm (not round-robin)
    for (int i = 1; i <= MAX_TASKS; i++) {
        int next_idx = (current_task_idx + i) % MAX_TASKS;
        if (task_list[next_idx].active) {
            current_task_idx = next_idx;
            break;
        }
    }
}