// interrupt descriptor table

#include <arch/x86_64/idt/idt.h>
#include <arch/x86_64/gdt/gdt.h>

struct idt_entry {
    uint16_t base_low;
    uint16_t sel;
    uint8_t  ist;
    uint8_t  flags;
    uint16_t base_mid;
    uint32_t base_high;
    uint32_t zero;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtr;

extern void *isr_stub_table[];
extern void *irq_stub_table[];

void idt_set_gate(uint8_t num, uint64_t base, uint16_t sel, uint8_t flags) {
    idt[num].base_low  = base & 0xFFFF;
    idt[num].sel       = sel;
    idt[num].ist       = 0;
    idt[num].flags     = flags;
    idt[num].base_mid  = (base >> 16) & 0xFFFF;
    idt[num].base_high = (base >> 32) & 0xFFFFFFFF;
    idt[num].zero      = 0;
}

void idt_init(void) {
    idtr.limit = sizeof(idt) - 1;
    idtr.base  = (uint64_t)&idt;

    // Register CPU exceptions (0-31)
    for (uint8_t i = 0; i < 32; i++) {
        idt_set_gate(i, (uint64_t)isr_stub_table[i], GDT_KERNEL_CODE, 0x8E);
    }

    // Register Hardware IRQs (32-47)
    for (uint8_t i = 0; i < 16; i++) {
        idt_set_gate(32 + i, (uint64_t)irq_stub_table[i], GDT_KERNEL_CODE, 0x8E);
    }
    
    asm volatile ("lidt %0" : : "m"(idtr));
}