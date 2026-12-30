#include "arch.h"
#include <stdint.h>
#include "serial.h"
#include "scheduler.h"
#include "target.h"
#include "pmm.h"
#include "heap.h"
#include "interrupts.h"

#define SHELL_LINE_MAX 512

static int text_equal(const char *left, const char *right) {
    while (*left && *right && *left == *right) { ++left; ++right; }
    return *left == '\0' && *right == '\0';
}


#include "ramfs.h"
#include "ata.h"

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
    serial_write("  sys-init | sys-status | hostname [NAME] | whoami\n");
    serial_write("  pkg-list | pkg-installed | pkg-install NAME | pkg-remove NAME\n");
    serial_write("  uptime     Show elapsed timer ticks\n");
    serial_write("  diskinfo   Detect legacy ATA master\n");
    serial_write("  ls [PATH] | pwd | cd PATH | mkdir PATH | rmdir PATH\n");
    serial_write("  touch NAME | cat NAME | rm NAME\n");
    serial_write("  write NAME TEXT | append NAME TEXT | df\n");
    serial_write("  savefs | loadfs   Save or restore dedicated disk snapshot\n");
    serial_write("  Unsaved RAM files are lost on reboot.\n");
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
    if (text_equal(line, "diskinfo")) {
        uint16_t data[256];
        if (ata_identify(data)) serial_write("No legacy ATA master detected\n");
        else {
            serial_write("ATA model: ");
            for (unsigned i=27;i<47;i++) {
                serial_write_char((char)(data[i]>>8));
                serial_write_char((char)data[i]);
            }
            serial_write("\nLBA28 sectors: ");
            serial_write_hex((uint32_t)data[60] | ((uint32_t)data[61]<<16));
            serial_write("\n");
        }
        return;
    }
    if (text_equal(line, "uptime")) {
        serial_write("Timer ticks (100 Hz): "); serial_write_hex(timer_ticks()); serial_write("\n"); return;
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
