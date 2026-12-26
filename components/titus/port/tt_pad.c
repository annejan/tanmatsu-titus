// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "tt_pad.h"

static const struct {
    uint32_t buttons;
    uint32_t key;
} keys[] = {
    {TTP_PAD_LEFT, 80},
    {TTP_PAD_RIGHT, 79},
    {TTP_PAD_DOWN, 81},
    {TTP_PAD_UP | TTP_PAD_B, 82},  // up is the jump
    {TTP_PAD_A | TTP_PAD_X, 44},   // space: pick up, throw; go on in a menu
    {TTP_PAD_Y, 8},                // E: show the energy
    {TTP_PAD_START, 19},           // P: pause
    {TTP_PAD_BACK, 41},            // Esc
};

void tt_pad_keys(uint32_t buttons, void (*push)(ttp_event_type_t type, uint32_t code)) {
    static uint32_t was;
    for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        const bool before = (was & keys[i].buttons) != 0, now = (buttons & keys[i].buttons) != 0;
        if (before != now) {
            push(now ? TTP_KEY_DOWN : TTP_KEY_UP, keys[i].key);
        }
    }
    was = buttons;
}
