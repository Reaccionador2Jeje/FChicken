#include <stddef.h>
#include <stdint.h>
#include "vfs.h"
#include "memory.h"

#define VFS_DATA_SIZE (VFS_FILE_MAX + 1)
#define VFS_INVALID_NODE (-1)

typedef struct {
    uint8_t used;
    uint8_t directory;
    int16_t parent;
    uint16_t size;
    char name[VFS_NAME_MAX + 1];
    char data[VFS_DATA_SIZE];
} vfs_node_t;

static vfs_node_t nodes[VFS_MAX_NODES];
static int current_directory;
static uint32_t active_nodes;
static uint32_t stored_bytes;
static int initialized;

static size_t string_length(const char *text) {
    size_t length = 0;
    if (!text) return 0;
    while (text[length]) ++length;
    return length;
}

static int string_equal(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b && *a == *b) { ++a; ++b; }
    return *a == 0 && *b == 0;
}

static int find_child(int parent, const char *name) {
    for (int i = 1; i < VFS_MAX_NODES; ++i) {
        if (nodes[i].used && nodes[i].parent == parent &&
            string_equal(nodes[i].name, name)) return i;
    }
    return VFS_INVALID_NODE;
}

static int resolve_path(const char *path) {
    if (!initialized || !path) return VFS_INVALID_NODE;
    size_t length = string_length(path);
    if (length > VFS_PATH_MAX) return VFS_INVALID_NODE;
    int node = path[0] == '/' ? 0 : current_directory;
    size_t position = 0;

    while (position < length) {
        while (position < length && path[position] == '/') ++position;
        if (position >= length) break;
        char component[VFS_NAME_MAX + 1];
        size_t count = 0;
        while (position < length && path[position] != '/') {
            if (count >= VFS_NAME_MAX) return VFS_INVALID_NODE;
            component[count++] = path[position++];
        }
        component[count] = 0;
        if (string_equal(component, ".")) continue;
        if (string_equal(component, "..")) {
            if (node != 0) node = nodes[node].parent;
            continue;
        }
        if (!nodes[node].directory) return VFS_INVALID_NODE;
        node = find_child(node, component);
        if (node == VFS_INVALID_NODE) return VFS_INVALID_NODE;
    }
    return node;
}

static int resolve_parent(const char *path, char *name_out) {
    if (!path || !name_out) return VFS_INVALID_NODE;
    size_t length = string_length(path);
    if (length == 0 || length > VFS_PATH_MAX) return VFS_INVALID_NODE;
    while (length > 1 && path[length - 1] == '/') --length;
    size_t start = length;
    while (start > 0 && path[start - 1] != '/') --start;
    size_t name_length = length - start;
    if (name_length == 0 || name_length > VFS_NAME_MAX) return VFS_INVALID_NODE;
    for (size_t i = 0; i < name_length; ++i) {
        char c = path[start + i];
        if (c < 0x21 || c == '/' || c == '\\') return VFS_INVALID_NODE;
        name_out[i] = c;
    }
    name_out[name_length] = 0;

    if (start == 0) return current_directory;
    if (start == 1 && path[0] == '/') return 0;
    char parent_path[VFS_PATH_MAX + 1];
    size_t parent_length = start;
    if (parent_length > VFS_PATH_MAX) return VFS_INVALID_NODE;
    for (size_t i = 0; i < parent_length; ++i) parent_path[i] = path[i];
    parent_path[parent_length] = 0;
    while (parent_length > 1 && parent_path[parent_length - 1] == '/')
        parent_path[--parent_length] = 0;
    if (parent_length == 0) return current_directory;
    return resolve_path(parent_path);
}

static int create_node(const char *path, int directory) {
    char name[VFS_NAME_MAX + 1];
    int parent = resolve_parent(path, name);
    if (parent == VFS_INVALID_NODE || !nodes[parent].directory ||
        string_equal(name, ".") || string_equal(name, "..") ||
        find_child(parent, name) != VFS_INVALID_NODE) return -1;
    int slot = VFS_INVALID_NODE;
    for (int i = 1; i < VFS_MAX_NODES; ++i) {
        if (!nodes[i].used) { slot = i; break; }
    }
    if (slot == VFS_INVALID_NODE) return -2;
    vfs_node_t *node = &nodes[slot];
    fchicken_memset(node, 0, sizeof(*node));
    node->used = 1;
    node->directory = directory ? 1 : 0;
    node->parent = (int16_t)parent;
    size_t length = string_length(name);
    fchicken_memcpy(node->name, name, length + 1);
    ++active_nodes;
    return 0;
}

void vfs_init(void) {
    fchicken_memset(nodes, 0, sizeof(nodes));
    nodes[0].used = 1;
    nodes[0].directory = 1;
    nodes[0].parent = 0;
    nodes[0].name[0] = '/';
    nodes[0].name[1] = 0;
    current_directory = 0;
    active_nodes = 1;
    stored_bytes = 0;
    initialized = 1;
}

int vfs_mkdir(const char *path) { return create_node(path, 1); }
int vfs_touch(const char *path) { return create_node(path, 0); }

int vfs_write(const char *path, const char *data, int append) {
    if (!data) return -1;
    int index = resolve_path(path);
    if (index == VFS_INVALID_NODE || nodes[index].directory) return -1;
    size_t incoming = string_length(data);
    size_t offset = append ? nodes[index].size : 0;
    if (incoming > VFS_FILE_MAX - offset) return -2;
    if (!append) stored_bytes -= nodes[index].size;
    for (size_t i = 0; i < incoming; ++i) nodes[index].data[offset + i] = data[i];
    nodes[index].size = (uint16_t)(offset + incoming);
    nodes[index].data[nodes[index].size] = 0;
    stored_bytes += (uint32_t)incoming;
    return 0;
}

int vfs_read(const char *path, char *buffer, size_t capacity, size_t *size_out) {
    if (!buffer || capacity == 0) return -1;
    int index = resolve_path(path);
    if (index == VFS_INVALID_NODE || nodes[index].directory) return -1;
    if ((size_t)nodes[index].size + 1 > capacity) return -2;
    fchicken_memcpy(buffer, nodes[index].data, (size_t)nodes[index].size + 1);
    if (size_out) *size_out = nodes[index].size;
    return 0;
}

int vfs_list(const char *path, vfs_entry_t *entries, size_t capacity, size_t *count_out) {
    int directory = resolve_path(path && path[0] ? path : ".");
    if (directory == VFS_INVALID_NODE || !nodes[directory].directory) return -1;
    size_t count = 0;
    for (int i = 1; i < VFS_MAX_NODES; ++i) {
        if (!nodes[i].used || nodes[i].parent != directory) continue;
        if (count < capacity && entries) {
            size_t length = string_length(nodes[i].name);
            fchicken_memcpy(entries[count].name, nodes[i].name, length + 1);
            entries[count].size = nodes[i].size;
            entries[count].is_directory = nodes[i].directory;
        }
        ++count;
    }
    if (count_out) *count_out = count;
    return count > capacity ? -2 : 0;
}

int vfs_chdir(const char *path) {
    int index = resolve_path(path);
    if (index == VFS_INVALID_NODE || !nodes[index].directory) return -1;
    current_directory = index;
    return 0;
}

int vfs_getcwd(char *buffer, size_t capacity) {
    if (!buffer || capacity == 0 || !initialized) return -1;
    if (current_directory == 0) {
        if (capacity < 2) return -2;
        buffer[0] = '/'; buffer[1] = 0;
        return 0;
    }
    int chain[VFS_MAX_NODES];
    size_t depth = 0;
    int node = current_directory;
    while (node != 0 && depth < VFS_MAX_NODES) {
        chain[depth++] = node;
        node = nodes[node].parent;
    }
    size_t needed = 1;
    for (size_t i = 0; i < depth; ++i) needed += string_length(nodes[chain[i]].name) + 1;
    if (needed > capacity) return -2;
    size_t out = 0;
    buffer[out++] = '/';
    while (depth > 0) {
        const char *name = nodes[chain[--depth]].name;
        size_t length = string_length(name);
        fchicken_memcpy(buffer + out, name, length);
        out += length;
        if (depth > 0) buffer[out++] = '/';
    }
    buffer[out] = 0;
    return 0;
}

int vfs_stat(const char *path, vfs_stat_t *result) {
    if (!result) return -1;
    int index = resolve_path(path);
    if (index == VFS_INVALID_NODE) return -1;
    result->size = nodes[index].size;
    result->is_directory = nodes[index].directory;
    result->children = 0;
    if (nodes[index].directory) {
        for (int i = 1; i < VFS_MAX_NODES; ++i)
            if (nodes[i].used && nodes[i].parent == index) ++result->children;
    }
    return 0;
}

int vfs_remove(const char *path) {
    int index = resolve_path(path);
    if (index <= 0) return -1;
    for (int ancestor = current_directory; ancestor != 0; ancestor = nodes[ancestor].parent)
        if (ancestor == index) return -1;
    if (index == current_directory) return -1;
    if (nodes[index].directory) {
        for (int i = 1; i < VFS_MAX_NODES; ++i)
            if (nodes[i].used && nodes[i].parent == index) return -2;
    }
    stored_bytes -= nodes[index].size;
    fchicken_memset(&nodes[index], 0, sizeof(nodes[index]));
    --active_nodes;
    return 0;
}

uint32_t vfs_node_count(void) { return active_nodes; }
uint32_t vfs_used_bytes(void) { return stored_bytes; }
uint32_t vfs_capacity_bytes(void) { return (VFS_MAX_NODES - 1) * VFS_FILE_MAX; }
