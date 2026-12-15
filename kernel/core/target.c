#include "target.h"

#if defined(FCHICKEN_TARGET_X86_64)
static const fchicken_target_info_t target = {
    "x86_64", "PC compatible", FCHICKEN_ARCH_X86_64, 64, 64, 0
};
#elif defined(FCHICKEN_TARGET_X86_32)
static const fchicken_target_info_t target = {
    "x86", "PC compatible", FCHICKEN_ARCH_X86_32, 32, 32, 0
};
#elif defined(FCHICKEN_TARGET_X86_16)
static const fchicken_target_info_t target = {
    "x86-16", "IBM PC compatible", FCHICKEN_ARCH_X86_16, 16, 20, 0
};
#elif defined(FCHICKEN_TARGET_Z80)
static const fchicken_target_info_t target = {
    "Z80", "Zilog Z80 microcomputer", FCHICKEN_ARCH_Z80, 8, 16, 0
};
#elif defined(FCHICKEN_TARGET_MOS6502)
static const fchicken_target_info_t target = {
    "MOS 6502", "6502 microcomputer", FCHICKEN_ARCH_MOS6502, 8, 16, 0
};
#else
#error "Select a FChicken target with a FCHICKEN_TARGET_* define"
#endif

const fchicken_target_info_t *fchicken_target_info(void) {
    return &target;
}
