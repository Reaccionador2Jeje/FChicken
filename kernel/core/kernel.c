#include <limine.h>
#include "kernel.h"
#include "serial.h"
#include "pmm.h"
#include "heap.h"
#include "memory.h"
#include "arch.h"
#include "scheduler.h"
#include "target.h"

void kernel_main(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    const fchicken_target_info_t *target = fchicken_target_info();

    serial_init();
    serial_write("\n================================\n");
    serial_write("            FCHICKEN\n");
    serial_write("          Fried Chicken\n");
    serial_write("             AtDev\n");
    serial_write("================================\n");
    serial_write("[ OK ] Serial console initialized\n");
    serial_write("[ OK ] Limine entry reached\n");
    serial_write("[ OK ] Build target: ");
    serial_write(target->name);
    serial_write(" (");
    serial_write_hex(target->word_bits);
    serial_write("-bit word)\n");

    gdt_init();
    serial_write("[ OK ] Global descriptor table loaded\n");
    idt_init();
    serial_write("[ OK ] Interrupt descriptor table loaded\n");

    serial_write("[ OK ] Kernel core started\n");
    pmm_init(memmap, hhdm_offset);
    serial_write("[ OK ] Physical memory map received\n");
    serial_write("      Usable physical memory: ");
    serial_write_hex(pmm_total_usable_bytes());
    serial_write(" bytes\n");
    serial_write("      HHDM offset: ");
    serial_write_hex(pmm_hhdm_offset());
    serial_write("\n");

    const uint64_t first_page = pmm_alloc_page();
    if (first_page == 0) kernel_panic("Physical page allocator is out of memory");
    serial_write("[ OK ] Physical page allocator initialized\n");
    serial_write("      First free page: ");
    serial_write_hex(first_page);
    serial_write("\n");

    heap_init();
    unsigned char *heap_probe = heap_alloc(64);
    if (!heap_probe) kernel_panic("Kernel heap initialization failed");
    heap_probe[0] = 0x46;
    heap_probe[63] = 0x43;
    if (heap_probe[0] != 0x46 || heap_probe[63] != 0x43)
        kernel_panic("Kernel heap read/write test failed");
    serial_write("[ OK ] Page-backed kernel heap initialized\n");
    serial_write("      Heap pages: ");
    serial_write_hex(heap_pages());
    serial_write("; allocated bytes: ");
    serial_write_hex(heap_used());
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
