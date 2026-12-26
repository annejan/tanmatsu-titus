// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The game's AdLib music and sound effects. They are inside its program file.
// OpenTitus wants them cut out as "music.bin"; this takes them from the
// program itself: FOX.COM, which its packer made of an LZW stream of the same
// kind as the game's .SQZ files, or Moktar.exe, which is not packed.
//
// GOG's Moktar.exe has no AdLib table for the effects. The table that OpenTitus has from another release of Moktar is the
// one in FOX.COM, byte for byte: so Moktar gets its effects from there, when
// the folder FOX is next to its own.

#include "tt_music.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tt_files.h"
#include "tt_platform.h"

typedef struct {
    const char* file;
    size_t      size;     // of the program, unpacked
    size_t      at;       // where the music is in it
    size_t      length;   // with its songs, instruments and effects
    uint16_t    first;    // the first word there, to know the release by
    unsigned    segment;  // what its pointers count from
    bool        effects;
} release_t;

static const release_t releases[] = {
    // The Titus the Fox bundle of GOG.com.
    {"FOX.COM", 63985, 28677, 18749, 3688, 1301, true},
    {"MOKTAR.EXE", 59082, 24560, 18030, 3513, 1280, false},
    // What OpenTitus has for its players.
    {"music.bin", 18749, 0, 18749, 3688, 1301, true},
    {"music.bin", 18184, 0, 18184, 3732, 1345, true},
};

// The effects are a table inside the music, of 14 times 11 bytes.
#define EFFECTS_AT   1950
#define EFFECTS_SIZE 154
static uint8_t effects[EFFECTS_SIZE];
static bool    has_effects;

static uint8_t* read_file(const char* name, size_t* size) {
    FILE* f = tt_fopen(name, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    const long n    = ftell(f);
    uint8_t*   data = n > 0 && n < 1000000 ? ttp_alloc((size_t)n) : NULL;
    fseek(f, 0, SEEK_SET);
    if (data != NULL && fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        data = NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return data;
}

// Codes of 9 to 12 bits, the high bit first; 0x100 starts anew, 0x101 ends.
static size_t unpack(const uint8_t* in, size_t in_size, uint8_t* out, size_t out_size) {
    enum { FIRST = 0x102, LAST = 0x1000 };
    // A code is the text of the code before it and one byte more, so it is a
    // place in the output.
    typedef struct {
        uint32_t at;
        uint32_t length;
    } code_t;
    code_t* codes = ttp_alloc(LAST * sizeof(code_t));
    if (codes == NULL) {
        return 0;
    }
    uint32_t bits = 0, have = 0, width = 9, next = FIRST;
    size_t   pos = 0, done = 0;
    code_t   before = {0, 0};
    for (;;) {
        while (have < width && pos < in_size) {
            bits = bits << 8 | in[pos++];
            have += 8;
        }
        if (have < width) {
            break;
        }
        const uint32_t code = bits >> (have - width) & ((1u << width) - 1);
        have -= width;
        if (code == 0x100) {
            width  = 9;
            next   = FIRST;
            before = (code_t){0, 0};
            continue;
        }
        if (code == 0x101) {
            break;
        }
        if (before.length > 0 && next < LAST) {
            codes[next++] = (code_t){before.at, before.length + 1};
        }
        const code_t text = {(uint32_t)done, code < 0x100 ? 1 : (code < next ? codes[code].length : 0)};
        if (text.length == 0 || text.length > out_size - done) {
            break;
        }
        if (code < 0x100) {
            out[done] = (uint8_t)code;
        } else {
            // A byte at a time: the text can reach into itself.
            for (uint32_t i = 0; i < text.length; i++) {
                out[done + i] = out[codes[code].at + i];
            }
        }
        done += text.length;
        before = text;
        if (next == 1u << width && width < 12) {
            width++;
        }
    }
    free(codes);
    return done;
}

// The program inside a packed one, or the data as it was.
static uint8_t* unpack_program(uint8_t* data, size_t* size) {
    static const char packer[] = "ZIVpackED";
    if (*size < 0x400 || memcmp(data + 6, packer, sizeof(packer) - 1) != 0) {
        return data;
    }
    for (size_t i = 0x20; i < 0x400; i++) {
        // "MZ" and then the head of an .SQZ file: the size, and 1 for LZW.
        const uint8_t* h = data + i;
        if (h[0] != 'M' || h[1] != 'Z' || h[3] != 0x10) {
            continue;
        }
        const size_t full = (size_t)(h[2] & 15) << 16 | (size_t)h[5] << 8 | h[4];
        uint8_t*     out  = ttp_alloc(full + 1);
        if (out == NULL) {
            return data;
        }
        *size = unpack(h + 6, *size - i - 6, out, full);
        free(data);
        return out;
    }
    return data;
}

// The program in memory, when it is the release that this port knows.
static uint8_t* load_release(const release_t* r, const char* path) {
    size_t   size;
    uint8_t* data = read_file(path, &size);
    if (data != NULL) {
        data = unpack_program(data, &size);
        if (size == r->size && (data[r->at] | data[r->at + 1] << 8) == r->first) {
            return data;
        }
        free(data);
    }
    return NULL;
}

static void take_effects(const release_t* r, const uint8_t* data) {
    memcpy(effects, data + r->at + EFFECTS_AT, EFFECTS_SIZE);
    has_effects = true;
}

// From FOX.COM in the folder FOX next to the game's own.
static void effects_of_titus(void) {
    char        path[300];
    const char* dir = ttp_data_dir();
    const char* end = strrchr(dir, '/');
    if (end == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%.*s/FOX/FOX.COM", (int)(end - dir), dir);
    uint8_t* data = load_release(&releases[0], path);
    if (data != NULL) {
        take_effects(&releases[0], data);
        free(data);
    }
}

int tt_music_load(uint8_t** music, uint16_t* segment) {
    *music = NULL;
    for (size_t i = 0; i < sizeof(releases) / sizeof(releases[0]); i++) {
        const release_t* r = &releases[i];
        uint8_t*         data = load_release(r, r->file);
        if (data != NULL) {
            // The engine reads one word past the end of the last song's list.
            uint8_t* part = ttp_alloc(r->length + 4);
            if (part != NULL) {
                memcpy(part, data + r->at, r->length);
                memset(part + r->length, 0xFF, 4);
                if (r->effects) {
                    take_effects(r, data);
                } else {
                    effects_of_titus();
                }
                free(data);
                char line[80];
                snprintf(line, sizeof(line), "The music: from %s%s", r->file, r->effects ? "" : (has_effects ? ", the effects from FOX.COM" : ", no sound effects"));
                ttp_log(false, line);
                *music   = part;
                *segment = (uint16_t)r->segment;
                return (int)r->length;
            }
        }
        free(data);
    }
    ttp_log(false, "No music: there is no FOX.COM, MOKTAR.EXE or music.bin that this port knows");
    return -1;
}

const uint8_t* tt_music_effects(void) {
    return has_effects ? effects : NULL;
}
