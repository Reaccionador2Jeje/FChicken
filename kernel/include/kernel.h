#ifndef FCHICKEN_KERNEL_H
#define FCHICKEN_KERNEL_H

#include <stdint.h>
struct limine_memmap_response;

#define FCHICKEN_NAME "FChicken"
#define FCHICKEN_VERSION "0.3.0"

void kernel_main(struct limine_memmap_response *memmap, uint64_t hhdm_offset);
_Noreturn void kernel_panic(const char *reason);

#endif
