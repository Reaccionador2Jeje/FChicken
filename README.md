# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own kernel. It is not a Linux distribution and does not use the Linux kernel.

## Current status — 0.3.0 development

The active x86_64 kernel boots through Limine and has early memory management, paging, a cooperative scheduler, a serial shell and FChicken Files.

The 0.2.0 milestone introduced a bounded hierarchical RAM-backed VFS. The 0.3.0 development milestone adds:
- A fixed block-device registry with checked sector ranges and read-only handling.
- A polling ATA PIO driver for the primary legacy IDE channel (master and slave), using LBA28.
- MBR primary-partition discovery with extent and overlap validation.
- A disks shell command to inspect registered disks and partitions.
- Hosted mock-device tests and a QEMU smoke test using a disposable IDE disk image.

**Important:** the RAM VFS is still volatile, but the kernel now mounts valid FAT16 partitions read-only. The shell can list directories and read text files from disk with fls/fcat. Persistent write support and integration into the general VFS namespace are still future milestones.

FChicken remains an early-stage kernel, not a complete general-purpose operating system.

## Ecosystem roadmap

The ecosystem is developed in this order. **FChicken Desktop is intentionally last.**

1. **FChicken Shell** — interactive command interpreter and system console.
2. **FChicken Files** — VFS, storage drivers, mount points and file utilities.
3. **FChicken Packages** — package format, local installer and repository client.
4. **FChicken System** — service lifecycle, users, configuration and startup management.
5. **FChicken Applications** — base utilities and application runtime.
6. **FChicken Desktop** — graphical environment, window manager, panel, settings and graphical applications.

The shell currently runs as a cooperative kernel task over the COM1 serial console. It supports system diagnostics, RAM filesystem commands, disk inventory and read-only FAT16 browsing. A serial console is a development interface, not the final interactive experience.

## Multi-generation computer goal

FChicken is designed as a family of architecture ports, not one binary expected to run on every processor.

| Target | Example machines | Status |
|---|---|---|
| x86_64 | Modern PCs and mini-PCs | Active; QEMU smoke test |
| x86 32-bit | 386, 486, Pentium | Planned |
| x86 16-bit | IBM PC/XT/AT-class machines | Planned |
| Z80 | MSX and ZX Spectrum | Planned |
| MOS 6502 / 6510 | Commodore 64 | Planned |

The Z80 and 6502 systems have very different memory maps, firmware and peripherals. They will need separate machine-specific kernels and boot paths. They cannot execute the x86_64 kernel binary. See kernel/arch/README.md for the porting contract and status.

## Current x86_64 kernel foundations

- Limine BIOS/UEFI boot path and serial diagnostics.
- GDT, IDT and CPU exception reporting.
- Legacy 8259 PIC routing and PIT system tick at approximately 100 Hz.
- Limine memory-map and HHDM readers, a 4 KiB physical free-page list with basic invalid/double-free rejection, a page-backed kernel bump heap (single-page allocations up to 4 KiB), and initial x86_64 four-level paging primitives.
- Cooperative round-robin scheduler with diagnostic tasks and one shell task.
- COM1 serial input/output and a command interpreter.
- Block-device API, ATA PIO LBA28 driver, primary MBR partition devices and a read-only FAT16 driver.

The current RAM VFS supports up to 96 total nodes (including root), names up to 31 bytes and file contents up to 511 bytes per file. It is a kernel-integrated VFS foundation, not yet a persistent disk filesystem. Permissions, independent process address spaces, user-mode execution, comprehensive allocator ownership tracking and concurrent filesystem access control remain future work. The current shell and filesystem run as privileged kernel code and must not be treated as a security boundary.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, curl, xorriso, tar and x86_64 ELF binutils. Kernel C code is compiled for the baseline x86-64 ISA rather than the build host's newest extensions. QEMU is required for the emulator smoke test.

Build the kernel ELF:

~~~sh
make prepare
make
~~~

The kernel ELF is written to build/fchicken.elf.

Run hosted regression tests:

~~~sh
make test-vfs
make test-storage
make test-fat16
~~~

Build a bootable BIOS/UEFI hybrid ISO:

~~~sh
make prepare
make iso
~~~

The ISO is written to build/FChicken-0.3.0-x86_64.iso. The ISO target downloads pinned Limine boot files, verifies their SHA-256 checksum, builds Limine's installer utility and packages the FChicken kernel.

## QEMU testing

The kernel workflow creates a disposable 32 MiB disk image with a test MBR partition and attaches it as a legacy IDE disk. The smoke test checks ATA detection and partition discovery. It does not write to a physical disk.

For a manual boot without a test disk:

~~~sh
qemu-system-x86_64 -machine pc -m 256M \
  -cdrom build/FChicken-0.3.0-x86_64.iso \
  -boot d -serial stdio
~~~

## FChicken Files shell quick start

After booting, the RAM filesystem starts with / as the working directory. Try:

~~~text
mkdir /home
touch /home/notes.txt
write /home/notes.txt Hello from FChicken
append /home/notes.txt  Files is working
cat /home/notes.txt
ls /home
stat /home/notes.txt
df
disks
fatvol
fls /
fcat HELLO.TXT
~~~

Files created through the current VFS are lost on reboot. The disks command lists hardware block devices and discovered primary partitions. fatvol reports read-only FAT16 mounts; fls and fcat browse their contents.

## Storage limitations

The ATA driver currently supports only the primary legacy IDE channel and LBA28 polling transfers. FAT16 support is read-only and limited to short 8.3 names; long filenames and filesystem writes are not supported. It does not implement AHCI, NVMe, DMA, GPT, extended/logical MBR partitions or secondary IDE channels. The partition scanner exposes only primary MBR entries and rejects invalid or overlapping ranges.

Never point experimental filesystem code at a disk containing personal or important data. Use disposable QEMU images and keep backups. See docs/storage.md for the current architecture and next steps.

## Repository layout

- .github/workflows/: build, hosted tests, ISO packaging and QEMU smoke tests.
- boot/: Limine configuration.
- docs/: architecture, storage, editions and roadmap documentation.
- kernel/arch/: architecture-specific implementations and port specifications.
- kernel/core/: kernel startup, memory management, scheduler, shell, VFS, block layer and partition discovery.
- kernel/include/: kernel interfaces.
- kernel/lib/: portable freestanding routines.
- kernel/drivers/: serial and ATA PIO drivers.
- linker/: x86_64 linker script.
- scripts/: build helpers.
- tests/: hosted regression tests.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See LICENSE.
