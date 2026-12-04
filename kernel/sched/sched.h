#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint64_t id;
    uint64_t rsp; // stack pointer for context switching bc we kinda need it
                  // i don't even know what a stack pointer is
    bool active;
} task_t;

void sched_init(void);
void sched_yield(void);