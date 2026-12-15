#include "kernel.h"
#include "serial.h"
_Noreturn void kernel_panic(const char *reason) {
    __asm__ volatile ("cli");
    serial_write("\n[FCHICKEN PANIC] ");
    serial_write(reason);
    serial_write("\n");
    for (;;) __asm__ volatile ("hlt");
}
