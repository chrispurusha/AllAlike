/*
 * AllAlike - the distortion ProphAlike and Z1Alike share.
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

#include <string.h>

#include "pzDistortion.h"
#include "pzParts.h"

#define RATE           (48000.0)
#define BLOCK_KEEP     (0.9844)       // notes §1: the high-pass, 120 Hz
#define DRIVE_LEAST    (16.0)         // notes §2
#define DRIVE_MOST     (256.0)
#define FOLD           (0.203)        // notes §3: how far up the bow full scale reaches
#define SHELF_HZ       (100.0)        // notes §4: at Tone 0, up an octave every 14 steps
#define SHELF_STEPS    (14.0)
#define SHELF_RATIO    (15.85)        // 24 dB between the two sides of it
#define SHELF_GAIN     (0.25)
#define PEAK_HZ        (12300.0)      // notes §5
#define PEAK_Q         (4.2)
#define PEAK_DB        (12.0)
#define QUIET          (1.0e-5)

void pz_distortion_reset(tPzDistortion * d) {
    memset(d, 0, sizeof(*d));
    d->fresh = true;
}

void pz_distortion_set(tPzDistortion * d, const tPzDistortionSound * s) {
    double tone  = pz_limit(floor(s->tone), 0.0, 99.0);
    double bend  = tan(M_PI * SHELF_HZ * exp2(tone / SHELF_STEPS) / RATE);
    double upper = SHELF_RATIO * bend;

    double angle = 2.0 * M_PI * PEAK_HZ / RATE, lift = pow(10.0, PEAK_DB / 40.0), width = sin(angle) / (2.0 * PEAK_Q), whole = 1.0 + (width / lift);

    d->peakNow   = (1.0 + (width * lift)) / whole;   // notes §5
    d->peakMid   = -2.0 * cos(angle) / whole;
    d->peakPast  = (1.0 - (width * lift)) / whole;
    d->peakKeep  = (1.0 - (width / lift)) / whole;

    // notes §4: (upper + s) / (bend + s), brought to the sample rate
    d->toDrive   = DRIVE_LEAST + ((DRIVE_MOST - DRIVE_LEAST) * pz_share_up(s->gain));
    d->toBalance = pz_limit(s->balance, 0.0, 100.0) / 100.0;
    d->level     = 0.5 * pz_limit(floor(s->level), 0.0, 99.0) / 99.0;
    d->shelfIn   = SHELF_GAIN * (1.0 + upper) / (SHELF_RATIO * (1.0 + bend));
    d->shelfPast = SHELF_GAIN * (upper - 1.0) / (SHELF_RATIO * (1.0 + bend));
    d->shelfKeep = (1.0 - bend) / (1.0 + bend);
}

bool pz_distortion_sounding(const tPzDistortion * d) {
    return d->fresh || (d->balance > QUIET);
}

static double bow(double x) {   // notes §3
    double left = 1.0 - fabs(FOLD * x);

    return 4.0 * FOLD * x * left * left * left;
}

static double peak(tPzDistortion * d, double x) {   // notes §5
    double y = (d->peakNow * x) + (d->peakMid * (d->peakIn[0] - d->peakOut[0])) + (d->peakPast * d->peakIn[1]) - (d->peakKeep * d->peakOut[1]);

    d->peakIn[1]  = d->peakIn[0];
    d->peakIn[0]  = x;
    d->peakOut[1] = d->peakOut[0];
    d->peakOut[0] = pz_clip(y);
    return y;
}

double pz_distortion_next(tPzDistortion * d, double x) {
    pz_glide(&d->drive, d->toDrive, PZ_GLIDE);
    pz_glide(&d->balance, d->toBalance, PZ_GLIDE);

    d->blocked   = pz_clip(x - d->lastIn + (BLOCK_KEEP * d->blocked));
    d->lastIn    = x;

    double driven = d->level * bow(pz_clip(d->drive * d->blocked));

    d->shelved   = pz_clip((d->shelfIn * driven) + (d->shelfPast * d->shelfLast) + (d->shelfKeep * d->shelved));
    d->shelfLast = driven;
    d->fresh     = false;
    return pz_clip(x + (d->balance * (pz_clip(peak(d, d->shelved)) - x)));
}
