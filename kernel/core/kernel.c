#include <limine.h>
#include "kernel.h"
#include "serial.h"
#include "pmm.h"

void kernel_main(struct limine_memmap_response *memmap) {
    serial_init();
    serial_write("\n================================\n");
    serial_write("            FCHICKEN\n");
    serial_write("          Fried Chicken\n");
    serial_write("             AtDev\n");
    serial_write("================================\n");
    serial_write("[ OK ] Serial console initialized\n");
    serial_write("[ OK ] Limine entry reached\n");
    serial_write("[ OK ] Kernel core started\n");

    pmm_init(memmap);
    serial_write("[ OK ] Physical memory map received\n");
    serial_write("      Usable physical memory: ");
    serial_write_hex(pmm_total_usable_bytes());
    serial_write(" bytes\n");

    const uint64_t first_page = pmm_alloc_page();
    if (first_page == 0) {
        kernel_panic("Physical page allocator is out of memory");
    }

    serial_write("[ OK ] Physical page allocator initialized\n");
    serial_write("      First free page: ");
    serial_write_hex(first_page);
    serial_write("\n");

    serial_write("\nFChicken kernel is alive.\n");
    for (;;) __asm__ volatile ("hlt");
}
