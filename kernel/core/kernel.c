#include <limine.h>
#include "kernel.h"
#include "serial.h"
#include "pmm.h"
#include "arch.h"
#include "scheduler.h"

void kernel_main(struct limine_memmap_response *memmap) {
    serial_init();
    serial_write("\n================================\n");
    serial_write("            FCHICKEN\n");
    serial_write("          Fried Chicken\n");
    serial_write("             AtDev\n");
    serial_write("================================\n");
    serial_write("[ OK ] Serial console initialized\n");
    serial_write("[ OK ] Limine entry reached\n");

    /* Install exception handling before touching memory-map structures. */
    gdt_init();
    serial_write("[ OK ] Global descriptor table loaded\n");
    idt_init();
    serial_write("[ OK ] Interrupt descriptor table loaded\n");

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

    interrupts_init();
    pit_init(100);
    serial_write("[ OK ] PIC remapped; PIT configured at 100 Hz\n");

    scheduler_init();
    serial_write("[ OK ] Cooperative round-robin scheduler initialized\n");
    serial_write("[ OK ] Enabling CPU interrupts\n");
    cpu_enable_interrupts();
    scheduler_start();
}
