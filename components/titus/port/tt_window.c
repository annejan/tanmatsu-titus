// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// In the place of the engine's window.c: its screen of 352x200 RGB565 pixels
// goes to the panel, 320 pixels of it, moved by the engine's fine scrolling.

#include <string.h>

#include "SDL.h"
#include "tt_engine.h"
#include "tt_platform.h"
#include "tt_settings.h"
#include "tt_stats.h"
#include "window.h"
// This one last: it makes macros of uint8_t and its like.
#include "globals.h"

#define WIDTH  320
#define HEIGHT 200

SDL_Surface* screen;
SDL_Window*  window;

// The menus draw as often as they can. The panel shows 60 pictures a second.
#define SHORTEST_MS 14

int window_init(void) {
    screen = SDL_CreateRGBSurfaceWithFormat(0, WIDTH + 32, HEIGHT, 16, SDL_PIXELFORMAT_RGB565);
    return screen != NULL ? 0 : -2;
}

void window_toggle_fullscreen(void) {
    tt_next_picture();
}

void tt_next_picture(void) {
    tt_settings.picture = (tt_settings.picture + 1) % 3;
    window_render();
}

void window_clear(const SDL_Rect* rect) {
    SDL_FillRect(screen, rect, 0);
}

void window_render(void) {
    // The picture in a larger black one gives the size without a fraction:
    // 400x240 fills the panel at exactly 2.
    static const struct {
        int   w, h;
        float aspect;
    } shapes[3] = {{WIDTH, HEIGHT, 1.2f}, {WIDTH, HEIGHT, 1.0f}, {400, 240, 1.0f}};
    static int      shape_of[3] = {-1, -1, -1};  // whose black border a buffer has
    static uint32_t last;

    if (screen == NULL) {
        return;
    }
    const uint32_t since = ttp_ticks_ms() - last;
    if (since < SHORTEST_MS) {
        SDL_Delay(SHORTEST_MS - since);
    }
    last = ttp_ticks_ms();

    const uint32_t start = ttp_micros();
    int            number;
    uint16_t* const picture = ttp_picture(&number);
    const uint32_t got     = ttp_micros();
    const int      shape   = tt_settings.picture;
    const int      w = shapes[shape].w, h = shapes[shape].h;
    if (shape_of[number] != shape) {
        shape_of[number] = shape;
        memset(picture, 0, (size_t)w * h * 2);
    }
    int left = 16 - g_scroll_px_offset;
    left     = left < 0 ? 0 : (left > 32 ? 32 : left);
    const Uint8* in  = (const Uint8*)screen->pixels + left * 2;
    uint16_t*    out = picture + (h - HEIGHT) / 2 * w + (w - WIDTH) / 2;
    for (int y = 0; y < HEIGHT; y++) {
        memcpy(out, in, WIDTH * 2);
        in += screen->pitch;
        out += w;
    }
    const uint32_t converted = ttp_micros();
    ttp_present(picture, w, h, shapes[shape].aspect);
    tt_count_frame(converted - got, (got - start) + (ttp_micros() - converted));
}
