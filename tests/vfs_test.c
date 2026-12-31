#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "vfs.h"

int main(void) {
    char buffer[VFS_FILE_MAX + 1];
    char cwd[VFS_PATH_MAX + 1];
    size_t size = 0;
    size_t count = 0;
    vfs_entry_t entries[8];
    vfs_stat_t info;

    vfs_init();
    assert(vfs_node_count() == 1);
    assert(vfs_getcwd(cwd, sizeof(cwd)) == 0 && strcmp(cwd, "/") == 0);
    assert(vfs_mkdir("/home") == 0);
    assert(vfs_mkdir("/home/projects") == 0);
    assert(vfs_touch("/home/notes.txt") == 0);
    assert(vfs_write("/home/notes.txt", "FChicken", 0) == 0);
    assert(vfs_write("/home/notes.txt", " Files", 1) == 0);
    assert(vfs_read("/home/notes.txt", buffer, sizeof(buffer), &size) == 0);
    assert(size == strlen("FChicken Files"));
    assert(strcmp(buffer, "FChicken Files") == 0);

    assert(vfs_chdir("/home/projects") == 0);
    assert(vfs_getcwd(cwd, sizeof(cwd)) == 0);
    assert(strcmp(cwd, "/home/projects") == 0);
    assert(vfs_read("../notes.txt", buffer, sizeof(buffer), &size) == 0);
    assert(strcmp(buffer, "FChicken Files") == 0);
    assert(vfs_touch("./relative.txt") == 0);
    assert(vfs_stat("../", &info) == 0 && info.is_directory);
    assert(info.children == 2);

    assert(vfs_list("..", entries, 8, &count) == 0);
    assert(count == 2);
    assert(vfs_stat("../notes.txt", &info) == 0);
    assert(!info.is_directory && info.size == strlen("FChicken Files"));

    assert(vfs_remove("/home") == -1); /* Cannot remove an ancestor of cwd. */
    assert(vfs_remove(".") == -1);     /* Cannot remove the working directory. */
    assert(vfs_chdir("/") == 0);
    assert(vfs_remove("/home/projects") == -2); /* Non-empty directory. */
    assert(vfs_remove("/home/projects/relative.txt") == 0);
    assert(vfs_remove("/home/projects") == 0);
    assert(vfs_remove("/home/notes.txt") == 0);
    assert(vfs_remove("/home") == 0);
    assert(vfs_node_count() == 1);
    assert(vfs_used_bytes() == 0);

    assert(vfs_mkdir("/limit") == 0);
    assert(vfs_touch("/limit/data") == 0);
    char too_large[VFS_FILE_MAX + 2];
    memset(too_large, 'x', sizeof(too_large) - 1);
    too_large[sizeof(too_large) - 1] = 0;
    assert(vfs_write("/limit/data", too_large, 0) == -2);
    assert(vfs_write("/limit/data", "safe", 0) == 0);
    assert(vfs_write("/limit/data", "x", 1) == 0);
    assert(vfs_read("/limit/data", buffer, sizeof(buffer), &size) == 0);
    assert(strcmp(buffer, "safex") == 0);

    puts("FChicken Files: all VFS tests passed.");
    return 0;
}
