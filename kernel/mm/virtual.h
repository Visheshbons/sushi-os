#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PAGE_SIZE 4096ULL
#define VMM_FLAG_PRESENT (1ULL << 0)
#define VMM_FLAG_WRITABLE (1ULL << 1)
#define VMM_FLAG_USER (1ULL << 2)
#define VMM_FLAG_NX (1ULL << 63)

void vmm_init(uint64_t hhdm_offset);
uint64_t vmm_get_hhdm_offset(void);

bool vmm_map_page(uint64_t *pml4, uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags);
bool vmm_map_page_in_active(uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags);

uint64_t *vmm_get_kernel_pml4(void);
uint64_t vmm_get_kernel_pml4_phys(void);

uint64_t *vmm_new_address_space(void); /* returns virtual ptr to new PML4 (phys accessible via HHDM) */
uint64_t vmm_address_space_phys(uint64_t *pml4_virt);
void vmm_switch(uint64_t pml4_phys);

uint64_t vmm_virt_to_phys(uint64_t *pml4, uint64_t virt);

bool vmm_map_user_range(uint64_t *pml4, uint64_t virt, uint64_t phys, size_t size, uint64_t flags);
