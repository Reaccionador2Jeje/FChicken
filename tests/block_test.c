#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "block.h"
#include "partition.h"
#include "serial.h"

void serial_write(const char *text) { (void)text; }
void serial_write_hex(uint64_t value) { (void)value; }

#define TEST_SECTORS 64U

static uint8_t disk[TEST_SECTORS][BLOCK_SECTOR_SIZE];
static uint8_t readonly_disk[TEST_SECTORS][BLOCK_SECTOR_SIZE];

static int mock_read(void *context, uint64_t lba, uint32_t count, void *buffer) {
    uint8_t (*storage)[BLOCK_SECTOR_SIZE] = context;
    if (lba >= TEST_SECTORS || count > TEST_SECTORS - lba) return -1;
    memcpy(buffer, &storage[lba][0], count * BLOCK_SECTOR_SIZE);
    return 0;
}

static int mock_write(void *context, uint64_t lba, uint32_t count, const void *buffer) {
    uint8_t (*storage)[BLOCK_SECTOR_SIZE] = context;
    if (lba >= TEST_SECTORS || count > TEST_SECTORS - lba) return -1;
    memcpy(&storage[lba][0], buffer, count * BLOCK_SECTOR_SIZE);
    return 0;
}

static void put_le32(uint8_t *where, uint32_t value) {
    where[0] = (uint8_t)value;
    where[1] = (uint8_t)(value >> 8);
    where[2] = (uint8_t)(value >> 16);
    where[3] = (uint8_t)(value >> 24);
}

int main(void) {
    block_init();
    memset(disk, 0, sizeof(disk));
    memset(readonly_disk, 0, sizeof(readonly_disk));

    uint8_t input[BLOCK_SECTOR_SIZE], output[BLOCK_SECTOR_SIZE];
    memset(input, 0xA5, sizeof(input));

    block_device_t physical = {0};
    strcpy(physical.name, "mock0");
    physical.sector_size = BLOCK_SECTOR_SIZE;
    physical.sector_count = TEST_SECTORS;
    physical.flags = BLOCK_READABLE | BLOCK_WRITABLE;
    physical.read = mock_read;
    physical.write = mock_write;
    physical.context = disk;
    assert(block_register(&physical) == BLOCK_OK);
    assert(block_register(&physical) == BLOCK_ERR_EXISTS);
    assert(block_device_count() == 1);
    assert(block_find("mock0") != 0);

    block_device_t readonly = physical;
    strcpy(readonly.name, "readonly0");
    readonly.flags = BLOCK_READABLE;
    readonly.write = 0;
    readonly.context = readonly_disk;
    assert(block_register(&readonly) == BLOCK_OK);
    assert(block_write(&readonly, 0, 1, input) == BLOCK_ERR_READ_ONLY);

    assert(block_write(&physical, 4, 1, input) == BLOCK_OK);
    memset(output, 0, sizeof(output));
    assert(block_read(&physical, 4, 1, output) == BLOCK_OK);
    assert(memcmp(input, output, sizeof(input)) == 0);
    assert(block_read(&physical, TEST_SECTORS - 1, 2, output) == BLOCK_ERR_RANGE);
    assert(block_read(&physical, 0, 0, output) == BLOCK_ERR_ARGUMENT);

    uint8_t *mbr = disk[0];
    mbr[446 + 4] = 0x06;
    put_le32(mbr + 446 + 8, 8);
    put_le32(mbr + 446 + 12, 24);
    mbr[462 + 4] = 0x83;
    put_le32(mbr + 462 + 8, 16);
    put_le32(mbr + 462 + 12, 8); /* overlaps partition one */
    mbr[478 + 4] = 0x83;
    put_le32(mbr + 478 + 8, 60);
    put_le32(mbr + 478 + 12, 8); /* extends beyond the disk */
    mbr[494 + 4] = 0x05;
    put_le32(mbr + 494 + 8, 32);
    put_le32(mbr + 494 + 12, 16); /* extended partition is not followed */
    mbr[510] = 0x55;
    mbr[511] = 0xAA;
    for (unsigned i = 0; i < BLOCK_SECTOR_SIZE; ++i) disk[9][i] = (uint8_t)i;

    partition_scan_all();
    assert(partition_count() == 1);
    const partition_info_t *partition = partition_at(0);
    assert(partition != 0);
    assert(strcmp(partition->name, "mock0p1") == 0);
    assert(partition->start_lba == 8);
    assert(partition->sector_count == 24);

    const block_device_t *logical = block_find("mock0p1");
    assert(logical != 0 && logical->sector_count == 24);
    memset(output, 0, sizeof(output));
    assert(block_read(logical, 1, 1, output) == BLOCK_OK);
    for (unsigned i = 0; i < BLOCK_SECTOR_SIZE; ++i)
        assert(output[i] == (uint8_t)i);
    memset(input, 0x3C, sizeof(input));
    assert(block_write(logical, 2, 1, input) == BLOCK_OK);
    assert(memcmp(disk[10], input, sizeof(input)) == 0);
    assert(block_read(logical, 24, 1, output) == BLOCK_ERR_RANGE);

    puts("FChicken block layer and MBR partition tests passed.");
    return 0;
}
