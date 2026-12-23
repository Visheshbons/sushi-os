#include <mm/elf.h>
#include <mm/virtual.h>
#include <mm/physical.h>
#include <drivers/serial.h>
#include <string.h>

#define PAGE_SIZE 4096ULL
#define USER_STACK_TOP  0x00007FFFFFF00000ULL
#define USER_STACK_SIZE (16 * PAGE_SIZE) /* 64 KiB */

static inline uint64_t align_down_u64(uint64_t v, uint64_t a) { return v & ~(a - 1); }
static inline uint64_t align_up_u64(uint64_t v, uint64_t a) { return (v + a - 1) & ~(a - 1); }

static bool validate_elf(const elf64_ehdr_t *eh, size_t size) {
    if (size < sizeof(elf64_ehdr_t)) return false;
    const uint8_t *id = eh->e_ident;
    if (!(id[0] == 0x7F && id[1] == 'E' && id[2] == 'L' && id[3] == 'F')) return false;
    if (id[4] != ELFCLASS64) return false;
    if (id[5] != ELFDATA2LSB) return false;
    if (id[6] != EV_CURRENT) return false;
    if (eh->e_type != ET_EXEC) return false;
    if (eh->e_machine != EM_X86_64) return false;
    if (eh->e_phentsize != sizeof(elf64_phdr_t)) return false;
    if (eh->e_phoff + (uint64_t)eh->e_phnum * sizeof(elf64_phdr_t) > size) return false;
    return true;
}

static uint64_t flags_for_phdr(uint32_t pflags) {
    uint64_t f = VMM_FLAG_USER;
    if (pflags & PF_W) f |= VMM_FLAG_WRITABLE;
    /* NX not enabled (no EFER.NXE setup here) so ignore PF_X */
    (void)pflags;
    return f;
}

bool elf_load(const void *image, size_t size, elf_load_info_t *info) {
    const elf64_ehdr_t *eh = (const elf64_ehdr_t *)image;
    if (!validate_elf(eh, size)) {
        serial_puts("[elf] invalid ELF64\n");
        return false;
    }

    uint64_t *pml4 = vmm_new_address_space();
    if (!pml4) {
        serial_puts("[elf] failed to create address space\n");
        return false;
    }

    uint64_t hhdm = vmm_get_hhdm_offset();
    const uint8_t *img = (const uint8_t *)image;
    const elf64_phdr_t *phdrs = (const elf64_phdr_t *)(img + eh->e_phoff);

    uint64_t max_end = 0;

    for (uint16_t i = 0; i < eh->e_phnum; i++) {
        const elf64_phdr_t *ph = &phdrs[i];
        if (ph->p_type != PT_LOAD) continue;
        if (ph->p_memsz == 0) continue;
        if (ph->p_filesz > ph->p_memsz) return false;
        if (ph->p_offset + ph->p_filesz > size) return false;

        uint64_t seg_start = align_down_u64(ph->p_vaddr, PAGE_SIZE);
        uint64_t seg_end = align_up_u64(ph->p_vaddr + ph->p_memsz, PAGE_SIZE);
        uint64_t flags = flags_for_phdr(ph->p_flags);

        for (uint64_t va = seg_start; va < seg_end; va += PAGE_SIZE) {
            void *page = pmm_alloc_page();
            if (!page) return false;
            /* page is zeroed by pmm_alloc_page */
            uint8_t *dst = (uint8_t *)((uint64_t)page + hhdm);

            /* copy file data that falls within this page */
            uint64_t page_end = va + PAGE_SIZE;
            uint64_t copy_start = (ph->p_vaddr > va) ? ph->p_vaddr : va;
            uint64_t file_end = ph->p_vaddr + ph->p_filesz;
            uint64_t copy_end = (file_end < page_end) ? file_end : page_end;
            if (copy_start < copy_end) {
                uint64_t src_off = ph->p_offset + (copy_start - ph->p_vaddr);
                uint64_t dst_off = copy_start - va;
                memcpy(dst + dst_off, img + src_off, (size_t)(copy_end - copy_start));
            }
            /* BSS (memsz beyond filesz) remains zeroed */

            if (!vmm_map_page(pml4, va, (uint64_t)page, flags)) return false;
        }

        if (seg_end > max_end) max_end = seg_end;
    }

    /* map user stack */
    uint64_t stack_base = USER_STACK_TOP - USER_STACK_SIZE;
    for (uint64_t va = stack_base; va < USER_STACK_TOP; va += PAGE_SIZE) {
        void *page = pmm_alloc_page();
        if (!page) return false;
        if (!vmm_map_page(pml4, va, (uint64_t)page, VMM_FLAG_USER | VMM_FLAG_WRITABLE)) return false;
    }

    /* Initial stack layout (minimal): argc=0, argv[0]=NULL, envp[0]=NULL, auxv AT_NULL */
    uint64_t stack_data[5];
    stack_data[0] = 0; /* argc */
    stack_data[1] = 0; /* argv terminator */
    stack_data[2] = 0; /* envp terminator */
    stack_data[3] = 0; /* auxv type AT_NULL */
    stack_data[4] = 0; /* auxv value */
    size_t stack_bytes = sizeof(stack_data);
    uint64_t sp = (USER_STACK_TOP - stack_bytes) & ~0xFULL;

    uint8_t *src_bytes = (uint8_t *)stack_data;
    for (size_t off = 0; off < stack_bytes; off++) {
        uint64_t va = sp + off;
        uint64_t phys = vmm_virt_to_phys(pml4, va);
        if (!phys) return false;
        uint8_t *dst = (uint8_t *)(phys + hhdm);
        dst[0] = src_bytes[off];
    }

    info->entry = eh->e_entry;
    info->user_stack_top = sp;
    info->brk_start = align_up_u64(max_end, PAGE_SIZE);
    info->pml4_virt = pml4;
    info->pml4_phys = vmm_address_space_phys(pml4);

    serial_puts("[elf] loaded ELF entry=");
    serial_put_hex(info->entry);
    serial_puts(" brk=");
    serial_put_hex(info->brk_start);
    serial_puts("\n");
    return true;
}
