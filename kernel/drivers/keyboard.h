#pragma once
#include <stdint.h>
#include <stdbool.h>

void keyboard_init(void);
void keyboard_handle_irq(void);
bool keyboard_haschar(void);
char keyboard_read_char(void);
char keyboard_getchar(void);