#include <drivers/serial.h>
#include <arch/x86_64/io.h>

bool serial_init(void) {
    outb(COM1_PORT + 1, 0x00); // turn off interrupts
    outb(COM1_PORT + 3, 0x80); // turn on DLAB (set baud rate divisor) (baud rate is the speed of serial port communications)
    outb(COM1_PORT + 0, 0x03); // set divisor to 3 (lo byte) -> 38400 baud
    outb(COM1_PORT + 1, 0x00); //                  (hi byte)
    outb(COM1_PORT + 3, 0x03); // 8 bits, no parity, one stop bit
    outb(COM1_PORT + 2, 0xC7); // enable FIFO then clear them with 14-byte threshold
    outb(COM1_PORT + 4, 0x0B); // IRQs enabled, RTS/DSR set

    // test serial chip in loopback mode
    outb(COM1_PORT + 4, 0x1E);
    outb(COM1_PORT + 0, 0xAE);

    if (inb(COM1_PORT + 0) != 0xAE) {
        return false; // shits fucked (hardware)
    }

    // set operation mode to normal operation
    outb(COM1_PORT + 4, 0x0F);
    return true;
}

static bool serial_is_transmit_empty(void) {
    return (inb(COM1_PORT + 5) & 0x20) != 0;
}

void serial_putc(char c) {
    if (c == '\n') {
        serial_putc('\r'); // terminals expect CRLF
    }
    while (!serial_is_transmit_empty());
    outb(COM1_PORT, (uint8_t)c);
}

void serial_puts(const char *str) {
    while (*str) {
        serial_putc(*str++);
    }
}

void serial_put_hex(uint64_t val) {
    const char *hex = "0123456789ABCDEF";
    serial_puts("0x");
    for (int i = 60; i >= 0; i -= 4) {
        serial_putc(hex[(val >> i) & 0xF]);
    }
}