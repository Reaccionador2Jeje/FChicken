#include <stdint.h>
#include "serial.h"
#include "console.h"
#define COM1 0x3F8
#define COM1_LSR (COM1 + 5)
#define LSR_RX_READY 0x01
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
    outb(COM1 + 1, 0x00); outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03); outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03); outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}
void serial_write_char(char c) {
    console_putc(c);
    while ((inb(COM1_LSR) & LSR_TX_READY) == 0) __asm__ volatile ("pause");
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
    static const char digits[] = "0123456789ABCDEF";
    char buffer[16];
    for (unsigned i = 0; i < 16; ++i) {
        buffer[15 - i] = digits[value & 0x0f]; value >>= 4;
    }
    serial_write("0x");
    for (unsigned i = 0; i < 16; ++i) serial_write_char(buffer[i]);
}

static int keyboard_read(char *character) {
    static unsigned shifts;
    static int extended;
    static const char normal[128] = {
        [1]=27,[2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',[12]='-',[13]='=',[14]='\b',[15]='\t',
        [16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',[26]='[',[27]=']',[28]='\n',
        [30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',[39]=';',[40]='\'',[41]='\x60',[43]='\\',
        [44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[51]=',',[52]='.',[53]='/',[57]=' '
    };
    static const char shifted[128] = {
        [2]='!',[3]='@',[4]='#',[5]='(char *character) {
    if (!character) return 0;
    if ((inb(COM1_LSR) & LSR_RX_READY) == 0) return keyboard_read(character);
    *character = (char)inb(COM1);
    return 1;
}
,[6]='%',[7]='^',[8]='&',[9]='*',[10]='(',[11]=')',[12]='_',[13]='+',
        [26]='{',[27]='}',[39]=':',[40]='"',[41]='~',[43]='|',[51]='<',[52]='>',[53]='?'
    };
    uint8_t status = inb(0x64);
    if (!(status & 1) || (status & 0x20)) return 0;
    uint8_t scan = inb(0x60);
    if (scan == 0xe0) { extended = 1; return 0; }
    if (extended) { extended = 0; return 0; }
    if (scan == 0x2a) { shifts |= 1; return 0; }
    if (scan == 0x36) { shifts |= 2; return 0; }
    if (scan == 0xaa) { shifts &= ~1u; return 0; }
    if (scan == 0xb6) { shifts &= ~2u; return 0; }
    if (scan & 0x80) return 0;
    char c = normal[scan];
    if (shifts && c >= 'a' && c <= 'z') c -= 'a' - 'A';
    else if (shifts && shifted[scan]) c = shifted[scan];
    if (!c) return 0;
    *character = c;
    return 1;
}

int serial_read_char_nonblocking(char *character) {
    if (!character || (inb(COM1_LSR) & LSR_RX_READY) == 0) return 0;
    *character = (char)inb(COM1);
    return 1;
}
