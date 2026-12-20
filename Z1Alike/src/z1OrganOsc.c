/*
 * Z1Alike - the Organ model: three drawbars on the harmonics of a base an octave below the note, with percussion.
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

// Notes: Docs/code-notes/z1OrganOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1OrganOsc.h"

#define BASE_DIVIDE    (2.0)         // notes §1: Harmonics 1 is 16', an octave below the note
#define FINE_SPAN      (198.0)       // notes §1: Fine +-99 is half a harmonic of the base
#define PERC_GAIN      (1.38)        // notes §3: percussion 99 strikes 2.8 dB above a full bar
#define PERC_UNDER     (0.3)         // notes §3: the percussion falls towards this far below silence
#define DECAY_A        (-4.539)      // notes §3: ln T = A + B d + C d^2 + D d^3, T in seconds
#define DECAY_B        (0.03044)
#define DECAY_C        (-4.677e-4)
#define DECAY_D        (6.138e-6)
#define SINE3_THIRD    (0.355)       // notes §2
#define ORGAN_GAIN     (0.393)       // notes §4
#define TWO_PI         (6.283185307179586)

static double clampd(double v, double lo, double hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static double moved(double amount, int32_t value) {
    return amount * (value / 32767.0);
}

tZ1OrganOscWords z1_organ_osc_words(const tZ1OrganOscSound * s, double increment, double rate,
                                    const int32_t levelMods[Z1_ORGAN_BARS], int32_t percussionMod) {
    tZ1OrganOscWords w      = {0};
    double           baseHz = increment * rate / 2.0 / BASE_DIVIDE;
    double           a      = clampd(s->percussionAmount / 99.0, -1.0, 1.0);   // notes §3: scales, as the Amp EG's Level Mod
    double           src    = percussionMod / 32767.0;
    double           perc   = (a >= 0.0) ? (1.0 - a + (a * src)) : (1.0 + (a * src));
    double           d      = clampd(s->decay, 0.0, 99.0);
    double           T      = exp(DECAY_A + (d * (DECAY_B + (d * (DECAY_C + (d * DECAY_D))))));

    for (int b = 0; b < Z1_ORGAN_BARS; b++) {
        const tZ1OrganBar * bar   = &s->bar[b];
        double              level = clampd(bar->level + moved(bar->levelAmount, levelMods[b]), 0.0, 99.0) / 99.0;

        w.inc[b]    = fmin(baseHz * (clampd(bar->harmonics, 0.0, 15.0) + 1.0 + (bar->fine / FINE_SPAN)) / rate, 0.49);
        w.level[b]  = ORGAN_GAIN * level * level;   // notes §1: the drawbar's law is squared
        w.strike[b] = ORGAN_GAIN * PERC_GAIN * fmax(0.0, perc) * clampd(bar->percussion, 0.0, 99.0) / 99.0;
        w.wave[b]   = bar->wave;
    }

    // notes §3: exp(-t/T) towards -PERC_UNDER, as a step a sample
    w.fall = 1.0 - exp(-1.0 / (T * rate));
    return w;
}

static double wave_of(int wave, double p) {   // notes §2: p 0..1
    double s = sin(TWO_PI * p);

    switch (wave) {
        case 1:
            return 0.5 * (s + (0.5 * sin(2.0 * TWO_PI * p)));

        case 2:
            return 0.5 * (s + (0.5 * sin(2.0 * TWO_PI * p)) + (SINE3_THIRD * sin(3.0 * TWO_PI * p)));

        case 3:
            return (p < 0.25) ? (4.0 * p) : ((p < 0.75) ? (2.0 - (4.0 * p)) : ((4.0 * p) - 4.0));

        default:
            return s;
    }
}

double z1_organ_osc_next(tZ1OrganOsc * o, const tZ1OrganOscWords * w) {
    double y      = 0.0;

    if (o->percussion > 0.0) {
        o->percussion += ((-PERC_UNDER) - o->percussion) * w->fall;
    }
    double strike = fmax(0.0, o->percussion);

    for (int b = 0; b < Z1_ORGAN_BARS; b++) {
        double a = w->level[b] + (w->strike[b] * strike);

        o->phase[b] += w->inc[b];
        o->phase[b] -= floor(o->phase[b]);

        if (a != 0.0) {
            y += a * wave_of(w->wave[b], o->phase[b]);
        }
    }

    return y;
}

double z1_organ_osc_phase(const tZ1OrganOsc * o) {
    return (2.0 * o->phase[0]) - 1.0;
}

void z1_organ_osc_strike(tZ1OrganOsc * o) {
    o->percussion = 1.0;
}

void z1_organ_osc_reset(tZ1OrganOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_organ_osc_start(tZ1OrganOsc * o, uint32_t * seed) {   // notes §1
    memset(o, 0, sizeof(*o));

    for (int b = 1; b < Z1_ORGAN_BARS; b++) {
        *seed       = (*seed * 1664525u) + 1013904223u;
        o->phase[b] = (double)(*seed >> 8) / 16777216.0;
    }
}

void z1_organ_osc_restart(tZ1OrganOsc * o, uint32_t * seed) {
    o->phase[0] = 0.0;

    for (int b = 1; b < Z1_ORGAN_BARS; b++) {
        *seed       = (*seed * 1664525u) + 1013904223u;
        o->phase[b] = (double)(*seed >> 8) / 16777216.0;
    }
}
