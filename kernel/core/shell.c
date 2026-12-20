#include <stddef.h>
#include <stdint.h>
#include "serial.h"
#include "scheduler.h"
#include "target.h"
#include "pmm.h"
#include "heap.h"
#include "vfs.h"
#include "block.h"
#include "fat16.h"

#define SHELL_LINE_MAX 128
#define SHELL_LIST_MAX 32

static int text_equal(const char *left, const char *right) {
    if (!left || !right) return 0;
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
}

static void print_prompt(void) {
    char cwd[VFS_PATH_MAX + 1];
    if (vfs_getcwd(cwd, sizeof(cwd)) != 0) serial_write("fchicken> ");
    else { serial_write("fchicken:"); serial_write(cwd); serial_write("> "); }
}

static void print_help(void) {
    serial_write("FChicken Shell 0.3.0 - command reference\n");
    serial_write("System:\n");
    serial_write("  help                 Show commands\n");
    serial_write("  clear                Clear the terminal\n");
    serial_write("  uname                Show the active target\n");
    serial_write("  version              Show FChicken version\n");
    serial_write("  mem                  Show physical memory statistics\n");
    serial_write("  tasks                Show scheduler activity\n");
    serial_write("Files:\n");
    serial_write("  pwd                  Print working directory\n");
    serial_write("  ls [PATH]             List directory contents\n");
    serial_write("  cd [PATH]             Change working directory (default /)\n");
    serial_write("  mkdir PATH            Create a directory\n");
    serial_write("  touch PATH            Create an empty file\n");
    serial_write("  write PATH TEXT       Replace file contents\n");
    serial_write("  append PATH TEXT      Append to a file\n");
    serial_write("  cat PATH              Print a file\n");
    serial_write("  stat PATH             Show file or directory metadata\n");
    serial_write("  rm PATH               Remove a file or empty directory\n");
    serial_write("  df                    Show FChicken Files capacity\n");
    serial_write("  disks                 List detected block devices and partitions\n");
    serial_write("  fatvol                Show mounted FAT16 volumes (read-only)\n");
    serial_write("  fls [PATH]            List a FAT16 directory\n");
    serial_write("  fcat PATH             Read a FAT16 text file (up to 2 KiB)\n");
    serial_write("  echo TEXT             Print TEXT\n");
}

static void print_fs_error(int result) {
    if (result == -2) serial_write("Error: capacity or size limit reached.\n");
    else serial_write("Error: path not found, invalid, or operation not permitted.\n");
}

static void command_ls(const char *path) {
    vfs_entry_t entries[SHELL_LIST_MAX];
    size_t count = 0;
    int result = vfs_list(path, entries, SHELL_LIST_MAX, &count);
    if (result != 0 && result != -2) { print_fs_error(result); return; }
    if (count == 0) { serial_write("(empty)\n"); return; }
    size_t shown = count < SHELL_LIST_MAX ? count : SHELL_LIST_MAX;
    for (size_t i = 0; i < shown; ++i) {
        serial_write(entries[i].is_directory ? "[DIR]  " : "[FILE] ");
        serial_write(entries[i].name);
        if (!entries[i].is_directory) {
            serial_write("  ");
            serial_write_hex(entries[i].size);
        }
        serial_write("\n");
    }
    if (count > shown) serial_write("... listing truncated; directory has more entries.\n");
}

static void command_cat(const char *path) {
    char buffer[VFS_FILE_MAX + 1];
    size_t size = 0;
    int result = vfs_read(path, buffer, sizeof(buffer), &size);
    if (result != 0) { print_fs_error(result); return; }
    serial_write(buffer);
    if (size == 0 || buffer[size - 1] != '\n') serial_write("\n");
}

static void command_stat(const char *path) {
    vfs_stat_t info;
    if (vfs_stat(path, &info) != 0) { print_fs_error(-1); return; }
    serial_write(info.is_directory ? "Type: directory\n" : "Type: regular file\n");
    serial_write("Size: "); serial_write_hex(info.size); serial_write(" bytes\n");
    if (info.is_directory) {
        serial_write("Entries: "); serial_write_hex(info.children); serial_write("\n");
    }
}

static void command_write(const char *arguments, int append) {
    char path[VFS_PATH_MAX + 1];
    size_t path_length = 0;
    while (arguments[path_length] && arguments[path_length] != ' ' &&
           arguments[path_length] != '\t') {
        if (path_length >= VFS_PATH_MAX) { serial_write("Error: path too long.\n"); return; }
        path[path_length] = arguments[path_length];
        ++path_length;
    }
    if (path_length == 0) { serial_write("Usage: write PATH TEXT\n"); return; }
    path[path_length] = 0;
    const char *payload = arguments + path_length;
    while (*payload == ' ' || *payload == '\t') ++payload;
    if (!append) {
        vfs_stat_t info;
        if (vfs_stat(path, &info) != 0) {
            int create_result = vfs_touch(path);
            if (create_result != 0) { print_fs_error(create_result); return; }
        } else if (info.is_directory) {
            serial_write("Error: destination is a directory.\n"); return;
        }
    }
    int result = vfs_write(path, payload, append);
    if (result != 0) print_fs_error(result);
    else serial_write(append ? "Appended.\n" : "Written.\n");
}


static void print_fat_error(int result) {
    if (result == FAT16_ERR_NOT_FOUND) serial_write("FAT16: path not found.\n");
    else if (result == FAT16_ERR_NOT_DIRECTORY) serial_write("FAT16: path is not a directory.\n");
    else if (result == FAT16_ERR_IS_DIRECTORY) serial_write("FAT16: path is a directory.\n");
    else if (result == FAT16_ERR_BUFFER) serial_write("FAT16: result exceeds the command buffer.\n");
    else if (result == FAT16_ERR_CORRUPT) serial_write("FAT16: invalid or damaged cluster chain.\n");
    else serial_write("FAT16: read failed or invalid path.\n");
}

static void command_fatvol(void) {
    size_t count = fat16_volume_count();
    if (!count) { serial_write("No FAT16 volumes mounted.\\n"); return; }
    for (size_t i = 0; i < count; ++i) {
        const fat16_volume_t *volume = fat16_volume_at(i);
        serial_write(fat16_volume_device_name(volume));
        serial_write(" [read-only], sectors: ");
        serial_write_hex(fat16_volume_total_sectors(volume));
        serial_write(", clusters: ");
        serial_write_hex(fat16_volume_cluster_count(volume));
        serial_write("\\n");
    }
}

static void command_fls(const char *path) {
    const fat16_volume_t *volume = fat16_volume_at(0);
    if (!volume) { serial_write("No FAT16 volume mounted.\\n"); return; }
    fat16_entry_t entries[32];
    size_t count = 0;
    int result = fat16_list(volume, path && *path ? path : "/", entries, 32, &count);
    if (result != FAT16_OK && result != FAT16_ERR_BUFFER) {
        print_fat_error(result);
        return;
    }
    size_t shown = count < 32 ? count : 32;
    for (size_t i = 0; i < shown; ++i) {
        serial_write(entries[i].is_directory ? "[DIR]  " : "[FILE] ");
        serial_write(entries[i].name);
        if (!entries[i].is_directory) {
            serial_write("  ");
            serial_write_hex(entries[i].size);
        }
        serial_write("\\n");
    }
    if (count == 0) serial_write("(empty)\\n");
    if (count > shown) serial_write("FAT16 listing truncated.\\n");
}

static void command_fcat(const char *path) {
    const fat16_volume_t *volume = fat16_volume_at(0);
    if (!volume) { serial_write("No FAT16 volume mounted.\\n"); return; }
    if (!path || !*path) { serial_write("Usage: fcat PATH\\n"); return; }
    char buffer[2048];
    size_t size = 0;
    int result = fat16_read(volume, path, buffer, sizeof(buffer), &size);
    if (result != FAT16_OK) { print_fat_error(result); return; }
    for (size_t i = 0; i < size; ++i) {
        if (buffer[i] == '\\n') serial_write_char('\\r');
        serial_write_char(buffer[i]);
    }
    if (!size || buffer[size - 1] != '\\n') serial_write("\\n");
}

static void execute_command(char *line) {
    while (*line == ' ' || *line == '\t') ++line;
    if (*line == '\0') return;
    char *argument = line;
    while (*argument && *argument != ' ' && *argument != '\t') ++argument;
    if (*argument) {
        *argument++ = '\0';
        while (*argument == ' ' || *argument == '\t') ++argument;
    }
    if (text_equal(line, "help")) print_help();
    else if (text_equal(line, "clear")) serial_write("\033[2J\033[H");
    else if (text_equal(line, "uname")) {
        const fchicken_target_info_t *target = fchicken_target_info();
        serial_write("FChicken "); serial_write(target->name); serial_write(" (");
        serial_write(target->family); serial_write(")\n");
    } else if (text_equal(line, "version")) {
        serial_write("FChicken 0.3.0 - Fried Chicken\n");
    } else if (text_equal(line, "mem")) {
        serial_write("Usable physical memory: "); serial_write_hex(pmm_total_usable_bytes());
        serial_write(" bytes\nFree physical pages: "); serial_write_hex(pmm_free_pages());
        serial_write("\nKernel heap consumed: "); serial_write_hex(heap_used());
        serial_write(" bytes\n");
    } else if (text_equal(line, "tasks")) {
        serial_write("Cooperative scheduler switches: "); serial_write_hex(scheduler_switches());
        serial_write("\n");
    } else if (text_equal(line, "pwd")) {
        char cwd[VFS_PATH_MAX + 1];
        if (vfs_getcwd(cwd, sizeof(cwd)) == 0) { serial_write(cwd); serial_write("\n"); }
        else serial_write("Error: cannot read working directory.\n");
    } else if (text_equal(line, "ls")) command_ls(argument);
    else if (text_equal(line, "cd")) {
        if (*argument == 0) argument = "/";
        int result = vfs_chdir(argument);
        if (result != 0) print_fs_error(result);
    } else if (text_equal(line, "mkdir")) {
        int result = vfs_mkdir(argument);
        if (result != 0) print_fs_error(result);
    } else if (text_equal(line, "touch")) {
        int result = vfs_touch(argument);
        if (result != 0) print_fs_error(result);
    } else if (text_equal(line, "cat")) command_cat(argument);
    else if (text_equal(line, "write")) command_write(argument, 0);
    else if (text_equal(line, "append")) command_write(argument, 1);
    else if (text_equal(line, "stat")) command_stat(argument);
    else if (text_equal(line, "rm")) {
        int result = vfs_remove(argument);
        if (result != 0) print_fs_error(result);
    } else if (text_equal(line, "df")) {
        serial_write("FChicken Files (volatile RAM filesystem)\n");
        serial_write("Nodes used: "); serial_write_hex(vfs_node_count());
        serial_write("\nFile data used: "); serial_write_hex(vfs_used_bytes());
        serial_write(" / "); serial_write_hex(vfs_capacity_bytes());
        serial_write(" bytes\n");
    } else if (text_equal(line, "disks")) {
        size_t count = block_device_count();
        if (count == 0) serial_write("No block devices detected.\n");
        for (size_t i = 0; i < count; ++i) {
            const block_device_t *device = block_device_at(i);
            if (!device) continue;
            serial_write(device->name);
            serial_write("  ");
            serial_write_hex(device->sector_count);
            serial_write(" sectors, ");
            serial_write_hex(device->sector_size);
            serial_write(" bytes/sector");
            if (device->flags & BLOCK_WRITABLE) serial_write(" [read/write]");
            else serial_write(" [read-only]");
            serial_write("\n");
        }
    } else if (text_equal(line, "fatvol")) command_fatvol();
    else if (text_equal(line, "fls")) command_fls(argument);
    else if (text_equal(line, "fcat")) command_fcat(argument);
    else if (text_equal(line, "echo")) {
        serial_write(argument); serial_write("\n");
    } else {
        serial_write("Unknown command: "); serial_write(line);
        serial_write("\nType 'help' to see available commands.\n");
    }
}

_Noreturn void shell_task(void) {
    char line[SHELL_LINE_MAX];
    unsigned length = 0;
    serial_write("\nFChicken Shell 0.3.0\n");
    serial_write("FChicken Files RAM filesystem is mounted at /.\n");
    if (fat16_volume_count()) serial_write("FAT16 disk volumes are available read-only with fls/fcat.\n");
    serial_write("Type 'help' to see available commands.\n");
    print_prompt();
    for (;;) {
        char character;
        if (!serial_read_char_nonblocking(&character)) {
            scheduler_yield();
            continue;
        }
        if (character == '\r' || character == '\n') {
            serial_write("\n");
            line[length] = '\0';
            execute_command(line);
            length = 0;
            print_prompt();
        } else if (character == '\b' || character == 0x7f) {
            if (length > 0) { --length; serial_write("\b \b"); }
        } else if (character >= 0x20 && character <= 0x7e) {
            if (length + 1 < SHELL_LINE_MAX) {
                line[length++] = character;
                serial_write_char(character);
            }
        }
    }
}
