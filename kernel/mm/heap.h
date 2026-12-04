#pragma once
#include <stddef.h>

void heap_init(void);
void *kmalloc(size_t size);
void kfree(void *ptr); // todo: actually use this to free memory (currently does nothing)