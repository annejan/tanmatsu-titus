// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "tt_settings.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "tt_platform.h"

tt_settings_t        tt_settings = {.volume = 100, .picture = 0, .level = 0};
static tt_settings_t saved       = {.volume = -1};

static const struct {
    const char* name;
    int*        value;
    int         max;
} items[] = {
    {"volume", &tt_settings.volume, 100},
    {"picture", &tt_settings.picture, 2},
    {"level", &tt_settings.level, 15},
};
#define ITEMS (sizeof(items) / sizeof(items[0]))

static void path_of(char* path, size_t size, const char* name) {
    snprintf(path, size, "%s/%s", ttp_save_dir(), name);
}

void tt_settings_load(void) {
    char path[200], line[80], name[32];
    int  value;
    path_of(path, sizeof(path), "settings.txt");
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        // The power went between the two steps of tt_settings_save().
        path_of(path, sizeof(path), "settings.new");
        f = fopen(path, "r");
    }
    if (f == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (sscanf(line, "%31s %d", name, &value) != 2) {
            continue;
        }
        for (size_t i = 0; i < ITEMS; i++) {
            if (strcmp(name, items[i].name) == 0 && value >= 0 && value <= items[i].max) {
                *items[i].value = value;
            }
        }
    }
    fclose(f);
    saved = tt_settings;
}

bool tt_settings_save(void) {
    if (memcmp(&saved, &tt_settings, sizeof(saved)) == 0) {
        return true;
    }
    char path[200], temp[200];
    path_of(path, sizeof(path), "settings.txt");
    path_of(temp, sizeof(temp), "settings.new");
    FILE* f = fopen(temp, "w");
    if (f == NULL) {
        ttp_log(true, "The settings could not be saved");
        return false;
    }
    const tt_settings_t now = tt_settings;
    for (size_t i = 0; i < ITEMS; i++) {
        fprintf(f, "%s %d\n", items[i].name, *items[i].value);
    }
    bool ok = fflush(f) == 0 && ferror(f) == 0;
    fsync(fileno(f));
    ok = fclose(f) == 0 && ok;
    if (ok) {
        // FAT does not rename over a file that is there.
        unlink(path);
        ok = rename(temp, path) == 0;
    } else {
        unlink(temp);
    }
    if (ok) {
        saved = now;
    } else {
        ttp_log(true, "The settings could not be saved: is the card full?");
    }
    return ok;
}
