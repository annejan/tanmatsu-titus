// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include <stdbool.h>
#include <stdint.h>

// The music's data, for free(), and what its pointers count from. Returns
// its length, or -1: then the game plays without sound.
int  tt_music_load(uint8_t** music, uint16_t* segment);
// The table of the 14 sound effects, or NULL.
const uint8_t* tt_music_effects(void);
