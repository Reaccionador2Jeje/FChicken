#include <stdint.h>
#include "serial.h"

#define COM1 0x3F8
#define COM1_LSR (COM1 + 5)
#define LSR_TX_READY 0x20

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void serial_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

void serial_write_char(char c) {
    while ((inb(COM1_LSR) & LSR_TX_READY) == 0) {
        __asm__ volatile ("pause");
    }
    outb(COM1, (uint8_t)c);
}

void serial_write(const char *text) {
    if (!text) return;
    while (*text) {
        if (*text == '\n') serial_write_char('\r');
        serial_write_char(*text++);
    }
}

void serial_write_hex(uint64_t value) {
    serial_write("0x");
    for (int shift = 60; shift >= 0; shift -= 4) {
        const uint8_t nibble = (uint8_t)((value >> shift) & 0x0f);
        const char digit = nibble < 10
            ? (char)('0' + nibble)
            : (char)('A' + nibble - 10);
        serial_write_char(digit);
    }
}
