#include <stdint.h>
#include "vmm.h"
#include "pmm.h"
#include "memory.h"

#define PAGE_MASK 0x000ffffffffff000ULL
#define ENTRY_PRESENT (1ULL << 0)
#define ENTRY_WRITABLE (1ULL << 1)
#define ENTRY_USER (1ULL << 2)
#define ENTRY_HUGE (1ULL << 7)
#define CR4_LA57 (1ULL << 12)

static uint64_t *kernel_pml4;

static uint64_t read_cr3(void) {
    uint64_t value;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(value));
    return value & PAGE_MASK;
}

static uint64_t read_cr4(void) {
    uint64_t value;
    __asm__ volatile ("mov %%cr4, %0" : "=r"(value));
    return value;
}

static int canonical_address(uint64_t address) {
    const uint64_t upper = address >> 48;
    const uint64_t sign = (address >> 47) & 1ULL;
    return sign ? upper == 0xffff : upper == 0;
}

static uint64_t *table_from_entry(uint64_t entry) {
    return (uint64_t *)pmm_phys_to_virt(entry & PAGE_MASK);
}

static uint64_t *allocate_table(void) {
    const uint64_t physical = pmm_alloc_page();
    if (!physical) return 0;
    uint64_t *table = (uint64_t *)pmm_phys_to_virt(physical);
    if (!table) return 0;
    fchicken_memset(table, 0, VMM_PAGE_SIZE);
    return table;
}

int vmm_init(void) {
    if (read_cr4() & CR4_LA57) return -1;
    kernel_pml4 = (uint64_t *)pmm_phys_to_virt(read_cr3());
    return kernel_pml4 ? 0 : -1;
}

static uint64_t *walk_to_pt(uint64_t virtual_address, int create) {
    if (!kernel_pml4 || !canonical_address(virtual_address)) return 0;
    const unsigned indexes[3] = {
        (unsigned)((virtual_address >> 39) & 0x1ff),
        (unsigned)((virtual_address >> 30) & 0x1ff),
        (unsigned)((virtual_address >> 21) & 0x1ff)
    };
    uint64_t *table = kernel_pml4;
    for (unsigned level = 0; level < 3; ++level) {
        uint64_t entry = table[indexes[level]];
        if (!(entry & ENTRY_PRESENT)) {
            if (!create) return 0;
            uint64_t *next = allocate_table();
            if (!next) return 0;
            const uint64_t physical = (uint64_t)(uintptr_t)next - pmm_hhdm_offset();
            table[indexes[level]] = (physical & PAGE_MASK) |
                ENTRY_PRESENT | ENTRY_WRITABLE | ENTRY_USER;
            entry = table[indexes[level]];
        }
        if (entry & ENTRY_HUGE) return 0;
        table = table_from_entry(entry);
        if (!table) return 0;
    }
    return table;
}

int vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags) {
    if ((virtual_address & (VMM_PAGE_SIZE - 1)) ||
        (physical_address & (VMM_PAGE_SIZE - 1)) ||
        !canonical_address(virtual_address) ||
        (physical_address & ~PAGE_MASK)) return -1;

    uint64_t *pt = walk_to_pt(virtual_address, 1);
    if (!pt) return -1;
    const unsigned index = (unsigned)((virtual_address >> 12) & 0x1ff);
    if (pt[index] & ENTRY_PRESENT) return -1;

    const uint64_t allowed = VMM_WRITABLE | VMM_USER |
        VMM_WRITE_THROUGH | VMM_CACHE_DISABLE | VMM_GLOBAL;
    pt[index] = (physical_address & PAGE_MASK) | ENTRY_PRESENT | (flags & allowed);
    __asm__ volatile ("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 0;
}

int vmm_unmap_page(uint64_t virtual_address) {
    if ((virtual_address & (VMM_PAGE_SIZE - 1)) || !canonical_address(virtual_address))
        return -1;
    uint64_t *pt = walk_to_pt(virtual_address, 0);
    if (!pt) return -1;
    const unsigned index = (unsigned)((virtual_address >> 12) & 0x1ff);
    if (!(pt[index] & ENTRY_PRESENT)) return -1;
    pt[index] = 0;
    __asm__ volatile ("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return 0;
}

uint64_t vmm_translate(uint64_t virtual_address) {
    if (!canonical_address(virtual_address)) return 0;
    uint64_t *pt = walk_to_pt(virtual_address, 0);
    if (!pt) return 0;
    const unsigned index = (unsigned)((virtual_address >> 12) & 0x1ff);
    const uint64_t entry = pt[index];
    if (!(entry & ENTRY_PRESENT)) return 0;
    return (entry & PAGE_MASK) | (virtual_address & (VMM_PAGE_SIZE - 1));
}
