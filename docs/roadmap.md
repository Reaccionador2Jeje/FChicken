# FChicken development roadmap

This roadmap separates implemented foundations from future targets. It is not a promise that every milestone is complete or scheduled.

## Phase 0 — project foundations

- [x] Independent kernel project identity and x86_64 as the active target.
- [x] Public source repository and early boot/kernel foundations.
- [x] Static project website and release-feed integration.
- [ ] Establish a green automated kernel build and QEMU smoke-test baseline for the current default branch.

## Phase 1 — FChicken Classic kernel baseline

- [ ] Reproducible x86_64 boot image.
- [ ] Stable serial diagnostics and panic reporting.
- [ ] Memory allocator tests and clear memory-map ownership.
- [ ] Interrupt and timer initialization with documented failure states.
- [ ] Device enumeration baseline.
- [ ] VFS contract, RAM filesystem and shell integration merged to the primary development line.
- [ ] Automated QEMU boot test with a timeout and serial-output assertions.

## Phase 2 — usable base system

- [ ] Define the kernel/userland ABI before introducing general-purpose user processes.
- [ ] Implement a minimal init process and service lifecycle.
- [ ] Define filesystem mount and storage discovery behavior.
- [ ] Add a small set of core command-line utilities.
- [ ] Document configuration, logs and system directory layout.

## Phase 3 — build and installation

- [ ] Reproducible image builder with pinned toolchain inputs.
- [ ] Image manifest, architecture identifier and build metadata.
- [ ] Checksums and release notes generated from tagged builds.
- [ ] Installer design only after storage and boot configuration are stable.
- [ ] Recovery image derived from tested shared components.

## Phase 4 — package ecosystem

- [ ] Versioned package manifest.
- [ ] Deterministic archive format and inspection utility.
- [ ] Signed repository metadata and digest verification.
- [ ] Transactional install, upgrade and removal.
- [ ] Classic package repository.

## Phase 5 — editions and platform ports

- [ ] Classic reaches the first developer preview.
- [ ] Lite profile based on measured resource usage.
- [ ] Server profile and service management.
- [ ] Rescue live environment.
- [ ] Legacy x86 research port.
- [ ] Separate Z80 and 6502 feasibility prototypes.

## Release policy

A release may be called stable only when its target hardware, boot path, installation method, recovery behavior and upgrade path have repeatable tests. Until then, builds must be labeled experimental or development previews.
