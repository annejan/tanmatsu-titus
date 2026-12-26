// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "tt_stats.h"

#include <stdatomic.h>

static atomic_uint frames, convert, present, mix, mix_worst, mix_frames, mix_peak, delay;

void tt_count_frame(uint32_t convert_us, uint32_t present_us) {
    atomic_fetch_add(&frames, 1);
    atomic_fetch_add(&convert, convert_us);
    atomic_fetch_add(&present, present_us);
}

void tt_count_mix(uint32_t us, const int16_t* samples, int frames) {
    int peak = 0;
    for (int i = 0; i < 2 * frames; i++) {
        const int v = samples[i] < 0 ? -samples[i] : samples[i];
        peak        = v > peak ? v : peak;
    }
    atomic_fetch_add(&mix_frames, (unsigned)frames);
    if ((unsigned)peak > atomic_load(&mix_peak)) {
        atomic_store(&mix_peak, (unsigned)peak);
    }
    atomic_fetch_add(&mix, us);
    if (us > atomic_load(&mix_worst)) {
        atomic_store(&mix_worst, us);
    }
}

void tt_count_delay(uint32_t us) {
    atomic_fetch_add(&delay, us);
}

void ttp_take_stats(ttp_stats_t* out) {
    out->frames     = atomic_exchange(&frames, 0);
    out->convert_us = atomic_exchange(&convert, 0);
    out->present_us = atomic_exchange(&present, 0);
    out->mix_us     = atomic_exchange(&mix, 0);
    out->mix_worst  = atomic_exchange(&mix_worst, 0);
    out->mix_frames = atomic_exchange(&mix_frames, 0);
    out->mix_peak   = atomic_exchange(&mix_peak, 0);
    out->delay_us   = atomic_exchange(&delay, 0);
}
