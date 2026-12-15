#include <stdint.h>
#include "arch.h"

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} idt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idtr_t;

extern void *isr_stub_table[33];
static idt_entry_t idt[256];

static void idt_set_gate(uint8_t vector, void *handler, uint8_t attributes) {
    uint64_t address = (uint64_t)handler;
    idt[vector] = (idt_entry_t) {
        .offset_low = (uint16_t)address,
        .selector = 0x08,
        .ist = 0,
        .attributes = attributes,
        .offset_mid = (uint16_t)(address >> 16),
        .offset_high = (uint32_t)(address >> 32),
        .reserved = 0
    };
}

void idt_init(void) {
    for (uint16_t i = 0; i < 256; ++i) {
        idt[i] = (idt_entry_t){0};
    }
    for (uint8_t i = 0; i < 33; ++i) {
        idt_set_gate(i, isr_stub_table[i], 0x8e);
    }
    idtr_t idtr = { .limit = sizeof(idt) - 1, .base = (uint64_t)idt };
    __asm__ volatile ("lidt %0" : : "m"(idtr) : "memory");
}
