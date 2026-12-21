// global descriptor table 

#include <arch/x86_64/gdt/gdt.h>
#include <string.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct tss_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
    uint32_t base_upper;
    uint32_t reserved;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

// 0:null,1:kcode,2:kdata,3:udata,4:ucode,5-6:tss (16 bytes)
static struct {
    struct gdt_entry entries[5];
    struct tss_entry tss;
} __attribute__((packed)) gdt;

static struct gdt_ptr gdtr;
static tss_t tss;

extern void gdt_flush(uint64_t gdtr_addr);
extern void tss_flush(uint16_t selector);

static void gdt_set_gate(int num, uint8_t access, uint8_t gran) {
    gdt.entries[num].limit_low   = 0xFFFF;
    gdt.entries[num].base_low    = 0;
    gdt.entries[num].base_middle = 0;
    gdt.entries[num].access      = access;
    gdt.entries[num].granularity = gran;
    gdt.entries[num].base_high   = 0;
}

static void gdt_set_tss(uint64_t base, uint32_t limit) {
    gdt.tss.limit_low   = limit & 0xFFFF;
    gdt.tss.base_low    = base & 0xFFFF;
    gdt.tss.base_middle = (base >> 16) & 0xFF;
    gdt.tss.access      = 0x89; // present, 64-bit available TSS
    gdt.tss.granularity = ((limit >> 16) & 0x0F);
    gdt.tss.base_high   = (base >> 24) & 0xFF;
    gdt.tss.base_upper  = (base >> 32) & 0xFFFFFFFF;
    gdt.tss.reserved    = 0;
}

void tss_set_rsp0(uint64_t rsp0) {
    tss.rsp0 = rsp0;
}

void gdt_init(void) {
    memset(&tss, 0, sizeof(tss));
    tss.iopb_offset = sizeof(tss);
    // default kernel stack for ring3->ring0 transitions (overridden per-process later)
    uint64_t rsp0;
    asm volatile ("mov %%rsp, %0" : "=r"(rsp0));
    tss.rsp0 = rsp0;

    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base  = (uint64_t)&gdt;

    gdt_set_gate(0, 0x00, 0x00); // 0x00: Null descriptor
    gdt_set_gate(1, 0x9A, 0x20); // 0x08: Kernel Code (Ring 0, 64-bit)
    gdt_set_gate(2, 0x92, 0x00); // 0x10: Kernel Data (Ring 0)
    gdt_set_gate(3, 0xF2, 0x00); // 0x18: User Data   (Ring 3)
    gdt_set_gate(4, 0xFA, 0x20); // 0x20: User Code   (Ring 3, 64-bit)
    gdt_set_tss((uint64_t)&tss, sizeof(tss) - 1);

    gdt_flush((uint64_t)&gdtr);
    tss_flush(GDT_TSS);
}
