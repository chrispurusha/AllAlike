/*
 * Restrike - checks of the engine without a host: see do-test.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/rsTest.md

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "samplerSample.h"
#include "rsLearn.h"
#include "rsSounds.h"
#include "rsVoice.h"

#define RATE    (48000)

static int gWrong;

static void check(const char * what, double got, double least, double most) {
    bool right = (got >= least) && (got <= most);

    printf("%-66s %9.3f  %s\n", what, got, right ? "right" : "WRONG");
    gWrong += right ? 0 : 1;
}

static double now(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (t.tv_nsec * 1e-9);
}

static void write_wav(const char * path, const float * l, const float * r, uint32_t n) {
    FILE *   f = fopen(path, "wb");
    uint32_t bytes = n * 4u, v;
    uint16_t s;

    if (f == NULL) {
        return;
    }
    fwrite("RIFF", 1, 4, f);
    v = bytes + 36u;
    fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    v = 16;
    fwrite(&v, 4, 1, f);
    s = 1;
    fwrite(&s, 2, 1, f);
    s = 2;
    fwrite(&s, 2, 1, f);
    v = RATE;
    fwrite(&v, 4, 1, f);
    v = RATE * 4;
    fwrite(&v, 4, 1, f);
    s = 4;
    fwrite(&s, 2, 1, f);
    s = 16;
    fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&bytes, 4, 1, f);

    for (uint32_t i = 0; i < n; i++) {
        int16_t x[2] = {(int16_t)lrintf(fminf(fmaxf(l[i], -1.0f), 1.0f) * 32767.0f), (int16_t)lrintf(fminf(fmaxf(r[i], -1.0f), 1.0f) * 32767.0f)};

        fwrite(x, 2, 2, f);
    }

    fclose(f);
}

static tRsHit plain(const tRsModel * m) {
    return (tRsHit){
        .model = m, .velocity = 1.0f, .spread = 1.0f, .decay = 1.0f, .noiseDecay = 1.0f, .body = 1.0f, .noise = 1.0f, .level = 1.0f, .bendMs = 50.0f
    };
}

static uint32_t gSeed = 0x2545F491u;

static uint32_t render(const tRsHit * h, double rate, float * l, float * r, uint32_t most) {
    static tRsEngine e;
    uint32_t         n = 0;

    rs_engine_init(&e, rate);
    e.seed = gSeed;
    rs_engine_hit(&e, h);
    memset(l, 0, most * sizeof(float));
    memset(r, 0, most * sizeof(float));

    while ((n < most) && rs_engine_render(&e, l + n, r + n, ((most - n) < 256u) ? (most - n) : 256u)) {
        n += 256u;
    }
    return (n < most) ? n : most;
}

static float rnd(void) {
    static uint32_t s = 77u;

    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return ((float)s / 2147483648.0f) - 1.0f;
}

static bool finite_all(const float * x, uint32_t n, float * peak) {
    *peak = 0.0f;

    for (uint32_t i = 0; i < n; i++) {
        if (!isfinite(x[i])) {
            return false;
        }
        *peak = fmaxf(*peak, fabsf(x[i]));
    }

    return true;
}

static void known(void) {
    static float        x[RATE * 2];
    static tRsModel     m;
    static const double kHz[5] = {183.0, 291.0, 424.5, 1311.0, 5210.0}, kMs[5] = {600.0, 420.0, 300.0, 200.0, 120.0}, kLevel[5] = {0.5, 0.3, 0.2, 0.1, 0.05};
    char                error[200];
    float               off = 0.0f;
    double              hz = 0.0, ms = 0.0, level = 0.0;

    for (int i = 0; i < RATE; i++) {                             // five modes and a short hiss
        x[i] = 0.1f * rnd() * expf(-(float)i / 500.0f);

        for (int k = 0; k < 5; k++) {
            x[i] += (float)(kLevel[k] * sin((6.283185307 * kHz[k] * i / RATE) + (0.7 * k)) * pow(10.0, -3.0 * i * 1000.0 / (RATE * kMs[k])));
        }
    }

    check("five modes and a hiss: learnt", rs_learn(x, x, RATE, RATE, "five", NULL, &m, &off, error, sizeof(error)) ? 1 : 0, 1, 1);
    check("    modes found", m.modes, 5, 12);

    for (int k = 0; k < 5; k++) {
        int near = 0;

        for (int j = 1; j < m.modes; j++) {
            near = (fabs(m.mode[j].hz - kHz[k]) < fabs(m.mode[near].hz - kHz[k])) ? j : near;
        }

        hz    = fmax(hz, 100.0 * fabs((m.mode[near].hz / kHz[k]) - 1.0));
        ms    = fmax(ms, 100.0 * fabs((m.mode[near].ms / kMs[k]) - 1.0));
        level = fmax(level, fabs(20.0 * log10((m.mode[near].level / m.mode[0].level) / (kLevel[k] / kLevel[0]))));
    }

    check("    pitches off by at most, per cent", hz, 0.0, 0.1);
    check("    falls off by at most, per cent", ms, 0.0, 6.0);
    check("    levels off by at most, dB", level, 0.0, 0.7);
    check("    the whole off by, dB", off, 0.0, 2.0);

    for (int i = 0; i < (2 * RATE); i++) {                        // a kick: 200 Hz falling to 50
        double t = (double)i / RATE, turn = 6.283185307 * ((50.0 * t) + (150.0 * 0.03 * (1.0 - exp(-t / 0.03))));

        x[i] = (float)(0.8 * sin(turn) * exp(-t / 0.15));
    }

    check("a kick: learnt", rs_learn(x, x, 2 * RATE, RATE, "kick", NULL, &m, &off, error, sizeof(error)) ? 1 : 0, 1, 1);
    check("    its fall, semitones", m.bend[0], 15.0, 30.0);
    check("    its loudest mode, Hz", m.mode[0].hz, 48.0, 52.0);
    check("    the whole off by, dB", off, 0.0, 5.0);

    for (int i = 0; i < RATE; i++) {
        x[i] = 0.5f * rnd() * expf(-(float)i / 6000.0f);
    }

    check("plain noise: learnt", rs_learn(x, x, RATE, RATE, "noise", NULL, &m, &off, error, sizeof(error)) ? 1 : 0, 1, 1);
    check("    modes found in it", m.modes, 0, 3);
    check("    the whole off by, dB", off, 0.0, 3.6);

    memset(x, 0, sizeof(x));
    check("silence is refused", rs_learn(x, x, RATE, RATE, "none", NULL, &m, &off, error, sizeof(error)) ? 1 : 0, 0, 0);
    x[10] = 0.5f;
    check("one click is not", rs_learn(x, x, RATE, RATE, "click", NULL, &m, &off, error, sizeof(error)) ? 1 : 0, 1, 1);
}

// Our own sounds, learnt from a hit of each: how much further off than the same sound struck again - part k of n
static void again(int part, int parts) {
    static float    l[RATE * 8], r[RATE * 8];
    static tRsModel m, back;
    char            error[200];
    double          worst = -9.0;
    int             far   = 0;

    for (int i = part; i < rs_sound_count(); i += parts) {
        float    off    = 99.0f;

        rs_sound_make(i, &m);
        tRsHit   h      = plain(&m);
        uint32_t n      = render(&h, RATE, l, r, RATE * 8);

        if (!rs_learn(l, r, n, RATE, m.name, NULL, &back, &off, error, sizeof(error))) {
            printf("%s: %s\n", m.name, error);
        }
        float    itself = rs_learn_compare(l, r, n, RATE, &m);

        printf("    %-20s %2d modes to %2d, %5.2f dB off, %5.2f dB when struck again, bend %.1f: %.1f\n", m.name, m.modes, back.modes, off, itself, m.bend[0], back.bend[0]);
        worst = fmax(worst, off - itself);
        far  += ((off - itself) > 2.7) ? 1 : 0;
    }

    check("our own sounds learnt again: further off than that by at most", worst, -9.0, 7.0);      // notes §3
    check("    ... and how many of these by more than 2.7 dB", far, 0, 2);
}

static void sound_checks(void) {
    static float     l[RATE * 10], r[RATE * 10], l2[RATE * 10], r2[RATE * 10];
    static tRsModel  m[2];
    static tRsEngine e;
    float            peak, top = 0.0f, low = 9.0f, rateOff = 0.0f;
    bool             good = true;

    for (int i = 0; i < rs_sound_count(); i++) {
        rs_sound_make(i, &m[0]);
        tRsHit   h    = plain(&m[0]);
        uint32_t n    = render(&h, RATE, l, r, RATE * 10);

        bool     ends = finite_all(l, n, &peak) && (n < (RATE * 10)) && rs_model_sound(&m[0]);

        if (!ends || (peak > 1.2f)) {
            printf("    %s: %u frames, peak %.2f\n", m[0].name, n, (double)peak);
        }
        good = good && ends;
        top  = fmaxf(top, peak);
        low  = fminf(low, peak);
        double   a = 0.0, b = 0.0;

        for (uint32_t take = 0; take < 12; take++) {
            gSeed = 1000u + (take * 7919u);
            n     = render(&h, RATE, l, r, RATE);

            for (uint32_t k = 0; k < n; k++) {
                a += (double)l[k] * l[k];
            }

            n     = render(&h, 96000.0, l2, r2, RATE * 2);

            for (uint32_t k = 0; k < n; k++) {
                b += (double)l2[k] * l2[k] * 0.5;
            }
        }

        if (fabs(10.0 * log10(b / a)) > 1.0) {
            printf("    %s: %.2f dB\n", m[0].name, 10.0 * log10(b / a));
        }
        rateOff = fmaxf(rateOff, fabsf((float)(10.0 * log10(b / a))));
    }

    check("every sound ends, and is a number throughout", good ? 1 : 0, 1, 1);
    check("    the loudest peak", top, 0.4, 1.2);
    check("    the softest peak", low, 0.2, 1.0);
    check("    at 96 kHz, louder or softer by at most, dB", rateOff, 0.0, 1.2);

    good = true;
    srand(5);
    rs_engine_init(&e, 44100.0);

    for (int i = 0; i < 4000; i++) {                               // anything, at any time
        float block[2][256] = {{0.0f}};

#define ANY(a, b)    ((a) + (((b) - (a)) * (float)rand() / (float)RAND_MAX))
        if ((i % 3) == 0) {
            rs_sound_make(rand() % rs_sound_count(), &m[0]);
            rs_sound_make(rand() % rs_sound_count(), &m[1]);
            tRsHit h = {
                .model = &m[0],   .other  = ((rand() % 2) == 0) ? &m[1] : NULL, .morph  = ANY(0,                                    1), .velocity = ANY(0,    1), .tune       = ANY(-24,  24),
                .bend  = ANY(-24, 24), .bendMs = ANY(2,                  1000), .spread = ANY(0.5f,                              1.5f), .decay    = ANY(0.1f, 4), .noiseDecay = ANY(0.1f,  4),
                .body  = ANY(0, 1), .noise = ANY(0,                           1), .snap = ANY(-12,                                 12), .tone     = ANY(-6,   6), .touch      = ANY(0,     1),.human= ANY(0, 2),
                .pan   = ANY(-1, 1), .level = ANY(0,                           1), .pad = (uint8_t)(rand() % 8), .choke = (uint8_t)(rand() % 3),.wait     = (uint32_t)(rand() % 256)
            };

            rs_engine_hit(&e, &h);
        }
        (void)rs_engine_render(&e, block[0], block[1], (uint32_t)(1 + (rand() % 256)));
        good = good && finite_all(block[0], 256, &peak) && (peak < 60.0f) && finite_all(block[1], 256, &peak);
    }

    check("four thousand blocks of anything", good ? 1 : 0, 1, 1);
    rs_sound_make(0, &m[0]);
    tRsHit h = plain(&m[0]);

    h.pan = -1.0f;
    (void)render(&h, RATE, l, r, RATE);
    (void)finite_all(r, RATE, &peak);
    check("panned hard left, what is on the right", peak, 0.0, 0.0001);
}

static void speed(void) {
    static float     l[512], r[512];
    static tRsModel  m;
    static tRsEngine e;
    double           worst = 0.0;

    for (int i = 0; i < rs_sound_count(); i++) {
        rs_engine_init(&e, RATE);
        rs_sound_make(i, &m);
        m.alike = 0.5f;
        tRsHit h    = plain(&m);

        for (int k = 0; k < 16; k++) {
            rs_engine_hit(&e, &h);
        }

        double from = now();

        for (int k = 0; k < 20; k++) {
            (void)rs_engine_render(&e, l, r, 512);
        }

        worst   = fmax(worst, 100.0 * (now() - from) / (20.0 * 512.0 / RATE));
    }

    printf("sixteen wide voices at once, the dearest sound: %.1f %% of a core\n", worst);
}

static int learn(int count, char ** path) {                       // learn <out folder> <files>: ours beside each
    static float l[RATE * 10], r[RATE * 10];

    for (int i = 1; i < count; i++) {
        char             error[300] = "", out[2048];
        tSamplerSample * s    = sampler_sample_load(path[i], error, sizeof(error));
        static tRsModel  m;
        float            off  = 0.0f;
        double           from = now();
        const char *     name = (strrchr(path[i], '/') != NULL) ? (strrchr(path[i], '/') + 1) : path[i];

        if ((s == NULL) || !rs_learn(s->data[0], s->data[1], s->frames, s->rate, name, NULL, &m, &off, error, sizeof(error))) {
            printf("%-40s %s\n", name, error);
            continue;
        }
        double           took = now() - from;
        tRsHit           h    = plain(&m);
        uint32_t         n    = render(&h, RATE, l, r, RATE * 10);

        snprintf(out, sizeof(out), "%s/%s", path[0], name);
        write_wav(out, l, r, n);
        printf("%-40.40s %5.2f dB off, %2d modes, bend %5.1f st, swell %5.1f, attack %4.1f, sides %.2f, %.2f s long, took %.1f s\n", name, off, m.modes, m.bend[0], m.swell[0], m.attack, m.alike,
               s->frames / s->rate, took);
        sampler_sample_free(s);
    }

    return 0;
}

int main(int argc, char ** argv) {
    if ((argc > 3) && (strcmp(argv[1], "learn") == 0)) {
        return learn(argc - 2, argv + 2);
    }

    if ((argc > 2) && (strcmp(argv[1], "wav") == 0)) {            // wav <folder>: every sound of ours
        static float    l[RATE * 10], r[RATE * 10];
        static tRsModel m;

        for (int i = 0; i < rs_sound_count(); i++) {
            char     path[2048];
            rs_sound_make(i, &m);
            tRsHit   h = plain(&m);
            uint32_t n = render(&h, RATE, l, r, RATE * 10);

            snprintf(path, sizeof(path), "%s/%02d %s.wav", argv[2], i + 1, m.name);
            write_wav(path, l, r, n);
        }

        return 0;
    }

    if ((argc > 1) && (strcmp(argv[1], "speed") == 0)) {
        speed();
        return 0;
    }

    if ((argc > 3) && (strcmp(argv[1], "again") == 0)) {
        again(atoi(argv[2]), atoi(argv[3]));
    } else if ((argc > 1) && (strcmp(argv[1], "known") == 0)) {
        known();
    } else {
        sound_checks();
    }
    printf(gWrong ? "%d WRONG\n" : "all right\n", gWrong);
    return gWrong ? 1 : 0;
}
