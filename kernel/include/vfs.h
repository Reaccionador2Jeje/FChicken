#ifndef FCHICKEN_VFS_H
#define FCHICKEN_VFS_H

#include <stddef.h>
#include <stdint.h>

#define VFS_NAME_MAX 31
#define VFS_PATH_MAX 255
#define VFS_FILE_MAX 511
#define VFS_MAX_NODES 96

typedef struct {
    char name[VFS_NAME_MAX + 1];
    uint32_t size;
    uint8_t is_directory;
} vfs_entry_t;

typedef struct {
    uint32_t size;
    uint8_t is_directory;
    uint32_t children;
} vfs_stat_t;

void vfs_init(void);
int vfs_mkdir(const char *path);
int vfs_touch(const char *path);
int vfs_write(const char *path, const char *data, int append);
int vfs_read(const char *path, char *buffer, size_t capacity, size_t *size_out);
int vfs_list(const char *path, vfs_entry_t *entries, size_t capacity, size_t *count_out);
int vfs_chdir(const char *path);
int vfs_getcwd(char *buffer, size_t capacity);
int vfs_stat(const char *path, vfs_stat_t *result);
int vfs_remove(const char *path);
uint32_t vfs_node_count(void);
uint32_t vfs_used_bytes(void);
uint32_t vfs_capacity_bytes(void);

#endif
