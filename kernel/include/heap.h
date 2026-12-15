#ifndef FCHICKEN_HEAP_H
#define FCHICKEN_HEAP_H
#include <stddef.h>
#include <stdint.h>
void heap_init(void);
void *heap_alloc(size_t size);
void *heap_alloc_aligned(size_t size, size_t alignment);
uint64_t heap_used(void);
uint64_t heap_pages(void);
#endif
