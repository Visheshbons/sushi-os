#include <mm/mmap.h>
#include <mm/virtual.h>
#include <mm/physical.h>
#include <sched/sched.h>
#include <drivers/serial.h>
#include <string.h>

#define PAGE_SIZE 4096ULL

static inline uint64_t align_down_u64(uint64_t v) { return v & ~(PAGE_SIZE - 1); }
static inline uint64_t align_up_u64(uint64_t v) { return (v + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1); }

static bool map_anon_user_page(uint64_t *pml4, uint64_t va, uint64_t prot) {
    void *page = pmm_alloc_page();
    if (!page) return false;
    uint64_t flags = VMM_FLAG_USER;
    if (prot & PROT_WRITE) flags |= VMM_FLAG_WRITABLE;
    (void)prot;
    return vmm_map_page(pml4, va, (uint64_t)page, flags);
}

uint64_t sys_brk(uint64_t new_brk) {
    task_t *cur = sched_current();
    if (!cur || !cur->user) return (uint64_t)-1;
    if (cur->brk_start == 0) {
        /* initialize lazily for kernel-created user test without ELF */
        cur->brk_start = 0x0000000001000000ULL;
        cur->brk_current = cur->brk_start;
        cur->mmap_next = 0x00007FFFF0000000ULL;
    }

    if (new_brk == 0) {
        return cur->brk_current;
    }

    uint64_t old = cur->brk_current;
    uint64_t new_aligned = align_up_u64(new_brk);
    uint64_t old_aligned = align_up_u64(old);

    if (new_brk < cur->brk_start) return (uint64_t)-1;

    /* grow */
    if (new_aligned > old_aligned) {
        uint64_t cr3 = cur->cr3;
        uint64_t *pml4 = (uint64_t *)(vmm_get_hhdm_offset() + (cr3 & 0xFFFFFFFFFFFFF000ULL));
        for (uint64_t va = old_aligned; va < new_aligned; va += PAGE_SIZE) {
            if (!map_anon_user_page(pml4, va, PROT_READ | PROT_WRITE)) {
                return (uint64_t)-1;
            }
        }
    }
    /* shrink: we don't unmap pages for now (simple) */

    cur->brk_current = new_brk;
    return cur->brk_current;
}

uint64_t sys_mmap(uint64_t addr, uint64_t length, uint64_t prot, uint64_t flags, uint64_t fd, uint64_t offset) {
    (void)fd; (void)offset;
    task_t *cur = sched_current();
    if (!cur || !cur->user) return (uint64_t)-1;
    if (length == 0) return (uint64_t)-1;
    if (!(flags & MAP_ANONYMOUS)) {
        /* file-backed mmap not implemented yet */
        return (uint64_t)-1;
    }

    uint64_t size = align_up_u64(length);
    uint64_t va = 0;
    if (flags & MAP_FIXED) {
        va = align_down_u64(addr);
        if (va == 0) return (uint64_t)-1;
    } else {
        if (cur->mmap_next == 0) cur->mmap_next = 0x00007FFFF0000000ULL;
        va = cur->mmap_next - size;
        cur->mmap_next = va - PAGE_SIZE;
    }

    uint64_t cr3 = cur->cr3;
    uint64_t *pml4 = (uint64_t *)(vmm_get_hhdm_offset() + (cr3 & 0xFFFFFFFFFFFFF000ULL));
    for (uint64_t p = va; p < va + size; p += PAGE_SIZE) {
        if (!map_anon_user_page(pml4, p, prot)) return (uint64_t)-1;
    }
    return va;
}

int sys_munmap(uint64_t addr, uint64_t length) {
    (void)addr; (void)length;
    /* minimal stub: no-op */
    return 0;
}

bool vmm_handle_page_fault(uint64_t fault_addr, uint64_t err_code) {
    (void)err_code;
    task_t *cur = sched_current();
    if (!cur || !cur->user) return false;

    uint64_t addr = fault_addr & ~(PAGE_SIZE - 1);
    uint64_t cr3 = cur->cr3;
    uint64_t *pml4 = (uint64_t *)(vmm_get_hhdm_offset() + (cr3 & 0xFFFFFFFFFFFFF000ULL));

    /* Stack growth: allow faults within 1MB below current mapped stack, above a guard */
    if (cur->user_stack_low != 0) {
        uint64_t guard = (cur->user_stack_low > (1024 * 1024)) ? (cur->user_stack_low - (1024 * 1024)) : 0;
        if (fault_addr >= guard && fault_addr < cur->user_stack_top) {
            /* map pages from addr up to current stack_low */
            uint64_t start = addr;
            uint64_t end = cur->user_stack_low;
            if (start >= end) start = addr;
            for (uint64_t va = start; va < end; va += PAGE_SIZE) {
                uint64_t phys = vmm_virt_to_phys(pml4, va);
                if (phys == 0) {
                    if (!map_anon_user_page(pml4, va, PROT_READ | PROT_WRITE)) return false;
                }
            }
            if (addr < cur->user_stack_low) cur->user_stack_low = addr;
            return true;
        }
    }
    return false;
}
