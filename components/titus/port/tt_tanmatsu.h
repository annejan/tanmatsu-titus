// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#define TT_SD_MOUNT "/sd"
#define TT_FOLDER   "/titus"  // as the player sees it on the card
#define TT_GAME_DIR TT_SD_MOUNT TT_FOLDER  // the games, the log
#define TT_SAVE_DIR TT_GAME_DIR "/saves"   // a folder for each game: settings.txt
#define TT_RECORD   TT_GAME_DIR "/test-record.txt"

// Shows a text until a key goes down, then starts the launcher.
typedef void (*tt_fatal_fn)(const char* text);

// The chosen game's folder and that of its settings. The texts must stay.
void tt_tanmatsu_set_folders(const char* data, const char* saves);
// Starts the game on a task of its own and returns.
void tt_tanmatsu_start(tt_fatal_fn fatal);
