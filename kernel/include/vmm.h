#ifndef FCHICKEN_VMM_H
#define FCHICKEN_VMM_H
#include <stdint.h>

#define VMM_PAGE_SIZE 4096ULL
#define VMM_PRESENT  (1ULL << 0)
#define VMM_WRITABLE (1ULL << 1)
#define VMM_USER     (1ULL << 2)
#define VMM_WRITE_THROUGH (1ULL << 3)
#define VMM_CACHE_DISABLE (1ULL << 4)
#define VMM_GLOBAL   (1ULL << 8)

int vmm_init(void);
int vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags);
int vmm_unmap_page(uint64_t virtual_address);
uint64_t vmm_translate(uint64_t virtual_address);
#endif
