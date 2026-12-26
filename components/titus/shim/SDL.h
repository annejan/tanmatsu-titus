// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The part of SDL 2 that OpenTitus uses, by its SDL 2 names. port/tt_sdl.c
// has the events, the clock and the sound, port/tt_surface.c the surfaces.
// A surface has 8 bits for a pixel and a palette, or it is RGB565.

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef int32_t  Sint32;

typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;

#define SDL_malloc malloc
#define SDL_free   free

// Program

#define SDL_INIT_TIMER 0x00000001u
#define SDL_INIT_AUDIO 0x00000010u
#define SDL_INIT_VIDEO 0x00000020u

int         SDL_Init(Uint32 flags);
Uint32      SDL_WasInit(Uint32 flags);
void        SDL_Quit(void);
const char* SDL_GetError(void);
Uint32      SDL_GetTicks(void);
void        SDL_Delay(Uint32 ms);

// Surfaces

typedef struct {
    int x, y, w, h;
} SDL_Rect;

typedef struct {
    Uint8 r, g, b, a;
} SDL_Color;

typedef struct {
    int        ncolors;
    SDL_Color* colors;
} SDL_Palette;

typedef struct {
    Uint32       format;
    SDL_Palette* palette;
    Uint8        BitsPerPixel, BytesPerPixel;
    Uint32       Rmask, Gmask, Bmask, Amask;
    Uint8        Rloss, Gloss, Bloss, Aloss;
    Uint8        Rshift, Gshift, Bshift, Ashift;
} SDL_PixelFormat;

typedef struct {
    Uint32           flags;
    SDL_PixelFormat* format;
    int              w, h, pitch;
    void*            pixels;
    // the stand-in's own
    bool   has_key, blend;
    Uint32 key;
    Uint8  alpha;
} SDL_Surface;

typedef enum { SDL_BLENDMODE_NONE = 0, SDL_BLENDMODE_BLEND = 1 } SDL_BlendMode;

#define SDL_SWSURFACE          0u
#define SDL_RLEACCEL           2u
#define SDL_PIXELFORMAT_RGB565 0x15151002u

SDL_Surface* SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth, Uint32 r, Uint32 g, Uint32 b, Uint32 a);
SDL_Surface* SDL_CreateRGBSurfaceWithFormat(Uint32 flags, int w, int h, int depth, Uint32 format);
SDL_Surface* SDL_ConvertSurface(SDL_Surface* src, const SDL_PixelFormat* format, Uint32 flags);
SDL_Surface* SDL_ConvertSurfaceFormat(SDL_Surface* src, Uint32 format, Uint32 flags);
void         SDL_FreeSurface(SDL_Surface* surface);
int          SDL_SetColorKey(SDL_Surface* surface, int flag, Uint32 key);
int          SDL_SetSurfaceAlphaMod(SDL_Surface* surface, Uint8 alpha);
int          SDL_SetSurfaceBlendMode(SDL_Surface* surface, SDL_BlendMode mode);
int          SDL_FillRect(SDL_Surface* dst, const SDL_Rect* rect, Uint32 color);
int          SDL_BlitSurface(SDL_Surface* src, const SDL_Rect* srcrect, SDL_Surface* dst, SDL_Rect* dstrect);
Uint32       SDL_MapRGB(const SDL_PixelFormat* format, Uint8 r, Uint8 g, Uint8 b);

// The window: there is none (port/tt_window.c)

typedef struct SDL_Window   SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture  SDL_Texture;

Uint32 SDL_GetWindowPixelFormat(SDL_Window* window);

// Events. The numbers are SDL's, which are those of USB keyboards.

typedef enum {
    SDL_SCANCODE_UNKNOWN   = 0,
    SDL_SCANCODE_A         = 4,
    SDL_SCANCODE_D         = 7,
    SDL_SCANCODE_E         = 8,
    SDL_SCANCODE_F         = 9,
    SDL_SCANCODE_G         = 10,
    SDL_SCANCODE_N         = 17,
    SDL_SCANCODE_P         = 19,
    SDL_SCANCODE_S         = 22,
    SDL_SCANCODE_1         = 30,
    SDL_SCANCODE_9         = 38,
    SDL_SCANCODE_0         = 39,
    SDL_SCANCODE_RETURN    = 40,
    SDL_SCANCODE_ESCAPE    = 41,
    SDL_SCANCODE_BACKSPACE = 42,
    SDL_SCANCODE_SPACE     = 44,
    SDL_SCANCODE_F1        = 58,
    SDL_SCANCODE_F2        = 59,
    SDL_SCANCODE_F3        = 60,
    SDL_SCANCODE_F4        = 61,
    SDL_SCANCODE_F11       = 68,
    SDL_SCANCODE_RIGHT     = 79,
    SDL_SCANCODE_LEFT      = 80,
    SDL_SCANCODE_DOWN      = 81,
    SDL_SCANCODE_UP        = 82,
    SDL_SCANCODE_KP_ENTER  = 88,
    SDL_NUM_SCANCODES      = 512
} SDL_Scancode;

enum {
    SDL_QUIT        = 0x100,
    SDL_WINDOWEVENT = 0x200,
    SDL_KEYDOWN     = 0x300,
    SDL_KEYUP       = 0x301,
};
enum {
    SDL_WINDOWEVENT_RESIZED      = 5,
    SDL_WINDOWEVENT_SIZE_CHANGED = 6,
    SDL_WINDOWEVENT_MAXIMIZED    = 8,
    SDL_WINDOWEVENT_RESTORED     = 9,
};

typedef struct {
    SDL_Scancode scancode;
} SDL_Keysym;

typedef union {
    Uint32 type;
    struct {
        Uint32     type;
        SDL_Keysym keysym;
    } key;
    struct {
        Uint32 type;
        Uint8  event;
    } window;
} SDL_Event;

int          SDL_PollEvent(SDL_Event* event);
void         SDL_PumpEvents(void);
const Uint8* SDL_GetKeyboardState(int* numkeys);
void         SDL_StartTextInput(void);

// Sound: only the lock. The engine plays its notes through opl/opl.h, which
// port/tt_opl.c has.

void SDL_LockAudio(void);
void SDL_UnlockAudio(void);
void SDL_PauseAudio(int pause_on);
void SDL_CloseAudio(void);
