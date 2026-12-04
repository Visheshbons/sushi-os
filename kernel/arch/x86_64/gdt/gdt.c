// global descriptor table 

#include <arch/x86_64/gdt/gdt.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct gdt_entry gdt[5];
static struct gdt_ptr gdtr;

extern void gdt_flush(uint64_t gdtr_addr);

static void gdt_set_gate(int num, uint8_t access, uint8_t gran) {
    gdt[num].limit_low   = 0xFFFF;
    gdt[num].base_low    = 0;
    gdt[num].base_middle = 0;
    gdt[num].access      = access;
    gdt[num].granularity = gran;
    gdt[num].base_high   = 0;
}

void gdt_init(void) {
    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base  = (uint64_t)&gdt;

    gdt_set_gate(0, 0x00, 0x00); // 0x00: Null descriptor
    gdt_set_gate(1, 0x9A, 0x20); // 0x08: Kernel Code (Ring 0, 64-bit)
    gdt_set_gate(2, 0x92, 0x00); // 0x10: Kernel Data (Ring 0)
    gdt_set_gate(3, 0xF2, 0x00); // 0x18: User Data   (Ring 3)
    gdt_set_gate(4, 0xFA, 0x20); // 0x20: User Code   (Ring 3, 64-bit)

    gdt_flush((uint64_t)&gdtr);
}