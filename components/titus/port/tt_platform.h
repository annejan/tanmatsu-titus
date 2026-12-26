// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the port's engine side needs from the machine below it. The badge has
// it in tt_tanmatsu.c, a PC in host/host_platform.c.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The largest picture.
#define TTP_MAX_W 400
#define TTP_MAX_H 240

#define TTP_AUDIO_RATE 44100

typedef enum {
    TTP_NONE = 0,
    TTP_KEY_DOWN,  // code: a USB keyboard's number for the key, as in SDL
    TTP_KEY_UP,
    TTP_QUIT,
} ttp_event_type_t;

typedef struct {
    ttp_event_type_t type;
    uint32_t         code;
} ttp_event_t;

// A picture of TTP_MAX_W x TTP_MAX_H RGB565 pixels that nothing reads now.
// Between two pictures its number stays the same buffer (0 to 2).
uint16_t* ttp_picture(int* number);
// Shows the left w pixels and top h lines of it, lines w pixels apart, as
// large as fits. A pixel is `aspect` times as tall as it is wide.
void ttp_present(const uint16_t* picture, int w, int h, float aspect);

// Memory for free(). The second one is for a screen that the engine draws
// to: the fastest memory that has room.
void* ttp_alloc(size_t bytes);
void* ttp_alloc_screen(size_t bytes);

uint32_t ttp_ticks_ms(void);
uint32_t ttp_micros(void);
void     ttp_delay_ms(uint32_t ms);

bool ttp_poll(ttp_event_t* ev);

// Fills `frames` stereo frames of signed 16 bit at TTP_AUDIO_RATE.
typedef void (*ttp_audio_fill_t)(int16_t* samples, int frames);
bool ttp_audio_start(ttp_audio_fill_t fill);
void ttp_audio_stop(void);
void ttp_audio_lock(void);  // the same task may take it more than once
void ttp_audio_unlock(void);

// A line of the engine's, for the log. `error`: it went to stderr.
void ttp_log(bool error, const char* line);

// The game's files, and the port's own.
const char* ttp_data_dir(void);
const char* ttp_save_dir(void);

// The end of the program. status 0 is a normal end. `why` goes on the screen
// when it is not.
void ttp_exit(int status, const char* why) __attribute__((noreturn));

// Counted on the engine's side, for the heartbeat line. A call takes the
// numbers and sets them to zero.
typedef struct {
    uint32_t frames;      // pictures presented
    uint32_t convert_us;  // making the picture for the panel
    uint32_t present_us;  // in ttp_picture() and ttp_present()
    uint32_t mix_us;      // in the sound callback
    uint32_t mix_worst;   // the longest one
    uint32_t mix_frames;  // stereo frames made
    uint32_t mix_peak;    // the loudest sample, to 32768
    uint32_t delay_us;    // waiting: the time the game had to spare
} ttp_stats_t;
void ttp_take_stats(ttp_stats_t* out);
