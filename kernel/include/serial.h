#ifndef FCHICKEN_SERIAL_H
#define FCHICKEN_SERIAL_H
#include <stdint.h>
void serial_init(void);
void serial_write_char(char c);
void serial_write(const char *text);
void serial_write_hex(uint64_t value);
int serial_read_char_nonblocking(char *character);
#endif
