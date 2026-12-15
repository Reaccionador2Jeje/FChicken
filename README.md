# FChicken

**Fried Chicken** is an independent AtDev operating-system project built around its own hybrid kernel. It is not a Linux distribution and does not use the Linux kernel.

## Status

FChicken is in early development. Version 0.1.0 establishes an x86_64 boot path, serial diagnostics, and a freestanding kernel foundation.

## Architecture

- **Kernel space:** architecture support, interrupt handling, memory management, scheduling, core drivers, and syscall entry points.
- **User space:** independent system services and applications communicating through syscalls and IPC.
- **Boot protocol:** Limine.
- **Initial target:** x86_64.
- **Languages:** C and x86_64 assembly.
- **Emulator:** QEMU.

## Build prerequisites

Use an x86_64 development environment with GCC, GNU Make, Git, and x86_64 ELF binutils.

```sh
make prepare
make
```

The kernel ELF is written to `build/fchicken.elf`. This milestone builds the ELF only; bootable ISO packaging and automated QEMU tests are the next milestone.

## Repository layout

- `boot/`: Limine configuration.
- `kernel/`: FChicken kernel source.
- `linker/`: kernel linker script.
- `scripts/`: build helpers.
- `limine-protocol/`: upstream protocol headers fetched by `make prepare`.

The project name is **FChicken**. Its expanded name is **Fried Chicken**. Do not append “OS” to the name.

## License

MIT. See [LICENSE](LICENSE).
