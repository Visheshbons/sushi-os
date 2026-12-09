#include <syscall/syscall.h>
#include <drivers/serial.h>

// universal syscall handler for all syscalls
uint64_t syscall_handler(uint64_t syscall_number, uint64_t arg1, uint64_t arg2, uint64_t arg3) {
    (void)arg2;
    (void)arg3;

    switch (syscall_number) {
        case 0: // sys_read stub
            return 0;
        case 1: // sys_write (print to serial)
            if (arg1) {
                serial_puts((const char *)arg1);
            }
            return 0;
        default:
            serial_puts("[Syscall] Unknown syscall number received.\n");
            return (uint64_t)-1;
    }
}

void syscall_init(void) {
    // todo:
    // fully activate 'syscall' by configuring the IA32_STAR, IA32_LSTAR, and IA32_FMASK MSRs.
    // for now the framework and dispatcher are online
    serial_puts("[Syscall] System call interface initialized.\n");
}