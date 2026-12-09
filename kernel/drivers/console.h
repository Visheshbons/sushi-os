#pragma once
#include <stddef.h>
#include <stdint.h>

void console_init(void);
void console_putc(char c);
void console_puts(const char *str);
void console_write(const char *str, size_t len);

// Read a line into buf (NUL-terminated). Returns number of chars read (excluding NUL).
// Supports basic line editing (backspace). Echoes input.
size_t console_read_line(char *buf, size_t max_len);

// Run the built-in kernel shell (does not return).
void console_run_shell(void);
