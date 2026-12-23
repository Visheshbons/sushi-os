// interrupt service routines

#include <arch/x86_64/interrupts/isr.h>
#include <arch/x86_64/interrupts/pic.h>
#include <drivers/timer.h>
#include <drivers/keyboard.h>
#include <drivers/serial.h>
#include <drivers/framebuffer.h>
#include <sched/sched.h>
#include <mm/mmap.h>

static const char *exception_messages[32] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Control Protection Exception",
    "Reserved", "Reserved", "Reserved", "Reserved", "Reserved", "Reserved",
    "Hypervisor Injection Exception",
    "VMM Communication Exception",
    "Security Exception",
    "Reserved"
};

void exception_handler(struct interrupt_frame *frame) {
    // page fault: try to handle (user stack growth / demand mapping)
    if (frame->int_no == 14) {
        uint64_t cr2;
        asm volatile ("mov %%cr2, %0" : "=r"(cr2));
        if (vmm_handle_page_fault(cr2, frame->err_code)) {
            return; // handled, resume
        }
        // unhandled page fault: if from user mode, kill the process
        if (frame->cs & 0x3) {
            serial_puts("[pf] unhandled user page fault addr=");
            serial_put_hex(cr2);
            serial_puts(" rip=");
            serial_put_hex(frame->rip);
            serial_puts("\n");
            sched_exit(139);
            return;
        }
        // kernel page fault falls through to panic
        fb_clear(COLOR_RED);
        serial_puts("\n========================================\n");
        serial_puts("KERNEL PANIC: Page Fault\n");
        serial_puts("Exception #: ");
        serial_put_hex(frame->int_no);
        serial_puts("\nError Code:  ");
        serial_put_hex(frame->err_code);
        serial_puts("\nRIP:         ");
        serial_put_hex(frame->rip);
        serial_puts("\nRSP:         ");
        serial_put_hex(frame->rsp);
        serial_puts("\nCR2 (Addr):  ");
        serial_put_hex(cr2);
        serial_puts("\n========================================\n");
        asm volatile ("cli");
        for (;;) { asm volatile ("hlt"); }
    }

    // Turn the screen red so you immediately see a panic visually
    fb_clear(COLOR_RED);

    serial_puts("\n========================================\n");
    serial_puts("KERNEL PANIC: ");
    if (frame->int_no < 32) {
        serial_puts(exception_messages[frame->int_no]);
    } else {
        serial_puts("Unknown Exception");
    }
    serial_puts("\nException #: ");
    serial_put_hex(frame->int_no);
    serial_puts("\nError Code:  ");
    serial_put_hex(frame->err_code);
    serial_puts("\nRIP:         ");
    serial_put_hex(frame->rip);
    serial_puts("\nRSP:         ");
    serial_put_hex(frame->rsp);

    // // if its a page fault then print the faulty address
    // if (frame->int_no == 14) {
    //     uint64_t cr2;
    //     asm volatile ("mov %%cr2, %0" : "=r"(cr2));
    //     serial_puts("\nCR2 (Addr):  ");
    //     serial_put_hex(cr2);
    // }

    serial_puts("\n========================================\n");

    // stop the cpu
    asm volatile ("cli");
    for (;;) {
        asm volatile ("hlt");
    }
}

uint64_t irq_handler(struct interrupt_frame *frame) {
    uint8_t irq = frame->int_no - 32;
    uint64_t rsp = (uint64_t)frame;

    if (irq == 0) {
        // timer tick (IRQ0)
        timer_handler();
        // preemptive scheduling: may return a different task's frame
        rsp = sched_tick(frame);
    } else if (irq == 1) {
        // keyboard press (IRQ1)
        keyboard_handle_irq();
    }

    // send eoi to pic (end of interrupt), (programmable interrupt controller)
    pic_send_eoi(irq);
    return rsp;
}
