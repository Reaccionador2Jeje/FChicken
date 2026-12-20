# FChicken hardware support matrix

This matrix is deliberately conservative. A processor family is not considered supported until a specific machine has passed boot, memory, interrupt, timer and device tests.

| Platform family | Status | Requirements before support can be claimed |
|---|---|---|
| x86_64 PC | Active development | Repeatable BIOS/UEFI boot, memory map validation, interrupts, timer and basic device discovery |
| Legacy 32-bit x86 | Research / future port | Dedicated 32-bit architecture code, boot protocol validation and per-generation CPU testing |
| Z80 microcomputers | Research only | Independent architecture port, memory model, toolchain and machine-specific I/O |
| 6502 microcomputers | Research only | Independent architecture port, memory model, toolchain and machine-specific I/O |

## Test layers

1. **Compile:** architecture target and toolchain are explicit; unsupported combinations fail early.
2. **Boot:** emulator or physical target reaches a known kernel milestone.
3. **Memory:** allocator and address translation invariants pass.
4. **Interrupts:** exception paths are observable and timer interrupts behave as expected.
5. **Devices:** each supported device is enumerated and has a documented driver status.
6. **System:** shell, VFS and userland milestones pass their own tests.

## Emulator policy

QEMU is suitable for repeatable x86_64 development tests, but a successful QEMU boot does not prove support for every physical PC. Hardware claims must list the tested device or machine class and known limitations.
