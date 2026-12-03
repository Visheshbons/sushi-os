#pragma once
#include <stdint.h>
#include <stdbool.h>

#define COM1_PORT 0x3F8

bool serial_init(void);
void serial_putc(char c);
void serial_puts(const char *str);
void serial_put_hex(uint64_t val);