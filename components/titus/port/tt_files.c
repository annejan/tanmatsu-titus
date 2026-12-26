// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The engine's files, its messages and its end (tt_prefix.h). A name without
// a folder is a file of the game.

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "tt_files.h"
#include "tt_platform.h"

static char error_line[200];

FILE* tt_fopen(const char* path, const char* mode) {
    if (strchr(path, '/') != NULL) {
        return fopen(path, mode);
    }
    char full[300];
    snprintf(full, sizeof(full), "%s/%s", ttp_data_dir(), path);
    FILE* f = fopen(full, mode);
    if (f == NULL && strcasecmp(path, "MOKTAR.EXE") == 0) {
        // GOG's spelling, for a PC: the card's file system does not care.
        snprintf(full, sizeof(full), "%s/Moktar.exe", ttp_data_dir());
        f = fopen(full, mode);
    }
    return f;
}

// Whole lines for the log: the engine writes some in parts.
static void put(bool error, const char* format, va_list args) {
    static char   line[2][200];
    static size_t used[2];
    char          text[300];
    vsnprintf(text, sizeof(text), format, args);
    for (const char* p = text; *p != '\0'; p++) {
        char*   l = line[error];
        size_t* n = &used[error];
        if (*p != '\n' && *n < sizeof(line[0]) - 1) {
            l[(*n)++] = *p;
        }
        if (*p == '\n' || *n == sizeof(line[0]) - 1) {
            l[*n] = '\0';
            if (*n > 0) {
                ttp_log(error, l);
                if (error) {
                    snprintf(error_line, sizeof(error_line), "%s", l);
                }
            }
            *n = 0;
        }
    }
}

int tt_printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    put(false, format, args);
    va_end(args);
    return 0;
}

int tt_fprintf(FILE* f, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int res = 0;
    if (f == stdout || f == stderr) {
        put(f == stderr, format, args);
    } else {
        res = vfprintf(f, format, args);
    }
    va_end(args);
    return res;
}

void tt_exit(int status) {
    ttp_exit(status, error_line);
}
