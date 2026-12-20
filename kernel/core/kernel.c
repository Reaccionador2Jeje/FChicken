#include <limine.h>
#include "kernel.h"
#include "serial.h"
#include "pmm.h"
#include "heap.h"
#include "memory.h"
#include "vmm.h"
#include "arch.h"
#include "scheduler.h"
#include "target.h"
#include "vfs.h"
#include "block.h"
#include "ata_pio.h"
#include "partition.h"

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

    pmm_init(memmap, hhdm_offset);
    serial_write("[ OK ] Physical memory map received\n");
    serial_write("      Usable physical memory: ");
    serial_write_hex(pmm_total_usable_bytes());
    serial_write(" bytes\n");

    const uint64_t first_page = pmm_alloc_page();
    const uint64_t second_page = pmm_alloc_page();
    if (!first_page || !second_page)
        kernel_panic("Physical page allocator is out of memory");
    const uint64_t pages_before_free = pmm_free_pages();
    if (pmm_free_page(first_page) != 0 || pmm_alloc_page() != first_page)
        kernel_panic("Physical page free-list reuse test failed");
    if (pmm_free_page(first_page) != 0 || pmm_free_page(second_page) != 0 ||
        pmm_free_pages() != pages_before_free + 2)
        kernel_panic("Physical page free-list accounting failed");
    if (pmm_free_page(first_page) == 0)
        kernel_panic("Physical page allocator accepted a double free");
    serial_write("[ OK ] Physical page allocator initialized\n");
    serial_write("[ OK ] Physical page free/reuse test passed\n");

    heap_init();
    unsigned char *heap_probe = heap_alloc(64);
    if (!heap_probe) kernel_panic("Kernel heap initialization failed");
    heap_probe[0] = 0x46;
    heap_probe[63] = 0x43;
    if (heap_probe[0] != 0x46 || heap_probe[63] != 0x43)
        kernel_panic("Kernel heap read/write test failed");
    serial_write("[ OK ] Page-backed kernel heap initialized\n");

    if (vmm_init() != 0) kernel_panic("Unsupported paging mode or invalid CR3");
    const uint64_t probe_physical = pmm_alloc_page();
    const uint64_t probe_virtual = 0x0000400000000000ULL;
    if (!probe_physical ||
        vmm_map_page(probe_virtual, probe_physical, VMM_WRITABLE) != 0)
        kernel_panic("Virtual memory test mapping failed");
    volatile uint64_t *probe = (volatile uint64_t *)(uintptr_t)probe_virtual;
    *probe = 0x46434849434b454eULL;
    if (*probe != 0x46434849434b454eULL ||
        vmm_translate(probe_virtual) != probe_physical)
        kernel_panic("Virtual memory mapping verification failed");
    if (vmm_unmap_page(probe_virtual) != 0)
        kernel_panic("Virtual memory unmap failed");
    serial_write("[ OK ] x86_64 virtual memory mapper initialized\n");
    serial_write("[ OK ] Map/write/translate/unmap test passed\n");

    vfs_init();
    if (vfs_mkdir("/home") != 0 ||
        vfs_touch("/home/README.txt") != 0 ||
        vfs_write("/home/README.txt", "FChicken Files is online.\n", 0) != 0 ||
        vfs_write("/home/README.txt", "This is a volatile RAM filesystem.\n", 1) != 0)
        kernel_panic("FChicken Files create/write test failed");
    char filesystem_probe[128];
    size_t filesystem_probe_size = 0;
    if (vfs_read("/home/README.txt", filesystem_probe, sizeof(filesystem_probe),
                 &filesystem_probe_size) != 0 ||
        filesystem_probe_size == 0 ||
        filesystem_probe[0] != 'F' ||
        vfs_mkdir("/tmp") != 0 ||
        vfs_chdir("/home") != 0)
        kernel_panic("FChicken Files read/navigation test failed");
    char filesystem_cwd[VFS_PATH_MAX + 1];
    if (vfs_getcwd(filesystem_cwd, sizeof(filesystem_cwd)) != 0 ||
        filesystem_cwd[0] != '/' || filesystem_cwd[1] != 'h' ||
        vfs_chdir("/") != 0)
        kernel_panic("FChicken Files working-directory test failed");
    serial_write("[ OK ] FChicken Files RAM filesystem initialized\n");
    serial_write("[ OK ] Filesystem create/read/write/append test passed\n");
    serial_write("[ OK ] Directory navigation and working-directory test passed\n");

    serial_write("[ OK ] Directory navigation and working-directory test passed\\n");

    block_init();
    ata_pio_init();
    partition_scan_all();
    serial_write("[ OK ] Block device registry initialized\\n");
    serial_write("[ OK ] MBR primary partition scan completed\\n");

    interrupts_init();
    pit_init(100);
    serial_write("[ OK ] PIC remapped; PIT configured at 100 Hz\n");
    scheduler_init();
    serial_write("[ OK ] Cooperative round-robin scheduler initialized\n");
    cpu_enable_interrupts();
    scheduler_start();
}
