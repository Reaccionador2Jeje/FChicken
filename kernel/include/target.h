#ifndef FCHICKEN_TARGET_H
#define FCHICKEN_TARGET_H

typedef enum {
    FCHICKEN_ARCH_UNKNOWN = 0,
    FCHICKEN_ARCH_X86_64,
    FCHICKEN_ARCH_X86_32,
    FCHICKEN_ARCH_X86_16,
    FCHICKEN_ARCH_Z80,
    FCHICKEN_ARCH_MOS6502
} fchicken_arch_t;

typedef struct {
    const char *name;
    const char *family;
    fchicken_arch_t architecture;
    unsigned word_bits;
    unsigned address_bits;
    unsigned is_hosted;
} fchicken_target_info_t;

/* Describes the build target, not a runtime CPU probe. */
const fchicken_target_info_t *fchicken_target_info(void);
#endif
