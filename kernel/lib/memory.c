#include <stddef.h>
#include <stdint.h>
#include "memory.h"

void *fchicken_memset(void *destination, int value, size_t count) {
    unsigned char *out = destination;
    for (size_t i = 0; i < count; ++i) out[i] = (unsigned char)value;
    return destination;
}
void *fchicken_memcpy(void *destination, const void *source, size_t count) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    for (size_t i = 0; i < count; ++i) out[i] = in[i];
    return destination;
}
void *fchicken_memmove(void *destination, const void *source, size_t count) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    if (out == in || count == 0) return destination;
    if ((uintptr_t)out < (uintptr_t)in) {
        for (size_t i = 0; i < count; ++i) out[i] = in[i];
    } else {
        while (count != 0) { --count; out[count] = in[count]; }
    }
    return destination;
}
int fchicken_memcmp(const void *left, const void *right, size_t count) {
    const unsigned char *a = left, *b = right;
    for (size_t i = 0; i < count; ++i)
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    return 0;
}
size_t fchicken_strlen(const char *text) {
    size_t length = 0;
    if (!text) return 0;
    while (text[length] != '\0') ++length;
    return length;
}
