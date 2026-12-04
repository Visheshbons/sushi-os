#include <drivers/timer.h>
#include <arch/x86_64/io.h>
#include <drivers/serial.h>

static volatile uint64_t tick_count = 0;

// pit channel 0 ports
// pit stands for programmable interval timer which is hardware timer in x86_64
#define PIT_CHANNEL0_PORT 0x40
#define PIT_COMMAND_PORT  0x43
#define PIT_BASE_FREQ     1193182

void timer_init(uint32_t frequency) {
    if (frequency == 0) return;

    uint32_t divisor = PIT_BASE_FREQ / frequency;

    // sends the byte:
    // bits 6-7: channel 0 (00)
    // bits 4-5: access mode - lobyte/hibyte (11)
    // bits 1-3: operating mode 3 - square wave generator (011)
    // bit 0: binary mode 16-bit (0)
    outb(PIT_COMMAND_PORT, 0x36);

    // Send divisor low byte, then high byte
    outb(PIT_CHANNEL0_PORT, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0_PORT, (uint8_t)((divisor >> 8) & 0xFF));

    serial_puts("[Timer] PIT initialized at 1000Hz.\n");
}

uint64_t timer_get_ticks(void) {
    return tick_count;
}

// todo: implement
// called from IRQ0 handler
void timer_handler(void) {
    tick_count++;
}