#include <drivers/console.h>
#include <drivers/serial.h>
#include <drivers/framebuffer.h>
#include <drivers/keyboard.h>
#include <drivers/timer.h>
#include <mm/physical.h>
#include <mm/heap.h>
#include <string.h>

#define CONSOLE_MAX_LINE 256

static void console_backspace(void) {
    // erase last char on serial: move back, space, move back
    serial_putc('\b');
    serial_putc(' ');
    serial_putc('\b');
    // erase on framebuffer
    fb_backspace();
}

void console_init(void) {
    // nothing special for now; keyboard/fb/serial already initialised
    serial_puts("[console] tty console initialized\n");
}

void console_putc(char c) {
    serial_putc(c);
    fb_putc_cursor(c, COLOR_WHITE, COLOR_BLACK);
}

void console_puts(const char *str) {
    while (*str) {
        console_putc(*str++);
    }
}

void console_write(const char *str, size_t len) {
    for (size_t i = 0; i < len; i++) {
        console_putc(str[i]);
    }
}

size_t console_read_line(char *buf, size_t max_len) {
    size_t len = 0;
    if (max_len == 0) return 0;

    while (1) {
        char c = keyboard_getchar();
        if (c == 0) {
            continue;
        }

        if (c == '\n' || c == '\r') {
            console_putc('\n');
            buf[len] = '\0';
            return len;
        }

        if (c == '\b' || c == 127) {
            if (len > 0) {
                len--;
                console_backspace();
            }
            continue;
        }

        // ignore other non-printable control chars
        if ((unsigned char)c < 32) {
            continue;
        }

        if (len + 1 < max_len) {
            buf[len++] = c;
            console_putc(c);
        }
        // if buffer full, silently drop extra chars until newline
    }
}

static int streq(const char *a, const char *b) {
    return strcmp(a, b) == 0;
}

static int starts_with(const char *s, const char *prefix) {
    while (*prefix) {
        if (*s++ != *prefix++) return 0;
    }
    return 1;
}

static void cmd_help(void) {
    console_puts("sushi shell (sh-like) - built-in commands:\n");
    console_puts("  help            show this help\n");
    console_puts("  clear           clear the screen\n");
    console_puts("  echo [text]     print text\n");
    console_puts("  ticks           show PIT timer ticks\n");
    console_puts("  uptime          show uptime in seconds (approx)\n");
    console_puts("  mem             show physical memory info\n");
    console_puts("  uname           show system info\n");
    console_puts("  halt            halt the CPU\n");
    console_puts("  reboot          reboot via keyboard controller\n");
    console_puts("\n");
}

static void cmd_mem(void) {
    uint64_t total = pmm_get_total_memory();
    uint64_t free_mem = pmm_get_free_memory();
    uint64_t used = total - free_mem;

    console_puts("memory (physical):\n");
    console_puts("  total: ");
    // print decimal KiB/MiB simply
    char buf[32];
    // simple uint64 to decimal
    uint64_t val;
    int i;

    val = total / 1024;
    // convert
    char tmp[32];
    i = 0;
    if (val == 0) tmp[i++] = '0';
    while (val > 0 && i < (int)sizeof(tmp) - 1) { tmp[i++] = '0' + (val % 10); val /= 10; }
    // reverse into buf
    int j = 0;
    while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
    console_puts(buf);
    console_puts(" KiB\n");

    console_puts("  used:  ");
    val = used / 1024;
    i = 0;
    if (val == 0) tmp[i++] = '0';
    while (val > 0 && i < (int)sizeof(tmp) - 1) { tmp[i++] = '0' + (val % 10); val /= 10; }
    j = 0;
    while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
    console_puts(buf);
    console_puts(" KiB\n");

    console_puts("  free:  ");
    val = free_mem / 1024;
    i = 0;
    if (val == 0) tmp[i++] = '0';
    while (val > 0 && i < (int)sizeof(tmp) - 1) { tmp[i++] = '0' + (val % 10); val /= 10; }
    j = 0;
    while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
    console_puts(buf);
    console_puts(" KiB\n");
}

static void print_u64(uint64_t val) {
    char tmp[32];
    char buf[32];
    int i = 0;
    if (val == 0) tmp[i++] = '0';
    while (val > 0 && i < (int)sizeof(tmp) - 1) { tmp[i++] = '0' + (val % 10); val /= 10; }
    int j = 0;
    while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
    console_puts(buf);
}

static void cmd_ticks(void) {
    console_puts("ticks: ");
    print_u64(timer_get_ticks());
    console_putc('\n');
}

static void cmd_uptime(void) {
    uint64_t ticks = timer_get_ticks();
    // timer is initialized at 1000Hz in main.c
    // todo: make this NOT be hardcoded, let the value be set in compile-time
    uint64_t seconds = ticks / 1000;
    uint64_t ms = ticks % 1000;
    console_puts("uptime: ");
    print_u64(seconds);
    console_puts(".");
    // print ms with leading zeros
    if (ms < 100) console_putc('0');
    if (ms < 10) console_putc('0');
    print_u64(ms);
    console_puts(" s\n");
}

static void cmd_reboot(void) {
    console_puts("rebooting...\n");
    // Pulse CPU reset line via keyboard controller (8042)
    // Wait for input buffer empty
    uint8_t good = 0x02;
    while (good & 0x02) {
        // read status port 0x64
        uint8_t status;
        asm volatile ("inb $0x64, %0" : "=a"(status));
        good = status;
        if (!(status & 0x02)) break;
    }
    asm volatile ("outb %0, $0x64" : : "a"((uint8_t)0xFE));
    // fallback: halt
    asm volatile ("cli");
    for (;;) asm volatile ("hlt");
}

static void cmd_halt(void) {
    console_puts("halting.\n");
    asm volatile ("cli");
    for (;;) asm volatile ("hlt");
}

static void rstrip(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) {
        s[n - 1] = '\0';
        n--;
    }
}

static char *lskip(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    return s;
}

static void dispatch(char *line) {
    char *cmd = lskip(line);
    rstrip(cmd);
    if (cmd[0] == '\0') return;

    if (streq(cmd, "help") || streq(cmd, "?")) {
        cmd_help();
    } else if (streq(cmd, "clear")) {
        fb_clear(COLOR_BLACK);
    } else if (streq(cmd, "ticks")) {
        cmd_ticks();
    } else if (streq(cmd, "uptime")) {
        cmd_uptime();
    } else if (streq(cmd, "mem")) {
        cmd_mem();
    } else if (streq(cmd, "uname")) {
        console_puts("sushi-os 0.15.0 x86_64\n");
    } else if (streq(cmd, "halt") || streq(cmd, "poweroff") || streq(cmd, "exit")) {
        cmd_halt();
    } else if (streq(cmd, "reboot")) {
        cmd_reboot();
    } else if (starts_with(cmd, "echo ")) {
        console_puts(cmd + 5);
        console_putc('\n');
    } else if (streq(cmd, "echo")) {
        console_putc('\n');
    } else {
        console_puts("unknown command: ");
        console_puts(cmd);
        console_puts(" (try 'help')\n");
    }
}

void console_run_shell(void) {
    char line[CONSOLE_MAX_LINE];

    console_puts("\n");
    console_puts("  ____            _     _    ___  ____  \n");
    console_puts(" / ___| _   _ ___| |__ (_)  / _ \\/ ___| \n");
    console_puts(" \\___ \\| | | / __| '_ \\| | | | | \\___ \\ \n");
    console_puts("  ___) | |_| \\__ \\ | | | | | |_| |___) |\n");
    console_puts(" |____/ \\__,_|___/_| |_|_|  \\___/|____/ \n");
    console_puts("\n");
    console_puts("sushi-os kernel console\n");
    console_puts("WARNING: This is a placeholder shell built into the kernel.\n");
    console_puts("         If you see this shell, something has gone seriously wrong.\n");
    console_puts("         This shell will only appear if userspace is not avalable.\n");
    console_puts("         Run <w.i.p> to launch userspace.\n");
    console_puts("Type 'help' for commands.\n\n");

    while (1) {
        console_puts("kernel # ");
        size_t n = console_read_line(line, sizeof(line));
        (void)n;
        dispatch(line);
    }
}
