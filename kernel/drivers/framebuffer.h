#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>

// 32-bit colors (ARGB)
// todo: add more
#define COLOR_BLACK      0x00000000
#define COLOR_WHITE      0x00FFFFFF
#define COLOR_RED        0x00FF0000
#define COLOR_GREEN      0x0000FF00
#define COLOR_BLUE       0x000000FF
#define COLOR_CYAN       0x0000FFFF
#define COLOR_YELLOW     0x00FFFF00
#define COLOR_GREY       0x00A9A9A9
#define COLOR_PINK       0x00FA8072

bool fb_init(struct limine_framebuffer_response *response);
void fb_put_pixel(size_t x, size_t y, uint32_t color);
void fb_fill_rect(size_t x, size_t y, size_t width, size_t height, uint32_t color);
void fb_clear(uint32_t color);

// text renderer (hopefully will work)
void fb_putc(char c, size_t x, size_t y, uint32_t fg_color, uint32_t bg_color);
void fb_puts(const char *str, size_t x, size_t y, uint32_t fg_color, uint32_t bg_color);
void printfb(const char *str, uint32_t fg_color, uint32_t bg_color);
void log(const char *str, char type);

// cursor-based console helpers
void fb_putc_cursor(char c, uint32_t fg_color, uint32_t bg_color);
void fb_backspace(void);
void fb_set_cursor(size_t xchar, size_t ychar);
void fb_get_cursor(size_t *xchar, size_t *ychar);

size_t fb_get_width(void);
size_t fb_get_height(void);