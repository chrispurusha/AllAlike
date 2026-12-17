/*
 * VoyAlike - an offline renderer: the plug-in's engine playing a sound into a WAV.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Renders notes through the plug-in's own engine, offline: a Voyager Panel Dump or Single Preset Dump (or one of the
// plug-in's sounds) loaded, the notes held, a 32-bit float WAV written at the plug-in's own level.
// usage: vyrender <sound.syx|-> <note> <hold_s> <tail_s> <out.wav> [rate] [title=plain ...]   ("-" keeps the defaults)
//        <note> may be a chord, "48,52,55", or a sequence of note:start:length in seconds, "48:0:0.4,60:0.6:0.15"
//        (with a sequence, hold_s is the length before the tail)
//        a title is the parameter's, matched without case or spaces: osc1level=16383 modwheel=0
//        ext=<file.wav> plays a mono WAV (16/24/32-bit integer or 32-bit float, the render's rate) into the side-chain,
//        the External channel's and osc 3 EXT's input, from the render's first sample (vyPlugin notes §65, §95)
//        stereo writes both outputs (left, right); without it the WAV is the left output alone
//        vel=N sets the notes' velocity, 1-127 (default 100)
//        @T:title=plain sets a parameter T seconds after the first note, to the block: @0.5:touchgate=1 @0.5:touchx=12000
// Build: tools/do-vyrender
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibPlugin.h"
#include "vyParams.h"
#include "vyPatch.h"
#include "vyVoyager.h"

// The wrapper's half of the contract; the engine does not need it offline.
static void offline_param_edited(void * inst, uint32_t id, double normalized) {
    (void)inst;
    (void)id;
    (void)normalized;
}

static const tSynthLibPluginFormat kOfflineFormat = {
    .paramEdited = offline_param_edited,
};

// "Osc 1 Level" and "osc1level" are the same parameter
static bool title_matches(const char * title, const char * key, size_t keyLen) {
    size_t k = 0;

    for (const char * t = title; *t != '\0'; t++) {
        if (*t == ' ') {
            continue;
        }

        if ((k >= keyLen) || (tolower((unsigned char)*t) != tolower((unsigned char)key[k]))) {
            return false;
        }
        k++;
    }

    return k == keyLen;
}

// The parameter "title=plain" names, kVyParamCount if none, and its normalized value
static uint32_t parse_override(const char * arg, double * normalized) {
    const char * eq = strchr(arg, '=');

    for (uint32_t i = 0; (eq != NULL) && (i < kVyParamCount); i++) {
        if (title_matches(gVyParams[i].title, arg, (size_t)(eq - arg))) {
            double span = gVyParams[i].plainMax - gVyParams[i].plainMin;

            *normalized = (span > 0.0) ? ((atof(eq + 1) - gVyParams[i].plainMin) / span) : 0.0;
            return i;
        }
    }

    return kVyParamCount;
}

static bool apply_override(double values[kVyParamCount], const char * arg) {
    double   v = 0.0;
    uint32_t i = parse_override(arg, &v);

    if (i < kVyParamCount) {
        values[i] = v;
    }
    return i < kVyParamCount;
}

// A mono (or the first channel of a) WAV, as floats; NULL if it is not one this reads
static float * read_wav(const char * path, size_t * count) {
    FILE *        f = fopen(path, "rb");
    unsigned char h[12], ck[8];
    uint16_t      fmt = 0, channels = 0, bits = 0;
    float *       x = NULL;

    *count = 0;

    if ((f == NULL) || (fread(h, 1, 12, f) != 12) || (memcmp(h, "RIFF", 4) != 0) || (memcmp(h + 8, "WAVE", 4) != 0)) {
        if (f != NULL) {
            fclose(f);
        }
        return NULL;
    }

    while (fread(ck, 1, 8, f) == 8) {
        uint32_t len = (uint32_t)ck[4] | ((uint32_t)ck[5] << 8) | ((uint32_t)ck[6] << 16) | ((uint32_t)ck[7] << 24);

        if (memcmp(ck, "fmt ", 4) == 0) {
            unsigned char b[16];

            if (fread(b, 1, 16, f) != 16) {
                break;
            }
            fmt      = (uint16_t)(b[0] | (b[1] << 8));
            channels = (uint16_t)(b[2] | (b[3] << 8));
            bits     = (uint16_t)(b[14] | (b[15] << 8));
            fseek(f, (long)len - 16, SEEK_CUR);
        } else if (memcmp(ck, "data", 4) == 0) {
            size_t          bytes = (size_t)bits / 8;
            size_t          n     = (channels > 0) && (bytes > 0) ? len / (bytes * channels) : 0;
            unsigned char * raw   = malloc(len);
            size_t          i     = 0;

            x = calloc(n + 1, sizeof(float));

            if ((raw == NULL) || (x == NULL) || (fread(raw, 1, len, f) != len)) {
                free(raw);
                free(x);
                x = NULL;
                break;
            }

            for (i = 0; i < n; i++) {
                const unsigned char * s = raw + (i * bytes * channels);

                if ((fmt == 3) && (bits == 32)) {
                    memcpy(&x[i], s, 4);
                } else if (bits == 32) {
                    x[i] = (float)((int32_t)((uint32_t)s[0] | ((uint32_t)s[1] << 8) | ((uint32_t)s[2] << 16) | ((uint32_t)s[3] << 24)) / 2147483648.0);
                } else if (bits == 24) {
                    x[i] = (float)((int32_t)(((uint32_t)s[0] << 8) | ((uint32_t)s[1] << 16) | ((uint32_t)s[2] << 24)) / 2147483648.0);
                } else if (bits == 16) {
                    x[i] = (float)((int16_t)(s[0] | (s[1] << 8)) / 32768.0);
                }
            }

            free(raw);
            *count = n;
            break;
        } else {
            fseek(f, (long)len + (long)(len & 1), SEEK_CUR);
        }
    }
    fclose(f);
    return x;
}

// x holds n frames of ch interleaved channels; 32-bit float, unscaled: the plug-in's float output may pass full scale
static void write_wav(const char * path, const float * x, size_t n, uint16_t ch, int rate) {
    FILE *   f = fopen(path, "wb");
    uint32_t dataBytes = (uint32_t)(n * 4 * ch), riff = 36 + dataBytes, fmtLen = 16, rate32 = (uint32_t)rate, byteRate = rate32 * 4 * ch;
    uint16_t ieee = 3, align = (uint16_t)(4 * ch), bits = 32;

    fwrite("RIFF", 1, 4, f);
    fwrite(&riff, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmtLen, 4, 1, f);
    fwrite(&ieee, 2, 1, f);
    fwrite(&ch, 2, 1, f);
    fwrite(&rate32, 4, 1, f);
    fwrite(&byteRate, 4, 1, f);
    fwrite(&align, 2, 1, f);
    fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&dataBytes, 4, 1, f);
    fwrite(x, sizeof(float), n * ch, f);
    fclose(f);
}

// a Panel Dump, a Single Preset Dump, or one of the plug-in's own sounds
static bool load_sound(const char * path, double values[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    static uint8_t data[VY_VOYAGER_BANK_LENGTH];
    FILE *         f   = fopen(path, "rb");
    size_t         len = 0;

    if (f != NULL) {
        len = fread(data, 1, sizeof(data), f);
        fclose(f);
    }
    return vy_voyager_from_panel(data, len, values, name) || vy_voyager_from_single(data, len, values, name)
           || vy_patch_load_file(path, values, name);
}

int main(int argc, char ** argv) {
    if (argc < 6) {
        fprintf(stderr, "usage: vyrender <sound.syx|-> <note> <hold_s> <tail_s> <out.wav> [rate] [title=plain ...]\n");
        return 2;
    }
    synthlib_plugin_set_format(&kOfflineFormat);
    const tSynthLibPluginDesc * d                              = &synthlib_plugin_variants()->variants[0];
    int                         notes[32], noteCount = 0;
    double                      starts[32], lengths[32];
    float                       velocity                       = 100.0f / 127.0f; // "48" or a chord, "48,52,55"

    bool                        sequence                       = (strchr(argv[2], ':') != NULL);

    for (char * tok = strtok(argv[2], ","); (tok != NULL) && (noteCount < 32); tok = strtok(NULL, ",")) {
        char * c1 = strchr(tok, ':');

        notes[noteCount]   = atoi(tok);
        starts[noteCount]  = (c1 != NULL) ? atof(c1 + 1) : 0.0;
        lengths[noteCount] = ((c1 != NULL) && (strchr(c1 + 1, ':') != NULL)) ? atof(strchr(c1 + 1, ':') + 1) : -1.0;
        noteCount++;
    }

    int                         note                           = notes[0];
    double                      hold = atof(argv[3]), tail = atof(argv[4]);
    int                         rate                           = (argc > 6) ? atoi(argv[6]) : 48000;
    void *                      inst                           = d->cb.create(d);
    tSynthLibSetup              setup                          = {.sampleRate = rate, .maxFrames = 256, .offline = true};
    double                      values[kVyParamCount];
    char                        name[VY_SOUND_NAME_LENGTH + 1] = "defaults";

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        values[i] = gVyParams[i].defaultNormalized;
    }

    values[kVyParamHeadroom]   = 2.0 / 7.0; // -6 dB, the level every comparison was made at (vyPlugin notes §19)
    values[kVyParamOversample] = 0.5;       // 2x, as every comparison was made (vyPlugin notes §33); oversampling=2 for 4x

    if ((strcmp(argv[1], "-") != 0) && !load_sound(argv[1], values, name)) {
        fprintf(stderr, "not a Voyager dump or a VoyAlike sound: %s\n", argv[1]);
        return 1;
    }
    float *                     ext                            = NULL;
    size_t                      extCount                       = 0;
    uint16_t                    channels                       = 1;

    double                      atTime[64], atValue[64];
    uint32_t                    atId[64];
    int                         atCount                        = 0;

    for (int a = 7; a < argc; a++) {
        if ((argv[a][0] == '@') && (strchr(argv[a], ':') != NULL) && (atCount < 64)) {   // a change during the render
            atId[atCount]     = parse_override(strchr(argv[a], ':') + 1, &atValue[atCount]);

            if (atId[atCount] >= kVyParamCount) {
                fprintf(stderr, "no parameter for %s\n", argv[a]);
                return 2;
            }
            atTime[atCount++] = atof(argv[a] + 1);
            continue;
        }

        if (strncmp(argv[a], "ext=", 4) == 0) {             // the side-chain's signal
            ext = read_wav(argv[a] + 4, &extCount);

            if (ext == NULL) {
                fprintf(stderr, "cannot read %s\n", argv[a] + 4);
                return 3;
            }
            continue;
        }

        if (strcmp(argv[a], "stereo") == 0) {
            channels = 2;
            continue;
        }

        if (strncmp(argv[a], "vel=", 4) == 0) {             // the notes' velocity, 1..127 (default 100)
            velocity = (float)atof(argv[a] + 4) / 127.0f;
            continue;
        }

        if (!apply_override(values, argv[a])) {
            fprintf(stderr, "no parameter for %s\n", argv[a]);
            return 2;
        }
    }

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        // not Program or Bank: setting them IS a program change, which would load P001 over the sound under test
        if ((i != kVyParamProgram) && (i != kVyParamBank)) {
            d->cb.setParam(inst, i, values[i]);
        }
    }

    d->cb.prepare(inst, &setup);
    d->cb.setActive(inst, true);

    size_t  total = (size_t)((0.1 + hold + tail) * rate), on = (size_t)(0.1 * rate), off = on + (size_t)(hold * rate);
    float * interleaved = calloc(total * channels, sizeof(float));
    float   left[256], right[256];
    float * outs[2]     = {left, right};

    for (size_t at = 0; at < total; at += 256) {
        uint32_t frames = (uint32_t)((total - at) < 256 ? (total - at) : 256);

        for (int n = 0; n < noteCount; n++) {
            size_t nOn  = sequence ? (on + (size_t)(starts[n] * rate)) : on;
            size_t nOff = sequence ? (nOn + (size_t)(lengths[n] * rate)) : off;

            if ((at <= nOn) && (nOn < at + frames)) {
                d->cb.noteOn(inst, 0, (uint8_t)notes[n], velocity, (uint32_t)(nOn - at));
            }

            if ((at <= nOff) && (nOff < at + frames)) {
                d->cb.noteOff(inst, 0, (uint8_t)notes[n], 0.0f, (uint32_t)(nOff - at));
            }
        }

        for (int c = 0; c < atCount; c++) {   // each @ change sets only the parameter it names
            size_t when = on + (size_t)(atTime[c] * rate);

            if ((at <= when) && (when < at + frames)) {
                d->cb.setParam(inst, atId[c], atValue[c]);
            }
        }

        float         extBlock[256];
        const float * ins[2] = {extBlock, extBlock};

        for (uint32_t k = 0; k < frames; k++) {
            extBlock[k] = ((ext != NULL) && ((at + k) < extCount)) ? ext[at + k] : 0.0f;
        }

        d->cb.process(inst, (ext != NULL) ? ins : NULL, (ext != NULL) ? 2 : 0, outs, 2, frames, NULL);

        for (uint32_t k = 0; k < frames; k++) {
            for (uint16_t c = 0; c < channels; c++) {
                interleaved[((at + k) * channels) + c] = outs[c][k];
            }
        }
    }

    write_wav(argv[5], interleaved, total, channels, rate);
    printf("%s: \"%s\" note %d, %.2f s\n", argv[5], name, note, (double)total / rate);
    d->cb.destroy(inst);
    free(interleaved);
    free(ext);
    return 0;
}
