// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// A gamepad as keys: the engine knows only a keyboard.

#pragma once

#include <stdint.h>

#include "tt_platform.h"

// The buttons by their place on an Xbox pad. The stick counts as the D-pad.
enum {
    TTP_PAD_A     = 1 << 0,
    TTP_PAD_B     = 1 << 1,
    TTP_PAD_X     = 1 << 2,
    TTP_PAD_Y     = 1 << 3,
    TTP_PAD_START = 1 << 4,
    TTP_PAD_BACK  = 1 << 5,
    TTP_PAD_UP    = 1 << 10,
    TTP_PAD_DOWN  = 1 << 11,
    TTP_PAD_LEFT  = 1 << 12,
    TTP_PAD_RIGHT = 1 << 13,
};

// Calls `push` for each key that goes down or up between the last call's
// buttons and these. Two buttons can hold one key: it goes up with the last.
void tt_pad_keys(uint32_t buttons, void (*push)(ttp_event_type_t type, uint32_t code));
