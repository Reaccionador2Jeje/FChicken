# FChicken storage architecture

**Milestone:** 0.3.0 development. The block layer, ATA PIO driver, MBR partition discovery and a read-only FAT16 reader are implemented. The RAM VFS is still volatile and is not yet a general mount namespace.

## Current stack

1. **Block-device API** (kernel/include/block.h, kernel/core/block.c)
   - Fixed registry with 32 slots.
   - Sector-size and capacity metadata.
   - Read, write and optional flush operations.
   - Central range validation and read-only checks.
2. **ATA PIO driver** (kernel/drivers/ata_pio.c)
   - Primary legacy IDE channel, master and slave.
   - IDENTIFY probe and model/capacity extraction.
   - LBA28 sector reads and writes, one sector per command.
   - Bounded polling loops and cache flush command.
   - No IRQ-driven transfers, DMA, AHCI, NVMe or secondary IDE channel yet.
3. **MBR partition discovery** (kernel/core/partition.c)
   - Reads sector zero and checks the 0x55AA signature.
   - Exposes up to four primary, non-extended, non-GPT partitions as block devices.
   - Validates partition extents against parent capacity.
   - Extended partitions and GPT are deliberately not followed.
4. **FChicken Files VFS** (kernel/core/vfs.c)
   - Existing VFS remains RAM-backed and volatile.
   - It is not yet backed by the new block devices.

## Shell

Use the disks command to list registered devices and discovered primary partitions. Sector counts and sector sizes are shown in hexadecimal by the current diagnostic output.

## Testing

Run make test-storage to build a hosted mock-device test. It checks block range validation, duplicate registration, sector reads/writes and partition LBA translation without touching a physical disk.

The kernel build compiles the ATA and FAT16 drivers with strict warnings and an explicit baseline x86-64 target, avoiding accidental use of newer BMI/SIMD instructions. Block-device operations are currently expected to be serialized; the registry and ATA PIO driver do not yet provide locking for concurrent callers.

## Next filesystem milestone

The next step is to connect the read-only FAT16 driver to the general VFS namespace and design safe write transactions. FAT16 writes should remain disabled until FAT mirror updates, allocation rollback, directory-entry consistency and flush ordering have dedicated tests.

## Safety while testing

Never point an experimental filesystem writer at a disk containing personal or important data. Use a disposable QEMU disk image and keep a backup. The current code exposes low-level block writes but does not automatically format, mount or modify a filesystem.
