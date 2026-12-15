# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own hybrid kernel. It is not a Linux distribution and does not use the Linux kernel.

## Status

FChicken is in early development. The x86_64 kernel now has a Limine boot path, serial diagnostics, a memory-map reader, a first-fit-style bump page allocator, a private GDT and IDT, CPU exception reporting, legacy PIC IRQ routing, a PIT system tick, and a small cooperative round-robin task scheduler. These are foundational kernel primitives, not yet a complete general-purpose operating system.

## Kernel foundations

- **GDT:** installs kernel code/data descriptors and reserves user-mode descriptors for later privilege transitions.
- **IDT:** installs gates for CPU exceptions and the timer interrupt.
- **Exceptions:** reports the exception vector, error code, and instruction pointer, then halts through the kernel panic path.
- **Hardware interrupts:** remaps the legacy 8259 PIC to vectors 32-47 and currently enables the PIT IRQ.
- **Timer:** configures the PIT to approximately 100 Hz and counts timer ticks.
- **Multitasking:** includes a cooperative round-robin scheduler with two statically stacked kernel tasks and an x86_64 context switch routine. Timer-driven preemption is not implemented yet.

The physical page allocator is still an early bump allocator: it does not yet free pages, track reservations comprehensively, or manage virtual memory. User-mode execution, TSS/IST stacks, APIC support, preemptive scheduling, process isolation, and system calls remain future work.

## Architecture

- **Kernel space:** architecture support, interrupt handling, memory management, scheduling, core drivers, and syscall entry points.
- **User space:** independent system services and applications communicating through syscalls and IPC.
- **Boot protocol:** Limine.
- **Initial target:** x86_64.
- **Languages:** C and x86_64 assembly.
- **Emulator:** QEMU.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, curl, xorriso, NASM, Autoconf, Automake, M4, patch, and x86_64 ELF binutils.

Build only the kernel ELF:

```sh
make prepare
make
```

The kernel ELF is written to `build/fchicken.elf`.

Build a bootable BIOS/UEFI hybrid ISO:

```sh
make prepare
make iso
```

The ISO is written to `build/FChicken-0.1.0-x86_64.iso`. The ISO target downloads the pinned Limine boot files, builds Limine's installer utility from its pinned source release, and packages only the bootloader plus the FChicken kernel; it does not bundle a Linux userland or a third-party distribution.

To try it in QEMU:

```sh
qemu-system-x86_64 -machine q35 -m 256M \
  -cdrom build/FChicken-0.1.0-x86_64.iso \
  -boot d -serial stdio
```

GitHub Actions builds the kernel and ISO, runs a serial-output smoke test in QEMU, and uploads the ISO as a workflow artifact.

## ISO size policy

FChicken should remain a small, independently built system. The initial goal is to keep early development ISOs in the low-megabyte range. Actual size is measured by CI for every build; no fixed size is promised until the first successful ISO is produced and measured. The ISO size is separate from the future installed-system footprint and RAM requirements.

## Repository layout

- `.github/workflows/`: build, ISO packaging, and QEMU smoke test.
- `boot/`: Limine configuration.
- `kernel/arch/x86_64/`: GDT, IDT, interrupt entry, and context-switch primitives.
- `kernel/core/`: kernel startup, panic, physical memory allocation, and scheduler.
- `kernel/include/`: kernel interfaces.
- `kernel/drivers/`: low-level device drivers.
- `linker/`: kernel linker script.
- `scripts/`: build helpers.
- `limine-protocol/`: upstream protocol headers fetched by `make prepare`.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See [LICENSE](LICENSE).
