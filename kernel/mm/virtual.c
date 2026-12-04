#include <mm/virtual.h>
#include <mm/physical.h>
#include <drivers/serial.h>

#define PAGE_SIZE 4096
#define PRESENT   (1ULL << 0)
#define WRITABLE  (1ULL << 1)
#define USER      (1ULL << 2)

static uint64_t *kernel_pml4 = NULL;
static uint64_t g_hhdm_offset = 0;

void vmm_init(uint64_t hhdm_offset) {
    g_hhdm_offset = hhdm_offset;

    // read the cr3 register so we get the address of the pml4 table
    // cr3 stands for "Control Register 3"
    // pml4 stands for "Page Map Level 4"
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    
    // convert physical address to virtual address using the HHDM offset
    // your house goes from road to backrooms
    kernel_pml4 = (uint64_t *)( (cr3 & 0xFFFFFFFFFFFFF000ULL) + g_hhdm_offset );

    serial_puts("[VMM] Initialized higher-half paging tables.\n");
}

bool vmm_map_page(uint64_t *pml4, uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags) {
    uint64_t pml4_idx = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdpt_idx = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_idx   = (virtual_addr >> 21) & 0x1FF;
    uint64_t pt_idx   = (virtual_addr >> 12) & 0x1FF;

    // pml4 entry (page map level 4)
    uint64_t *pdpt = NULL;
    if (!(pml4[pml4_idx] & PRESENT)) {
        void *new_frame = pmm_alloc_page();
        if (!new_frame) return false;
        pdpt = (uint64_t *)((uint64_t)new_frame + g_hhdm_offset);
        for (int i = 0; i < 512; i++) pdpt[i] = 0;
        pml4[pml4_idx] = (uint64_t)new_frame | PRESENT | WRITABLE | flags;
    } else {
        pdpt = (uint64_t *)((pml4[pml4_idx] & 0xFFFFFFFFFFFFF000ULL) + g_hhdm_offset);
    }

    // pdpt entry (page directory pointer table)
    uint64_t *pd = NULL;
    if (!(pdpt[pdpt_idx] & PRESENT)) {
        void *new_frame = pmm_alloc_page();
        if (!new_frame) return false;
        pd = (uint64_t *)((uint64_t)new_frame + g_hhdm_offset);
        for (int i = 0; i < 512; i++) pd[i] = 0;
        pdpt[pdpt_idx] = (uint64_t)new_frame | PRESENT | WRITABLE | flags;
    } else {
        pd = (uint64_t *)((pdpt[pdpt_idx] & 0xFFFFFFFFFFFFF000ULL) + g_hhdm_offset);
    }

    // pd entry (page directory)
    uint64_t *pt = NULL;
    if (!(pd[pd_idx] & PRESENT)) {
        void *new_frame = pmm_alloc_page();
        if (!new_frame) return false;
        pt = (uint64_t *)((uint64_t)new_frame + g_hhdm_offset);
        for (int i = 0; i < 512; i++) pt[i] = 0;
        pd[pd_idx] = (uint64_t)new_frame | PRESENT | WRITABLE | flags;
    } else {
        pt = (uint64_t *)((pd[pd_idx] & 0xFFFFFFFFFFFFF000ULL) + g_hhdm_offset);
    }

    // now map the page in the page table
    pt[pt_idx] = (physical_addr & 0xFFFFFFFFFFFFF000ULL) | PRESENT | WRITABLE | flags;

    // make tlb nuke itself so cpu doesnt use the old mapping
    asm volatile ("invlpg (%0)" : : "r"(virtual_addr) : "memory");
    return true;
}

uint64_t *vmm_get_kernel_pml4(void) {
    return kernel_pml4;
}