// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Between the port and the changed lines of the engine (sources.cmake).

#pragma once

#include <stdbool.h>

// Runs OpenTitus until its end, then ttp_exit(). tt_config.c.
void tt_engine_run(void) __attribute__((noreturn));

// Titus the Fox or Moktar, by the files in ttp_data_dir(). The first file
// that is missing, or NULL.
const char* tt_missing_file(void);
bool        tt_is_moktar(void);

// In place of the engine's readconfig("game.conf").
int tt_config(void);

// True when SDL_PollEvent() has given the engine an SDL_QUIT. Its other way
// out, Esc, goes back to the menu.
bool tt_quit_sent(void);

// A level starts: the highest one is kept on the card.
void tt_level_reached(int level);
// The code screen: a key goes down. Returns the new number of digits.
int tt_code_key(char* code, int digits, int scancode);

// The size of the picture: the next one.
void tt_next_picture(void);
