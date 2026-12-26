// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "tt_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tt_pad.h"

typedef struct {
    uint32_t ms;
    uint32_t a;
    char     what[8];
} line_t;

static line_t*  lines;
static size_t   count, next;
static bool     shot, ended;
static uint32_t release_key, release_at;

// What the gamepad's buttons became.
static ttp_event_t pad_events[16];
static int         pad_count;

static void push_pad(ttp_event_type_t type, uint32_t code) {
    if (pad_count < (int)(sizeof(pad_events) / sizeof(pad_events[0]))) {
        pad_events[pad_count++] = (ttp_event_t){type, code};
    }
}

bool tt_script_load(const char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char   text[160];
    size_t room = 0;
    while (fgets(text, sizeof(text), f) != NULL) {
        line_t   l  = {0};
        unsigned ms = 0, a = 0;
        if (text[0] == '#' || sscanf(text, "%u %7s %u", &ms, l.what, &a) < 2) {
            continue;
        }
        l.ms = ms;
        l.a  = a;
        if (count == room) {
            room         = room ? room * 2 : 64;
            line_t* more = realloc(lines, room * sizeof(*lines));
            if (more == NULL) {
                break;
            }
            lines = more;
        }
        lines[count++] = l;
    }
    fclose(f);
    return count > 0;
}

bool tt_script_poll(uint32_t now_ms, ttp_event_t* ev) {
    if (release_key != 0 && (int32_t)(now_ms - release_at) >= 0) {
        *ev         = (ttp_event_t){TTP_KEY_UP, release_key};
        release_key = 0;
        return true;
    }
    for (;;) {
        if (pad_count > 0) {
            *ev = pad_events[0];
            memmove(pad_events, pad_events + 1, (size_t)--pad_count * sizeof(pad_events[0]));
            return true;
        }
        if (release_key != 0 || next >= count || lines[next].ms > now_ms) {
            return false;
        }
        const line_t* l = &lines[next++];
        if (strcmp(l->what, "key") == 0) {
            *ev         = (ttp_event_t){TTP_KEY_DOWN, l->a};
            release_key = l->a;
            release_at  = now_ms + 60;
            return true;
        } else if (strcmp(l->what, "down") == 0) {
            *ev = (ttp_event_t){TTP_KEY_DOWN, l->a};
            return true;
        } else if (strcmp(l->what, "up") == 0) {
            *ev = (ttp_event_t){TTP_KEY_UP, l->a};
            return true;
        } else if (strcmp(l->what, "quit") == 0) {
            *ev = (ttp_event_t){TTP_QUIT, 0};
            return true;
        } else if (strcmp(l->what, "pad") == 0) {
            tt_pad_keys(l->a, push_pad);
        } else if (strcmp(l->what, "shot") == 0) {
            shot = true;
        } else if (strcmp(l->what, "end") == 0) {
            ended = true;
        }
    }
}

bool tt_script_take_shot(void) {
    const bool s = shot;
    shot         = false;
    return s;
}

bool tt_script_ended(void) {
    return ended;
}
