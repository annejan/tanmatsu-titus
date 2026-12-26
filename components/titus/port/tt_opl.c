// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The engine's opl/opl.h, which is Chocolate Doom's, on the AdLib emulator
// in opl2/. The engine uses one callback at a time, which sets itself again
// every 13.75 ms: that plays the notes. Chocolate Doom's own emulator
// (Nuked OPL3) is exact and costs about ten times as much.

#include "opl.h"

#include <stdbool.h>
#include <string.h>

#include "adlibemu.h"
#include "tt_platform.h"
#include "tt_stats.h"

static opl_callback_t callback;
static void*          callback_data;
static uint64_t       callback_at;  // in microseconds of sound
static uint64_t       played;       // frames
static bool           started;

static uint64_t sound_us(void) {
    return played * 1000000 / TTP_AUDIO_RATE;
}

static void fill(int16_t* samples, int frames) {
    const uint32_t start = ttp_micros();
    ttp_audio_lock();
    // Mono into the second half, then spread from the front: a place is read
    // before it is written over.
    int16_t* mono = samples + frames;
    int      done = 0;
    while (done < frames) {
        while (callback != NULL && callback_at <= sound_us()) {
            const opl_callback_t now = callback;
            callback                 = NULL;
            now(callback_data);
        }
        int n = frames - done;
        if (callback == NULL) {
            // The music is off: its last notes must not go on for ever.
            memset(mono + done, 0, (size_t)n * 2);
        } else {
            const uint64_t until = (callback_at - sound_us()) * TTP_AUDIO_RATE / 1000000 + 1;
            n                    = until < (uint64_t)n ? (int)until : n;
            // The emulator makes at most 512 samples at a time.
            n = n < 512 ? n : 512;
            adlib_getsample(mono + done, n);
        }
        done += n;
        played += (uint64_t)n;
    }
    for (int i = 0; i < frames; i++) {
        const int16_t v    = mono[i];
        samples[2 * i]     = v;
        samples[2 * i + 1] = v;
    }
    ttp_audio_unlock();
    tt_count_mix(ttp_micros() - start, samples, frames);
}

opl_init_result_t OPL_Init(unsigned int port_base) {
    (void)port_base;
    if (!started) {
        adlib_init(TTP_AUDIO_RATE);
        // Chocolate Doom's start: the waveforms on, all else 0.
        adlib_write(OPL_REG_WAVEFORM_ENABLE, 0x20);
        started = ttp_audio_start(fill);
    }
    return OPL_INIT_OPL2;
}

void OPL_Shutdown(void) {
    if (started) {
        started = false;
        ttp_audio_stop();
    }
}

void OPL_SetSampleRate(unsigned int rate) {
    (void)rate;
}

void OPL_WriteRegister(int reg, int value) {
    if (!started) {
        return;  // no music: the emulator has no tables yet
    }
    ttp_audio_lock();
    adlib_write((Bitu)reg, (Bit8u)value);
    ttp_audio_unlock();
}

void OPL_SetCallback(uint64_t us, opl_callback_t function, void* data) {
    ttp_audio_lock();
    callback      = function;
    callback_data = data;
    callback_at   = sound_us() + us;
    ttp_audio_unlock();
}
