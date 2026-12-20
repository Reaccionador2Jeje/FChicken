#ifndef FCHICKEN_BLOCK_H
#define FCHICKEN_BLOCK_H

#include <stddef.h>
#include <stdint.h>

#define BLOCK_DEVICE_NAME_MAX 15
#define BLOCK_SECTOR_SIZE 512U
#define BLOCK_MAX_DEVICES 32U

enum {
    BLOCK_READABLE = 1U << 0,
    BLOCK_WRITABLE = 1U << 1
};

enum {
    BLOCK_OK = 0,
    BLOCK_ERR_ARGUMENT = -1,
    BLOCK_ERR_RANGE = -2,
    BLOCK_ERR_IO = -3,
    BLOCK_ERR_FULL = -4,
    BLOCK_ERR_EXISTS = -5,
    BLOCK_ERR_READ_ONLY = -6
};

typedef int (*block_read_fn)(void *context, uint64_t lba, uint32_t count, void *buffer);
typedef int (*block_write_fn)(void *context, uint64_t lba, uint32_t count, const void *buffer);
typedef int (*block_flush_fn)(void *context);

typedef struct {
    char name[BLOCK_DEVICE_NAME_MAX + 1];
    uint32_t sector_size;
    uint64_t sector_count;
    uint32_t flags;
    block_read_fn read;
    block_write_fn write;
    block_flush_fn flush;
    void *context;
} block_device_t;

void block_init(void);
int block_register(const block_device_t *device);
size_t block_device_count(void);
const block_device_t *block_device_at(size_t index);
const block_device_t *block_find(const char *name);
int block_read(const block_device_t *device, uint64_t lba, uint32_t count, void *buffer);
int block_write(const block_device_t *device, uint64_t lba, uint32_t count, const void *buffer);
int block_flush(const block_device_t *device);

#endif
