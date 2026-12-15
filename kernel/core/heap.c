#include <stddef.h>
#include <stdint.h>
#include "heap.h"
#include "pmm.h"
#include "memory.h"
#include "kernel.h"

#define PAGE_SIZE 4096ULL

static unsigned char *heap_page;
static size_t heap_offset;
static uint64_t allocated_pages;
static uint64_t allocated_bytes;

static int is_power_of_two(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

void heap_init(void) {
    heap_page = 0;
    heap_offset = PAGE_SIZE;
    allocated_pages = 0;
    allocated_bytes = 0;
}

void *heap_alloc_aligned(size_t size, size_t alignment) {
    if (size == 0) return 0;
    if (!is_power_of_two(alignment) || alignment > PAGE_SIZE) return 0;
    if (size > PAGE_SIZE) return 0;

    size_t aligned = (heap_offset + alignment - 1) & ~(alignment - 1);
    if (!heap_page || aligned > PAGE_SIZE || size > PAGE_SIZE - aligned) {
        heap_page = pmm_alloc_page_virtual();
        if (!heap_page) kernel_panic("Kernel heap exhausted physical memory");
        fchicken_memset(heap_page, 0, PAGE_SIZE);
        heap_offset = 0;
        aligned = 0;
        ++allocated_pages;
    }

    void *result = heap_page + aligned;
    heap_offset = aligned + size;
    allocated_bytes += size;
    return result;
}

void *heap_alloc(size_t size) {
    return heap_alloc_aligned(size, sizeof(uintptr_t));
}

uint64_t heap_used(void) { return allocated_bytes; }
uint64_t heap_pages(void) { return allocated_pages; }
