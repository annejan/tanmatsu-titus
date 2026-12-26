// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the port keeps on the card, in settings.txt in the save folder: a
// name and a number on each line.

#pragma once

#include <stdbool.h>

typedef struct {
    int volume;   // 0 to 100
    int picture;  // 0: 4:3, 1: square pixels, 2: exactly two times as large
    int level;    // the highest level reached, from 0
} tt_settings_t;

extern tt_settings_t tt_settings;

void tt_settings_load(void);
// Writes them when one has changed since the last time. A badge that loses
// its power in the middle keeps the old file.
bool tt_settings_save(void);
