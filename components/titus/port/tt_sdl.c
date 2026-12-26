// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The events, the clock and the sound's lock of shim/SDL.h, on
// tt_platform.h. The engine calls them from one task.

#include <string.h>

#include "SDL.h"
#include "tt_engine.h"
#include "tt_platform.h"
#include "tt_stats.h"

int SDL_Init(Uint32 flags) {
    (void)flags;
    return 0;
}

Uint32 SDL_WasInit(Uint32 flags) {
    return flags;
}

void SDL_Quit(void) {
}

const char* SDL_GetError(void) {
    return "";
}

Uint32 SDL_GetTicks(void) {
    return ttp_ticks_ms();
}

void SDL_Delay(Uint32 ms) {
    const uint32_t start = ttp_micros();
    ttp_delay_ms(ms);
    tt_count_delay(ttp_micros() - start);
}

Uint32 SDL_GetWindowPixelFormat(SDL_Window* window) {
    (void)window;
    return SDL_PIXELFORMAT_RGB565;
}

// Keys. In a level the engine looks at the state of the keys once in 29 ms
// and not at the events: a key that went down and up again since then still
// counts as down, once.

#define TAP_MS 60

static uint8_t  down[SDL_NUM_SCANCODES], state[SDL_NUM_SCANCODES];
static uint32_t tapped[SDL_NUM_SCANCODES];  // when it went down, or 0: the engine has seen it
static bool     quit_sent;

bool tt_quit_sent(void) {
    return quit_sent;
}

#define QUEUE 64
static SDL_Event queue[QUEUE];
static int       queue_head, queue_count;

void SDL_PumpEvents(void) {
    ttp_event_t ev;
    while (queue_count < QUEUE && ttp_poll(&ev)) {
        SDL_Event e;
        memset(&e, 0, sizeof(e));
        if (ev.type == TTP_QUIT) {
            quit_sent = true;
            e.type    = SDL_QUIT;
        } else if ((ev.type == TTP_KEY_DOWN || ev.type == TTP_KEY_UP) && ev.code < SDL_NUM_SCANCODES) {
            const bool is_down    = ev.type == TTP_KEY_DOWN;
            e.type                = is_down ? SDL_KEYDOWN : SDL_KEYUP;
            e.key.keysym.scancode = (SDL_Scancode)ev.code;
            down[ev.code]         = is_down;
            if (is_down) {
                const uint32_t now = ttp_ticks_ms();
                tapped[ev.code]    = now != 0 ? now : 1;
            }
        } else {
            continue;
        }
        queue[(queue_head + queue_count) % QUEUE] = e;
        queue_count++;
    }
}

int SDL_PollEvent(SDL_Event* event) {
    if (queue_count == 0) {
        SDL_PumpEvents();
    }
    if (queue_count == 0) {
        // Some of the engine's loops take an SDL_QUIT and go on: say it again.
        static uint32_t last;
        if (quit_sent && ttp_ticks_ms() - last > 50) {
            last = ttp_ticks_ms();
            memset(event, 0, sizeof(*event));
            event->type = SDL_QUIT;
            return 1;
        }
        return 0;
    }
    *event     = queue[queue_head];
    queue_head = (queue_head + 1) % QUEUE;
    queue_count--;
    return 1;
}

const Uint8* SDL_GetKeyboardState(int* numkeys) {
    const uint32_t now = ttp_ticks_ms();
    for (int i = 0; i < SDL_NUM_SCANCODES; i++) {
        state[i]  = down[i] || (tapped[i] != 0 && now - tapped[i] < TAP_MS);
        tapped[i] = 0;
    }
    if (numkeys != NULL) {
        *numkeys = SDL_NUM_SCANCODES;
    }
    return state;
}

void SDL_StartTextInput(void) {
}

// Sound

void SDL_LockAudio(void) {
    ttp_audio_lock();
}

void SDL_UnlockAudio(void) {
    ttp_audio_unlock();
}

void SDL_PauseAudio(int pause_on) {
    (void)pause_on;
}

void SDL_CloseAudio(void) {
}
