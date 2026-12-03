#include <drivers/framebuffer.h>

// fb for limine
static struct limine_framebuffer *active_fb = NULL;

// init fb
bool fb_init(struct limine_framebuffer_response *response) {
    if (response == NULL || response->framebuffer_count < 1) {
        return false;
    }

    active_fb = response->framebuffers[0];
    return active_fb != NULL;
}

// put pixel on fb (believe it or not)
void fb_put_pixel(size_t x, size_t y, uint32_t color) {
    if (!active_fb || x >= active_fb->width || y >= active_fb->height) {
        return;
    }

    // pitch is in bytes; divide by 4 for 32-bit (4-byte) pixels
    volatile uint32_t *fb_ptr = (volatile uint32_t *)active_fb->address;
    size_t stride = active_fb->pitch / 4;
    fb_ptr[y * stride + x] = color;
}

// put a lot of pixels in fb in a rectacle shape
void fb_fill_rect(size_t x, size_t y, size_t width, size_t height, uint32_t color) {
    if (!active_fb) return;

    for (size_t dy = 0; dy < height; dy++) {
        if (y + dy >= active_fb->height) break;
        for (size_t dx = 0; dx < width; dx++) {
            if (x + dx >= active_fb->width) break;
            fb_put_pixel(x + dx, y + dy, color);
        }
    }
}

// clear fb with a color
void fb_clear(uint32_t color) {
    if (!active_fb) return;
    fb_fill_rect(0, 0, active_fb->width, active_fb->height, color);
}

// how wide is the fb
size_t fb_get_width(void) {
    return active_fb ? active_fb->width : 0;
}

// yk what, youre not dumb, figure it out
size_t fb_get_height(void) {
    return active_fb ? active_fb->height : 0;
}