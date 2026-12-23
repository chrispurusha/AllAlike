/*
 * Pulse2Alike - the LFOs.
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
// Notes: Docs/code-notes/p2Lfo.md - "// notes §k" refers there.

#include <math.h>
#include <stdbool.h>

#include "p2Lfo.h"

// notes §1
#define HZ_AT_64            (6.8886)
#define SPEED_PER_OCTAVE    (12.0)
#define SHAPE_COUNT         (5)

// notes §6: below speed 16 the rate falls faster - 4 steps an octave, then linear to 125 s at speed 0
#define SLOW_END_SPEED      (16.0)
#define HZ_AT_5             (0.06792)
#define SLOW_PER_OCTAVE     (4.0)
#define HZ_PER_STEP_LOW     (0.008)

double p2_lfo_hz(double value) {
    double speed = floor(2.0 * fmin(127.0, fmax(0.0, value))) / 2.0;   // a modulated speed moves in half steps

    if (speed >= SLOW_END_SPEED) {
        return HZ_AT_64 * pow(2.0, (speed - 64.0) / SPEED_PER_OCTAVE);
    }

    if (speed >= 5.0) {
        return HZ_AT_5 * pow(2.0, (speed - 5.0) / SLOW_PER_OCTAVE);
    }

    if (speed >= 4.5) {
        return 0.056 + ((speed - 4.5) * 2.0 * (HZ_AT_5 - 0.056));
    }

    if (speed >= 3.0) {
        return (HZ_PER_STEP_LOW * 4.0) + ((speed - 3.0) * 2.0 * HZ_PER_STEP_LOW);
    }
    return HZ_PER_STEP_LOW * (1.0 + fmax(0.0, speed));
}

// notes §5: the synced shapes' cycle by Speed / 4, in 1/48 beats: 32 bars down to a 1/64 triplet
#define DIVISIONS           (32)
#define BEAT_PARTS          (48.0)
#define SLOW_DIVISIONS      (12)          // the divisions longer than a bar, which a faster Speed cuts short
#define BEATS_PER_BAR       (4.0)
#define SYNC_PHASE_UNITS    (0x5A000000)  // notes §5: a synced cycle in the units Phase is counted in, 2^32 a turn

static const double kDivision[DIVISIONS] = {
    6144.0, 4608.0, 3072.0, 2304.0, 1536.0, 1152.0, 960.0, 768.0, 576.0, 384.0, 288.0, 256.0, 192.0, 144.0, 128.0, 96.0,
    72.0,     64.0,   48.0,   36.0,   32.0,   24.0,  18.0,  16.0,  12.0,   9.0,   8.0,   6.0,   4.5,   4.0,   3.0, 2.0
};

static int division_of(double speed) {
    return (int)(fmin(127.0, fmax(0.0, speed)) / 4.0);
}

double p2_lfo_beats(double speed) {
    return kDivision[division_of(speed)] / BEAT_PARTS;
}

void p2_lfo_restart_sync(tP2Lfo * l) {
    l->from     = 0.0;
    l->barFrom  = 0.0;
    l->division = -1;
}

static double next_random(tP2Lfo * l) {
    l->random = (l->random * 1103515245u) + 12345u;
    return (double)(int16_t)(l->random >> 16) / 32768.0;
}

static double wrap(double p) {
    return p - floor(p);
}

// notes §5: where the synced cycle is, 0..1, with the division taken up as each cycle ends
static double sync_phase(tP2Lfo * l, double speed, double beats) {
    int    want = division_of(speed);

    if (l->division < 0) {
        l->division = want;
    }
    double at   = (beats - l->from) * BEAT_PARTS / kDivision[l->division];

    if ((at < 0.0) || (at >= 1.0)) {
        l->from    += floor(at) * kDivision[l->division] / BEAT_PARTS;
        l->division = want;
        at          = (beats - l->from) * BEAT_PARTS / kDivision[l->division];
    } else if ((want < SLOW_DIVISIONS) && (fabs(beats - l->barFrom) >= BEATS_PER_BAR)) {
        l->barFrom = floor(beats / BEATS_PER_BAR) * BEATS_PER_BAR;

        if (want > l->division) {
            l->from     = l->barFrom;
            l->division = want;
            at          = (beats - l->from) * BEAT_PARTS / kDivision[l->division];
        }
    }
    return wrap(at);
}

// notes §3
void p2_lfo_note(tP2Lfo * l, tP2LfoPhase phase, double speed, int shape) {
    if ((shape == SHAPE_COUNT - 1) && (speed < 0.5)) {
        l->held = next_random(l);   // S&H at Speed 0: a new value a note
    }

    if (phase == eP2LfoPhaseFree) {
        l->offset = (shape >= P2_LFO_SYNCED_FROM) ? (l->phase * SYNC_PHASE_UNITS / 4294967296.0) : l->phase;
    } else if (phase == eP2LfoPhaseRandom) {
        l->offset = (next_random(l) + 1.0) / 2.0;
    } else {
        l->offset = 0.25 * (phase - eP2LfoPhase0);
    }

    if (shape < P2_LFO_SYNCED_FROM) {
        l->phase = 0.0;
    }
}

void p2_lfo2_note(tP2Lfo * l, tP2LfoPhase phase) {
    l->offset = (phase == eP2LfoPhaseFree) ? wrap(l->phase * 65536.0) : 0.0;
    l->phase  = 0.0;
}

// notes §2, §4: s is -0.5..0.5, and every shape is at its middle (SQR at its top) as s passes 0
static double shape_at(tP2Lfo * l, double p, int shape) {
    double s       = (p >= 0.5) ? (p - 1.0) : p;
    bool   crossed = (s < 0.0) != (l->last < 0.0);

    l->last = s;

    switch (shape) {
        case 0:  return 8.0 * s * (1.0 - (2.0 * fabs(s)));

        case 1:  return (s >= 0.25) ? (2.0 - (4.0 * s)) : ((s < -0.25) ? (-2.0 - (4.0 * s)) : (4.0 * s));

        case 2:  return 2.0 * s;

        case 3:  return (s >= 0.0) ? 1.0 : -1.0;

        default:

            if (crossed) {
                l->held = next_random(l);
            }
            return l->held;
    }
}

double p2_lfo_step(tP2Lfo * l, double dt, double speed, int shape, double beats) {
    if (shape >= P2_LFO_SYNCED_FROM) {
        l->phase = sync_phase(l, speed, beats);
        double turn = wrap((l->phase * SYNC_PHASE_UNITS / 4294967296.0) + l->offset) * 4294967296.0 / SYNC_PHASE_UNITS;   // notes §5

        return shape_at(l, wrap(turn), shape - P2_LFO_SYNCED_FROM);
    }
    p2_lfo_restart_sync(l);
    l->phase = wrap(l->phase + (p2_lfo_hz(speed) * dt));
    return shape_at(l, wrap(l->phase + l->offset), shape);
}

double p2_lfo2_step(tP2Lfo * l, double dt, double speed) {
    l->phase = wrap(l->phase + (p2_lfo_hz(speed) * dt));
    return shape_at(l, wrap(l->phase + l->offset + 0.75), 1);
}
