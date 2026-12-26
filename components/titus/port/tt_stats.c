// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "tt_stats.h"

#include <stdatomic.h>

static atomic_uint frames, convert, present, mix, mix_worst, delay;

void tt_count_frame(uint32_t convert_us, uint32_t present_us) {
    atomic_fetch_add(&frames, 1);
    atomic_fetch_add(&convert, convert_us);
    atomic_fetch_add(&present, present_us);
}

void tt_count_mix(uint32_t us) {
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
    out->delay_us   = atomic_exchange(&delay, 0);
}
