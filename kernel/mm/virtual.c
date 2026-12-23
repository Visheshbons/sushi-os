#include <mm/virtual.h>
#include <mm/physical.h>
#include <drivers/serial.h>
#include <string.h>

#define PAGE_SIZE 4096ULL
#define PRESENT   (1ULL << 0)
#define WRITABLE  (1ULL << 1)
#define USER      (1ULL << 2)
#define NX        (1ULL << 63)

static uint64_t *kernel_pml4 = NULL;
static uint64_t kernel_pml4_phys = 0;
static uint64_t g_hhdm_offset = 0;

static inline uint64_t *phys_to_virt(uint64_t phys) {
    return (uint64_t *)(phys + g_hhdm_offset);
}

static inline uint64_t read_cr3(void) {
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

void vmm_init(uint64_t hhdm_offset) {
    g_hhdm_offset = hhdm_offset;

    uint64_t cr3 = read_cr3();
    kernel_pml4_phys = cr3 & 0xFFFFFFFFFFFFF000ULL;
    kernel_pml4 = (uint64_t *)(kernel_pml4_phys + g_hhdm_offset);

    serial_puts("[VMM] Initialized higher-half paging tables.\n");
}

uint64_t vmm_get_hhdm_offset(void) { return g_hhdm_offset; }
uint64_t *vmm_get_kernel_pml4(void) { return kernel_pml4; }
uint64_t vmm_get_kernel_pml4_phys(void) { return kernel_pml4_phys; }

void vmm_switch(uint64_t pml4_phys) {
    asm volatile ("mov %0, %%cr3" : : "r"(pml4_phys) : "memory");
}

static uint64_t *get_or_create(uint64_t *table, uint16_t idx, uint64_t flags) {
    if (!(table[idx] & PRESENT)) {
        void *new_frame = pmm_alloc_page();
        if (!new_frame) return NULL;
        uint64_t *virt = phys_to_virt((uint64_t)new_frame);
        memset(virt, 0, PAGE_SIZE);
        // propagate USER/WRITABLE as needed for intermediate entries
        uint64_t entry_flags = PRESENT | WRITABLE;
        if (flags & USER) entry_flags |= USER;
        table[idx] = ((uint64_t)new_frame & 0xFFFFFFFFFFFFF000ULL) | entry_flags;
        return virt;
    } else {
        // ensure USER is set on intermediate entry if requested
        if ((flags & USER) && !(table[idx] & USER)) {
            table[idx] |= USER;
        }
        if (flags & WRITABLE) {
            table[idx] |= WRITABLE;
        }
        uint64_t phys = table[idx] & 0xFFFFFFFFFFFFF000ULL;
        return phys_to_virt(phys);
    }
}

bool vmm_map_page(uint64_t *pml4, uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags) {
    uint64_t pml4_idx = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdpt_idx = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_idx   = (virtual_addr >> 21) & 0x1FF;
    uint64_t pt_idx   = (virtual_addr >> 12) & 0x1FF;

    uint64_t *pdpt = get_or_create(pml4, (uint16_t)pml4_idx, flags);
    if (!pdpt) return false;
    uint64_t *pd = get_or_create(pdpt, (uint16_t)pdpt_idx, flags);
    if (!pd) return false;
    uint64_t *pt = get_or_create(pd, (uint16_t)pd_idx, flags);
    if (!pt) return false;

    uint64_t entry = (physical_addr & 0xFFFFFFFFFFFFF000ULL) | PRESENT | (flags & (WRITABLE | USER | NX));
    pt[pt_idx] = entry;

    asm volatile ("invlpg (%0)" : : "r"(virtual_addr) : "memory");
    return true;
}

bool vmm_map_page_in_active(uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags) {
    uint64_t cr3 = read_cr3() & 0xFFFFFFFFFFFFF000ULL;
    uint64_t *pml4 = phys_to_virt(cr3);
    return vmm_map_page(pml4, virtual_addr, physical_addr, flags);
}

uint64_t vmm_virt_to_phys(uint64_t *pml4, uint64_t virt) {
    uint64_t pml4_idx = (virt >> 39) & 0x1FF;
    uint64_t pdpt_idx = (virt >> 30) & 0x1FF;
    uint64_t pd_idx   = (virt >> 21) & 0x1FF;
    uint64_t pt_idx   = (virt >> 12) & 0x1FF;
    uint64_t offset   = virt & 0xFFF;

    if (!(pml4[pml4_idx] & PRESENT)) return 0;
    uint64_t *pdpt = phys_to_virt(pml4[pml4_idx] & 0xFFFFFFFFFFFFF000ULL);
    if (!(pdpt[pdpt_idx] & PRESENT)) return 0;
    uint64_t *pd = phys_to_virt(pdpt[pdpt_idx] & 0xFFFFFFFFFFFFF000ULL);
    if (!(pd[pd_idx] & PRESENT)) return 0;
    uint64_t *pt = phys_to_virt(pd[pd_idx] & 0xFFFFFFFFFFFFF000ULL);
    if (!(pt[pt_idx] & PRESENT)) return 0;
    return (pt[pt_idx] & 0xFFFFFFFFFFFFF000ULL) + offset;
}

uint64_t *vmm_new_address_space(void) {
    void *frame = pmm_alloc_page();
    if (!frame) return NULL;
    uint64_t *new_pml4 = phys_to_virt((uint64_t)frame);
    memset(new_pml4, 0, PAGE_SIZE);

    // Share kernel higher-half (upper 256 entries). This maps kernel space into every process.
    for (int i = 256; i < 512; i++) {
        new_pml4[i] = kernel_pml4[i];
    }
    return new_pml4;
}

uint64_t vmm_address_space_phys(uint64_t *pml4_virt) {
    // pml4_virt is in HHDM
    uint64_t v = (uint64_t)pml4_virt;
    if (v >= g_hhdm_offset) return v - g_hhdm_offset;
    return vmm_virt_to_phys(kernel_pml4, v);
}

bool vmm_map_user_range(uint64_t *pml4, uint64_t virt, uint64_t phys, size_t size, uint64_t flags) {
    uint64_t start = virt & ~(PAGE_SIZE - 1);
    uint64_t end = (virt + size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    uint64_t p = phys & ~(PAGE_SIZE - 1);
    for (uint64_t a = start; a < end; a += PAGE_SIZE, p += PAGE_SIZE) {
        if (!vmm_map_page(pml4, a, p, flags | USER)) return false;
    }
    return true;
}
