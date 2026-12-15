#include <stdint.h>
#include "arch.h"

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} gdtr_t;

static uint64_t gdt[5];

static uint64_t segment_descriptor(uint8_t access, uint8_t flags) {
    return ((uint64_t)access << 40) | ((uint64_t)flags << 52) | 0x000000000000ffffULL;
}

void gdt_init(void) {
    gdt[0] = 0;
    gdt[1] = segment_descriptor(0x9a, 0x2); /* ring 0 code, long mode */
    gdt[2] = segment_descriptor(0x92, 0x0); /* ring 0 data */
    gdt[3] = segment_descriptor(0xfa, 0x2); /* ring 3 code (reserved) */
    gdt[4] = segment_descriptor(0xf2, 0x0); /* ring 3 data (reserved) */

    gdtr_t gdtr = { .limit = sizeof(gdt) - 1, .base = (uint64_t)gdt };
    __asm__ volatile ("lgdt %0" : : "m"(gdtr) : "memory");
    __asm__ volatile (
        "pushq $0x08\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1:\n"
        "movw $0x10, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%ss\n"
        "xorw %%ax, %%ax\n"
        "movw %%ax, %%fs\n"
        "movw %%ax, %%gs\n"
        : : : "rax", "memory"
    );
}
