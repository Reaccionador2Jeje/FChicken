# FChicken editions

**Status:** product profiles and development targets, not six completed operating systems.

All editions should share the FChicken kernel and common system interfaces when the target hardware supports them. An edition is a curated profile, not a fork of the kernel.

| Edition | Purpose | Status |
|---|---|---|
| Classic | General-purpose desktop and laptop system | First desktop target |
| Server | Headless services, networking and virtual machines | Planned |
| Lite | Reduced footprint for modest computers | Planned |
| Retro | Selected legacy x86 systems and retro tools | Research |
| Rescue | Live diagnostics and offline recovery | Planned |
| Micro | Constrained microcomputers such as Z80/6502 targets | Research |

## FChicken Classic — first implementation target

Classic is the first edition to receive end-to-end attention. Its initial milestone is a bootable x86_64 development image with reliable kernel startup, serial console, memory management, basic device discovery and a small command environment. A graphical desktop is a later milestone, not a prerequisite for the first usable developer image.

## Shared components

The intended shared foundation is:

- FChicken kernel and architecture interfaces.
- System call / userland ABI once defined.
- VFS and storage abstractions.
- Driver model and device discovery.
- Init and service supervision.
- Configuration and logging.
- Package and update infrastructure after the base system stabilizes.

## Hardware honesty

No edition should advertise a machine as supported solely because its CPU family sounds compatible. Support requires a tested boot path, memory map, interrupt/timer behavior and required device support for that specific platform.
