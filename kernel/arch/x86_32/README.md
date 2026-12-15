# x86 32-bit port

Target: 80386 and later processors in 32-bit protected mode.

Planned foundations:
- BIOS boot path suitable for 386-era machines.
- 32-bit GDT and IDT setup.
- PIC/PIT support for legacy PC hardware.
- PAE-free baseline, with paging optional and capability-gated.
- Conservative compiler flags that avoid instructions newer than the 80386.
- Text console and serial diagnostics before optional graphics.

This directory is a port specification only; no bootable x86_32 kernel exists yet.
