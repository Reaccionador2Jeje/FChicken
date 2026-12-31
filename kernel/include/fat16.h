#ifndef FCHICKEN_FAT16_H
#define FCHICKEN_FAT16_H

#include <stddef.h>
#include <stdint.h>
#include "block.h"

#define FAT16_NAME_MAX 12U
#define FAT16_PATH_MAX 255U
#define FAT16_MAX_VOLUMES 4U

enum {
    FAT16_OK = 0,
    FAT16_ERR_INVALID = -1,
    FAT16_ERR_BUFFER = -2,
    FAT16_ERR_IO = -3,
    FAT16_ERR_NOT_FOUND = -4,
    FAT16_ERR_NOT_DIRECTORY = -5,
    FAT16_ERR_IS_DIRECTORY = -6,
    FAT16_ERR_CORRUPT = -7,
    FAT16_ERR_FULL = -8
};

typedef struct fat16_volume fat16_volume_t;

typedef struct {
    char name[FAT16_NAME_MAX + 1];
    uint32_t size;
    uint8_t is_directory;
} fat16_entry_t;

void fat16_init(void);
int fat16_mount_device(const block_device_t *device);
size_t fat16_volume_count(void);
const fat16_volume_t *fat16_volume_at(size_t index);
const char *fat16_volume_device_name(const fat16_volume_t *volume);
uint32_t fat16_volume_total_sectors(const fat16_volume_t *volume);
uint32_t fat16_volume_cluster_count(const fat16_volume_t *volume);
int fat16_list(const fat16_volume_t *volume, const char *path,
               fat16_entry_t *entries, size_t capacity, size_t *count_out);
int fat16_read(const fat16_volume_t *volume, const char *path,
               void *buffer, size_t capacity, size_t *size_out);

#endif
