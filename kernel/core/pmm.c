#include <stdint.h>
#include <limine.h>
#include "pmm.h"
#include "kernel.h"

#define PAGE_SIZE 4096ULL

static struct limine_memmap_response *memory_map;
static uint64_t current_entry;
static uint64_t current_address;
static uint64_t usable_bytes;

static uint64_t align_up_page(uint64_t value) {
    if (value == 0) value = PAGE_SIZE;
    if (value > UINT64_MAX - (PAGE_SIZE - 1)) return 0;
    return (value + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
}

void pmm_init(struct limine_memmap_response *memmap) {
    if (!memmap || !memmap->entries) {
        kernel_panic("Limine did not provide a memory map");
    }

    memory_map = memmap;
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

uint64_t pmm_total_usable_bytes(void) {
    return usable_bytes;
}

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
        if (current_address == 0) {
            current_address = align_up_page(entry->base);
        }

        if (current_address != 0 &&
            current_address <= end &&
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
