# FChicken architecture ports

FChicken separates architecture-independent kernel code from CPU- and machine-specific code.

## Port status

| Port | CPU family | Status |
|---|---|---|
| x86_64 | AMD64 / Intel 64 PCs | Active kernel; QEMU boot smoke test passes |
| x86_32 | 80386 and later 32-bit x86 | Planned port |
| x86_16 | 8088, 8086, 80286 PC compatibles | Planned port |
| Z80 | MSX, ZX Spectrum and compatible systems | Planned port |
| MOS 6502 | Commodore 64 and compatible systems | Planned port |

A planned port is not currently bootable. Each needs its own entry code, ABI, interrupt model, memory map, device drivers, linker/build configuration and boot medium.

## Shared-code contract

Architecture-independent code belongs in kernel/core or kernel/lib. It must not contain inline CPU instructions, port I/O, assumptions about a specific interrupt controller, or pointers to architecture-private structures.

Architecture-specific code belongs under kernel/arch/<port>/. It implements low-level contracts declared in kernel/include, such as CPU control, context switching, interrupt setup and machine discovery.

The build must select exactly one target using a FCHICKEN_TARGET_* define. The selected target descriptor reports the build target; it is not hardware auto-detection.

## Hardware boundary

The 6502 and Z80 ports are separate kernels for distinct machines, not compatibility modes inside the x86_64 kernel. They will share portable algorithms and user-facing design where practical, but not the same binary or low-level runtime.
