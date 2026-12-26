// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "tt_platform.h"

void tt_count_frame(uint32_t convert_us, uint32_t present_us);
void tt_count_mix(uint32_t us);
void tt_count_delay(uint32_t us);
