#ifndef FCHICKEN_MEMORY_H
#define FCHICKEN_MEMORY_H
#include <stddef.h>
void *fchicken_memset(void *destination, int value, size_t count);
void *fchicken_memcpy(void *destination, const void *source, size_t count);
void *fchicken_memmove(void *destination, const void *source, size_t count);
int fchicken_memcmp(const void *left, const void *right, size_t count);
size_t fchicken_strlen(const char *text);
#endif
