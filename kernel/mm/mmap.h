#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Minimal anonymous mmap/brk support */

#define PROT_READ  0x1
#define PROT_WRITE 0x2
#define PROT_EXEC  0x4

#define MAP_ANONYMOUS 0x20
#define MAP_PRIVATE   0x02
#define MAP_FIXED     0x10

uint64_t sys_brk(uint64_t new_brk);
uint64_t sys_mmap(uint64_t addr, uint64_t length, uint64_t prot, uint64_t flags, uint64_t fd, uint64_t offset);
int sys_munmap(uint64_t addr, uint64_t length);

/* Handle a user page fault (stack growth / demand anon). Returns true if handled. */
bool vmm_handle_page_fault(uint64_t fault_addr, uint64_t err_code);
