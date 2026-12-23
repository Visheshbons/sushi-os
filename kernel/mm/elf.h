#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Minimal ELF64 definitions */

#define ELF_MAGIC 0x464C457F /* "\x7FELF" little-endian as uint32 */

#define ELFCLASS64 2
#define ELFDATA2LSB 1
#define EV_CURRENT 1

#define ET_EXEC 2
#define EM_X86_64 62

#define PT_LOAD 1

#define PF_X 1
#define PF_W 2
#define PF_R 4

typedef struct {
    uint8_t  e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} __attribute__((packed)) elf64_ehdr_t;

typedef struct {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} __attribute__((packed)) elf64_phdr_t;

typedef struct {
    uint64_t entry;
    uint64_t user_stack_top;
    uint64_t brk_start; /* initial program break (page-aligned, after segments) */
    uint64_t pml4_phys;
    uint64_t *pml4_virt;
} elf_load_info_t;

/* Load an ELF64 image into a new user address space.
 * image points to the ELF file in memory (e.g. from initramfs/module).
 * Returns true on success and fills info. */
bool elf_load(const void *image, size_t size, elf_load_info_t *info);
