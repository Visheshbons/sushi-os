// remapping PIC (programmable interrupt controller) bc otherwise it would clash with CPU exceptions which is bad

#include <arch/x86_64/interrupts/pic.h>
#include <arch/x86_64/io.h>

#define PIC1          0x20
#define PIC2          0xA0
#define PIC1_COMMAND  PIC1
#define PIC1_DATA     (PIC1 + 1)
#define PIC2_COMMAND  PIC2
#define PIC2_DATA     (PIC2 + 1)

#define ICW1_ICW4     0x01
#define ICW1_INIT     0x10
#define ICW4_8086     0x01

void pic_remap(void) {
    uint8_t mask1, mask2;

    // save current masks
    mask1 = inb(PIC1_DATA);
    mask2 = inb(PIC2_DATA);

    // init (ICW1) and set ICW4
    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);

    // remap offsets (ICW2)
    outb(PIC1_DATA, 0x20); // master
    outb(PIC2_DATA, 0x28); // slave

    // setup cascading (ICW3)
    outb(PIC1_DATA, 4); // tell master that there is a slave at IRQ2 (0000 0100)
    outb(PIC2_DATA, 2); // tell slave its cascade identity (0000 0010)

    // set icw4_8086 (ICW4)
    outb(PIC1_DATA, ICW4_8086);
    outb(PIC2_DATA, ICW4_8086);

    // restore the saved masks from the start
    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, 0x20); // send EOI to slave PIC (end of interrupt)
    }
    outb(PIC1_COMMAND, 0x20);     // send EOI to master PIC
}

void pic_unmask_irq(uint8_t irq) {
    uint16_t port = (irq < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t line = (irq < 8) ? irq : (uint8_t)(irq - 8);

    // clearing a mask bit enables that IRQ line
    uint8_t mask = inb(port);
    outb(port, (uint8_t)(mask & ~(1u << line)));
}

void pic_disable(void) {
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}