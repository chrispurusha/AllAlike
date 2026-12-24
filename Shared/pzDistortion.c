/*
 * ProphAlike and Z1Alike - the program's Distortion.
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
// Notes: Docs/code-notes/pzDistortion.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "pzDistortion.h"

#define DISTORTION_HZ    (48000.0)
#define HIGHPASS_KEEP    PZ_GAIN(0.984375)   // notes §1
#define GAIN_LEAST       (0x800000)          // notes §2: 1/256
#define GAIN_STEP        (3838)
#define CLIP_STAGE       (16)
#define SHAPER_DRIVE     PZ_GAIN(0.203125)   // notes §3
#define QUARTER          (PZ_GAIN(0.25) - 1)

// notes §5: the peaking band, a quarter of each gain
static const int32_t kPeakIn[3]  = {PZ_GAIN(0.2918166597), PZ_GAIN(0.0208547064), PZ_GAIN(0.1801288216)};
static const int32_t kPeakOut[2] = {-PZ_GAIN(0.0208547064), -PZ_GAIN(0.2219453696)};

void pz_distortion_reset(tPzDistortion * d) {
    memset(d, 0, sizeof(*d));
    d->fresh = true;
}

void pz_distortion_set(tPzDistortion * d, const tPzDistortionSound * s) {
    int    tone   = (int)fmin(99.0, fmax(0.0, floor(s->tone)));
    double corner = tan((M_PI * 100.0 * pow(2.0, tone / 14.0)) / DISTORTION_HZ);   // notes §4
    double pole   = (1.0 - corner) / (1.0 + corner);
    double upper  = pow(10.0, 24.0 / 20.0) * corner;
    double zero   = -(1.0 - upper) / (1.0 + upper);

    d->gain.target    = GAIN_LEAST + (GAIN_STEP * pz_step16(s->gain));
    d->level          = (int32_t)(((int64_t)fmin(99.0, fmax(0.0, floor(s->level))) * INT32_MAX) / 198);
    d->toneGain       = pz_spread((int)floor(0.25 * ((1.0 - pole) / (1.0 + zero)) * 32768.0));
    d->toneZero       = (int32_t)floor(zero * 2147483648.0);
    d->tonePole       = (int32_t)floor(pole * 2147483648.0);
    d->balance.target = pz_balance_gain(s->balance);
}

bool pz_distortion_sounding(const tPzDistortion * d) {
    return d->fresh || (d->balance.now != 0);
}

// notes §1
static int32_t highpass(tPzDistortion * d, int32_t in) {
    d->highpassOut = pz_sample(pz_mul(PZ_ALMOST_ONE, in) + pz_mul(-PZ_ALMOST_ONE, d->highpassIn) + pz_mul(HIGHPASS_KEEP, d->highpassOut));
    d->highpassIn  = in;
    return d->highpassOut;
}

// notes §2: three clipping stages
static int32_t clip_hard(int64_t sum) {
    for (int stage = 0; stage < 3; stage++) {
        sum = pz_clip(sum * CLIP_STAGE) & ~0xFFFFLL;
    }

    return pz_sample(sum);
}

// notes §3: 4 x (1 - |x|)^3
static int32_t shape(int32_t in) {
    int32_t x    = pz_sample(pz_mul(SHAPER_DRIVE, in));
    int32_t room = PZ_ALMOST_ONE - (abs(x) << 8);

    x = pz_sample(pz_mul(room, x));
    x = pz_sample(pz_mul(room, x));
    return pz_sample(4 * pz_mul(room, x));
}

// notes §4: a first-order shelf, the treble 24 dB down
static int32_t tone_shelf(tPzDistortion * d, int32_t in) {
    int32_t zeroed = pz_sample(pz_mul(QUARTER, in) + pz_mul(d->toneZero, d->toneIn));

    d->toneIn  = pz_sample(pz_mul(QUARTER, in));
    d->toneOut = pz_sample((4 * pz_mul(d->toneGain, zeroed)) + pz_mul(d->tonePole, d->toneOut));
    return d->toneOut;
}

// notes §5: 12 dB up at 12.3 kHz; the output keeps its extra bits for the balance
static int32_t peak(tPzDistortion * d, int32_t in) {
    int64_t sum = pz_mul(kPeakIn[0], in) + pz_mul(kPeakIn[1], d->peakIn[0]) + pz_mul(kPeakIn[2], d->peakIn[1])
                  + pz_mul(kPeakOut[0], d->peakOut[0]) + pz_mul(kPeakOut[1], d->peakOut[1]);

    d->peakIn[1]  = d->peakIn[0];
    d->peakIn[0]  = in;
    d->peakOut[1] = d->peakOut[0];
    d->peakOut[0] = pz_sample(4 * sum);
    return pz_fine(4 * sum);
}

int32_t pz_distortion_frame(tPzDistortion * d, int32_t in) {
    int32_t gain    = pz_glide(&d->gain);
    int32_t balance = pz_glide(&d->balance);
    int32_t driven  = shape(clip_hard(pz_mul(gain, highpass(d, in))));
    int32_t wet     = peak(d, tone_shelf(d, pz_sample(pz_mul(d->level, driven))));

    d->fresh = false;
    return pz_sample(pz_mul(wet, balance >> 8) + pz_mul(PZ_ALMOST_ONE - balance, in));
}
