// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the engine reads from game.conf, for the game that is on the card:
// the values of its bin/titus/game.conf and bin/moktar/game.conf. And the
// code screen, whose keys the engine lost on its way to SDL 2.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "SDL.h"
#include "settings.h"
#include "tituserror.h"
#include "tt_engine.h"
#include "tt_platform.h"
#include "tt_settings.h"

int opentitus_main(int argc, char* argv[]);

// The levels in their order. Moktar has one more, before the last.
static const char titus_levels[]  = "0J123456789BCEG";
static const char moktar_levels[] = "0J123456789BCEFG";

static bool exists(const char* name) {
    char        path[300];
    struct stat st;
    snprintf(path, sizeof(path), "%s/%s", ttp_data_dir(), name);
    return stat(path, &st) == 0;
}

bool tt_is_moktar(void) {
    return !exists("SPREXP.SQZ") && exists("SPRITES.SQZ");
}

const char* tt_missing_file(void) {
    static char              name[16];
    static const char* const both[] = {"FONTS.SQZ", "TITUS.SQZ", "TITRE.SQZ", "MENU.SQZ"};
    const bool               moktar = tt_is_moktar();
    for (size_t i = 0; i < sizeof(both) / sizeof(both[0]); i++) {
        if (!exists(both[i])) {
            return both[i];
        }
    }
    if (!moktar && !exists("SPREXP.SQZ")) {
        return "SPREXP.SQZ";
    }
    for (const char* l = moktar ? moktar_levels : titus_levels; *l != '\0'; l++) {
        snprintf(name, sizeof(name), "LEVEL%c.SQZ", *l);
        if (!exists(name)) {
            return name;
        }
    }
    return moktar || exists("LEVELA.SQZ") ? NULL : "LEVELA.SQZ";
}

int tt_config(void) {
    const bool        moktar = tt_is_moktar();
    const char* const levels = moktar ? moktar_levels : titus_levels;
    game       = moktar ? Moktar : Titus;
    // For the tests on a PC: G no harm, N through the walls, S the next level.
    devmode    = getenv("TTHOST_DEV") != NULL;
    videomode  = 0;
    levelcount = (int)strlen(levels);
    for (int i = 0; i < levelcount; i++) {
        snprintf(levelfiles[i], sizeof(levelfiles[i]), "LEVEL%c.SQZ", levels[i]);
    }
    strcpy(spritefile, moktar ? "SPRITES.SQZ" : "SPREXP.SQZ");
    strcpy(fontfile, "FONTS.SQZ");
    // 2 is a picture of 256 colours, 0 one of 16 shades.
    strcpy(tituslogofile, "TITUS.SQZ");
    tituslogoformat = 2;
    strcpy(titusintrofile, "TITRE.SQZ");
    titusintroformat = 2;
    strcpy(titusmenufile, "MENU.SQZ");
    titusmenuformat = 2;
    strcpy(titusfinishfile, "LEVELA.SQZ");
    titusfinishformat = 0;
    ttp_log(false, moktar ? "The game: Moktar" : "The game: Titus the Fox");
    return 0;
}

void tt_level_reached(int level) {
    if (level > tt_settings.level) {
        tt_settings.level = level;
    }
    tt_settings_save();
}

int tt_code_key(char* code, int digits, int scancode) {
    char c = 0;
    if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9) {
        c = (char)('1' + scancode - SDL_SCANCODE_1);
    } else if (scancode == SDL_SCANCODE_0) {
        c = '0';
    } else if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_F) {
        c = (char)('A' + scancode - SDL_SCANCODE_A);
    }
    if (c != 0 && digits < 4) {
        code[digits++] = c;
    } else if (scancode == SDL_SCANCODE_BACKSPACE && digits > 0) {
        code[--digits] = '_';
    } else if (digits == 0 && (scancode == SDL_SCANCODE_RETURN || scancode == SDL_SCANCODE_KP_ENTER ||
                               scancode == SDL_SCANCODE_SPACE)) {
        // Nothing typed: the code of the highest level reached.
        memcpy(code, levelcode[tt_settings.level < levelcount ? tt_settings.level : 0], 4);
        digits = 4;
    }
    return digits;
}

void tt_engine_run(void) {
    static char  name[] = "opentitus";
    static char* argv[] = {name, NULL};
    const int    res    = opentitus_main(1, argv);
    tt_settings_save();
    ttp_exit(res, lasterror);
}
