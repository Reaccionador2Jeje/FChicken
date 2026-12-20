#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "block.h"
#include "fat16.h"
#include "partition.h"
#include "serial.h"

#define DISK_SECTORS 7000U
#define PARTITION_START 8U
#define PARTITION_SECTORS 6000U

void serial_write(const char *text) { (void)text; }
void serial_write_hex(uint64_t value) { (void)value; }

static uint8_t disk[DISK_SECTORS][BLOCK_SECTOR_SIZE];

static int mock_read(void *context, uint64_t lba, uint32_t count, void *buffer) {
    uint8_t (*storage)[BLOCK_SECTOR_SIZE] = context;
    if (lba >= DISK_SECTORS || count > DISK_SECTORS - lba) return -1;
    memcpy(buffer, &storage[lba][0], count * BLOCK_SECTOR_SIZE);
    return 0;
}

static int mock_write(void *context, uint64_t lba, uint32_t count, const void *buffer) {
    uint8_t (*storage)[BLOCK_SECTOR_SIZE] = context;
    if (lba >= DISK_SECTORS || count > DISK_SECTORS - lba) return -1;
    memcpy(&storage[lba][0], buffer, count * BLOCK_SECTOR_SIZE);
    return 0;
}

static void put_le16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void put_le32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static void write_dirent(uint8_t *where, const char *name11, uint8_t attr,
                         uint16_t cluster, uint32_t size) {
    memcpy(where, name11, 11);
    where[11] = attr;
    put_le16(where + 20, 0);
    put_le16(where + 26, cluster);
    put_le32(where + 28, size);
}

static void create_test_volume(void) {
    uint8_t *mbr = disk[0];
    mbr[446 + 4] = 0x06;
    put_le32(mbr + 446 + 8, PARTITION_START);
    put_le32(mbr + 446 + 12, PARTITION_SECTORS);
    mbr[510] = 0x55;
    mbr[511] = 0xAA;

    uint8_t *boot = disk[PARTITION_START];
    boot[0] = 0xEB; boot[1] = 0x3C; boot[2] = 0x90;
    memcpy(boot + 3, "MSWIN4.1", 8);
    put_le16(boot + 11, 512);
    boot[13] = 1;
    put_le16(boot + 14, 1);
    boot[16] = 2;
    put_le16(boot + 17, 512);
    put_le16(boot + 19, PARTITION_SECTORS);
    boot[21] = 0xF8;
    put_le16(boot + 22, 24);
    put_le16(boot + 24, 63);
    put_le16(boot + 26, 255);
    put_le32(boot + 28, PARTITION_START);
    boot[36] = 0x80;
    boot[38] = 0x29;
    memcpy(boot + 43, "FCHICKEN   ", 11);
    memcpy(boot + 54, "FAT16   ", 8);
    boot[510] = 0x55;
    boot[511] = 0xAA;

    uint8_t *fat = disk[PARTITION_START + 1];
    put_le16(fat + 0, 0xFFF8);
    put_le16(fat + 2, 0xFFFF);
    put_le16(fat + 4, 0xFFFF);
    put_le16(fat + 6, 0xFFFF);
    put_le16(fat + 8, 0xFFFF);
    memcpy(disk[PARTITION_START + 25], fat, BLOCK_SECTOR_SIZE);

    static const char hello[] = "FChicken FAT16 works!";
    static const char note[] = "Persistent test note";
    uint8_t *root = disk[PARTITION_START + 49];
    write_dirent(root, "HELLO   TXT", 0x20, 2, sizeof(hello) - 1);
    write_dirent(root + 32, "DOCS       ", 0x10, 3, 0);

    uint8_t *subdir = disk[PARTITION_START + 82];
    write_dirent(subdir, "NOTE    TXT", 0x20, 4, sizeof(note) - 1);
    memcpy(disk[PARTITION_START + 81], hello, sizeof(hello) - 1);
    memcpy(disk[PARTITION_START + 83], note, sizeof(note) - 1);
}

int main(void) {
    memset(disk, 0, sizeof(disk));
    block_init();

    block_device_t physical = {0};
    strcpy(physical.name, "mock0");
    physical.sector_size = BLOCK_SECTOR_SIZE;
    physical.sector_count = DISK_SECTORS;
    physical.flags = BLOCK_READABLE | BLOCK_WRITABLE;
    physical.read = mock_read;
    physical.write = mock_write;
    physical.context = disk;
    assert(block_register(&physical) == BLOCK_OK);

    create_test_volume();
    partition_scan_all();
    assert(partition_count() == 1);
    fat16_init();
    assert(fat16_volume_count() == 1);

    const fat16_volume_t *volume = fat16_volume_at(0);
    assert(volume != 0);
    assert(strcmp(fat16_volume_device_name(volume), "mock0p1") == 0);
    assert(fat16_volume_total_sectors(volume) == PARTITION_SECTORS);
    assert(fat16_volume_cluster_count(volume) >= 4085);

    fat16_entry_t entries[8];
    size_t count = 0;
    assert(fat16_list(volume, "/", entries, 8, &count) == FAT16_OK);
    assert(count == 2);
    assert(strcmp(entries[0].name, "HELLO.TXT") == 0);
    assert(!entries[0].is_directory);
    assert(strcmp(entries[1].name, "DOCS") == 0);
    assert(entries[1].is_directory);

    assert(fat16_list(volume, "/docs", entries, 8, &count) == FAT16_OK);
    assert(count == 1);
    assert(strcmp(entries[0].name, "NOTE.TXT") == 0);

    char buffer[128];
    size_t size = 0;
    assert(fat16_read(volume, "/hello.txt", buffer, sizeof(buffer), &size) == FAT16_OK);
    assert(size == strlen("FChicken FAT16 works!"));
    buffer[size] = 0;
    assert(strcmp(buffer, "FChicken FAT16 works!") == 0);

    assert(fat16_read(volume, "/DOCS/NOTE.TXT", buffer, sizeof(buffer), &size) == FAT16_OK);
    buffer[size] = 0;
    assert(strcmp(buffer, "Persistent test note") == 0);
    assert(fat16_read(volume, "/HELLO.TXT", buffer, 4, &size) == FAT16_ERR_BUFFER);
    assert(fat16_read(volume, "/DOCS", buffer, sizeof(buffer), &size) == FAT16_ERR_IS_DIRECTORY);
    assert(fat16_list(volume, "/HELLO.TXT", entries, 8, &count) == FAT16_ERR_NOT_DIRECTORY);

    puts("FChicken FAT16 read-only tests passed.");
    return 0;
}
