#ifndef FCHICKEN_ARCH_H
#define FCHICKEN_ARCH_H
#include <stdint.h>
void gdt_init(void);
void idt_init(void);
void interrupts_init(void);
void pit_init(uint32_t frequency);
uint64_t timer_ticks(void);
void cpu_enable_interrupts(void);
void cpu_disable_interrupts(void);
#endif
