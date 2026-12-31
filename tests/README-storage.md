# Storage stack tests

The hosted block tests use an in-memory mock device. They validate block-range checks, duplicate registration, sector reads/writes and primary MBR partition translation. They do not emulate ATA hardware or prove a physical disk is safe to modify.

Run:

~~~sh
gcc -std=c11 -O2 -Wall -Wextra -Werror -Ikernel/include \
  tests/block_test.c kernel/core/block.c kernel/core/partition.c \
  -o build/block-test
./build/block-test
~~~

The ATA PIO driver targets the primary legacy IDE channel and LBA28. It is polled, bounded by timeouts and intended for initial QEMU/legacy IDE development. It is not an AHCI, NVMe, SATA-native or GPT driver.
