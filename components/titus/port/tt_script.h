// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input from a file, for a run with nobody at the keys: on a PC (host/) and
// on the badge (script.txt in the game's folder, in every build).
//
// A line is "<milliseconds since the start> <what>":
//   key <number>    down, and up 60 ms later (41 Esc, 40 Enter, 44 space,
//                   79 right, 80 left, 81 down, 82 up)
//   down <number>   a key goes down and stays down
//   up <number>
//   pad <buttons>   the gamepad's buttons (TTP_PAD_*), until the next line
//   shot            keep the picture that is on the screen
//   quit            as the power button
//   end             stop the program
// Lines that start with # are comments. The times must not go back.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "tt_platform.h"

// False when there is no such file or it has no lines.
bool tt_script_load(const char* path);
// The next event that is due. "shot" and "end" are kept for the calls below.
bool tt_script_poll(uint32_t now_ms, ttp_event_t* ev);
bool tt_script_take_shot(void);
bool tt_script_ended(void);
