#include <stddef.h>
#include <stdint.h>
#include "fat16.h"
#include "partition.h"
#include "serial.h"

#define FAT16_SECTOR_SIZE 512U
#define FAT16_ATTR_DIRECTORY 0x10U
#define FAT16_ATTR_VOLUME_ID 0x08U
#define FAT16_ATTR_LONG_NAME 0x0FU
#define FAT16_CLUSTER_EOC 0xFFF8U
#define FAT16_CLUSTER_BAD 0xFFF7U
#define FAT16_CLUSTER_RESERVED 0xFFF0U

typedef struct {
    char short_name[11];
    uint8_t attributes;
    uint16_t first_cluster;
    uint32_t size;
} fat16_dirent_t;

struct fat16_volume {
    const block_device_t *device;
    uint32_t total_sectors;
    uint32_t root_dir_sectors;
    uint32_t first_fat_sector;
    uint32_t first_root_sector;
    uint32_t first_data_sector;
    uint32_t cluster_count;
    uint16_t sectors_per_fat;
    uint16_t root_entry_count;
    uint16_t reserved_sectors;
    uint8_t fat_count;
    uint8_t sectors_per_cluster;
};

static fat16_volume_t volumes[FAT16_MAX_VOLUMES];
static size_t mounted_volumes;

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int read_sector(const fat16_volume_t *volume, uint32_t lba,
                       uint8_t buffer[FAT16_SECTOR_SIZE]) {
    if (!volume || !volume->device || lba >= volume->total_sectors)
        return FAT16_ERR_CORRUPT;
    return block_read(volume->device, lba, 1, buffer) == BLOCK_OK
        ? FAT16_OK : FAT16_ERR_IO;
}

static int valid_cluster(const fat16_volume_t *volume, uint16_t cluster) {
    return cluster >= 2 && (uint32_t)cluster < volume->cluster_count + 2;
}

static int next_cluster(const fat16_volume_t *volume, uint16_t cluster,
                        uint16_t *next_out) {
    if (!valid_cluster(volume, cluster) || !next_out) return FAT16_ERR_CORRUPT;
    uint32_t fat_offset = (uint32_t)cluster * 2U;
    uint32_t fat_sector = volume->first_fat_sector + fat_offset / FAT16_SECTOR_SIZE;
    if (fat_offset / FAT16_SECTOR_SIZE >= volume->sectors_per_fat)
        return FAT16_ERR_CORRUPT;
    uint8_t sector[FAT16_SECTOR_SIZE];
    int result = read_sector(volume, fat_sector, sector);
    if (result != FAT16_OK) return result;
    uint16_t next = read_le16(sector + (fat_offset % FAT16_SECTOR_SIZE));
    if (next >= FAT16_CLUSTER_EOC) {
        *next_out = 0;
        return FAT16_OK;
    }
    if (next == 0 || next == 1 || next == FAT16_CLUSTER_BAD ||
        (next >= FAT16_CLUSTER_RESERVED && next < FAT16_CLUSTER_EOC) ||
        !valid_cluster(volume, next)) return FAT16_ERR_CORRUPT;
    *next_out = next;
    return FAT16_OK;
}

static int short_name_component(const char *component, size_t length,
                                 char output[11]) {
    if (!component || !output || length == 0 || length > 12) return -1;
    for (unsigned i = 0; i < 11; ++i) output[i] = ' ';
    size_t base_length = 0, extension_length = 0;
    int extension = 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)component[i];
        if (c == '.') {
            if (extension || base_length == 0 || base_length > 8) return -1;
            extension = 1;
            continue;
        }
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '$' || c == '~'))
            return -1;
        if (!extension) {
            if (base_length >= 8) return -1;
            output[base_length++] = (char)c;
        } else {
            if (extension_length >= 3) return -1;
            output[8 + extension_length++] = (char)c;
        }
    }
    return base_length > 0 ? 0 : -1;
}

static int next_component(const char *path, size_t *position,
                          char output[11], int *has_more) {
    size_t p = *position;
    while (path[p] == '/') ++p;
    if (!path[p]) {
        *position = p;
        *has_more = 0;
        return 0;
    }
    size_t start = p;
    while (path[p] && path[p] != '/') ++p;
    size_t length = p - start;
    size_t after = p;
    while (path[after] == '/') ++after;
    *has_more = path[after] != 0;
    *position = p;
    if (length == 1 && path[start] == '.') return 2;
    if (length == 2 && path[start] == '.' && path[start + 1] == '.') return -1;
    return short_name_component(path + start, length, output) == 0 ? 1 : -1;
}

static int entry_usable(const uint8_t *raw) {
    if (raw[0] == 0 || raw[0] == 0xE5) return 0;
    if (raw[11] == FAT16_ATTR_LONG_NAME || (raw[11] & FAT16_ATTR_VOLUME_ID))
        return 0;
    if (raw[0] == '.') return 0;
    return 1;
}

static void copy_dirent(const uint8_t *raw, fat16_dirent_t *entry) {
    for (unsigned i = 0; i < 11; ++i) entry->short_name[i] = (char)raw[i];
    entry->attributes = raw[11];
    entry->first_cluster = read_le16(raw + 26);
    entry->size = read_le32(raw + 28);
}

static int find_in_directory(const fat16_volume_t *volume, uint16_t directory_cluster,
                             const char short_name[11], fat16_dirent_t *found) {
    uint8_t sector[FAT16_SECTOR_SIZE];
    if (directory_cluster == 0) {
        for (uint32_t s = 0; s < volume->root_dir_sectors; ++s) {
            int result = read_sector(volume, volume->first_root_sector + s, sector);
            if (result != FAT16_OK) return result;
            for (unsigned i = 0; i < 16; ++i) {
                const uint8_t *raw = sector + i * 32;
                if (raw[0] == 0) return FAT16_ERR_NOT_FOUND;
                if (!entry_usable(raw)) continue;
                int match = 1;
                for (unsigned j = 0; j < 11; ++j)
                    if (raw[j] != (uint8_t)short_name[j]) { match = 0; break; }
                if (match) { copy_dirent(raw, found); return FAT16_OK; }
            }
        }
        return FAT16_ERR_NOT_FOUND;
    }

    uint16_t cluster = directory_cluster;
    for (uint32_t walked = 0; walked < volume->cluster_count; ++walked) {
        if (!valid_cluster(volume, cluster)) return FAT16_ERR_CORRUPT;
        uint32_t first_sector = volume->first_data_sector +
            ((uint32_t)cluster - 2U) * volume->sectors_per_cluster;
        for (uint32_t s = 0; s < volume->sectors_per_cluster; ++s) {
            int result = read_sector(volume, first_sector + s, sector);
            if (result != FAT16_OK) return result;
            for (unsigned i = 0; i < 16; ++i) {
                const uint8_t *raw = sector + i * 32;
                if (raw[0] == 0) return FAT16_ERR_NOT_FOUND;
                if (!entry_usable(raw)) continue;
                int match = 1;
                for (unsigned j = 0; j < 11; ++j)
                    if (raw[j] != (uint8_t)short_name[j]) { match = 0; break; }
                if (match) { copy_dirent(raw, found); return FAT16_OK; }
            }
        }
        uint16_t next = 0;
        int result = next_cluster(volume, cluster, &next);
        if (result != FAT16_OK) return result;
        if (next == 0) return FAT16_ERR_NOT_FOUND;
        cluster = next;
    }
    return FAT16_ERR_CORRUPT;
}

static int resolve_path(const fat16_volume_t *volume, const char *path,
                        fat16_dirent_t *result, int *is_root) {
    if (!volume || !path || !result || !is_root) return FAT16_ERR_INVALID;
    size_t length = 0;
    while (path[length]) {
        if (length >= FAT16_PATH_MAX) return FAT16_ERR_INVALID;
        ++length;
    }
    size_t position = 0;
    uint16_t directory_cluster = 0;
    int found_any = 0;
    for (;;) {
        char name[11];
        int has_more = 0;
        int state = next_component(path, &position, name, &has_more);
        if (state == 0) {
            *is_root = !found_any;
            if (!found_any) {
                result->attributes = FAT16_ATTR_DIRECTORY;
                result->first_cluster = 0;
                result->size = 0;
            }
            return FAT16_OK;
        }
        if (state == 2) continue;
        if (state < 0) return FAT16_ERR_INVALID;
        fat16_dirent_t entry;
        int rc = find_in_directory(volume, directory_cluster, name, &entry);
        if (rc != FAT16_OK) return rc;
        found_any = 1;
        if (has_more) {
            if (!(entry.attributes & FAT16_ATTR_DIRECTORY) ||
                !valid_cluster(volume, entry.first_cluster))
                return FAT16_ERR_NOT_DIRECTORY;
            directory_cluster = entry.first_cluster;
            continue;
        }
        *result = entry;
        *is_root = 0;
        return FAT16_OK;
    }
}

static void display_short_name(const char raw[11], char output[FAT16_NAME_MAX + 1]) {
    size_t out = 0;
    for (unsigned i = 0; i < 8 && raw[i] != ' '; ++i) output[out++] = raw[i];
    size_t extension = 0;
    while (extension < 3 && raw[8 + extension] != ' ') ++extension;
    if (extension) {
        output[out++] = '.';
        for (size_t i = 0; i < extension; ++i) output[out++] = raw[8 + i];
    }
    output[out] = 0;
}

int fat16_mount_device(const block_device_t *device) {
    if (!device || device->sector_size != FAT16_SECTOR_SIZE ||
        !(device->flags & BLOCK_READABLE)) return FAT16_ERR_INVALID;
    for (size_t i = 0; i < mounted_volumes; ++i)
        if (volumes[i].device == device) return FAT16_OK;
    if (mounted_volumes >= FAT16_MAX_VOLUMES) return FAT16_ERR_FULL;

    serial_write("[ FAT16 ] Reading BPB from ");
    serial_write(device->name);
    serial_write("\n");
    uint8_t boot[FAT16_SECTOR_SIZE];
    if (block_read(device, 0, 1, boot) != BLOCK_OK) return FAT16_ERR_IO;
    serial_write("[ FAT16 ] BPB sector read\n");
    if (boot[510] != 0x55 || boot[511] != 0xAA) return FAT16_ERR_INVALID;

    uint16_t bytes_per_sector = read_le16(boot + 11);
    uint8_t sectors_per_cluster = boot[13];
    uint16_t reserved = read_le16(boot + 14);
    uint8_t fats = boot[16];
    uint16_t root_entries = read_le16(boot + 17);
    uint32_t total_sectors = read_le16(boot + 19);
    if (!total_sectors) total_sectors = read_le32(boot + 32);
    uint16_t sectors_per_fat = read_le16(boot + 22);

    if (bytes_per_sector != FAT16_SECTOR_SIZE || !sectors_per_cluster ||
        sectors_per_cluster > 128 ||
        (sectors_per_cluster & (sectors_per_cluster - 1)) != 0 ||
        !reserved || !fats || fats > 2 || !root_entries ||
        !total_sectors || total_sectors > device->sector_count ||
        !sectors_per_fat) return FAT16_ERR_INVALID;

    uint32_t root_dir_sectors =
        ((uint32_t)root_entries * 32U + FAT16_SECTOR_SIZE - 1U) /
        FAT16_SECTOR_SIZE;
    uint32_t first_root = (uint32_t)reserved + (uint32_t)fats * sectors_per_fat;
    uint32_t first_data = first_root + root_dir_sectors;
    if (first_data >= total_sectors) return FAT16_ERR_INVALID;
    uint32_t cluster_count = (total_sectors - first_data) / sectors_per_cluster;
    serial_write("[ FAT16 ] BPB geometry parsed\n");
    if (cluster_count < 4085 || cluster_count > 65524)
        return FAT16_ERR_INVALID;
    uint32_t fat_entries = (uint32_t)sectors_per_fat * FAT16_SECTOR_SIZE / 2U;
    if (fat_entries < cluster_count + 2U) return FAT16_ERR_INVALID;

    fat16_volume_t *volume = &volumes[mounted_volumes];
    volume->device = device;
    volume->total_sectors = total_sectors;
    volume->root_dir_sectors = root_dir_sectors;
    volume->first_fat_sector = reserved;
    volume->first_root_sector = first_root;
    volume->first_data_sector = first_data;
    volume->cluster_count = cluster_count;
    volume->sectors_per_fat = sectors_per_fat;
    volume->root_entry_count = root_entries;
    volume->reserved_sectors = reserved;
    volume->fat_count = fats;
    volume->sectors_per_cluster = sectors_per_cluster;
    ++mounted_volumes;
    return FAT16_OK;
}

void fat16_init(void) {
    mounted_volumes = 0;
    for (size_t i = 0; i < partition_count(); ++i) {
        const partition_info_t *partition = partition_at(i);
        if (!partition || (partition->type != 0x04 &&
            partition->type != 0x06 && partition->type != 0x0E)) continue;
        const block_device_t *device = block_find(partition->name);
        if (device && fat16_mount_device(device) == FAT16_OK) {
            serial_write("[ OK ] FAT16 volume mounted read-only on ");
            serial_write(device->name);
            serial_write("\n");
        }
    }
    if (mounted_volumes == 0)
        serial_write("[ INFO ] No valid FAT16 volumes found\n");
}

size_t fat16_volume_count(void) { return mounted_volumes; }

const fat16_volume_t *fat16_volume_at(size_t index) {
    return index < mounted_volumes ? &volumes[index] : 0;
}

const char *fat16_volume_device_name(const fat16_volume_t *volume) {
    return volume && volume->device ? volume->device->name : 0;
}

uint32_t fat16_volume_total_sectors(const fat16_volume_t *volume) {
    return volume ? volume->total_sectors : 0;
}

uint32_t fat16_volume_cluster_count(const fat16_volume_t *volume) {
    return volume ? volume->cluster_count : 0;
}

int fat16_list(const fat16_volume_t *volume, const char *path,
               fat16_entry_t *entries, size_t capacity, size_t *count_out) {
    if (!volume || !path || (!entries && capacity)) return FAT16_ERR_INVALID;
    fat16_dirent_t target;
    int is_root = 0;
    int rc = resolve_path(volume, path, &target, &is_root);
    if (rc != FAT16_OK) return rc;
    if (!is_root && !(target.attributes & FAT16_ATTR_DIRECTORY))
        return FAT16_ERR_NOT_DIRECTORY;

    size_t count = 0;
    uint8_t sector[FAT16_SECTOR_SIZE];
    uint16_t cluster = is_root ? 0 : target.first_cluster;
    if (!is_root && !valid_cluster(volume, cluster)) return FAT16_ERR_CORRUPT;

    for (uint32_t walked = 0; walked <= volume->cluster_count; ++walked) {
        uint32_t sector_count = is_root ? volume->root_dir_sectors :
                                volume->sectors_per_cluster;
        uint32_t first_sector = is_root ? volume->first_root_sector :
            volume->first_data_sector + ((uint32_t)cluster - 2U) *
            volume->sectors_per_cluster;
        for (uint32_t s = 0; s < sector_count; ++s) {
            rc = read_sector(volume, first_sector + s, sector);
            if (rc != FAT16_OK) return rc;
            for (unsigned i = 0; i < 16; ++i) {
                const uint8_t *raw = sector + i * 32;
                if (raw[0] == 0) {
                    if (count_out) *count_out = count;
                    return count > capacity ? FAT16_ERR_BUFFER : FAT16_OK;
                }
                if (!entry_usable(raw)) continue;
                if (count < capacity && entries) {
                    char raw_name[11];
                    for (unsigned j = 0; j < 11; ++j) raw_name[j] = (char)raw[j];
                    display_short_name(raw_name, entries[count].name);
                    entries[count].is_directory =
                        (raw[11] & FAT16_ATTR_DIRECTORY) != 0;
                    entries[count].size = read_le32(raw + 28);
                }
                ++count;
            }
        }
        if (is_root) break;
        uint16_t next = 0;
        rc = next_cluster(volume, cluster, &next);
        if (rc != FAT16_OK) return rc;
        if (next == 0) break;
        cluster = next;
    }
    if (count_out) *count_out = count;
    return count > capacity ? FAT16_ERR_BUFFER : FAT16_OK;
}

int fat16_read(const fat16_volume_t *volume, const char *path,
               void *buffer, size_t capacity, size_t *size_out) {
    if (!volume || !path || (!buffer && capacity)) return FAT16_ERR_INVALID;
    fat16_dirent_t entry;
    int is_root = 0;
    int rc = resolve_path(volume, path, &entry, &is_root);
    if (rc != FAT16_OK) return rc;
    if (is_root || (entry.attributes & FAT16_ATTR_DIRECTORY))
        return FAT16_ERR_IS_DIRECTORY;
    if (entry.size > capacity) return FAT16_ERR_BUFFER;
    if (size_out) *size_out = entry.size;
    if (entry.size == 0) return FAT16_OK;
    if (!valid_cluster(volume, entry.first_cluster)) return FAT16_ERR_CORRUPT;

    uint8_t sector[FAT16_SECTOR_SIZE];
    uint8_t *destination = (uint8_t *)buffer;
    uint32_t remaining = entry.size;
    uint16_t cluster = entry.first_cluster;
    for (uint32_t walked = 0; walked < volume->cluster_count && remaining; ++walked) {
        if (!valid_cluster(volume, cluster)) return FAT16_ERR_CORRUPT;
        uint32_t first_sector = volume->first_data_sector +
            ((uint32_t)cluster - 2U) * volume->sectors_per_cluster;
        for (uint32_t s = 0; s < volume->sectors_per_cluster && remaining; ++s) {
            rc = read_sector(volume, first_sector + s, sector);
            if (rc != FAT16_OK) return rc;
            uint32_t amount = remaining < FAT16_SECTOR_SIZE ?
                              remaining : FAT16_SECTOR_SIZE;
            for (uint32_t i = 0; i < amount; ++i)
                destination[entry.size - remaining + i] = sector[i];
            remaining -= amount;
        }
        if (!remaining) return FAT16_OK;
        uint16_t next = 0;
        rc = next_cluster(volume, cluster, &next);
        if (rc != FAT16_OK || next == 0) return FAT16_ERR_CORRUPT;
        cluster = next;
    }
    return remaining == 0 ? FAT16_OK : FAT16_ERR_CORRUPT;
}
