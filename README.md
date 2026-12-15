# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own hybrid kernel. It is not a Linux distribution and does not use the Linux kernel.

## Status

FChicken is in early development. Version 0.1.0 establishes an x86_64 boot path, serial diagnostics, a freestanding kernel foundation, and the first BIOS/UEFI hybrid ISO build pipeline.

## Architecture

- **Kernel space:** architecture support, interrupt handling, memory management, scheduling, core drivers, and syscall entry points.
- **User space:** independent system services and applications communicating through syscalls and IPC.
- **Boot protocol:** Limine.
- **Initial target:** x86_64.
- **Languages:** C and x86_64 assembly.
- **Emulator:** QEMU.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, curl, xorriso, and x86_64 ELF binutils.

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

The ISO is written to `build/FChicken-0.1.0-x86_64.iso`. The ISO target downloads the pinned Limine binary release and packages only the bootloader plus the FChicken kernel; it does not bundle a Linux userland or a third-party distribution.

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
- `kernel/`: FChicken kernel source.
- `linker/`: kernel linker script.
- `scripts/`: build helpers.
- `limine-protocol/`: upstream protocol headers fetched by `make prepare`.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See [LICENSE](LICENSE).
