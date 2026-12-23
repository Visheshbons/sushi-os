#include <arch/x86_64/usermode.h>
#include <mm/physical.h>
#include <mm/virtual.h>
#include <drivers/serial.h>
#include <sched/sched.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PAGE_SIZE 4096
#define PTE_PRESENT (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER (1ULL << 2)

extern uint8_t user_stub_start[];
extern uint8_t user_stub_end[];

void usermode_enter_test(void) {
    uint64_t *pml4 = vmm_get_kernel_pml4();
    if (!pml4) {
        serial_puts("[user] no kernel pml4\n");
        return;
    }

    uint64_t user_code_vaddr = 0x0000000000400000; // 4 MiB
    uint64_t user_stack_vaddr = 0x0000000000800000; // 8 MiB

    void *code_phys = pmm_alloc_page();
    void *stack_phys = pmm_alloc_page();
    if (!code_phys || !stack_phys) {
        serial_puts("[user] failed to allocate user pages\n");
        return;
    }

    if (!vmm_map_page(pml4, user_code_vaddr, (uint64_t)code_phys, PTE_USER)) {
        serial_puts("[user] failed to map user code page\n");
        return;
    }
    if (!vmm_map_page(pml4, user_stack_vaddr, (uint64_t)stack_phys, PTE_USER | PTE_WRITABLE)) {
        serial_puts("[user] failed to map user stack page\n");
        return;
    }

    size_t stub_size = (size_t)(user_stub_end - user_stub_start);
    if (stub_size > PAGE_SIZE) {
        serial_puts("[user] stub too big\n");
        return;
    }

    memset((void *)user_code_vaddr, 0, PAGE_SIZE);
    memcpy((void *)user_code_vaddr, user_stub_start, stub_size);
    memset((void *)user_stack_vaddr, 0, PAGE_SIZE);

    uint64_t user_rsp = user_stack_vaddr + PAGE_SIZE - 8;

    // get current CR3 (physical)
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    cr3 &= 0xFFFFFFFFFFFFF000ULL;

    int pid = sched_create_user_process("user-test", user_code_vaddr, user_rsp, cr3);
    if (pid < 0) {
        serial_puts("[user] failed to create user process\n");
        return;
    }
    serial_puts("[user] scheduled ring3 test process pid=");
    serial_put_hex((uint64_t)pid);
    serial_puts("\n");
}
