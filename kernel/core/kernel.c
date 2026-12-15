#include "kernel.h"
#include "serial.h"
void kernel_main(void) {
    serial_init();
    serial_write("\n================================\n");
    serial_write("            FCHICKEN\n");
    serial_write("          Fried Chicken\n");
    serial_write("             AtDev\n");
    serial_write("================================\n");
    serial_write("[ OK ] Serial console initialized\n");
    serial_write("[ OK ] Limine entry reached\n");
    serial_write("[ OK ] Kernel core started\n");
    serial_write("\nFChicken kernel is alive.\n");
    for (;;) __asm__ volatile ("hlt");
}
