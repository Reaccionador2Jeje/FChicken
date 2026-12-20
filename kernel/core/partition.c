#include <stdint.h>
#include "partition.h"
#include "block.h"
#include "memory.h"
#include "serial.h"

#define MBR_PARTITION_OFFSET 446U
#define MBR_PARTITION_SIZE 16U
#define MBR_SIGNATURE_OFFSET 510U

typedef struct {
    partition_info_t info;
    const block_device_t *parent;
    block_device_t block;
} partition_device_t;

static partition_device_t partitions[PARTITION_MAX];
static size_t partitions_used;

static uint32_t read_le32(const uint8_t *data) {
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static int is_extended_partition(uint8_t type) {
    return type == 0x05 || type == 0x0F || type == 0x85;
}

static int partition_read(void *context, uint64_t lba, uint32_t count, void *buffer) {
    partition_device_t *partition = (partition_device_t *)context;
    if (!partition || !partition->parent || lba >= partition->info.sector_count ||
        (uint64_t)count > partition->info.sector_count - lba) return -1;
    return block_read(partition->parent, partition->info.start_lba + lba,
                      count, buffer) == BLOCK_OK ? 0 : -1;
}

static int partition_write(void *context, uint64_t lba, uint32_t count,
                           const void *buffer) {
    partition_device_t *partition = (partition_device_t *)context;
    if (!partition || !partition->parent || lba >= partition->info.sector_count ||
        (uint64_t)count > partition->info.sector_count - lba) return -1;
    return block_write(partition->parent, partition->info.start_lba + lba,
                       count, buffer) == BLOCK_OK ? 0 : -1;
}

static int partition_flush(void *context) {
    partition_device_t *partition = (partition_device_t *)context;
    return partition && partition->parent &&
        block_flush(partition->parent) == BLOCK_OK ? 0 : -1;
}

static int overlaps_existing(const block_device_t *parent, uint64_t start, uint64_t count) {
    uint64_t end = start + count;
    for (size_t i = 0; i < partitions_used; ++i) {
        const partition_device_t *existing = &partitions[i];
        if (existing->parent != parent) continue;
        uint64_t existing_start = existing->info.start_lba;
        uint64_t existing_end = existing_start + existing->info.sector_count;
        if (start < existing_end && existing_start < end) return 1;
    }
    return 0;
}

static void scan_device(const block_device_t *device) {
    if (!device || device->sector_size != BLOCK_SECTOR_SIZE ||
        device->sector_count < 2) return;
    uint8_t sector[BLOCK_SECTOR_SIZE];
    if (block_read(device, 0, 1, sector) != BLOCK_OK) return;
    if (sector[MBR_SIGNATURE_OFFSET] != 0x55 ||
        sector[MBR_SIGNATURE_OFFSET + 1] != 0xAA) {
        serial_write("[ INFO ] ");
        serial_write(device->name);
        serial_write(": no MBR partition table signature\n");
        return;
    }

    for (unsigned i = 0; i < 4 && partitions_used < PARTITION_MAX; ++i) {
        const uint8_t *entry = sector + MBR_PARTITION_OFFSET + i * MBR_PARTITION_SIZE;
        uint8_t type = entry[4];
        uint64_t start = read_le32(entry + 8);
        uint64_t count = read_le32(entry + 12);
        if (type == 0 || count == 0 || is_extended_partition(type) || type == 0xEE)
            continue;
        if (start == 0 || start >= device->sector_count ||
            count > device->sector_count - start) {
            serial_write("[ WARN ] Ignoring out-of-range MBR partition on ");
            serial_write(device->name);
            serial_write("\n");
            continue;
        }

        if (overlaps_existing(device, start, count)) {
            serial_write("[ WARN ] Ignoring overlapping MBR partition on ");
            serial_write(device->name);
            serial_write("\n");
            continue;
        }

        partition_device_t *partition = &partitions[partitions_used];
        fchicken_memset(partition, 0, sizeof(*partition));
        partition->parent = device;
        partition->info.type = type;
        partition->info.start_lba = start;
        partition->info.sector_count = count;
        partition->info.parent_name = device->name;
        size_t name_len = 0;
        while (device->name[name_len] && name_len < 15) {
            partition->info.name[name_len] = device->name[name_len];
            ++name_len;
        }
        partition->info.name[name_len++] = 'p';
        partition->info.name[name_len++] = (char)('1' + i);
        partition->info.name[name_len] = 0;

        block_device_t *block = &partition->block;
        size_t j = 0;
        while (partition->info.name[j] && j < BLOCK_DEVICE_NAME_MAX) {
            block->name[j] = partition->info.name[j];
            ++j;
        }
        block->name[j] = 0;
        block->sector_size = BLOCK_SECTOR_SIZE;
        block->sector_count = count;
        block->flags = BLOCK_READABLE;
        block->read = partition_read;
        if (device->flags & BLOCK_WRITABLE) {
            block->flags |= BLOCK_WRITABLE;
            block->write = partition_write;
            block->flush = partition_flush;
        }
        block->context = partition;
        if (block_register(block) == BLOCK_OK) {
            ++partitions_used;
            serial_write("[ OK ] MBR partition ");
            serial_write(block->name);
            serial_write(" found, type ");
            serial_write_hex(type);
            serial_write(", sectors ");
            serial_write_hex(count);
            serial_write("\n");
        }
    }
}

void partition_scan_all(void) {
    partitions_used = 0;
    size_t physical_devices = block_device_count();
    for (size_t i = 0; i < physical_devices; ++i)
        scan_device(block_device_at(i));
}

size_t partition_count(void) { return partitions_used; }

const partition_info_t *partition_at(size_t index) {
    return index < partitions_used ? &partitions[index].info : 0;
}
