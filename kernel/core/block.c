#include "block.h"
#include "memory.h"

static block_device_t devices[BLOCK_MAX_DEVICES];
static size_t device_count;

static size_t text_length(const char *text) {
    size_t length = 0;
    if (!text) return 0;
    while (text[length]) ++length;
    return length;
}

static int text_equal(const char *left, const char *right) {
    if (!left || !right) return 0;
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == 0 && *right == 0;
}

void block_init(void) {
    fchicken_memset(devices, 0, sizeof(devices));
    device_count = 0;
}

int block_register(const block_device_t *device) {
    if (!device || !device->name[0] || !device->sector_size ||
        !device->sector_count || !device->read ||
        !(device->flags & BLOCK_READABLE)) return BLOCK_ERR_ARGUMENT;
    size_t length = text_length(device->name);
    if (length > BLOCK_DEVICE_NAME_MAX) return BLOCK_ERR_ARGUMENT;
    if ((device->flags & BLOCK_WRITABLE) && !device->write)
        return BLOCK_ERR_ARGUMENT;
    for (size_t i = 0; i < device_count; ++i)
        if (text_equal(devices[i].name, device->name)) return BLOCK_ERR_EXISTS;
    if (device_count >= BLOCK_MAX_DEVICES) return BLOCK_ERR_FULL;
    devices[device_count] = *device;
    devices[device_count].name[BLOCK_DEVICE_NAME_MAX] = 0;
    ++device_count;
    return BLOCK_OK;
}

size_t block_device_count(void) { return device_count; }

const block_device_t *block_device_at(size_t index) {
    return index < device_count ? &devices[index] : 0;
}

const block_device_t *block_find(const char *name) {
    if (!name) return 0;
    for (size_t i = 0; i < device_count; ++i)
        if (text_equal(devices[i].name, name)) return &devices[i];
    return 0;
}

static int validate_io(const block_device_t *device, uint64_t lba,
                       uint32_t count, const void *buffer) {
    if (!device || !buffer || !count || !device->sector_size)
        return BLOCK_ERR_ARGUMENT;
    if (lba >= device->sector_count ||
        (uint64_t)count > device->sector_count - lba)
        return BLOCK_ERR_RANGE;
    return BLOCK_OK;
}

int block_read(const block_device_t *device, uint64_t lba,
               uint32_t count, void *buffer) {
    int result = validate_io(device, lba, count, buffer);
    if (result != BLOCK_OK) return result;
    if (!(device->flags & BLOCK_READABLE) || !device->read)
        return BLOCK_ERR_ARGUMENT;
    return device->read(device->context, lba, count, buffer) == 0
        ? BLOCK_OK : BLOCK_ERR_IO;
}

int block_write(const block_device_t *device, uint64_t lba,
                uint32_t count, const void *buffer) {
    int result = validate_io(device, lba, count, buffer);
    if (result != BLOCK_OK) return result;
    if (!(device->flags & BLOCK_WRITABLE) || !device->write)
        return BLOCK_ERR_READ_ONLY;
    return device->write(device->context, lba, count, buffer) == 0
        ? BLOCK_OK : BLOCK_ERR_IO;
}

int block_flush(const block_device_t *device) {
    if (!device) return BLOCK_ERR_ARGUMENT;
    if (!(device->flags & BLOCK_WRITABLE)) return BLOCK_ERR_READ_ONLY;
    if (!device->flush) return BLOCK_OK;
    return device->flush(device->context) == 0 ? BLOCK_OK : BLOCK_ERR_IO;
}
