/*
 * WavAlike - the wavetables and sampled waves made here, from a few numbers each.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waWaves.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "waWaves.h"

#define PER_OCTAVE      (4)
#define OCTAVES         (8)
#define SHORTEST        (4.0)         // a cycle's length, in samples
#define BEFORE          (2)           // kept either side of a cycle, for the reading between
#define AFTER           (3)
#define LOUD            (5600.0)      // rms, and no peak of the longest cycle past
#define PEAK            (30000.0)
#define SINES           (8192)
#define TAPS            (32)
#define PEAKS           (3)
#define SILENT          (-96.0)
#define WAVE_RATE       (44100.0)
#define WAVE_TOP        (18000.0)     // hertz: no harmonics of a sampled wave above it
#define WAVE_SECONDS    (0.35)
#define ZONE_STEP       (4)           // keys
#define ZONE_FIRST      (24)
#define ZONE_LAST       (108)
#define WAVE_LOUD       (0.016)       // rms: as loud as recordings of the kind

// notes §1: bars, a digit for each harmonic in 3 dB steps, or a slope and up to three peaks
typedef struct {
    double at, width, db;             // a harmonic (or hertz), octaves, height
} tPeak;

typedef struct {
    const char * name;
    const char * bars;
    double       slope;               // dB an octave
    int          every, first;        // only every so many, from this one
    tPeak        peak[PEAKS];
} tRecipe;

#define BARS(n, b)                      {n, b, 0, 1, 1, {{0, 0, 0}}}
#define SLOPE(n, s, e, f)               {n, NULL, s, e, f, {{0, 0, 0}}}
#define PEAKY(n, s, ...)                {n, NULL, s, 1, 1, {__VA_ARGS__}}
#define PEAKY_EVERY(n, s, e, f, ...)    {n, NULL, s, e, f, {__VA_ARGS__}}

/* *INDENT-OFF* */
static const tRecipe kTable[WA_TABLES] = {
    BARS("Organ 1", "8"),             BARS("Organ 2", "88"),              BARS("Organ 3", "7808"),            BARS("Organ 4", "888800080"),
    BARS("Organ 5", "88888808"),      BARS("Organ 6", "7778080808080000"), BARS("Organ 7", "77780708000700000"), BARS("Organ 8", "777808080808080"),
    BARS("Organ 9", "8888680070706060"), PEAKY("E Piano 1", -9, {1, 0.5, 4}, {3, 0.8, 5}), PEAKY("E Piano 2", -12, {3, 0.8, 9}, {13, 0.1, 30}), BARS("Tine", "800005"),
    BARS("Bar", "080000000000500"),   BARS("Bell", "080060000060002"),    SLOPE("Saw 1", -6, 1, 1),           PEAKY("Saw 2", -4, {8, 0.6, 4}),
    SLOPE("Harmonics 2", -3, 2, 1),   SLOPE("Harmonics 3", -3, 3, 1),     SLOPE("Harmonics 4", -3, 4, 1),     SLOPE("Harmonics 6", -3, 6, 1),
    BARS("Wire", "500000040607080000040050"), PEAKY("Dense", -3, {24, 1.5, 9}), SLOPE("Mellow", -14, 1, 1),   PEAKY("Hollow", -20, {9, 0.5, 60}),
    PEAKY("Flat 32", 0, {9, 0.6, 3}, {48, 0.6, -60}, {110, 1.0, -90}), PEAKY("Flat 64", 0, {9, 0.6, 3}, {96, 0.6, -60}, {200, 1.0, -90}),
    BARS("Box", "1870055043332211"),  BARS("Triplets", "888000088800000888000007770000066600000555"), PEAKY("Soft and Bright", -40, {1, 0.4, 20}, {40, 1.4, 190}),
    BARS("Clav", "88888880000077776666000005555444"), PEAKY("Digital 1", -12, {9, 0.2, 30}, {18, 0.15, 24}), PEAKY("Digital 2", -9, {2, 0.3, 6}, {7, 0.1, 21}, {13, 0.1, 27}),
    PEAKY("Digital 3", -10, {6, 0.15, 15}, {12, 0.1, 21}), SLOPE("Saw, No First", -5, 1, 2),                  BARS("Ice 1", "8807066005040400303"), PEAKY("Ice 2", -11, {7, 0.3, 21}, {13, 0.15, 24}),
    BARS("Soft Clav", "86504400003300022"), PEAKY_EVERY("Bright", 2, 2, 1, {10, 1.0, 6}),                     PEAKY("Throat", 0, {9, 0.5, 4}, {40, 1.0, -30}), SLOPE("Rounded", -13, 1, 1),
    PEAKY("Even", -1, {16, 1.0, -6}, {64, 1.5, -24}), BARS("FM Organ", "64578853603"),
    PEAKY_EVERY("Reso 1", -6, 2, 1, {12, 0.5, 20}), PEAKY("Reso 2", -9, {4, 0.7, 14}),                        PEAKY("Reso 3", -9, {6, 0.5, 20}, {40, 1.0, 12}), PEAKY("Reso 4", -1, {11, 0.7, 5}),
    PEAKY("Reso 5", -12, {1, 0.5, 2}, {14, 0.3, 42}), PEAKY("Reso 6", -14, {2, 0.6, 12}, {16, 0.4, 40}),      PEAKY("Reso 7", -20, {7, 0.6, 52}, {15, 0.2, 60}), PEAKY("Reso 8", -16, {4, 0.6, 30}, {15, 0.15, 50}),
    PEAKY("Reso 9", -24, {4, 0.3, 46}, {12, 0.25, 78}), PEAKY("Reso 10", -24, {2, 0.5, 22}, {13, 0.3, 78}),   PEAKY("Reso 11", -24, {2.5, 0.4, 28}, {16, 0.35, 88}), PEAKY("Reso 12", -30, {2, 0.6, 28}, {40, 0.5, 120}),
    PEAKY("Reso 13", -14, {1, 0.4, 0}, {8, 0.5, 40}), PEAKY("Reso 14", -12, {3, 0.7, 16}, {16, 0.3, 40}),     PEAKY("Reso 15", -30, {2, 0.7, 30}, {11, 0.3, 92}), PEAKY("Reso 16", -18, {1, 0.4, -4}, {7, 0.3, 48}),
    PEAKY("Reso 17", -30, {2.5, 0.4, 36}), PEAKY("Reso 18", -16, {2, 0.6, 14}, {12, 0.7, 40}),                BARS("Reso 19", "86430603040506040"), PEAKY("Reso 20", -6, {7, 0.5, 16}),
};
static const tRecipe kWave[WA_SWAVES] = {          // the peaks in hertz
    PEAKY("E Piano 1", -12, {300, 1.0, 8}, {2200, 0.5, 12}),  PEAKY("E Piano 2", -10, {500, 1.0, 9}, {3000, 0.7, 10}),  PEAKY("Grand 1", -9, {250, 1.2, 6}, {1800, 1.0, 5}),
    PEAKY("Grand 2", -8, {400, 1.2, 6}, {2600, 1.0, 7}),      PEAKY("Electric Grand", -8, {700, 0.8, 9}, {3500, 0.8, 6}), PEAKY("Clavinet 1", -5, {900, 0.7, 9}, {3800, 0.7, 8}),
    PEAKY("Clavinet 2", -4, {1400, 0.6, 10}, {5000, 0.8, 6}), PEAKY("Harpsichord 1", -2, {2500, 1.0, 8}, {6000, 0.8, 5}), PEAKY("Harpsichord 2", -1, {1600, 0.8, 7}, {4200, 0.9, 8}),
    BARS("Marimba", "8005000002"),                            BARS("Vibes", "800600000030"),                              PEAKY("Guitar 1", -8, {220, 0.6, 7}, {1200, 0.9, 6}),
    PEAKY("Guitar 2", -6, {450, 0.8, 7}, {2800, 0.8, 6}),     PEAKY("Distorted Guitar", -3, {900, 0.9, 8}, {3000, 0.7, 9}), PEAKY("Electric Bass 1", -11, {180, 1.0, 6}, {900, 0.7, 6}),
    PEAKY("Electric Bass 2", -8, {350, 1.0, 6}, {1800, 0.8, 7}), PEAKY("Acoustic Bass", -13, {120, 0.9, 7}, {700, 0.8, 5}), PEAKY("Violin", -5, {500, 0.6, 7}, {1100, 0.5, 6}, {3000, 0.7, 9}),
    PEAKY("Cello", -6, {250, 0.6, 6}, {600, 0.6, 5}, {2300, 0.7, 7}), PEAKY("Tenor Sax", -6, {600, 0.6, 9}, {1300, 0.5, 7}, {3000, 0.6, 5}), PEAKY_EVERY("Clarinet", -7, 2, 1, {1500, 0.7, 7}, {3600, 0.6, 5}),
    PEAKY("Accordion", -4, {800, 0.8, 5}, {2200, 0.8, 6}),
};
/* *INDENT-ON* */

static float gSine[SINES];

static void sines_make(void) {
    for (int i = SINES - 1; (gSine[1] == 0.0f) && (i > 0); i--) {
        gSine[i] = (float)sin(2.0 * M_PI * i / SINES);
    }
}

const char * wa_table_name(int i) {
    return kTable[i].name;
}

const char * wa_swave_name(int i) {
    return kWave[i].name;
}

static double strength(const tRecipe * r, int harmonic, double first) {   // first: where harmonic 1 lies on the peaks' scale
    double db = SILENT;

    if (r->bars != NULL) {
        int bar = (harmonic <= (int)strlen(r->bars)) ? (r->bars[harmonic - 1] - '0') : 0;

        db = (bar > 0) ? ((bar - 8) * 3.0) : SILENT;
    } else if ((harmonic >= r->first) && (((harmonic - r->first) % r->every) == 0)) {
        db = r->slope * log2(harmonic);

        for (int i = 0; i < PEAKS; i++) {
            if (r->peak[i].width > 0.0) {
                double off = log2(harmonic * first / r->peak[i].at) / r->peak[i].width;

                db += r->peak[i].db * exp(-off * off);
            }
        }

        db = fmin(db, 24.0);
    }
    return (db <= SILENT) ? 0.0 : pow(10.0, db / 20.0);
}

// ---- Tables ----------------------------------------------------------------------------------------------------

static tWaTable * table_new(const int * size, int count) {
    tWaTable * t = calloc(1, sizeof(tWaTable));
    size_t     n = 0;

    for (int i = 0; (t != NULL) && (i < count); i++) {
        t->start[i] = (uint32_t)(n + BEFORE);
        t->size[i]  = (uint32_t)size[i];
        n          += (size_t)size[i] + BEFORE + AFTER;
    }

    if (t != NULL) {
        t->count = count;
        t->used  = n;
        t->data  = calloc(n, sizeof(int16_t));
    }

    if ((t != NULL) && (t->data == NULL)) {
        free(t);
        t = NULL;
    }
    return t;
}

static void store(tWaTable * t, int cycle, const double * y, double scale) {
    int       n = (int)t->size[cycle];
    int16_t * d = t->data + t->start[cycle];

    for (int i = -BEFORE; i < n + AFTER; i++) {
        double v = y[((i % n) + n) % n] * scale;

        d[i] = (int16_t)lrint(fmax(-32767.0, fmin(32767.0, v)));
    }
}

tWaTable * wa_table_make(int index) {   // notes §1
    const tRecipe * r     = &kTable[index];
    const int       count = (OCTAVES * PER_OCTAVE) + 1;
    int             size[WA_CYCLES];
    double *        y     = calloc((size_t)(SHORTEST * 256 * WA_FINER) + 16, sizeof(double));
    tWaTable *      t;
    double          scale = 0.0;

    for (int i = 0; i < count; i++) {
        size[i] = (int)lround(SHORTEST * WA_FINER * exp2((double)i / PER_OCTAVE));
    }

    t = table_new(size, count);
    sines_make();

    for (int i = count - 1; (t != NULL) && (y != NULL) && (i >= 0); i--) {   // the longest first: it sets the level
        int    n = size[i], most = (n / WA_FINER / 2) - 1;
        double peak = 0.0, sum = 0.0;

        memset(y, 0, (size_t)n * sizeof(double));

        for (int h = 1; h <= ((most < 1) ? 1 : most); h++) {
            double   a = strength(r, h, 1.0);
            uint32_t by = (uint32_t)((4294967296.0 * h) / n), p = 0;

            for (int k = 0; (a > 0.0) && (k < n); k++, p += by) {
                y[k] += a * gSine[p >> 19];
            }
        }

        for (int k = 0; k < n; k++) {
            peak = fmax(peak, fabs(y[k]));
            sum += y[k] * y[k];
        }

        scale = (scale == 0.0) ? fmin(PEAK / fmax(peak, 1e-9), LOUD / fmax(sqrt(sum / n), 1e-9)) : scale;
        store(t, i, y, fmin(scale, 32000.0 / fmax(peak, 1e-9)));
    }

    free(y);
    return t;
}

tWaTable * wa_table_from(const tWaCycles * from) {   // notes §2
    int             size[WA_CYCLES];
    int             longest = 0;
    const int16_t * x       = from->sample;
    tWaTable *      t;
    double *        y;

    for (int i = 0; i < from->count; i++) {
        size[i] = from->length[i] * WA_FINER;
        longest = (size[i] > longest) ? size[i] : longest;
    }

    t = table_new(size, from->count);
    y = calloc((size_t)longest + 1, sizeof(double));

    for (int i = 0; (t != NULL) && (y != NULL) && (i < from->count); i++) {
        int n = from->length[i];

        for (int k = 0; k < size[i]; k++) {
            double f = (double)(k % WA_FINER) / WA_FINER, sum = 0.0;

            for (int j = 0; j < TAPS; j++) {
                double d  = f + (TAPS / 2 - 1) - j;
                double w  = (fabs(d) >= TAPS / 2) ? 0.0 : (0.5 + (0.5 * cos(M_PI * d / (TAPS / 2))));
                double s  = (fabs(d) < 1e-9) ? 1.0 : (sin(M_PI * d) / (M_PI * d));
                int    at = ((k / WA_FINER) + j - (TAPS / 2 - 1)) % n;

                sum += w * s * x[(at < 0) ? (at + n) : at];
            }

            y[k] = sum;
        }

        store(t, i, y, 1.0);
        x += n;
    }

    free(y);
    return t;
}

void wa_table_free(tWaTable * t) {
    if (t != NULL) {
        free(t->data);
        free(t);
    }
}

int wa_table_cycle(const tWaTable * t, double length) {
    int best = 0;

    for (int i = 1; (i < t->count) && ((double)t->size[i] <= (length * WA_FINER * 1.0001)); i++) {
        best = i;
    }

    return best;
}

// ---- Sampled waves - notes §3 ----------------------------------------------------------------------------------

static bool zone_make(const tRecipe * r, int root, int index, tWaRecording * out) {
    double   hertz  = 440.0 * exp2((root - 69) / 12.0);
    int      cycles = (int)ceil(WAVE_SECONDS * hertz);
    uint32_t frames = (uint32_t)lround(cycles * WAVE_RATE / hertz);
    double   sum    = 0.0;
    float *  y      = calloc(frames, sizeof(float));
    uint32_t hash   = (uint32_t)((index + 1) * 2654435761u);

    *out = (tWaRecording){
        .data = y, .channels = 1, .frames = frames, .looped = true, .rate = frames * hertz / cycles, .root = root, .gain = 1.0f, .top = root + (ZONE_STEP / 2) - 1
    };

    for (int h = 1; (y != NULL) && (h * hertz < WAVE_TOP); h++) {
        double   a  = strength(r, h, hertz);
        int      by = (h * cycles) + ((h > 1) ? ((int)((hash = (hash * 1664525u) + 1013904223u) >> 16) % 3) - 1 : 0);   // a little out of tune: it moves
        uint32_t step = (uint32_t)((4294967296.0 * by) / frames), p = hash;

        for (uint32_t k = 0; (a > 1e-4) && (k < frames); k++, p += step) {
            y[k] += (float)a * gSine[p >> 19];
        }
    }

    for (uint32_t k = 0; (y != NULL) && (k < frames); k++) {
        sum += (double)y[k] * y[k];
    }

    for (uint32_t k = 0; (y != NULL) && (k < frames); k++) {
        y[k] *= (float)(WAVE_LOUD / fmax(sqrt(sum / frames), 1e-9));
    }

    return y != NULL;
}

tWaInst * wa_swave_make(int index) {
    tWaRecording zone[((ZONE_LAST - ZONE_FIRST) / ZONE_STEP) + 1];
    int          count = 0;

    sines_make();

    for (int root = ZONE_FIRST; root <= ZONE_LAST; root += ZONE_STEP) {
        if (zone_make(&kWave[index], root, index, &zone[count])) {
            count++;
        }
    }

    if (count > 0) {
        zone[count - 1].top = WA_KEYS - 1;
    }
    return wa_inst_build(zone, count);
}
