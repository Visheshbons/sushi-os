#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>

bool pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset);
void *pmm_alloc_page(void);
void pmm_free_page(void *ptr);

uint64_t pmm_get_total_memory(void);
uint64_t pmm_get_free_memory(void);