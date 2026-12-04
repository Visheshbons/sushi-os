#include <drivers/keyboard.h>
#include <arch/x86_64/io.h>
#include <drivers/serial.h>

#define PS2_DATA_PORT 0x60
#define PS2_STATUS_PORT 0x64

// querty kinda
static const char scancode_ascii[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    // the other keys are too hard so they are 0 now 
    // if you need then then womp womp skill issue
};

void keyboard_init(void) {
    // clean up buffer so we dont nuke ourself and kernel panic
    while (inb(PS2_STATUS_PORT) & 1) {
        inb(PS2_DATA_PORT);
    }
    serial_puts("[Keyboard] PS/2 keyboard initialized.\n");
}

char keyboard_getchar(void) {
    // spam until we get input from the keyboard
    while (!(inb(PS2_STATUS_PORT) & 1));

    uint8_t scancode = inb(PS2_DATA_PORT);

    // ignore keyups on bit 7
    if (scancode & 0x80) {
        return 0;
    }

    if (scancode < 128) {
        return scancode_ascii[scancode];
    }

    return 0;
}