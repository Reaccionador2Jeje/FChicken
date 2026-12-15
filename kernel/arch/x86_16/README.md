# x86 16-bit PC port

Target: 8088/8086 real mode first, with a separate 80286 protected-mode profile later.

The 8088/8086 profile must account for segmented addressing, a 20-bit physical address space, limited conventional memory, BIOS services and the lack of protected mode. It cannot reuse the current Limine x86_64 entry path.

This directory is a port specification only; no bootable x86_16 kernel exists yet.
