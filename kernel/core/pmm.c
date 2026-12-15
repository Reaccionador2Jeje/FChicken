#include <stdint.h>
#include <limine.h>
#include "pmm.h"
#include "kernel.h"

#define PAGE_SIZE 4096ULL

static struct limine_memmap_response *memory_map;
static uint64_t current_entry;
static uint64_t current_address;
static uint64_t usable_bytes;
static uint64_t direct_map_offset;

static uint64_t align_up_page(uint64_t value) {
    if (value == 0) value = PAGE_SIZE;
    if (value > UINT64_MAX - (PAGE_SIZE - 1)) return 0;
    return (value + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
}

void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    if (!memmap || !memmap->entries || hhdm_offset == 0)
        kernel_panic("Missing memory map or HHDM response");

    memory_map = memmap;
    direct_map_offset = hhdm_offset;
    current_entry = 0;
    current_address = 0;
    usable_bytes = 0;

    for (uint64_t i = 0; i < memory_map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = memory_map->entries[i];
        if (entry && entry->type == LIMINE_MEMMAP_USABLE) {
            if (UINT64_MAX - usable_bytes < entry->length) {
                usable_bytes = UINT64_MAX;
                break;
            }
            usable_bytes += entry->length;
        }
    }
}

uint64_t pmm_total_usable_bytes(void) { return usable_bytes; }
uint64_t pmm_hhdm_offset(void) { return direct_map_offset; }

uint64_t pmm_alloc_page(void) {
    if (!memory_map) return 0;
    while (current_entry < memory_map->entry_count) {
        const struct limine_memmap_entry *entry = memory_map->entries[current_entry];
        if (!entry || entry->type != LIMINE_MEMMAP_USABLE ||
            entry->length < PAGE_SIZE ||
            entry->base > UINT64_MAX - entry->length) {
            ++current_entry;
            current_address = 0;
            continue;
        }
        const uint64_t end = entry->base + entry->length;
        if (current_address == 0) current_address = align_up_page(entry->base);
        if (current_address != 0 && current_address <= end &&
            end - current_address >= PAGE_SIZE) {
            const uint64_t page = current_address;
            current_address += PAGE_SIZE;
            return page;
        }
        ++current_entry;
        current_address = 0;
    }
    return 0;
}

void *pmm_phys_to_virt(uint64_t physical_address) {
    if (physical_address > UINT64_MAX - direct_map_offset) return 0;
    return (void *)(uintptr_t)(physical_address + direct_map_offset);
}

void *pmm_alloc_page_virtual(void) {
    const uint64_t physical = pmm_alloc_page();
    return physical == 0 ? 0 : pmm_phys_to_virt(physical);
}
