// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "tt_platform.h"

void tt_count_frame(uint32_t convert_us, uint32_t present_us);
// After the sound callback: its time, and what it made.
void tt_count_mix(uint32_t us, const int16_t* samples, int frames);
void tt_count_delay(uint32_t us);
