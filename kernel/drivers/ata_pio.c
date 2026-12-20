#include <stdint.h>
#include "ata_pio.h"
#include "block.h"
#include "serial.h"

#define ATA_PRIMARY_IO 0x1F0
#define ATA_PRIMARY_CONTROL 0x3F6
#define ATA_REG_DATA 0
#define ATA_REG_ERROR 1
#define ATA_REG_SECCOUNT 2
#define ATA_REG_LBA0 3
#define ATA_REG_LBA1 4
#define ATA_REG_LBA2 5
#define ATA_REG_HDDEVSEL 6
#define ATA_REG_STATUS 7
#define ATA_REG_COMMAND 7

#define ATA_CMD_IDENTIFY 0xEC
#define ATA_CMD_READ_SECTORS 0x20
#define ATA_CMD_WRITE_SECTORS 0x30
#define ATA_CMD_CACHE_FLUSH 0xE7

#define ATA_STATUS_ERR 0x01
#define ATA_STATUS_DRQ 0x08
#define ATA_STATUS_DF 0x20
#define ATA_STATUS_BSY 0x80
#define ATA_STATUS_TIMEOUT 0xFF
#define ATA_POLL_LIMIT 1000000U
#define ATA_LBA28_LIMIT 0x10000000ULL

typedef struct {
    uint16_t io;
    uint16_t control;
    uint8_t drive;
    uint8_t present;
    uint64_t sectors;
    char model[41];
    block_device_t block;
} ata_device_t;

static ata_device_t ata_devices[2];
static size_t detected_devices;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}
static inline uint16_t inw(uint16_t port) {
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void insw(uint16_t port, void *buffer, uint32_t words) {
    __asm__ volatile ("cld; rep insw"
        : "+D"(buffer), "+c"(words) : "d"(port) : "memory");
}
static inline void outsw(uint16_t port, const void *buffer, uint32_t words) {
    __asm__ volatile ("cld; rep outsw"
        : "+S"(buffer), "+c"(words) : "d"(port));
}

static void ata_delay(ata_device_t *device) {
    (void)inb(device->control);
    (void)inb(device->control);
    (void)inb(device->control);
    (void)inb(device->control);
}

static int wait_not_busy(ata_device_t *device, uint8_t *status_out) {
    for (uint32_t i = 0; i < ATA_POLL_LIMIT; ++i) {
        uint8_t status = inb(device->io + ATA_REG_STATUS);
        if (status == ATA_STATUS_TIMEOUT) return -1;
        if (!(status & ATA_STATUS_BSY)) {
            if (status_out) *status_out = status;
            return 0;
        }
        __asm__ volatile ("pause");
    }
    return -1;
}

static int wait_data_request(ata_device_t *device) {
    for (uint32_t i = 0; i < ATA_POLL_LIMIT; ++i) {
        uint8_t status = inb(device->io + ATA_REG_STATUS);
        if (status == ATA_STATUS_TIMEOUT || (status & ATA_STATUS_ERR) ||
            (status & ATA_STATUS_DF)) return -1;
        if (!(status & ATA_STATUS_BSY) && (status & ATA_STATUS_DRQ)) return 0;
        __asm__ volatile ("pause");
    }
    return -1;
}

static int identify_device(ata_device_t *device) {
    outb(device->io + ATA_REG_HDDEVSEL, (uint8_t)(0xA0 | (device->drive << 4)));
    ata_delay(device);
    outb(device->io + ATA_REG_SECCOUNT, 0);
    outb(device->io + ATA_REG_LBA0, 0);
    outb(device->io + ATA_REG_LBA1, 0);
    outb(device->io + ATA_REG_LBA2, 0);
    outb(device->io + ATA_REG_COMMAND, ATA_CMD_IDENTIFY);
    uint8_t status = inb(device->io + ATA_REG_STATUS);
    if (status == 0 || status == ATA_STATUS_TIMEOUT) return -1;
    if (wait_not_busy(device, &status) != 0) return -1;
    if (inb(device->io + ATA_REG_LBA1) != 0 ||
        inb(device->io + ATA_REG_LBA2) != 0) return -1;
    if (wait_data_request(device) != 0) return -1;

    uint16_t identify[256];
    for (unsigned i = 0; i < 256; ++i) identify[i] = inw(device->io + ATA_REG_DATA);
    if (!(identify[49] & (1U << 9))) return -1;
    uint64_t sectors = (uint64_t)identify[60] |
                       ((uint64_t)identify[61] << 16);
    if (!sectors) return -1;
    if (sectors > ATA_LBA28_LIMIT) sectors = ATA_LBA28_LIMIT;

    for (unsigned i = 0; i < 20; ++i) {
        device->model[i * 2] = (char)(identify[27 + i] >> 8);
        device->model[i * 2 + 1] = (char)(identify[27 + i] & 0xFF);
    }
    device->model[40] = 0;
    for (int i = 39; i >= 0 && device->model[i] == ' '; --i)
        device->model[i] = 0;
    device->sectors = sectors;
    return 0;
}

static int ata_read(void *context, uint64_t lba, uint32_t count, void *buffer) {
    ata_device_t *device = (ata_device_t *)context;
    if (!device || !device->present || !buffer || !count ||
        lba >= device->sectors || (uint64_t)count > device->sectors - lba ||
        lba + count > ATA_LBA28_LIMIT) return -1;
    uint8_t *destination = (uint8_t *)buffer;
    for (uint32_t sector = 0; sector < count; ++sector) {
        uint32_t address = (uint32_t)(lba + sector);
        uint8_t status;
        if (wait_not_busy(device, &status) != 0) return -1;
        outb(device->io + ATA_REG_HDDEVSEL,
             (uint8_t)(0xE0 | (device->drive << 4) | ((address >> 24) & 0x0F)));
        ata_delay(device);
        outb(device->io + ATA_REG_SECCOUNT, 1);
        outb(device->io + ATA_REG_LBA0, (uint8_t)address);
        outb(device->io + ATA_REG_LBA1, (uint8_t)(address >> 8));
        outb(device->io + ATA_REG_LBA2, (uint8_t)(address >> 16));
        outb(device->io + ATA_REG_COMMAND, ATA_CMD_READ_SECTORS);
        if (wait_data_request(device) != 0) return -1;
        insw(device->io + ATA_REG_DATA, destination + sector * BLOCK_SECTOR_SIZE, 256);
        if (wait_not_busy(device, &status) != 0 ||
            (status & (ATA_STATUS_ERR | ATA_STATUS_DF))) return -1;
    }
    return 0;
}

static int ata_write(void *context, uint64_t lba, uint32_t count, const void *buffer) {
    ata_device_t *device = (ata_device_t *)context;
    if (!device || !device->present || !buffer || !count ||
        lba >= device->sectors || (uint64_t)count > device->sectors - lba ||
        lba + count > ATA_LBA28_LIMIT) return -1;
    const uint8_t *source = (const uint8_t *)buffer;
    for (uint32_t sector = 0; sector < count; ++sector) {
        uint32_t address = (uint32_t)(lba + sector);
        uint8_t status;
        if (wait_not_busy(device, &status) != 0) return -1;
        outb(device->io + ATA_REG_HDDEVSEL,
             (uint8_t)(0xE0 | (device->drive << 4) | ((address >> 24) & 0x0F)));
        ata_delay(device);
        outb(device->io + ATA_REG_SECCOUNT, 1);
        outb(device->io + ATA_REG_LBA0, (uint8_t)address);
        outb(device->io + ATA_REG_LBA1, (uint8_t)(address >> 8));
        outb(device->io + ATA_REG_LBA2, (uint8_t)(address >> 16));
        outb(device->io + ATA_REG_COMMAND, ATA_CMD_WRITE_SECTORS);
        if (wait_data_request(device) != 0) return -1;
        outsw(device->io + ATA_REG_DATA, source + sector * BLOCK_SECTOR_SIZE, 256);
        if (wait_not_busy(device, &status) != 0 ||
            (status & (ATA_STATUS_ERR | ATA_STATUS_DF))) return -1;
    }
    return 0;
}

static int ata_flush(void *context) {
    ata_device_t *device = (ata_device_t *)context;
    uint8_t status;
    if (!device || !device->present || wait_not_busy(device, &status) != 0)
        return -1;
    outb(device->io + ATA_REG_COMMAND, ATA_CMD_CACHE_FLUSH);
    if (wait_not_busy(device, &status) != 0 ||
        (status & (ATA_STATUS_ERR | ATA_STATUS_DF))) return -1;
    return 0;
}

void ata_pio_init(void) {
    static const uint8_t drive_ids[2] = {0, 1};
    detected_devices = 0;
    for (size_t i = 0; i < 2; ++i) {
        ata_device_t *device = &ata_devices[i];
        device->io = ATA_PRIMARY_IO;
        device->control = ATA_PRIMARY_CONTROL;
        device->drive = drive_ids[i];
        device->present = 0;
        device->sectors = 0;
        if (identify_device(device) != 0) continue;
        device->present = 1;
        block_device_t block = {0};
        block.name[0] = 'a'; block.name[1] = 't'; block.name[2] = 'a';
        block.name[3] = '0'; block.name[4] = (char)('0' + i);
        block.name[5] = 0;
        block.sector_size = BLOCK_SECTOR_SIZE;
        block.sector_count = device->sectors;
        block.flags = BLOCK_READABLE | BLOCK_WRITABLE;
        block.read = ata_read;
        block.write = ata_write;
        block.flush = ata_flush;
        block.context = device;
        if (block_register(&block) == BLOCK_OK) {
            device->block = block;
            ++detected_devices;
            serial_write("[ OK ] ATA PIO device ");
            serial_write(block.name);
            serial_write(" detected: ");
            serial_write(device->model);
            serial_write(" (sectors ");
            serial_write_hex(device->sectors);
            serial_write(")\n");
        } else {
            device->present = 0;
        }
    }
    if (detected_devices == 0)
        serial_write("[ INFO ] No primary-channel ATA LBA28 disks detected\n");
}

size_t ata_pio_detected_count(void) { return detected_devices; }
