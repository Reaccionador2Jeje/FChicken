#include <stdint.h>
#include "serial.h"
#include "kernel.h"
#include "scheduler.h"
#include "target.h"
#include "pmm.h"
#include "heap.h"

#define SHELL_LINE_MAX 128

static int text_equal(const char *left, const char *right) {
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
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
        serial_write("FChicken "); serial_write(FCHICKEN_VERSION); serial_write(" - Fried Chicken\n");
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
    serial_write("\nFChicken Shell "); serial_write(FCHICKEN_VERSION); serial_write("\n");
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
