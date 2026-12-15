#include <stdint.h>
#include "arch.h"
#include "interrupts.h"
#include "kernel.h"
#include "serial.h"

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static volatile uint64_t ticks;

void cpu_enable_interrupts(void) {
    __asm__ volatile ("sti" : : : "memory");
}

void cpu_disable_interrupts(void) {
    __asm__ volatile ("cli" : : : "memory");
}

void interrupts_init(void) {
    /* Remap the legacy PIC to vectors 32-47 and unmask only IRQ0. */
    outb(0x20, 0x11); outb(0xa0, 0x11);
    outb(0x21, 0x20); outb(0xa1, 0x28);
    outb(0x21, 0x04); outb(0xa1, 0x02);
    outb(0x21, 0x01); outb(0xa1, 0x01);
    outb(0x21, 0xfe); outb(0xa1, 0xff);
}

void pit_init(uint32_t frequency) {
    if (frequency < 19) frequency = 19;
    if (frequency > 1000) frequency = 1000;
    uint32_t divisor = 1193182U / frequency;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xff));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xff));
}

uint64_t timer_ticks(void) { return ticks; }

void interrupt_dispatch(interrupt_frame_t *frame) {
    if (frame->vector < 32) {
        serial_write("\n[FATAL] CPU exception vector ");
        serial_write_hex(frame->vector);
        serial_write(" error=");
        serial_write_hex(frame->error_code);
        serial_write(" rip=");
        serial_write_hex(frame->rip);
        serial_write("\n");
        kernel_panic("Unhandled processor exception");
    }

    if (frame->vector == 32) {
        ++ticks;
        outb(0x20, 0x20);
        return;
    }

    if (frame->vector >= 40 && frame->vector <= 47) outb(0xa0, 0x20);
    if (frame->vector >= 32 && frame->vector <= 47) outb(0x20, 0x20);
}
