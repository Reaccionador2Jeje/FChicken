#ifndef FCHICKEN_PARTITION_H
#define FCHICKEN_PARTITION_H

#include <stddef.h>
#include <stdint.h>

#define PARTITION_MAX 32U

typedef struct {
    char name[20];
    uint8_t type;
    uint64_t start_lba;
    uint64_t sector_count;
    const char *parent_name;
} partition_info_t;

void partition_scan_all(void);
size_t partition_count(void);
const partition_info_t *partition_at(size_t index);

#endif
