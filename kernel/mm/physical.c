#include <mm/physical.h>
#include <drivers/serial.h>
#include <string.h>

static uint8_t *bitmap = NULL;
static size_t bitmap_size = 0;
static uint64_t total_frames = 0;
static uint64_t free_frames = 0;
static uint64_t last_alloc_idx = 0;
static uint64_t g_hhdm_offset = 0;

#define PAGE_SIZE 4096

static void bitmap_set(uint64_t bit) {
    bitmap[bit / 8] |= (1 << (bit % 8));
}

static void bitmap_clear(uint64_t bit) {
    bitmap[bit / 8] &= ~(1 << (bit % 8));
}

static bool bitmap_test(uint64_t bit) {
    return (bitmap[bit / 8] & (1 << (bit % 8))) != 0;
}

bool pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    g_hhdm_offset = hhdm_offset;

    uint64_t highest_address = 0;

    // see how much mem we have therefore how big the bitmap should be
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            uint64_t top = entry->base + entry->length;
            if (top > highest_address) {
                highest_address = top;
            }
        }
    }

    total_frames = highest_address / PAGE_SIZE;
    bitmap_size = (total_frames + 7) / 8;

    // the bitmap must live in whole pages, otherwise the frame allocator can
    // hand out the page that still holds part of the bitmap itself
    uint64_t bitmap_pages = (bitmap_size + PAGE_SIZE - 1) / PAGE_SIZE;
    uint64_t bitmap_bytes_reserved = bitmap_pages * PAGE_SIZE;

    // find where in mem to put the bitmap
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type != LIMINE_MEMMAP_USABLE) {
            continue;
        }

        // keep the bitmap page aligned
        uint64_t aligned_base = (entry->base + PAGE_SIZE - 1) & ~((uint64_t)PAGE_SIZE - 1);
        uint64_t entry_top = entry->base + entry->length;

        if (aligned_base + bitmap_bytes_reserved > entry_top) {
            continue;
        }

        // put it into virtual memory space using the HHDM offset
        bitmap = (uint8_t *)(aligned_base + hhdm_offset);

        // carve the bitmap's pages out of this usable region so they are never
        // handed back out by the frame allocator
        entry->base = aligned_base + bitmap_bytes_reserved;
        entry->length = entry_top - entry->base;
        break;
    }

    if (!bitmap) {
        // achievement got: how did we get here
        serial_puts("[PMM] FATAL: Failed to allocate physical memory bitmap!\n");
        return false;
    }

    // mark everything as 1 for init
    memset(bitmap, 0xFF, bitmap_size);

    // 4. mark usable mem as free
    free_frames = 0;
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *entry = memmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            uint64_t frame_start = entry->base / PAGE_SIZE;
            uint64_t frame_count = entry->length / PAGE_SIZE;

            for (uint64_t f = 0; f < frame_count; f++) {
                uint64_t frame = frame_start + f;
                if (frame >= total_frames) {
                    break;
                }
                bitmap_clear(frame);
                free_frames++;
            }
        }
    }

    serial_puts("[PMM] Initialized successfully.\n");
    return true;
}

void *pmm_alloc_page(void) {
    for (uint64_t i = last_alloc_idx; i < total_frames; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            free_frames--;
            last_alloc_idx = i;
            // hand back zeroed memory so stale RAM contents never leak and
            // freshly allocated pages/structs start in a known state
            memset((void *)((i * PAGE_SIZE) + g_hhdm_offset), 0, PAGE_SIZE);
            return (void *)(i * PAGE_SIZE);
        }
    }

    // if code reaches here it means we need to recheck everything from the start because last_alloc_idx might be too high
    for (uint64_t i = 0; i < last_alloc_idx; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            free_frames--;
            last_alloc_idx = i;
            memset((void *)((i * PAGE_SIZE) + g_hhdm_offset), 0, PAGE_SIZE);
            return (void *)(i * PAGE_SIZE);
        }
    }

    return NULL; // out of mem
}

void pmm_free_page(void *ptr) {
    uint64_t frame = (uint64_t)ptr / PAGE_SIZE;
    if (bitmap_test(frame)) {
        bitmap_clear(frame);
        free_frames++;
        if (frame < last_alloc_idx) {
            last_alloc_idx = frame;
        }
    }
}

uint64_t pmm_get_total_memory(void) {
    return total_frames * PAGE_SIZE;
}

uint64_t pmm_get_free_memory(void) {
    return free_frames * PAGE_SIZE;
}
