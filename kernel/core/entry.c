#include <stdint.h>
#include <limine.h>
#include "kernel.h"
#include "console.h"
#include "serial.h"

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] = LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID, .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

_Noreturn void _start(void) {
    serial_init();
    serial_write("[BOOT] Kernel entry\n");
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        serial_write("[BOOT] Unsupported Limine revision\n");
        for (;;) __asm__ volatile ("cli; hlt");
    }

    if (!memmap_request.response || !hhdm_request.response) {
        serial_write("[BOOT] Missing memory map or HHDM\n");
        for (;;) __asm__ volatile ("cli; hlt");
    }

    serial_write("[BOOT] Memory responses available\n");
    /* Keep early boot independent of framebuffer MMIO. */
    if (framebuffer_request.response && framebuffer_request.response->framebuffer_count) {
        serial_write("[BOOT] Framebuffer response available\n");
        /* Framebuffer MMIO mapping is not yet verified. Preserve serial boot. */
        serial_write("[BOOT] Framebuffer activation deferred\n");
    }
    serial_write("[BOOT] Entering kernel_main\n");
    kernel_main(memmap_request.response, hhdm_request.response->offset);

    for (;;) __asm__ volatile ("cli; hlt");
}
