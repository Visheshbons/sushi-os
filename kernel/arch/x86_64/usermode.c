#include <arch/x86_64/usermode.h>
#include <mm/physical.h>
#include <mm/virtual.h>
#include <drivers/serial.h>
#include <sched/sched.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define PAGE_SIZE 4096ULL
#define PTE_USER (1ULL << 2)
#define PTE_WRITABLE (1ULL << 1)
// #define PTE_USER (1ULL << 2)

extern uint8_t user_stub_start[];
extern uint8_t user_stub_end[];

/*
 * Step 3 smoke test: create a PER-PROCESS address space, map user code+stack
 * into it, schedule it as a ring-3 process. This exercises the per-process VMM
 * and the scheduler/CR3 switching. (The ELF loader is implemented in mm/elf.c
 * and will be used once we have a filesystem/initramfs in step 4.)
 */
void usermode_enter_test(void) {
    uint64_t *pml4 = vmm_new_address_space();
    if (!pml4) {
        serial_puts("[user] failed to create address space\n");
        return;
    }

    uint64_t user_code_vaddr = 0x0000000000400000ULL; // 4 MiB
    uint64_t user_stack_top  = 0x0000000000800000ULL; // 8 MiB (top)
    uint64_t user_stack_base = user_stack_top - PAGE_SIZE;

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
    if (!vmm_map_page(pml4, user_stack_base, (uint64_t)stack_phys, PTE_USER | PTE_WRITABLE)) {
        serial_puts("[user] failed to map user stack page\n");
        return;
    }

    size_t stub_size = (size_t)(user_stub_end - user_stub_start);
    if (stub_size > PAGE_SIZE) {
        serial_puts("[user] stub too big\n");
        return;
    }

    /* Copy stub via HHDM (address space is not active). */
    uint64_t hhdm = vmm_get_hhdm_offset();
    memset((void *)((uint64_t)code_phys + hhdm), 0, PAGE_SIZE);
    memcpy((void *)((uint64_t)code_phys + hhdm), user_stub_start, stub_size);
    memset((void *)((uint64_t)stack_phys + hhdm), 0, PAGE_SIZE);

    uint64_t user_rsp = user_stack_top - 8;
    uint64_t cr3_phys = vmm_address_space_phys(pml4);

    /* brk starts after code page; stack grows down from stack_base */
    uint64_t brk_start = (user_code_vaddr + PAGE_SIZE + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    int pid = sched_create_user_process("user-test", user_code_vaddr, user_rsp, cr3_phys,
                                        brk_start, user_stack_base);
    if (pid < 0) {
        serial_puts("[user] failed to create user process\n");
        return;
    }
    serial_puts("[user] scheduled ring3 test process pid=");
    serial_put_hex((uint64_t)pid);
    serial_puts("\n");
}
