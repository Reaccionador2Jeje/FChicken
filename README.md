# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own hybrid kernel. It is not a Linux distribution and does not use the Linux kernel.

## Status

The active x86_64 target boots in QEMU. CI builds a BIOS/UEFI hybrid ISO, checks the kernel ELF, boots it in QEMU, and verifies serial output from kernel initialization, memory allocation, timer interrupts and both cooperative tasks. The current ISO is approximately 4.2 MiB in the verified CI build.

FChicken is still an early kernel, not yet a complete general-purpose operating system. The current scheduler is cooperative, the physical allocator is an early free-page-list implementation, and there is no user mode, independent process address spaces, filesystem, syscall ABI or interactive shell yet.

## Multi-generation computer goal

FChicken is designed as a family of architecture ports, not one binary expected to run on every processor.

| Target | Example machines | Status |
|---|---|---|
| x86_64 | Modern PCs and mini-PCs | Active; QEMU smoke test passes |
| x86 32-bit | 386, 486, Pentium | Planned |
| x86 16-bit | IBM PC/XT/AT-class machines | Planned |
| Z80 | MSX and ZX Spectrum | Planned |
| MOS 6502 / 6510 | Commodore 64 | Planned |

The Z80 and 6502 systems have very different memory maps, firmware and peripherals. They will need separate machine-specific kernels and boot paths. They cannot execute the x86_64 kernel binary. See [kernel/arch/README.md](kernel/arch/README.md) for the porting contract and status.

## Shared kernel code

Portable algorithms and low-level-independent routines live in kernel/core and kernel/lib. The initial shared runtime includes memory operations (memset, memcpy, memmove, memcmp and strlen) and a build-target descriptor.

CPU instructions, interrupt controllers, context switching, boot entry and device drivers remain in kernel/arch/<port> or machine-specific drivers. The build selects exactly one target with a FCHICKEN_TARGET_* define.

## Current x86_64 kernel foundations

- Limine BIOS/UEFI boot path.
- Serial diagnostics.
- GDT and IDT setup.
- CPU exception reporting.
- Legacy 8259 PIC routing and PIT system tick at approximately 100 Hz.
- Limine memory-map and HHDM readers, a 4 KiB physical free-page list with page allocation/release and basic invalid/double-free rejection, a page-backed kernel bump heap (single-page allocations up to 4 KiB), and initial x86_64 four-level paging primitives.
- Cooperative round-robin scheduler with two static kernel tasks.

Not implemented yet: comprehensive memory reservations and allocator ownership tracking, a full virtual address-space manager, heap freeing/coalescing and multi-page allocations, user-mode execution, TSS/IST stacks, APIC, preemptive scheduling, process isolation, syscalls, IPC, filesystems, drivers beyond the early console/timer support, and a shell. The current paging layer only maps/unmaps 4 KiB pages in the active 4-level x86_64 address space; it does not yet create isolated processes or switch address spaces.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, curl, xorriso, NASM, Autoconf, Automake, M4, patch, and x86_64 ELF binutils.

Build the kernel ELF:

```sh
make prepare
make
```

The kernel ELF is written to build/fchicken.elf.

Build a bootable BIOS/UEFI hybrid ISO:

```sh
make prepare
make iso
```

The ISO is written to build/FChicken-0.1.0-x86_64.iso. The ISO target downloads pinned Limine boot files, verifies their SHA-256 checksum, builds Limine's installer utility, and packages the FChicken kernel.

Test in QEMU:

```sh
qemu-system-x86_64 -machine q35 -m 256M \
  -cdrom build/FChicken-0.1.0-x86_64.iso \
  -boot d -serial stdio
```

GitHub Actions runs the build and QEMU serial-output smoke test and uploads the ISO artifact.

## ISO size policy

FChicken should remain small. The measured x86_64 development ISO is approximately 4.2 MiB in the verified CI build. This is not a claim about installed footprint or RAM requirements. Each future port will have its own image format and size target.

## Repository layout

- .github/workflows/: build, ISO packaging and QEMU smoke test.
- boot/: Limine configuration.
- kernel/arch/: architecture-specific implementations and port specifications.
- kernel/core/: kernel startup, memory management, scheduler and target descriptor.
- kernel/include/: kernel interfaces.
- kernel/lib/: portable freestanding routines.
- kernel/drivers/: device drivers.
- linker/: x86_64 linker script.
- scripts/: build helpers.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See [LICENSE](LICENSE).
