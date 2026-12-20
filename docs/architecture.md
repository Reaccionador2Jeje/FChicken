# FChicken system architecture

**Status:** working architecture proposal for the current x86_64 development line. This document describes intended boundaries; it does not claim that every subsystem is implemented.

## Project identity

FChicken (Fried Chicken) is an independent operating-system project with its own kernel. It is not a Linux distribution and does not use a Linux kernel as its system foundation.

## Layer model

1. **Architecture layer** — CPU startup, ABI details, interrupt controller, timer, page-table operations and low-level context switching. The active implementation target is x86_64.
2. **Kernel core** — memory management, interrupt dispatch, scheduling, synchronization primitives, virtual filesystem interfaces and device abstractions.
3. **System layer** — process-facing interfaces, init/service management, configuration, users and system utilities. These depend on kernel interfaces rather than duplicating CPU-specific code.
4. **Distribution profile** — selected services, utilities, defaults, installer/recovery behavior and optional user interface for each edition.
5. **Build and delivery** — reproducible kernel/system builds, bootable images, checksums, release metadata and signed package indexes as these features are implemented.

## Kernel boundary

Architecture-specific code must remain behind explicit interfaces. The portable core should not contain direct assumptions about x86 port I/O, x86 interrupt frames or x86 page-table layouts. Architecture ports provide those operations.

Proposed source boundary:

- kernel/arch/<architecture>/ — CPU, boot and platform implementation.
- kernel/core/ — architecture-independent kernel subsystems.
- kernel/mm/ — physical and virtual memory management.
- kernel/interrupts/ — interrupt and exception dispatch abstractions.
- kernel/sched/ — scheduling and task state.
- kernel/fs/ — VFS contracts and filesystem implementations.
- kernel/drivers/ — device drivers grouped by bus or device family.
- system/ — userland and system services, once the userland ABI is established.

This is a target layout, not a claim that every directory currently exists.

## Supported platform policy

- **x86_64:** active development target.
- **Legacy x86:** separate port and boot constraints; compatibility must be tested per CPU generation.
- **Z80 / 6502:** research-only microcomputer targets. These require independent architecture ports, memory models, toolchains and boot strategies. They cannot run an x86_64 kernel binary.

## Current implementation status

The public project describes early foundations including Limine boot, BIOS/UEFI paths, GDT/IDT and exception setup, physical memory management, HHDM/paging/heap work, PIC/PIT foundations, an early cooperative scheduler and serial shell. VFS work is tracked separately in development branches and must not be treated as part of a released kernel until merged and tested.

## Design rules

- Keep the kernel independent from a particular edition.
- Make unsupported hardware fail clearly rather than silently pretending to work.
- Treat boot images as experimental until a repeatable test matrix passes.
- Keep userland, package management and desktop components outside the kernel.
- Publish release assets only from tagged, reviewed builds with checksums and release notes.
