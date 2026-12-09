#include <drivers/keyboard.h>
#include <stddef.h>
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

static const char scancode_ascii_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

#define KBD_BUF_SIZE 256
static volatile char kbd_buf[KBD_BUF_SIZE];
static volatile size_t kbd_head = 0;
static volatile size_t kbd_tail = 0;

static bool shift_down = false;
static bool caps_lock = false;
static bool extended = false;

static void kbd_buf_push(char c) {
    if (c == 0) return;
    size_t next = (kbd_head + 1) % KBD_BUF_SIZE;
    if (next == kbd_tail) {
        // buffer full, drop
        return;
    }
    kbd_buf[kbd_head] = c;
    kbd_head = next;
}

bool keyboard_haschar(void) {
    return kbd_head != kbd_tail;
}

char keyboard_read_char(void) {
    if (kbd_head == kbd_tail) return 0;
    char c = kbd_buf[kbd_tail];
    kbd_tail = (kbd_tail + 1) % KBD_BUF_SIZE;
    return c;
}

void keyboard_init(void) {
    // clean up buffer so we dont nuke ourself and kernel panic
    while (inb(PS2_STATUS_PORT) & 1) {
        inb(PS2_DATA_PORT);
    }
    serial_puts("[Keyboard] PS/2 keyboard initialized.\n");
}

void keyboard_handle_irq(void) {
    uint8_t status = inb(PS2_STATUS_PORT);
    if (!(status & 1)) return;

    uint8_t scancode = inb(PS2_DATA_PORT);

    if (scancode == 0xE0) {
        extended = true;
        return;
    }

    // ignore extended scancodes for now (arrows etc.)
    if (extended) {
        extended = false;
        // consume break code for extended key too
        return;
    }

    bool released = (scancode & 0x80) != 0;
    uint8_t code = scancode & 0x7F;

    // shift press/release
    if (code == 42 || code == 54) {
        shift_down = !released;
        return;
    }

    if (released) {
        return;
    }

    // caps lock toggle
    if (code == 58) {
        caps_lock = !caps_lock;
        return;
    }

    if (code >= 128) return;

    char c = scancode_ascii[code];
    if (c == 0) return;

    // handle letter case with shift/caps
    if (c >= 'a' && c <= 'z') {
        bool upper = shift_down ^ caps_lock;
        if (upper) c = scancode_ascii_shift[code];
    } else if (shift_down) {
        c = scancode_ascii_shift[code];
    }

    kbd_buf_push(c);
}

char keyboard_getchar(void) {
    // block until we get input from the keyboard (interrupt-driven buffer)
    while (!keyboard_haschar()) {
        asm volatile("hlt");
    }
    return keyboard_read_char();
}