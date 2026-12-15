#ifndef FCHICKEN_KERNEL_H
#define FCHICKEN_KERNEL_H

struct limine_memmap_response;

#define FCHICKEN_NAME "FChicken"
#define FCHICKEN_VERSION "0.1.0"

void kernel_main(struct limine_memmap_response *memmap);
_Noreturn void kernel_panic(const char *reason);

#endif
