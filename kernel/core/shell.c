#include <stdint.h>
#include "serial.h"
#include "scheduler.h"
#include "target.h"
#include "pmm.h"
#include "heap.h"

#define SHELL_LINE_MAX 128

static int text_equal(const char *left, const char *right) {
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
}


#define FILE_COUNT 32
#define FILE_NAME 32
#define FILE_DATA 512
static struct { char name[FILE_NAME]; char data[FILE_DATA]; } files[FILE_COUNT];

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
static int file_create(const char *name) {
    unsigned n = text_length(name);
    if (!n || n >= FILE_NAME) return -1;
    for (unsigned i = 0; i < n; ++i)
        if (name[i] <= ' ' || name[i] == '/') return -1;
    int existing = file_find(name);
    if (existing >= 0) return existing;
    for (int i = 0; i < FILE_COUNT; ++i) {
        if (!files[i].name[0]) {
            text_copy(files[i].name, name);
            files[i].data[0] = 0;
            return i;
        }
    }
    return -1;
}
static int file_command(const char *cmd, char *arg) {
    if (text_equal(cmd, "ls")) {
        for (int i = 0; i < FILE_COUNT; ++i)
            if (files[i].name[0]) { serial_write(files[i].name); serial_write("\n"); }
    } else if (text_equal(cmd, "touch")) {
        if (file_create(arg) < 0) serial_write("Invalid name or filesystem full\n");
    } else if (text_equal(cmd, "cat") || text_equal(cmd, "rm")) {
        int i = file_find(arg);
        if (i < 0) serial_write("File not found\n");
        else if (text_equal(cmd, "rm")) { files[i].name[0] = 0; files[i].data[0] = 0; }
        else { serial_write(files[i].data); serial_write("\n"); }
    } else if (text_equal(cmd, "write") || text_equal(cmd, "append")) {
        char *data = arg;
        while (*data && *data != ' ') ++data;
        if (!*data) { serial_write("Usage: write NAME TEXT / append NAME TEXT\n"); return 1; }
        *data++ = 0;
        int i = file_find(arg);
        unsigned offset = i >= 0 && text_equal(cmd, "append") ? text_length(files[i].data) : 0;
        if (text_length(data) >= FILE_DATA - offset) {
            serial_write("File too large\n"); return 1;
        }
        i = file_create(arg);
        if (i < 0) serial_write("Invalid name or filesystem full\n");
        else text_copy(files[i].data + offset, data);
    } else if (text_equal(cmd, "df")) {
        unsigned used = 0;
        for (int i = 0; i < FILE_COUNT; ++i) if (files[i].name[0]) ++used;
        serial_write("RAM files used (hex): "); serial_write_hex(used);
        serial_write(" / 0x20\n");
    } else return 0;
    return 1;
}

static void print_prompt(void) { serial_write("fchicken> "); }

static void print_help(void) {
    serial_write("FChicken Shell commands:\n");
    serial_write("  help       Show this command list\n");
    serial_write("  clear      Clear the terminal\n");
    serial_write("  uname      Show the active system target\n");
    serial_write("  version    Show FChicken version\n");
    serial_write("  mem        Show physical memory statistics\n");
    serial_write("  tasks      Show scheduler activity\n");
    serial_write("  echo TEXT  Print TEXT\n");
    serial_write("  ls | touch NAME | cat NAME | rm NAME\n");
    serial_write("  write NAME TEXT | append NAME TEXT | df\n");
    serial_write("  Files are stored in RAM and lost on reboot.\n");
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
    if (file_command(line, argument)) return;
    if (text_equal(line, "help")) print_help();
    else if (text_equal(line, "clear")) serial_write("\033[2J\033[H");
    else if (text_equal(line, "uname")) {
        const fchicken_target_info_t *target = fchicken_target_info();
        serial_write("FChicken "); serial_write(target->name); serial_write(" (");
        serial_write(target->family); serial_write(")\n");
    } else if (text_equal(line, "version")) {
        serial_write("FChicken 0.1.0 - Fried Chicken\n");
    } else if (text_equal(line, "mem")) {
        serial_write("Usable physical memory: "); serial_write_hex(pmm_total_usable_bytes());
        serial_write(" bytes\nFree physical pages: "); serial_write_hex(pmm_free_pages());
        serial_write("\nKernel heap consumed: "); serial_write_hex(heap_used());
        serial_write(" bytes\n");
    } else if (text_equal(line, "tasks")) {
        serial_write("Cooperative scheduler switches: "); serial_write_hex(scheduler_switches());
        serial_write("\n");
    } else if (text_equal(line, "echo")) {
        serial_write(argument); serial_write("\n");
    } else {
        serial_write("Unknown command: "); serial_write(line);
        serial_write("\nType 'help' to see available commands.\n");
    }
}

_Noreturn void shell_task(void) {
    char line[SHELL_LINE_MAX];
    unsigned length = 0;
    serial_write("\nFChicken Shell 0.1.0\n");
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
