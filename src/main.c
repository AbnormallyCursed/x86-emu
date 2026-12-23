#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#include "core.h"
#include "memory_device.h"
#include "test.h"

#if !(defined(__COVERAGE__) || defined(COVERAGE_ENABLED))
#define MAX_LINE 256
#define MAX_ARGS 10
#define ADDR64  "0x%016" PRIX64

typedef struct {
    const char *key;
    int value;
} MapEntry;

static const MapEntry lookup_table[] = {
    {"RAX", 0},
    {"RCX", 1},
    {"RDX", 2},
    {"RBX", 3},
    {"RSP", 4},
    {"RBP", 5},
    {"RSI", 6},
    {"RDI", 7},
    {"R8", 8},
    {"R9", 9},
    {"R10", 10},
    {"R11", 11},
    {"R12", 12},
    {"R13", 13},
    {"R14", 14},
    {"R15", 15},
};

int map_code_table(char *str) {
    size_t count = sizeof(lookup_table) / sizeof(lookup_table[0]);
    for (size_t i = 0; i < count; i++) {
        if (strcmp(str, lookup_table[i].key) == 0) {
            return lookup_table[i].value;
        }
    }
    return -1;
}

void to_uppercase(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}
#endif

int main(void) {
    /* emulator setup */
    struct memory_device* ram = memory_device_create(2 * 1000); // 2 KB
    struct core64 core;
    core.ram = ram;
    emulator_self_test(&core);

    #if !(defined(__COVERAGE__) || defined(COVERAGE_ENABLED))
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    /* command-line debugger & runner because I don't want to use gdb 
    and I don't like doing things manually or putting printfs everywhere 
    besides it looks kind of cool doesnt it?
    */
    while (1) {
        printf("x86-emu > ");
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        int argc = 0;
        char *token = strtok(line, " \t\r\n");
        while (token != NULL && argc < MAX_ARGS - 1) {
            args[argc++] = token;
            token = strtok(NULL, " \t\r\n");
        }
        args[argc] = NULL;

        if (argc == 0) {
            continue;
        }

        if (strcmp(args[0], "exit") == 0) {
            break;
        } else if (strcmp(args[0], "help") == 0) {
            printf("help             \tyou're reading it right now\n");
            printf("rhex             \tprints all registers and their values as 16-char hex\n");
            printf("ri <start> [end] \t(register-inspect): <start> must specify a number or 64-bit register name (e.g, RAX)\n");
            printf("                 \tif <start> is a number it, in conjunction with [end] can specify a range of registers to inspect\n");
            printf("step             \tsingle-steps the emulator once");
            printf("exit             \tclose this command line\n");
        }
        else if (strcmp(args[0], "rhex") == 0) {
            uint64_t* reg64 = core.reg64;
            printf("RIP: 0x%016" PRIX64 "\n", core.rip);
            printf("RFLAGS: " ADDR64 "\n", core.rflags);
            printf("RAX(0): "ADDR64" | RCX(1): "ADDR64" | RDX (2): "ADDR64" | RBX(3) "ADDR64
                        "\nRSP(4): "ADDR64" | RBP(5): "ADDR64" | RSI (6): "ADDR64" | RDI(7) "ADDR64
                        "\nR8 (8): "ADDR64" | R9 (9): "ADDR64" | R10(10): "ADDR64" | R11(11) "ADDR64
                        "\nR12(12: "ADDR64" | R13(13: "ADDR64" | R14(14): "ADDR64" | R15(15 "ADDR64 "\n"
                ,reg64[0], reg64[1], reg64[2], reg64[3], reg64[4], reg64[5], reg64[6], reg64[7], 
                reg64[8], reg64[9], reg64[10], reg64[11], reg64[12], reg64[13], reg64[14], reg64[15]);
        } 
        else if (strcmp(args[0], "ri") == 0) {
            if (argc < 2) {
                printf("Usage: ri <start> [end]\n");
            } else {
                char *endptr;
                int start = strtol(args[1], &endptr, 10);
                int end = 1;
                if (argc == 3) {
                    end = atoi(args[2]);
                    if (end < start || start > end) {
                        printf("invalid register range: %d - %d", start, end);
                        continue;
                    }
                    for (start = start; start <= end; start++) {
                        printf("reg[%d]=%lu\n", start, core.reg64[start]);
                    }
                } else {
                    if (endptr == args[1]) {
                        to_uppercase(args[1]);
                        int reg = map_code_table(args[1]);
                        printf("reg[%s]=%lu\n", args[1], core.reg64[reg]);
                    } else {
                        printf("reg[%d]=%lu\n", start, core.reg64[start]);
                    } 
                }
            }
        }
        else if (strcmp(args[0], "step") == 0) {
            step(&core);
        }
        else {
            printf("Unknown command: %s\n", args[0]);
        }
    }
    #endif

    memory_device_destroy(ram);
    return 0;
}