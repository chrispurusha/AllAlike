/*
 * TempestAlike - drums of our own, in place of samples the user does not have.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/tpStandInLoops.md - "// notes §k" refers there.

#include "tpStandInLoops.h"
#include "tpStandInLoopTable.h"
#include "synthlibFft.h"

#include <math.h>
#include <stdlib.h>

#define OWN             ((int)(sizeof(kWaves[0].own) / sizeof(kWaves[0].own[0])))
#define POINTS          (128)
#define MIDDLE_C        (261.6256)
#define NOISE_RATE      (44100.0)
#define NOISE_LOG2      (17)      // notes §2: about three seconds a turn
#define NOISE_FRAMES    (1 << NOISE_LOG2)
#define LOWEST_BAND     (31.25)
#define SPREAD          (4)       // notes §1: added to the law's kind
#define SILENT          (63)

static float level(uint8_t halves) {
    return powf(10.0f, (float)halves / -40.0f);
}

static float * at_level(float * x, int64_t n, double sum, uint8_t halves) {
    float gain = (sum > 0.0) ? level(halves) / (float)sqrt(sum / (double)n) : 0.0f;

    for (int64_t i = 0; i < n; i++) {
        x[i] *= gain;
    }

    return x;
}

static double harmonic(const uint8_t * law, const uint8_t(*own)[2], int k) {    // notes §1
    double octaves = log2(k);
    int    kind    = law[0] % SPREAD;

    for (int i = 0; i < OWN; i++) {
        if (own[i][0] == k) {
            return (own[i][1] >= SILENT) ? 0.0 : pow(10.0, own[i][1] / -20.0);
        }
    }

    if ((kind == 0) || ((kind == 2) && ((k % 2) == 0))) {
        return 0.0;
    }
    return pow(10.0, (-(double)law[1] + ((law[2] - 60.0) * 0.25 * octaves) + ((law[3] - 40.0) * 0.1 * octaves * octaves)) / 20.0);
}

static float * wave(const uint8_t * law, const uint8_t(*own)[2]) {
    float * x = (float *)calloc(POINTS + 1, sizeof(float));
    double  sum = 0.0, power = 0.0, before = 0.0, phase = 0.0;

    if (x == NULL) {
        return NULL;
    }

    for (int k = 1; k < (POINTS / 2); k++) {
        power += pow(harmonic(law, own, k), 2.0);
    }

    for (int k = 1; k < (POINTS / 2); k++) {
        double a = harmonic(law, own, k);

        for (int i = 0; i < POINTS; i++) {
            x[i] += (float)(a * sin((2.0 * M_PI * ((i * k) % POINTS) / POINTS) + phase));
        }

        if (law[0] >= SPREAD) {   // notes §1: the next harmonic's delay, by the power so far
            before += a * a / power;
            phase  += 2.0 * M_PI * before;
        }
    }

    for (int i = 0; i < POINTS; i++) {
        sum += (double)x[i] * x[i];
    }

    return at_level(x, POINTS, sum, law[4]);
}

static float * noise(const uint8_t * band, uint8_t halves, uint32_t seed) {   // notes §2
    tSynthLibFft * f     = synthlib_fft_create(NOISE_LOG2, NOISE_LOG2);
    float *        re    = (float *)calloc(NOISE_FRAMES / 2, sizeof(float));
    float *        im    = (float *)calloc(NOISE_FRAMES / 2, sizeof(float));
    float *        x     = (float *)calloc(NOISE_FRAMES + 1, sizeof(float));
    uint32_t       state = (seed * 2654435761u) | 1u;
    double         sum   = 0.0;

    if ((f != NULL) && (re != NULL) && (im != NULL) && (x != NULL)) {
        for (int k = 1; k < (NOISE_FRAMES / 2); k++) {
            double at   = 2.0 * log2((double)k * NOISE_RATE / NOISE_FRAMES / LOWEST_BAND);

            at     = fmin(18.999, fmax(0.0, at));
            int    b    = (int)at;
            double down = band[b] + ((band[b + 1] - (double)band[b]) * (at - b));
            double a    = pow(10.0, down / -20.0);

            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            re[k]  = (float)(a * cos(state * (2.0 * M_PI / 4294967296.0)));
            im[k]  = (float)(a * sin(state * (2.0 * M_PI / 4294967296.0)));
        }

        synthlib_fft_inverse(f, NOISE_LOG2, re, im, x);

        for (int i = 0; i < NOISE_FRAMES; i++) {
            sum += (double)x[i] * x[i];
        }

        at_level(x, NOISE_FRAMES, sum, halves);
    } else {
        free(x);
        x = NULL;
    }

    if (f != NULL) {
        synthlib_fft_destroy(f);
    }
    free(re);
    free(im);
    return x;
}

float * tpd_loop(int number, int64_t * frames, double * rate) {
    for (size_t i = 0; i < (sizeof(kWaves) / sizeof(kWaves[0])); i++) {
        if (kWaves[i].number == number) {
            *frames = POINTS;
            *rate   = POINTS * MIDDLE_C;
            return wave(kWaves[i].law, kWaves[i].own);
        }
    }

    for (size_t i = 0; i < (sizeof(kNoises) / sizeof(kNoises[0])); i++) {
        if (kNoises[i].number == number) {
            *frames = NOISE_FRAMES;
            *rate   = NOISE_RATE;
            return noise(kNoises[i].band, kNoises[i].level, (uint32_t)number);
        }
    }

    return NULL;
}
