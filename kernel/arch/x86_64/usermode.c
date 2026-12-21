#include <arch/x86_64/usermode.h>
#include <mm/physical.h>
#include <mm/virtual.h>
#include <drivers/serial.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PAGE_SIZE 4096
#define PTE_PRESENT (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER (1ULL << 2)

extern void enter_ring3(uint64_t user_rip, uint64_t user_rsp);
extern uint8_t user_stub_start[];
extern uint8_t user_stub_end[];

static inline uint64_t read_cr3(void) {
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

void usermode_enter_test(void) {
    uint64_t *pml4 = vmm_get_kernel_pml4();
    if (!pml4) {
        serial_puts("[user] no kernel pml4\n");
        return;
    }

    uint64_t user_code_vaddr = 0x0000000000400000; // 4 MiB
    uint64_t user_stack_vaddr = 0x0000000000800000; // 8 MiB (top of stack page)

    void *code_phys = pmm_alloc_page();
    void *stack_phys = pmm_alloc_page();
    if (!code_phys || !stack_phys) {
        serial_puts("[user] failed to allocate user pages\n");
        return;
    }

    // map user code (present + user)
    if (!vmm_map_page(pml4, user_code_vaddr, (uint64_t)code_phys, PTE_USER)) {
        serial_puts("[user] failed to map user code page\n");
        return;
    }
    // map user stack (present + writable + user)
    if (!vmm_map_page(pml4, user_stack_vaddr, (uint64_t)stack_phys, PTE_USER | PTE_WRITABLE)) {
        serial_puts("[user] failed to map user stack page\n");
        return;
    }

    // copy stub into the mapped code page (identity via HHDM: phys + hhdm)
    // We need hhdm offset; easiest is to access via the mapped virtual address since it's in current CR3.
    // But we just mapped it into the active pml4 (same CR3) so we can write via user_code_vaddr.
    size_t stub_size = (size_t)(user_stub_end - user_stub_start);
    if (stub_size > PAGE_SIZE) {
        serial_puts("[user] stub too big\n");
        return;
    }

    memset((void *)user_code_vaddr, 0, PAGE_SIZE);
    memcpy((void *)user_code_vaddr, user_stub_start, stub_size);

    // set up a user stack pointer at top of stack page
    uint64_t user_rsp = user_stack_vaddr + PAGE_SIZE - 8;
    memset((void *)user_stack_vaddr, 0, PAGE_SIZE);

    serial_puts("[user] entering ring 3...\n");
    (void)read_cr3();
    enter_ring3(user_code_vaddr, user_rsp);

    // should never return
    serial_puts("[user] ERROR: returned from ring 3\n");
}
