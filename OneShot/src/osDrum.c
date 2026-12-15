/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osDrum.md - "// notes §k" refers there.

#include "osDrum.h"
#include "osCircuit.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define INNER_RATE        (176400.0) // notes §3: the circuit runs at least this fast
#define TAPS_PER_SIDE     (24)       // of the decimating filter, in output samples
#define TRIGGER_SECS      (0.001)
#define FULL_SCALE        (13.5)     // volts: the op-amps' swing
#define COUPLING_HZ       (7.5)      // notes §2: each of the two output coupling stages
#define TAIL_FLOOR        (1e-4)     // -80 dB of the peak ends the sample
#define TAIL_FADE_SECS    (0.01)

static double seconds(const tOsDrum * drum) {
    return 0.5 + (2.5 * drum->decay);
}

uint32_t os_drum_frames(const tOsDrum * drum, double rate) {
    return (uint32_t)ceil(seconds(drum) * rate);
}

// notes §4: Tune sets the resistor the damping transistor shunts, from the resonator's law
#define KICK_C           (0.015e-6)
#define KICK_R167        (1e6)
#define KICK_R166        (6.8e3)
#define KICK_R165        (47e3)
#define KICK_R161        (1e6)
#define KICK_R170        (470e3)
#define DECAY_POT        (516.75e3) // notes §7: the Decay pot's track and how it runs
#define DECAY_CURVE      (1.18)
#define TONE_TAPER       (81.0)     // a 10% taper: a tenth of the track at mid-travel
#define KICK_R159        (100e3)    // notes §6: the switch's base resistor, from the envelope
#define KICK_Q43_BETA    (200.0)
#define KICK_VBE         (0.65)
#define KICK_VCE_SAT     (0.2)

// notes §2: the Tone pot - reverse-log, so most of its travel leaves the low-pass open; up is brighter
static double tone_pot(double knob) {
    return 1.0 + (10e3 * (pow(TONE_TAPER, 1.0 - knob) - 1.0) / (TONE_TAPER - 1.0));
}

static double kick_hz(double r165) {   // the resonator's law
    double side = 1.0 / ((1.0 / (KICK_R166 + r165)) + (1.0 / KICK_R161) + (1.0 / KICK_R170));

    return 1.0 / (2.0 * M_PI * KICK_C * sqrt(KICK_R167 * side));
}

// notes §4: Tune scales the two timing capacitors, so the damping, and the ring in periods, stay put
static double tune_scale(const tOsDrum * drum) {
    return (drum->tuneHz > 0.0) ? kick_hz(KICK_R165) / drum->tuneHz : 1.0;
}

static double kick_r165(double hz) {
    if (hz <= 0.0) {
        return KICK_R165;
    }
    double shunt = pow(1.0 / (2.0 * M_PI * KICK_C * hz), 2.0) / KICK_R167;
    double side  = 1.0 / ((1.0 / shunt) - (1.0 / KICK_R161) - (1.0 / KICK_R170));

    return fmax(1e3, side - KICK_R166);
}

// notes §2: the bass drum - a bridged-T resonator struck by a shaped trigger pulse, its damping
// resistor pulled down at the strike and let go, which is what bends the pitch down
enum {
    GND,
    TRIG,
    PLUS,
    MINUS,
    RES,
    COMM,
    DAMP,
    ENV,
    RAIL,
    HOLD,
    Q41B,
    RET,
    FBIN,
    FB,
    DECAY,
    TONE,
    OUT,
    NODES
};

static tOsCircuit * kick_808(const tOsDrum * drum, int * trigger, int * damping) {
    tOsCircuit * c = os_circuit_new(NODES);

    if (c == NULL) {
        return NULL;
    }
    *trigger = os_circuit_source(c, TRIG, GND, 0.0);
    // the pulse shaper
    os_circuit_capacitor(c, TRIG, PLUS, 0.015e-6);
    os_circuit_resistor(c, TRIG, PLUS, 100e3);
    os_circuit_resistor(c, PLUS, GND, 4.7e3);
    os_circuit_diode(c, GND, PLUS);
    // the bridged-T resonator round the first op-amp
    os_circuit_opamp(c, PLUS, MINUS, RES);
    os_circuit_resistor(c, MINUS, RES, KICK_R167);
    os_circuit_capacitor(c, MINUS, COMM, KICK_C * tune_scale(drum));   // notes §4: Tune scales the pair
    os_circuit_capacitor(c, COMM, RES, KICK_C * tune_scale(drum));
    os_circuit_resistor(c, COMM, DAMP, KICK_R166);
    *damping = os_circuit_variable_resistor(c, DAMP, GND, KICK_R165);
    // notes §6: the transistor across R165 is the timed sweep below, not a part
    os_circuit_resistor(c, COMM, RET, KICK_R161);
    os_circuit_capacitor(c, ENV, RET, 0.033e-6);
    os_circuit_diode(c, RET, GND);
    // the envelope: the trigger discharges a hold capacitor, which turns the damping transistor on
    os_circuit_source(c, RAIL, GND, 15.0);
    os_circuit_resistor(c, RAIL, ENV, 22e3);
    os_circuit_npn(c, ENV, HOLD, GND);
    os_circuit_resistor(c, RAIL, HOLD, 1e6);
    os_circuit_capacitor(c, HOLD, GND, 0.1e-6);
    os_circuit_npn(c, HOLD, Q41B, GND);
    os_circuit_resistor(c, TRIG, Q41B, 8.2e3);
    os_circuit_resistor(c, Q41B, GND, 2.7e3);
    // the feedback that sets the ring's length, through the Decay pot
    os_circuit_resistor(c, COMM, FB, KICK_R170);
    os_circuit_opamp(c, GND, FBIN, FB);
    os_circuit_resistor(c, RES, FBIN, 47e3);
    os_circuit_resistor(c, FBIN, FB, 47e3);
    os_circuit_resistor(c, FBIN, DECAY, 1.0 + DECAY_POT * (1.0 - pow(1.0 - drum->decay, DECAY_CURVE)));
    os_circuit_capacitor(c, DECAY, FB, 33e-6);
    // Tone: a low-pass whose resistance the pot shunts
    os_circuit_resistor(c, RES, TONE, 220.0);
    os_circuit_resistor(c, TONE, OUT, 1.0 / ((1.0 / 10e3) + (1.0 / tone_pot(drum->tone))));
    os_circuit_capacitor(c, OUT, GND, 0.1e-6);
    return c;
}

// notes §3: a windowed sinc, cutting at 0.45 of the output rate
static void decimate(const float * in, uint64_t inCount, int k, float * out, uint32_t frames) {
    int      half = TAPS_PER_SIDE * k;
    double * h    = (double *)malloc(sizeof(double) * (size_t)((2 * half) + 1));
    double   sum  = 0.0;

    if (h == NULL) {
        return;
    }

    for (int i = -half; i <= half; i++) {
        double x = 0.9 * (double)i / (double)k;
        double w = 0.42 + (0.5 * cos(M_PI * i / half)) + (0.08 * cos(2.0 * M_PI * i / half));

        h[i + half] = ((i == 0) ? 1.0 : (sin(M_PI * x) / (M_PI * x))) * w;
        sum        += h[i + half];
    }

    for (uint32_t n = 0; n < frames; n++) {
        int64_t centre = (int64_t)n * k;
        double  acc    = 0.0;

        for (int i = -half; i <= half; i++) {
            int64_t at = centre + i;

            if ((at >= 0) && ((uint64_t)at < inCount)) {
                acc += h[i + half] * in[at];
            }
        }

        out[n] = (float)(acc / sum);
    }

    free(h);
}

uint32_t os_drum_render(const tOsDrum * drum, double rate, float * out, uint32_t frames) {
    int          trigger = 0, damping = -1;
    tOsCircuit * c      = NULL;
    double       endHz  = (drum->tuneHz > 0.0) ? drum->tuneHz : kick_hz(KICK_R165);

    if (drum->model == eOsDrum808Kick) {
        c = kick_808(drum, &trigger, &damping);
    }

    if (c == NULL) {
        return 0;
    }
    int          k      = (int)fmax(1.0, ceil(INNER_RATE / rate));
    double       step   = 1.0 / (rate * k);
    uint64_t     count  = (uint64_t)frames * k;
    float *      inner  = (float *)malloc(sizeof(float) * count);
    uint64_t     pulse  = (uint64_t)llround(TRIGGER_SECS / step);
    double       strike = 4.0 + (10.0 * drum->accent);  // notes §2: volts

    if ((inner == NULL) || !os_circuit_start(c, step)) {
        free(inner);
        os_circuit_free(c);
        return 0;
    }
    double       rest   = os_circuit_voltage(c, OUT);

    for (uint64_t i = 0; i < count; i++) {
        os_circuit_set_source(c, trigger, (i < pulse) ? strike : 0.0);

        // notes §6: the damping resistor - pulled down and let go - with the switch the envelope closes across it
        double t    = (double)i * step * 1000.0;
        double ohms = kick_r165((endHz + (drum->sweepHz * exp(-t / fmax(0.1, drum->sweepMs)))) * tune_scale(drum));
        double held = KICK_Q43_BETA * fmax(0.0, os_circuit_voltage(c, ENV) - KICK_VBE) / KICK_R159;

        os_circuit_set_resistance(c, damping, 1.0 / ((1.0 / ohms) + (held / KICK_VCE_SAT)));
        os_circuit_step(c);
        inner[i] = (float)((os_circuit_voltage(c, OUT) - rest) / FULL_SCALE);
    }

    os_circuit_free(c);
    decimate(inner, count, k, out, frames);
    free(inner);

    // notes §2: the two output coupling stages
    double       a = exp(-2.0 * M_PI * COUPLING_HZ / rate), x1 = 0.0, y1 = 0.0, y2 = 0.0, z1 = 0.0, peak = 0.0;

    for (uint32_t n = 0; n < frames; n++) {
        double x = out[n];

        y1     = a * (y1 + x - x1);
        x1     = x;
        z1     = a * (z1 + y1 - y2);
        y2     = y1;
        out[n] = (float)z1;
        peak   = fmax(peak, fabs(z1));
    }

    // notes §5: ends once it has died away
    uint32_t     used = frames;

    while ((used > 1) && (fabs(out[used - 1]) < (peak * TAIL_FLOOR))) {
        used--;
    }
    uint32_t     fade = (uint32_t)fmin(used, TAIL_FADE_SECS * rate);

    for (uint32_t n = 0; n < fade; n++) {
        out[used - fade + n] *= (float)(1.0 - ((double)(n + 1) / fade));
    }

    return used;
}
