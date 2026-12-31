# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own hybrid kernel. It is not a Linux distribution and does not use the Linux kernel.

## Status

The active x86_64 target boots in QEMU. CI builds a BIOS/UEFI hybrid ISO, checks the kernel ELF, boots it in QEMU, and verifies kernel initialization and interactive shell commands. The early serial shell is the first usable user-facing component; FChicken is not yet a complete general-purpose operating system.

## Ecosystem roadmap

The ecosystem is developed in this order. **FChicken Desktop is intentionally last.**

1. **FChicken Shell** — interactive command interpreter and system console.
2. **FChicken Files** — filesystem abstraction, storage drivers and file utilities.
3. **FChicken Packages** — package format, local installer and repository client.
4. **FChicken System** — service lifecycle, users, configuration and startup management.
5. **FChicken Applications** — base utilities and application runtime.
6. **FChicken Desktop** — graphical environment, window manager, panel, settings and graphical applications.

These components will be implemented as working software, not mock interfaces. The shell currently runs as a cooperative kernel task over the COM1 serial console. It supports help, clear, uname, version, mem, tasks and echo. A serial console is a development interface, not the final interactive experience.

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
- Cooperative round-robin scheduler with two diagnostic tasks and one shell task.
- COM1 serial input/output and a command interpreter.

The memory and paging layers remain early foundations: no independent process address spaces, user-mode execution or comprehensive allocator ownership tracking yet. The current shell is privileged kernel code and must not be treated as a security boundary.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, curl, xorriso, NASM, Autoconf, Automake, M4, patch, and x86_64 ELF binutils.

Build the kernel ELF:

~~~sh
make prepare
make
~~~

The kernel ELF is written to build/fchicken.elf.

Build a bootable BIOS/UEFI hybrid ISO:

~~~sh
make prepare
make iso
~~~

The ISO is written to build/FChicken-0.1.0-x86_64.iso. The ISO target downloads pinned Limine boot files, verifies their SHA-256 checksum, builds Limine's installer utility, and packages the FChicken kernel. The version is configurable with VERSION, and the first edition metadata defaults to classic.

Generate a machine-readable manifest and a SHA-256 checksum for a built image:

~~~sh
make release-metadata VERSION=0.1.0 EDITION=classic CHANNEL=development
~~~

This produces a JSON manifest and a checksum sidecar next to the ISO. The manifest records the exact artifact filename, byte size, target, edition, channel and SHA-256 digest. It does not sign the artifact; cryptographic release signing is a separate future milestone.

Run the release metadata regression tests:

~~~sh
make test-release-metadata
~~~

Test in QEMU:

~~~sh
qemu-system-x86_64 -machine q35 -m 256M \
  -cdrom build/FChicken-0.1.0-x86_64.iso \
  -boot d -serial stdio
~~~

GitHub Actions runs the release metadata regression tests, builds the ISO, generates its manifest and checksum, runs the QEMU serial-command smoke test, and uploads all three artifacts.

## ISO size policy

FChicken should remain small. The earlier verified development ISO was approximately 4.2 MiB. This is not a claim about installed footprint or RAM requirements. The shell additions may change the size slightly; CI measures the current artifact. Each future port will have its own image format and size target.

## Repository layout

- .github/workflows/: build, ISO packaging and QEMU smoke test.
- boot/: Limine configuration.
- kernel/arch/: architecture-specific implementations and port specifications.
- kernel/core/: kernel startup, memory management, scheduler, shell and target descriptor.
- kernel/include/: kernel interfaces.
- kernel/lib/: portable freestanding routines.
- kernel/drivers/: device drivers.
- linker/: x86_64 linker script.
- scripts/: build and release metadata helpers.\n- tests/: host-side regression tests for build tooling.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See LICENSE.
