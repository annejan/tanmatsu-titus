// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// tt_platform.h on a PC, without a window. The input comes from a script, a
// "shot" of it writes a PPM file, the sound goes to a raw file, and the end
// prints how long a frame took.
//
//   tthost <data folder> <output folder> <seconds> [script]
//
// The settings go to the output folder. The script: port/tt_script.h.
// TTHOST_FAST=1: the clock is not the PC's but jumps over every wait, so a
// long run takes seconds and is the same each time. The sound is then made
// on the game's thread. TTHOST_SUMS=1: a checksum of every picture.

#define _GNU_SOURCE
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "tt_engine.h"
#include "tt_platform.h"
#include "tt_script.h"
#include "tt_settings.h"

static const char *      data_dir, *out_dir;
static uint32_t         run_ms = 10000;
static bool             fast, sums;
static size_t           heap_most;  // at a picture
static uint64_t         fast_us;
static uint16_t         buffer[TTP_MAX_W * TTP_MAX_H];
static int              shots, frames;
static uint64_t         mixed;
static ttp_audio_fill_t fill_fn;
static FILE*            sound;
static volatile bool    sound_on;
static pthread_t        sound_thread;
static pthread_mutex_t  lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;

static uint64_t real_us(void) {
    static uint64_t first;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    const uint64_t now = (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000;
    if (first == 0) {
        first = now;
    }
    return now - first;
}

static uint64_t now_us(void) {
    return fast ? fast_us : real_us();
}

static void make_sound(void) {
    int16_t block[512 * 2];
    while (sound_on && mixed < now_us() * TTP_AUDIO_RATE / 1000000) {
        fill_fn(block, 512);
        if (sound != NULL) {
            fwrite(block, 4, 512, sound);
        }
        mixed += 512;
    }
}

static void* sound_main(void* arg) {
    (void)arg;
    while (sound_on) {
        make_sound();
        usleep(2000);
    }
    return NULL;
}

static void finish(void) {
    ttp_stats_t s;
    ttp_take_stats(&s);
    printf("host: %d pictures in %u ms; mixer %.2f ms a second of sound; real time %.1f s\n", frames, ttp_ticks_ms(),
           mixed ? s.mix_us / 1000.0 / ((double)mixed / TTP_AUDIO_RATE) : 0.0, (double)real_us() / 1e6);
    printf("host: the heap at most %zu bytes at a picture\n", heap_most);
    fflush(NULL);
    _exit(0);
}

uint16_t* ttp_picture(int* number) {
    *number = 0;
    return buffer;
}

// The picture that the game showed last.
static int shown_w, shown_h;

static void take_shot(void) {
    const uint16_t* const p = buffer;
    const int             w = shown_w, h = shown_h;
    char name[512];
    snprintf(name, sizeof(name), "%s/shot%03d.ppm", out_dir, shots++);
    FILE* f = fopen(name, "wb");
    if (f != NULL) {
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (int i = 0; i < w * h; i++) {
            const uint8_t rgb[3] = {(uint8_t)((p[i] >> 11) << 3), (uint8_t)(((p[i] >> 5) & 63) << 2),
                                    (uint8_t)((p[i] & 31) << 3)};
            fwrite(rgb, 1, 3, f);
        }
        fclose(f);
    }
    printf("host: %u ms: %s\n", ttp_ticks_ms(), name);
}

void ttp_present(const uint16_t* p, int w, int h, float aspect) {
    (void)aspect;
    frames++;
    const struct mallinfo2 m = mallinfo2();
    if (m.uordblks + m.hblkhd > heap_most) {
        heap_most = m.uordblks + m.hblkhd;
    }
    if (sums) {
        uint32_t sum = 2166136261u;
        for (int i = 0; i < w * h; i++) {
            sum = (sum ^ p[i]) * 16777619u;
        }
        printf("sum %u %08x\n", ttp_ticks_ms(), sum);
    }
    shown_w = w;
    shown_h = h;
}

void* ttp_alloc(size_t bytes) {
    return malloc(bytes);
}

void* ttp_alloc_screen(size_t bytes) {
    return malloc(bytes);
}

uint32_t ttp_ticks_ms(void) {
    return (uint32_t)(now_us() / 1000);
}

uint32_t ttp_micros(void) {
    return (uint32_t)real_us();
}

void ttp_delay_ms(uint32_t ms) {
    if (fast) {
        fast_us += (ms ? ms : 1) * 1000;
        if (sound_on) {
            make_sound();
        }
    } else {
        usleep(ms * 1000);
    }
}

bool ttp_poll(ttp_event_t* ev) {
    const uint32_t now = ttp_ticks_ms();
    if (now >= run_ms || tt_script_ended()) {
        finish();
    }
    const bool any = tt_script_poll(now, ev);
    if (tt_script_take_shot()) {
        take_shot();
    }
    return any;
}

bool ttp_audio_start(ttp_audio_fill_t fill) {
    char name[512];
    snprintf(name, sizeof(name), "%s/sound-44100-s16-stereo.raw", out_dir);
    sound    = fopen(name, "wb");
    fill_fn  = fill;
    sound_on = true;
    if (!fast) {
        pthread_create(&sound_thread, NULL, sound_main, NULL);
    }
    return true;
}

void ttp_audio_stop(void) {
    sound_on = false;
    if (!fast) {
        pthread_join(sound_thread, NULL);
    }
}

void ttp_audio_lock(void) {
    pthread_mutex_lock(&lock);
}

void ttp_audio_unlock(void) {
    pthread_mutex_unlock(&lock);
}

void ttp_log(bool error, const char* line) {
    printf("%s: %s\n", error ? "stderr" : "engine", line);
}

const char* ttp_data_dir(void) {
    return data_dir;
}

const char* ttp_save_dir(void) {
    return out_dir;
}

void ttp_exit(int status, const char* why) {
    printf("host: exit(%d) %s\n", status, why);
    finish();
    abort();
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        fprintf(stderr, "tthost <data folder> <output folder> <seconds> [script]\n");
        return 2;
    }
    fast     = getenv("TTHOST_FAST") != NULL;
    sums     = getenv("TTHOST_SUMS") != NULL;
    data_dir = argv[1];
    out_dir  = argv[2];
    mkdir(out_dir, 0777);
    run_ms = (uint32_t)(atof(argv[3]) * 1000);
    if (argc > 4 && !tt_script_load(argv[4])) {
        fprintf(stderr, "no script\n");
        return 2;
    }
    const char* missing = tt_missing_file();
    if (missing != NULL) {
        printf("host: missing: %s\n", missing);
        return 3;
    }
    tt_settings_load();
    tt_engine_run();
}
