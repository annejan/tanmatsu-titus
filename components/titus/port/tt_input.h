// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "tt_platform.h"

void tt_input_start(void);
void tt_input_stop(void);
bool tt_input_poll(ttp_event_t* ev);

// The power button (tt_tanmatsu.c).
void tt_tanmatsu_leave(void);
