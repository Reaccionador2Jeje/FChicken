#include "serial.h"
#include "ramfs.h"
static int text_equal(const char *left, const char *right) {
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
}


#define FILE_COUNT 128
#define FILE_NAME 128
#define FILE_DATA 4096
static struct { char name[FILE_NAME]; char data[FILE_DATA]; int directory; } files[FILE_COUNT];

static unsigned text_length(const char *s) {
    unsigned n = 0; while (s[n]) ++n; return n;
}
static void text_copy(char *dst, const char *src) {
    while ((*dst++ = *src++)) {}
}
static int file_find(const char *name) {
    for (int i = 0; i < FILE_COUNT; ++i)
        if (files[i].name[0] && text_equal(files[i].name, name)) return i;
    return -1;
}
static char cwd[FILE_NAME] = "/";
static int resolve_path(const char *arg, char *out) {
    unsigned n = 0;
    if (*arg != '/') {
        text_copy(out, cwd); n = text_length(out);
        if (n > 1) out[n++] = '/';
    }
    while (*arg) {
        if (n + 1 >= FILE_NAME || *arg <= ' ') return 0;
        out[n++] = *arg++;
    }
    while (n > 1 && out[n-1] == '/') --n;
    out[n] = 0;
    for (unsigned i = 0; i < n; ++i) {
        if (out[i] == '/' && (out[i+1] == '/' ||
            (out[i+1] == '.' && (out[i+2] == '/' || !out[i+2] ||
             (out[i+2] == '.' && (out[i+3] == '/' || !out[i+3])))))) return 0;
    }
    return n > 0;
}
static int is_dir(const char *path) {
    int i = file_find(path);
    return text_equal(path, "/") || (i >= 0 && files[i].directory);
}
static int parent_exists(const char *path) {
    char parent[FILE_NAME]; text_copy(parent, path);
    unsigned n = text_length(parent);
    while (n > 1 && parent[n-1] != '/') --n;
    parent[n > 1 ? n-1 : 1] = 0;
    return is_dir(parent);
}
static int child_of(const char *path, const char *parent) {
    unsigned n = text_length(parent);
    for (unsigned i = 0; i < n; ++i) if (path[i] != parent[i]) return 0;
    return n == 1 ? path[1] != 0 : path[n] == '/';
}
static int file_create(const char *name) {
    unsigned n = text_length(name);
    if (n < 2 || n >= FILE_NAME || !parent_exists(name)) return -1;
    for (unsigned i = 0; i < n; ++i)
        if (name[i] <= ' ') return -1;
    int existing = file_find(name);
    if (existing >= 0) return existing;
    for (int i = 0; i < FILE_COUNT; ++i) {
        if (!files[i].name[0]) {
            text_copy(files[i].name, name);
            files[i].data[0] = 0;
            files[i].directory = 0;
            return i;
        }
    }
    return -1;
}
int file_command(const char *cmd, char *arg) {
    char path[FILE_NAME];
    if (text_equal(cmd, "pwd")) {
        serial_write(cwd); serial_write("\n");
    } else if (text_equal(cmd, "cd")) {
        if (text_equal(arg, "..")) {
            unsigned n = text_length(cwd);
            while (n > 1 && cwd[n-1] != '/') --n;
            cwd[n > 1 ? n-1 : 1] = 0;
        } else if (resolve_path(*arg ? arg : "/", path) && is_dir(path)) text_copy(cwd, path);
        else serial_write("Directory not found\n");
    } else if (text_equal(cmd, "ls")) {
        if (!resolve_path(*arg ? arg : cwd, path) || !is_dir(path)) {
            serial_write("Directory not found\n"); return 1;
        }
        for (int i = 0; i < FILE_COUNT; ++i) {
            if (!files[i].name[0] || !child_of(files[i].name, path)) continue;
            const char *name = files[i].name + text_length(path) + (text_equal(path, "/") ? 0 : 1);
            const char *p = name; while (*p && *p != '/') ++p;
            if (*p) continue;
            serial_write(name); if (files[i].directory) serial_write("/");
            serial_write("\n");
        }
    } else if (text_equal(cmd, "touch") || text_equal(cmd, "mkdir")) {
        int i = resolve_path(arg, path) ? file_find(path) : -1;
        int dir = text_equal(cmd, "mkdir");
        if (!resolve_path(arg, path) || (i >= 0 && files[i].directory != dir))
            serial_write("Invalid path or conflicting type\n");
        else if ((i = file_create(path)) < 0) serial_write("Cannot create entry\n");
        else files[i].directory = dir;
    } else if (text_equal(cmd, "cat") || text_equal(cmd, "rm") || text_equal(cmd, "rmdir")) {
        int i = resolve_path(arg, path) ? file_find(path) : -1;
        if (i < 0) serial_write("Entry not found\n");
        else if (text_equal(cmd, "rmdir")) {
            if (!files[i].directory || text_equal(path, cwd) || child_of(cwd, path)) {
                serial_write("Cannot remove directory\n"); return 1;
            }
            for (int j = 0; j < FILE_COUNT; ++j)
                if (files[j].name[0] && child_of(files[j].name, path)) {
                    serial_write("Directory not empty\n"); return 1;
                }
            files[i].name[0] = 0;
        } else if (files[i].directory) serial_write("Is a directory\n");
        else if (text_equal(cmd, "rm")) { files[i].name[0] = 0; files[i].data[0] = 0; }
        else { serial_write(files[i].data); serial_write("\n"); }
    } else if (text_equal(cmd, "write") || text_equal(cmd, "append")) {
        char *data = arg;
        while (*data && *data != ' ') ++data;
        if (!*data) { serial_write("Usage: write NAME TEXT / append NAME TEXT\n"); return 1; }
        *data++ = 0;
        if (!resolve_path(arg, path)) { serial_write("Invalid path\n"); return 1; }
        int i = file_find(path);
        if (i >= 0 && files[i].directory) { serial_write("Is a directory\n"); return 1; }
        unsigned offset = i >= 0 && text_equal(cmd, "append") ? text_length(files[i].data) : 0;
        if (text_length(data) >= FILE_DATA - offset) { serial_write("File too large\n"); return 1; }
        i = file_create(path);
        if (i < 0) serial_write("Cannot create file\n");
        else text_copy(files[i].data + offset, data);
    } else if (text_equal(cmd, "df")) {
        unsigned used = 0;
        for (int i = 0; i < FILE_COUNT; ++i) if (files[i].name[0]) ++used;
        serial_write("RAM files used (hex): "); serial_write_hex(used);
        serial_write(" / 0x80\n");
    } else return 0;
    return 1;
}

