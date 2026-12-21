/*
 * Z1Alike - the Resonance oscillator: four band-passes on the harmonics of the note.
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

// Notes: Docs/code-notes/z1ResonOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1ResonOsc.h"

#define TONE_DIVIDE       (1.0)      // notes §1: the tone is the note itself
#define FINE_SPAN         (198.0)    // notes §1: Fine +-99 moves a band half a harmonic of the tone
#define Q_SQUARE          (0.000425) // notes §3: log2 Q = Q_SQUARE r^2 + Q_LINEAR r
#define Q_LINEAR          (0.0440)
#define DAMPING_RISE      (2.41)     // notes §3: the damping alone gains DAMPING_RISE (r / 99)^DAMPING_POWER octaves of Q
#define DAMPING_POWER     (8.19)
#define GAIN_POWER        (-0.25)    // notes §3: the band's peak gain grows as Q^0.75
#define WARP_RATE         (44000.0)  // notes §1: the centres warp as a resonator run at this rate would
#define CENTRE_CEILING    (7900.0)   // notes §1: no band rises much above this
#define CEILING_KNEE      (24.0)
#define BAND_GAIN         (0.55)     // notes §5
#define OTHER_GAIN        (2.0)      // notes §2, §5: the other oscillator as it reaches the input
#define NOISE_GAIN        (2.4)      // notes §5: the noise reaches the bands 7.6 dB above the Noise mixer input
#define TOP_HARMONIC      (15.0)
#define BAND_LIMIT        (15.0)     // notes §3: a band's state saturates here

static double clampd(double v, double lo, double hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static double moved(double amount, int32_t value) {
    return amount * (value / 32767.0);
}

static double band_q(double resonance) {   // notes §3
    double r = clampd(resonance, 0.0, 99.0);

    return pow(2.0, (Q_SQUARE * r * r) + (Q_LINEAR * r));
}

static double damping_rise(double resonance) {   // notes §3
    return pow(2.0, DAMPING_RISE * pow(clampd(resonance, 0.0, 99.0) / 99.0, DAMPING_POWER));
}

static double warped(double hz) {   // notes §1
    double x = M_PI * hz / WARP_RATE;

    double w = (x >= 1.0) ? (WARP_RATE / 2.0) : (WARP_RATE / M_PI) * asin(x);

    return w / pow(1.0 + pow(w / CENTRE_CEILING, CEILING_KNEE), 1.0 / CEILING_KNEE);
}

tZ1ResonOscWords z1_reson_osc_words(const tZ1ResonOscSound * s, double increment, double rate, const int32_t inputMods[2],
                                    const int32_t harmonicsMods[Z1_RESON_BANDS], int32_t resonanceMod) {
    tZ1ResonOscWords w      = {0};
    double           noteHz = increment * rate / 2.0;
    double           toneHz = noteHz / TONE_DIVIDE;
    double           level  = s->inputLevel + moved(s->inputAmount[0], inputMods[0]) + moved(s->inputAmount[1], inputMods[1]);

    w.input     = s->input;
    w.toneInc   = toneHz / rate;
    w.inputGain = clampd(level, 0.0, 99.0) / 99.0;

    for (int b = 0; b < Z1_RESON_BANDS; b++) {
        const tZ1ResonBand * d  = &s->band[b];
        double               h  = clampd(round(d->harmonics + moved(d->harmonicsAmount, harmonicsMods[b])), 0.0, TOP_HARMONIC);   // notes §7: whole harmonics
        double               r  = d->resonance + moved(s->resonanceAmount, resonanceMod);
        double               q  = band_q(r);
        double               hz = warped(toneHz * (h + 1.0 + (d->fine / FINE_SPAN)));

        w.g[b]   = tan(M_PI * clampd(hz, 1.0, 0.49 * rate) / rate);
        w.k[b]   = 1.0 / (q * damping_rise(r));
        w.out[b] = BAND_GAIN * pow(q, GAIN_POWER) * (clampd(d->level, 0.0, 99.0) / 99.0);
    }

    return w;
}

double z1_reson_osc_next(tZ1ResonOsc * o, const tZ1ResonOscWords * w, const tZ1ResonOscInputs * in) {
    o->tone += w->toneInc;
    o->tone -= (o->tone >= 1.0) ? 1.0 : 0.0;

    double x = OTHER_GAIN * in->other;   // notes §2: OSC is the other oscillator

    if (w->input == 1) {
        x = in->sub;
    } else if (w->input == 2) {
        x = NOISE_GAIN * in->noise;
    } else if (w->input >= 3) {
        x = in->filtered;
    }
    x       *= w->inputGain;

    double y = 0.0;

    for (int b = 0; b < Z1_RESON_BANDS; b++) {   // notes §1: a state-variable band-pass each (topology-preserving)
        if (w->out[b] == 0.0) {
            continue;
        }
        double g = w->g[b], k = w->k[b];
        double hp = (x - ((k + g) * o->s1[b]) - o->s2[b]) / (1.0 + (g * (k + g)));
        double bp = (g * hp) + o->s1[b];
        double lp = (g * bp) + o->s2[b];

        o->s1[b] = clampd((g * hp) + bp, -BAND_LIMIT, BAND_LIMIT);   // notes §3
        o->s2[b] = (g * bp) + lp;
        y       += bp * w->out[b];
    }

    return y;
}

double z1_reson_osc_phase(const tZ1ResonOsc * o) {
    return (2.0 * o->tone) - 1.0;
}

void z1_reson_osc_reset(tZ1ResonOsc * o) {
    memset(o, 0, sizeof(*o));
}
