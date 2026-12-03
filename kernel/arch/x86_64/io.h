#pragma once
#include <stdint.h>

static inline void outb(uint16_t port, uint8_t val) {
    // 'outb' is asm to write 1 byte to I/O port
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port) : "memory");
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    // 'inb' is asm to read 1 byte from I/O port
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port) : "memory");
    return ret;
}