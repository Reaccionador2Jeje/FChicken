#ifndef FCHICKEN_PMM_H
#define FCHICKEN_PMM_H
#include <stdint.h>
struct limine_memmap_response;
void pmm_init(struct limine_memmap_response *memmap, uint64_t hhdm_offset);
uint64_t pmm_total_usable_bytes(void);
uint64_t pmm_free_pages(void);
uint64_t pmm_alloc_page(void);
int pmm_free_page(uint64_t physical_address);
void *pmm_alloc_page_virtual(void);
void *pmm_phys_to_virt(uint64_t physical_address);
uint64_t pmm_hhdm_offset(void);
#endif
