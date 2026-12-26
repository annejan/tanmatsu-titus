// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The surfaces of shim/SDL.h: 8 bit with a palette, or RGB565. The engine
// makes its pictures, tiles and sprites as 8 bit surfaces, turns each into
// the window's format once, and draws with those. host/ can build the port
// with the real SDL 2 in place of this file: the pictures must be the same.

#include "SDL.h"
#include "tt_platform.h"

typedef struct {
    SDL_Surface     surface;
    SDL_PixelFormat format;
    SDL_Palette     palette;
    SDL_Color       colors[];  // 256 for an 8 bit surface
} whole_t;

static inline uint16_t rgb565(SDL_Color c) {
    return (uint16_t)((c.r >> 3) << 11 | (c.g >> 2) << 5 | c.b >> 3);
}

static SDL_Surface* make(int w, int h, int bytes) {
    whole_t* s = ttp_alloc(sizeof(whole_t) + (bytes == 1 ? 256 * sizeof(SDL_Color) : 0));
    if (s == NULL) {
        return NULL;
    }
    memset(s, 0, sizeof(*s));
    s->format.BitsPerPixel  = (Uint8)(bytes * 8);
    s->format.BytesPerPixel = (Uint8)bytes;
    if (bytes == 1) {
        // SDL's new palettes are white.
        memset(s->colors, 0xFF, 256 * sizeof(SDL_Color));
        s->palette        = (SDL_Palette){256, s->colors};
        s->format.palette = &s->palette;
    } else {
        s->format.format = SDL_PIXELFORMAT_RGB565;
        s->format.Rmask  = 0xF800;
        s->format.Gmask  = 0x07E0;
        s->format.Bmask  = 0x001F;
    }
    const size_t size = (size_t)w * (size_t)h * (size_t)bytes;
    s->surface.format = &s->format;
    s->surface.w      = w;
    s->surface.h      = h;
    s->surface.pitch  = w * bytes;
    s->surface.alpha  = 255;
    // The one large RGB565 surface is the engine's screen.
    s->surface.pixels = size > 320 * 200 * 2 ? ttp_alloc_screen(size) : ttp_alloc(size > 0 ? size : 1);
    if (s->surface.pixels == NULL) {
        free(s);
        return NULL;
    }
    memset(s->surface.pixels, 0, size);
    return &s->surface;
}

SDL_Surface* SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth, Uint32 r, Uint32 g, Uint32 b, Uint32 a) {
    (void)flags, (void)r, (void)g, (void)b, (void)a;
    return make(w, h, depth == 8 ? 1 : 2);
}

SDL_Surface* SDL_CreateRGBSurfaceWithFormat(Uint32 flags, int w, int h, int depth, Uint32 format) {
    (void)flags, (void)depth, (void)format;
    return make(w, h, 2);
}

void SDL_FreeSurface(SDL_Surface* surface) {
    if (surface != NULL) {
        free(surface->pixels);
        free(surface);
    }
}

// A copy in the same format.
SDL_Surface* SDL_ConvertSurface(SDL_Surface* src, const SDL_PixelFormat* format, Uint32 flags) {
    (void)format, (void)flags;
    if (src == NULL) {
        return NULL;
    }
    SDL_Surface* s = make(src->w, src->h, src->format->BytesPerPixel);
    if (s == NULL) {
        return NULL;
    }
    memcpy(s->pixels, src->pixels, (size_t)src->pitch * (size_t)src->h);
    if (src->format->palette != NULL) {
        memcpy(s->format->palette->colors, src->format->palette->colors, 256 * sizeof(SDL_Color));
        s->format->palette->ncolors = src->format->palette->ncolors;
    }
    s->has_key = src->has_key;
    s->key     = src->key;
    s->blend   = src->blend;
    s->alpha   = src->alpha;
    return s;
}

SDL_Surface* SDL_ConvertSurfaceFormat(SDL_Surface* src, Uint32 format, Uint32 flags) {
    (void)format;
    if (src == NULL || src->format->BytesPerPixel == 2) {
        return SDL_ConvertSurface(src, NULL, flags);
    }
    SDL_Surface* s = make(src->w, src->h, 2);
    if (s == NULL) {
        return NULL;
    }
    uint16_t table[256];
    for (int i = 0; i < 256; i++) {
        table[i] = rgb565(src->format->palette->colors[i]);
    }
    const uint8_t* in  = src->pixels;
    uint16_t*      out = s->pixels;
    for (size_t n = (size_t)src->w * (size_t)src->h; n > 0; n--) {
        *out++ = table[*in++];
    }
    // As in SDL the key becomes a colour. The engine's transparent colour is
    // 4, 4, 4, which is still another one than black in RGB565.
    s->has_key = src->has_key;
    s->key     = src->has_key ? table[src->key & 0xFF] : 0;
    s->blend   = src->blend;
    s->alpha   = src->alpha;
    return s;
}

int SDL_SetColorKey(SDL_Surface* surface, int flag, Uint32 key) {
    surface->has_key = flag != 0;
    surface->key     = key;
    return 0;
}

int SDL_SetSurfaceAlphaMod(SDL_Surface* surface, Uint8 alpha) {
    surface->alpha = alpha;
    return 0;
}

int SDL_SetSurfaceBlendMode(SDL_Surface* surface, SDL_BlendMode mode) {
    surface->blend = mode == SDL_BLENDMODE_BLEND;
    return 0;
}

Uint32 SDL_MapRGB(const SDL_PixelFormat* format, Uint8 r, Uint8 g, Uint8 b) {
    (void)format;
    return rgb565((SDL_Color){r, g, b, 255});
}

int SDL_FillRect(SDL_Surface* dst, const SDL_Rect* rect, Uint32 color) {
    int x0 = 0, y0 = 0, x1 = dst->w, y1 = dst->h;
    if (rect != NULL) {
        x0 = rect->x > 0 ? rect->x : 0;
        y0 = rect->y > 0 ? rect->y : 0;
        x1 = rect->x + rect->w < x1 ? rect->x + rect->w : x1;
        y1 = rect->y + rect->h < y1 ? rect->y + rect->h : y1;
    }
    for (int y = y0; y < y1; y++) {
        uint8_t* line = (uint8_t*)dst->pixels + (size_t)y * (size_t)dst->pitch;
        for (int x = x0; x < x1; x++) {
            if (dst->format->BytesPerPixel == 1) {
                line[x] = (uint8_t)color;
            } else {
                ((uint16_t*)(void*)line)[x] = (uint16_t)color;
            }
        }
    }
    return 0;
}

int SDL_BlitSurface(SDL_Surface* src, const SDL_Rect* srcrect, SDL_Surface* dst, SDL_Rect* dstrect) {
    if (src == NULL || dst == NULL || src->format->BytesPerPixel != 2 || dst->format->BytesPerPixel != 2) {
        return -1;
    }
    int sx = 0, sy = 0, w = src->w, h = src->h;
    int dx = dstrect != NULL ? dstrect->x : 0, dy = dstrect != NULL ? dstrect->y : 0;
    if (srcrect != NULL) {
        sx = srcrect->x;
        sy = srcrect->y;
        w  = srcrect->w;
        h  = srcrect->h;
        if (sx < 0) {
            w += sx, dx -= sx, sx = 0;
        }
        if (sy < 0) {
            h += sy, dy -= sy, sy = 0;
        }
        w = w < src->w - sx ? w : src->w - sx;
        h = h < src->h - sy ? h : src->h - sy;
    }
    if (dx < 0) {
        w += dx, sx -= dx, dx = 0;
    }
    if (dy < 0) {
        h += dy, sy -= dy, dy = 0;
    }
    w = w < dst->w - dx ? w : dst->w - dx;
    h = h < dst->h - dy ? h : dst->h - dy;
    if (w <= 0 || h <= 0) {
        return 0;
    }
    const uint32_t a = src->blend ? src->alpha : 255;
    for (int y = 0; y < h; y++) {
        const uint16_t* in  = (const uint16_t*)src->pixels + (size_t)(sy + y) * (size_t)src->w + sx;
        uint16_t*       out = (uint16_t*)dst->pixels + (size_t)(dy + y) * (size_t)dst->w + dx;
        if (a == 255 && !src->has_key) {
            memcpy(out, in, (size_t)w * 2);
        } else if (a == 255) {
            const uint16_t key = (uint16_t)src->key;
            for (int x = 0; x < w; x++) {
                if (in[x] != key) {
                    out[x] = in[x];
                }
            }
        } else {
            // The fades: a picture over a black screen, in steps of 1/32.
            const uint32_t part = (a + 4) >> 3;
            for (int x = 0; x < w; x++) {
                if (src->has_key && in[x] == (uint16_t)src->key) {
                    continue;
                }
                const uint32_t s = (in[x] | (uint32_t)in[x] << 16) & 0x07E0F81Fu;
                const uint32_t d = (out[x] | (uint32_t)out[x] << 16) & 0x07E0F81Fu;
                const uint32_t m = ((s * part + d * (32 - part)) >> 5) & 0x07E0F81Fu;
                out[x]           = (uint16_t)(m | m >> 16);
            }
        }
    }
    return 0;
}
