#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

void vmm_init(uint64_t hhdm_offset);
bool vmm_map_page(uint64_t *pml4, uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags);
uint64_t *vmm_get_kernel_pml4(void);