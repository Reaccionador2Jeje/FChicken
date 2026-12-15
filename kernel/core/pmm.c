#include <stdint.h>
#include <limine.h>
#include "pmm.h"
#include "kernel.h"

#define PAGE_SIZE 4096ULL

typedef struct free_page {
    struct free_page *next;
} free_page_t;

static free_page_t *free_list;
static uint64_t free_page_count;
static uint64_t usable_bytes;
static uint64_t direct_map_offset;
static struct limine_memmap_response *active_memory_map;

static uint64_t align_up_page(uint64_t value) {
    if (value > UINT64_MAX - (PAGE_SIZE - 1)) return 0;
    return (value + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
}

static uint64_t align_down_page(uint64_t value) {
    return value & ~(PAGE_SIZE - 1);
}

void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset) {
    if (!memmap || !memmap->entries || hhdm_offset == 0)
        kernel_panic("Missing memory map or HHDM response");

    free_list = 0;
    free_page_count = 0;
    usable_bytes = 0;
    direct_map_offset = hhdm_offset;
    active_memory_map = memmap;

    for (uint64_t i = 0; i < memmap->entry_count; ++i) {
        const struct limine_memmap_entry *entry = memmap->entries[i];
        if (!entry || entry->type != LIMINE_MEMMAP_USABLE ||
            entry->length == 0 || entry->base > UINT64_MAX - entry->length)
            continue;

        const uint64_t start = align_up_page(entry->base);
        const uint64_t end = align_down_page(entry->base + entry->length);
        if (end <= start) continue;

        const uint64_t bytes = end - start;
        if (UINT64_MAX - usable_bytes < bytes)
            usable_bytes = UINT64_MAX;
        else
            usable_bytes += bytes;

        for (uint64_t address = start; address < end; address += PAGE_SIZE) {
            free_page_t *page = (free_page_t *)pmm_phys_to_virt(address);
            if (!page) kernel_panic("HHDM address overflow while initializing PMM");
            page->next = free_list;
            free_list = page;
            ++free_page_count;
        }
    }

    if (free_page_count == 0)
        kernel_panic("No usable physical pages found");
}

uint64_t pmm_total_usable_bytes(void) { return usable_bytes; }
uint64_t pmm_free_pages(void) { return free_page_count; }
uint64_t pmm_hhdm_offset(void) { return direct_map_offset; }

uint64_t pmm_alloc_page(void) {
    if (!free_list) return 0;
    free_page_t *page = free_list;
    free_list = page->next;
    --free_page_count;
    return (uint64_t)((uintptr_t)page - (uintptr_t)direct_map_offset);
}

static int pmm_is_usable_page(uint64_t physical_address) {
    if (!active_memory_map) return 0;
    for (uint64_t i = 0; i < active_memory_map->entry_count; ++i) {
        const struct limine_memmap_entry *entry = active_memory_map->entries[i];
        if (!entry || entry->type != LIMINE_MEMMAP_USABLE ||
            entry->base > UINT64_MAX - entry->length)
            continue;
        const uint64_t start = align_up_page(entry->base);
        const uint64_t end = align_down_page(entry->base + entry->length);
        if (physical_address >= start && physical_address < end &&
            end - physical_address >= PAGE_SIZE)
            return 1;
    }
    return 0;
}

int pmm_free_page(uint64_t physical_address) {
    if (physical_address == 0 || (physical_address & (PAGE_SIZE - 1)) != 0 ||
        !pmm_is_usable_page(physical_address))
        return -1;

    free_page_t *page = (free_page_t *)pmm_phys_to_virt(physical_address);
    if (!page) return -1;

    for (free_page_t *current = free_list; current; current = current->next) {
        if (current == page) return -1;
    }

    page->next = free_list;
    free_list = page;
    ++free_page_count;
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
