# Z80 microcomputer port

Target systems include MSX and ZX Spectrum, which share a CPU family but not a universal firmware, video, keyboard or storage interface.

The port will need machine profiles and small ROM/tape/disk loading options. Common services must be designed around a 16-bit address space and very limited RAM; the kernel will not assume a flat PC-style memory map.

This directory is a port specification only; no bootable Z80 kernel exists yet.
