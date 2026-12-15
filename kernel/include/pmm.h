#ifndef FCHICKEN_PMM_H
#define FCHICKEN_PMM_H
#include <stdint.h>
struct limine_memmap_response;
void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset);
uint64_t pmm_total_usable_bytes(void);
uint64_t pmm_alloc_page(void);
void *pmm_alloc_page_virtual(void);
uint64_t pmm_hhdm_offset(void);
#endif
