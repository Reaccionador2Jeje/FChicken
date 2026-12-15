# MOS 6502 microcomputer port

Initial target: Commodore 64 (6510-compatible CPU).

This port requires a C64-specific memory map, KERNAL/BASIC ROM policy, VIC-II display support, CIA keyboard/timer handling and storage support appropriate to the machine. The 6502 address space and available RAM are fundamentally different from a modern PC.

This directory is a port specification only; no bootable MOS 6502 kernel exists yet.
