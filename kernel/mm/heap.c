#include <mm/heap.h>
#include <mm/physical.h>
#include <mm/virtual.h>
#include <drivers/serial.h>

#define HEAP_START_VIRTUAL 0xffffffffa0000000ULL
#define HEAP_INITIAL_PAGES 4

static uint8_t *heap_current = (uint8_t *)HEAP_START_VIRTUAL;
static uint8_t *heap_max = (uint8_t *)(HEAP_START_VIRTUAL + (HEAP_INITIAL_PAGES * 4096));

void heap_init(void) {
    uint64_t current_virt = HEAP_START_VIRTUAL;

    // init the physical pages of mem for the heap
    for (int i = 0; i < HEAP_INITIAL_PAGES; i++) {
        void *frame = pmm_alloc_page();
        if (!frame) {
            serial_puts("[Heap] FATAL: Out of physical memory for heap!\n");
            return;
        }

        // map the virtual address to the physical frame
        // flags: Present (implied), Writable
        if (!vmm_map_page(vmm_get_kernel_pml4(), current_virt, (uint64_t)frame, 0)) {
            serial_puts("[Heap] FATAL: Failed to map heap page!\n");
            return;
        }

        current_virt += 4096;
    }

    serial_puts("[Heap] Initialized kernel bump allocator and mapped pages.\n");
}

void *kmalloc(size_t size) {
    // make it be 8 bytes (64 bits) bc we in x86_64
    size = (size + 7) & ~7;

    if (heap_current + size > heap_max) {
        serial_puts("[Heap] WARNING: Out of initial heap space!\n");
        return NULL;
    }

    void *ptr = heap_current;
    heap_current += size;
    return ptr;
}

void kfree(void *ptr) {
    (void)ptr;
    // TODO
}