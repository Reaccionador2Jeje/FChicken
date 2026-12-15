#ifndef FCHICKEN_INTERRUPTS_H
#define FCHICKEN_INTERRUPTS_H
#include <stdint.h>
typedef struct interrupt_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rsi, rdi, rbp, rdx, rcx, rbx, rax;
    uint64_t vector, error_code, rip, cs, rflags;
} interrupt_frame_t;
void interrupt_dispatch(interrupt_frame_t *frame);
#endif
