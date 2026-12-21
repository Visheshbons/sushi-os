#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <limine.h> // bootloader, pulls from ./include/limine.h

// todo:
#include <arch/x86_64/gdt/gdt.h>
#include <arch/x86_64/idt/idt.h>
#include <arch/x86_64/interrupts/isr.h>
#include <arch/x86_64/interrupts/pic.h>
#include <mm/physical.h>
#include <mm/virtual.h>
#include <mm/heap.h>
#include <drivers/serial.h>
#include <drivers/framebuffer.h>
#include <drivers/keyboard.h>
#include <drivers/timer.h>
#include <drivers/console.h>
#include <fs/vfs.h>
#include <sched/sched.h>
#include <syscall/syscall.h>
#include <arch/x86_64/usermode.h>










// limine

// set base revision (2, for limine)
__attribute__((used, section(".requests")))
static volatile LIMINE_BASE_REVISION(2);

// framebuffer for early graphics output
__attribute__((used, section(".requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
};

// get memory map
__attribute__((used, section(".requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0,
};

// get HHDM (Higher Half Direct Map) offset (for ./mm/virtual.c)
__attribute__((used, section(".requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0,
};

// marker for limine
__attribute__((used, section(".requests_start_marker")))
static volatile LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".requests_end_marker")))
static volatile LIMINE_REQUESTS_END_MARKER;










// helper functions

static void hcf(void) {
    asm volatile("cli");
    for (;;) {
        asm volatile("hlt");
    }
}










// kernel entry point

void kmain(void) {



    // check if limine will work
    if (LIMINE_BASE_REVISION_SUPPORTED == false) {
        hcf();
    }



    // debug output
    // setup com1 serial port
    serial_init();
    serial_puts("[kernel] kernel boot started\n");
    // need \n for serial_puts so it actually prints



    // was for testing framebuffer back in v0.2
    // // sanity check
    // // drawling a white line for framebuffer test
    // if (framebuffer_request.response != NULL && framebuffer_request.response->framebuffer_count >= 1) {
    //     struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    //     volatile uint32_t *fb_ptr = fb->address;
    //     for (size_t i = 0; i < 100; i++) { // yay js syntax :)
    //         fb_ptr[i * (fb->pitch / 4) + i] = 0xFFFFFFFF; // white pixel
    //     }
    // }
    fb_init(framebuffer_request.response);
    fb_clear(COLOR_BLACK);
    // fb_puts("[ kernel ] boot process started\n", 0, 0, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("[", 0, 10, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("  OK  ", 10, 10, COLOR_GREEN, COLOR_BLACK);
    // fb_puts("] ", 70, 10, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("Framebuffer and serial port initialised\n", 90, 10, COLOR_WHITE, COLOR_BLACK);
    // printfb("[kernel] Boot process started\n", COLOR_WHITE, COLOR_BLACK);
    // printfb("[", COLOR_WHITE, COLOR_BLACK);
    // printfb("  OK  ", COLOR_GREEN, COLOR_BLACK);
    // printfb("] ", COLOR_WHITE, COLOR_BLACK);
    // printfb("Framebuffer and serial port initialised\n", COLOR_WHITE, COLOR_BLACK);
    log("boot process started", 'k');
    log("Framebuffer and serial port initialised", 'o');



    // cpu core tables
    // need to be setup before interrupts
    gdt_init();
    idt_init();
    serial_puts("[kernel] cpu core tables initialized\n");
    // fb_puts("[", 0, 20, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("  OK  ", 10, 20, COLOR_GREEN, COLOR_BLACK);
    // fb_puts("] ", 70, 20, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("CPU core tables initialised\n", 90, 20, COLOR_WHITE, COLOR_BLACK);
    // printfb("[", COLOR_WHITE, COLOR_BLACK);
    // printfb("  OK  ", COLOR_GREEN, COLOR_BLACK);
    // printfb("] ", COLOR_WHITE, COLOR_BLACK);
    // printfb("CPU core tables initialised\n", COLOR_WHITE, COLOR_BLACK);
    log("CPU core tables initialised", 'o');

    // // test error
    // volatile int a = 1;
    // volatile int b = 0;
    // volatile int c = a / b;
    // (void)c;



    // mem management
    // IMPORTANT: future me, DONT YOU FUCKING CHANGE THIS ORDER
    if (memmap_request.response == NULL || hhdm_request.response == NULL) {
        hcf(); // cant do mem management without THE FUCKING MEMORTY MAP
    }
    // physical
    if (!pmm_init(memmap_request.response, hhdm_request.response->offset)) {
        serial_puts("[kernel] FATAL: physical memory manager failed to initialise\n");
        log("Physical memory manager failed to initialise", 'e');
        hcf();
    }
    serial_puts("[kernel] pmm initialised\n");
    log("Physical memory management initialised", 'd');
    // virtual
    vmm_init(hhdm_request.response->offset);
    log("Virtual memory management initialised", 'd');
    // kernel heap
    heap_init();
    serial_puts("[kernel] mem management initialised\n");
    log("Heap memory management initialised", 'd');
    // fb_puts("[", 0, 30, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("  OK  ", 10, 30, COLOR_GREEN, COLOR_BLACK);
    // fb_puts("] ", 70, 30, COLOR_WHITE, COLOR_BLACK);
    // fb_puts("Memory management initialised\n", 90, 30, COLOR_WHITE, COLOR_BLACK);
    // printfb("[", COLOR_WHITE, COLOR_BLACK);
    // printfb("  OK  ", COLOR_GREEN, COLOR_BLACK);
    // printfb("] ", COLOR_WHITE, COLOR_BLACK);
    // printfb("Memory management initialised\n", COLOR_WHITE, COLOR_BLACK);
    log("Memory management initialised", 'o');

    // test this shit rq
    void *test_page = pmm_alloc_page();
    if (test_page) {
        serial_puts("[kernel] Allocated test physical page at: ");
        serial_put_hex((uint64_t)test_page);
        serial_puts("\n");
        log("Allocated test physical page", 'd');
    } else {
        log("Failed to allocate test physical page", 'e');
    }

    // +1 so the copy includes the NUL terminator (otherwise puts reads past the buffer)
    const char *test_msg = "[memory] test message from kmalloc\n";
    size_t test_len = strlen(test_msg) + 1;
    char *test_str = kmalloc(test_len);
    if (test_str) {
        memcpy(test_str, test_msg, test_len);
        serial_puts(test_str);
        log(test_str, 'd');
    } else {
        log("Failed to allocate test string", 'e');
    }




    // pic
    pic_remap();
    // dont rely on whatever mask the BIOS left behind: explicitly enable the
    // lines we actually use (IRQ0 timer, IRQ1 keyboard)
    pic_unmask_irq(0);
    pic_unmask_irq(1);
    serial_puts("[kernel] pic remapped\n");
    log("Programmable Interrupt Controller remapped", 'd');



    // drivers
    // fb_init(framebuffer_request.response); // at top
    timer_init(1000); // 1000Hz
    keyboard_init();
    serial_puts("[kernel] drivers initialised\n");
    log("Drivers initialised", 'o');

    // // test
    // for (int i = 0; i < 5; i++) {
    //     char c = keyboard_getchar();
    //     if (c != 0) {
    //         serial_putc(c);
    //     }
    // }



    // fs and userspace
    vfs_init();
    syscall_init();
    sched_init();
    serial_puts("[kernel] fs and userspace initialised\n");
    log("Filesystem and userspace initialised", 'o');



    // console
    console_init();
    log("Console initialised", 'o');

    // step 1 smoke test: enter ring 3 and issue write/exit syscalls
    // (does not return; remove this call once a real userspace loader exists)
    usermode_enter_test();

    // hardware interrupts
    // only after timer works
    asm volatile("sti");
    serial_puts("[kernel] hardware interrupts enabled\n");
    log("Hardware interrupts enabled", 'o');

    // run kernel tty console (does not return)
    console_run_shell();

    // idle thread (fallback)
    for (;;) {
        asm volatile("hlt");
    }
}