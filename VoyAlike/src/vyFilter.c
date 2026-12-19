/*
 * VoyAlike - the filter: the Voyager's four-pole transistor ladder.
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
// Notes: Docs/code-notes/vyFilter.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "vyFilter.h"

#define DIAL_TO_VOYAGER         (16383.0 / 127.0) // notes §1: the panel's 0-127 onto the Voyager's 14-bit control

// notes §2
#define CORNER_LOG2_AT_MID      (8.88730)         // log2 Hz at 8192; notes §11, §11b
#define CORNER_OCT_PER_2048     (1.23015)
#define CORNER_BEND             (-0.00164)
#define CORNER_CUBE             (-0.00448)
#define CORNER_LOW_FROM         (-2.0)            // notes §12: below Cutoff 4096 the corner falls faster
#define CORNER_LOW_CENTS        (14.39)
#define CORNER_LOW_RATE         (1.621)

// notes §3
#define FEEDBACK_PER_2048       (0.662)
#define FEEDBACK_LOSS_PER_HZ    (1.88e-5)         // notes §13: the loop loses gain as the corner rises
#define LOSS_MEASURED_TOP       (127.0)           // notes §13b: and no more past the dial's top

// notes §14: the corner rises with the feedback, in octaves where the loop rings, by a little less at the top
#define LIFT_OCT                (0.047)
#define LIFT_CUBE               (0.00068)
#define RINGING_FEEDBACK        (4.0)

// notes §4
#define INPUT_DRIVE             (0.283) // notes §4: the input pair
#define STAGE_DRIVE             (0.533) // notes §4: each stage
#define OUTPUT_DRIVE            (0.877) // notes §4: the output VCAs' input, ahead of Volume
#define STAGE_POLE_LIMIT        (0.33)  // of the rate the stages run at

// notes §5: the other modes are still the Pulse 2's taps on the same ladder, until the Voyager's are measured
static const double kMix[eVyFilterCount][6] = {
    { 0.0000,  0.0000,  0.0000,  0.0000,  0.0000,  1.0000},    // LP24 - the Voyager: stage 4 alone
    { 0.0000,  0.0000,  0.0000,  1.5410, -0.2839,  0.1642},    // LP12
    { 0.0039, -0.0118,  0.9137, -0.9947,  0.1210, -0.0345},    // BP12
    {-0.0032,  0.4867, -1.0194,  0.4379,  0.2133, -0.1162},    // HP12
};

// notes §4: a transistor-ladder stage, g (tanh(x) - tanh(y)), with tanh(y) linearised about the state
static double ladder_pole(double * state, double g, double x) {
    double t = tanh(STAGE_DRIVE * *state);
    double y = *state + (g * (tanh(STAGE_DRIVE * x) - t) / STAGE_DRIVE / (1.0 + (g * (1.0 - (t * t)))));

    *state = (2.0 * y) - *state;
    return y;
}

// notes §2: the corner, where four equal poles are 12 dB down and the loop rings
double vy_filter_oscillation_hz(double cutoff) {
    double x   = ((cutoff * DIAL_TO_VOYAGER) - 8192.0) / 2048.0;

    double low = (x < CORNER_LOW_FROM) ? ((CORNER_LOW_CENTS / 1200.0) * (exp(CORNER_LOW_RATE * (CORNER_LOW_FROM - x)) - 1.0)) : 0.0;

    return pow(2.0, CORNER_LOG2_AT_MID + (CORNER_OCT_PER_2048 * x) + (CORNER_BEND * x * x) + (CORNER_CUBE * x * x * x) - low);
}

double vy_filter_feedback(double resonance) {
    return FEEDBACK_PER_2048 * fmax(0.0, resonance) * DIAL_TO_VOYAGER / 2048.0;
}

static double tpt_gain(double hz, double sampleRate, double limitOfRate) {
    double limit = limitOfRate * sampleRate;
    double g     = tan(M_PI * fmin(hz, limit) / sampleRate);

    return g / (1.0 + g);
}

void vy_filter_init(tVyFilter * f, double sampleRate) {
    memset(f, 0, sizeof(*f));

    f->sampleRate = sampleRate;
    f->gFrom      = NAN;   // notes §6: nothing kept yet
    f->kFrom      = NAN;
    f->spacing    = 8192.0;
    f->hpFrom[0]  = NAN;
    f->poles      = 4;
    vy_filter_set(f, 127.0, 0.0, eVyFilterLp24);
}

// notes §10: the pole switch takes the low-pass from stage 1, 2, 3 or 4 of the same ladder
void vy_filter_set_poles(tVyFilter * f, int poles) {
    f->poles = (poles < 1) ? 1 : ((poles > 4) ? 4 : poles);
}

void vy_filter_reset(tVyFilter * f) {
    memset(f->stage, 0, sizeof(f->stage));
    memset(f->hpS, 0, sizeof(f->hpS));
}

void vy_filter_set(tVyFilter * f, double cutoff, double resonance, tVyFilterMode mode) {
    if ((cutoff != f->gFrom) || (resonance != f->kFrom)) {   // notes §6: worked out again only when they have moved
        double hz   = vy_filter_oscillation_hz(cutoff);
        double x    = ((cutoff * DIAL_TO_VOYAGER) - 8192.0) / 2048.0;

        f->k     = vy_filter_feedback(resonance) / (1.0 + (FEEDBACK_LOSS_PER_HZ * vy_filter_oscillation_hz(fmin(cutoff, LOSS_MEASURED_TOP))));

        double lift = (LIFT_OCT - (LIFT_CUBE * x * x * x)) * fmin(1.0, f->k / RINGING_FEEDBACK);

        f->G     = tpt_gain(hz * exp2(lift), f->sampleRate, STAGE_POLE_LIMIT);
        f->gFrom = cutoff;
        f->kFrom = resonance;
    }
    memcpy(f->mix, kMix[((int)mode >= 0) && (mode < eVyFilterCount) ? mode : eVyFilterLp24], sizeof(f->mix));

    if ((mode == eVyFilterLp24) && (f->poles < 4)) {
        memset(f->mix, 0, sizeof(f->mix));
        f->mix[1 + f->poles] = 1.0;
    }
}

// notes §9: HP/LP - the input less a second, plain four-pole low-pass, whose corner follows the Cutoff and Spacing
#define HP_CORNER_OF_CUTOFF    (0.1733)
#define HP_OCT_PER_2048        (0.781)
#define HP_SUBTRACT            (1.344)     // the second low-pass comes back this much too strong: the floor inverts
#define HP_LOOP                (0.083)
#define HP_GAIN                (0.7727)    // -2.24 dB against DUAL LP

void vy_filter_set_spacing(tVyFilter * f, double spacing, bool highPass) {
    f->spacing = spacing;

    if (highPass && !f->hpOn) {
        memset(f->hpS, 0, sizeof(f->hpS));
    }
    f->hpOn    = highPass;
}

static double high_pass(tVyFilter * f, double x) {
    if ((f->gFrom != f->hpFrom[0]) || (f->spacing != f->hpFrom[1])) {
        double hz = HP_CORNER_OF_CUTOFF * vy_filter_oscillation_hz(f->gFrom) * pow(2.0, HP_OCT_PER_2048 * (f->spacing - 8192.0) / 2048.0);
        double g  = tan(M_PI * fmin(hz, 0.45 * f->sampleRate) / f->sampleRate);

        f->hpG       = g / (1.0 + g);
        f->hpFrom[0] = f->gFrom;
        f->hpFrom[1] = f->spacing;
    }
    double G = f->hpG, G2 = G * G;
    double S = (G2 * G * (1.0 - G) * f->hpS[0]) + (G2 * (1.0 - G) * f->hpS[1]) + (G * (1.0 - G) * f->hpS[2]) + ((1.0 - G) * f->hpS[3]);
    double y = (x - (HP_LOOP * S)) / (1.0 + (HP_LOOP * G2 * G2));

    for (int i = 0; i < 4; i++) {
        double v = G * (y - f->hpS[i]);

        y         = v + f->hpS[i];
        f->hpS[i] = y + v;
    }

    return HP_GAIN * (x - (HP_SUBTRACT * y));
}

// notes §4: the loop solved for this sample's stage-4 output, the stages' states carried through
double vy_filter_process(tVyFilter * f, double x) {
    x = f->hpOn ? high_pass(f, x) : x;   // notes §9: ahead of the ladder, as the instrument has it
    double G   = f->G;
    double G2  = G * G;
    double S   = (G2 * G * (1.0 - G) * f->stage[0]) + (G2 * (1.0 - G) * f->stage[1]) + (G * (1.0 - G) * f->stage[2]) + ((1.0 - G) * f->stage[3]);
    double u   = tanh(INPUT_DRIVE * (x - (f->k * S)) / (1.0 + (f->k * G2 * G2))) / INPUT_DRIVE;
    double g   = G / (1.0 - G);
    double y1  = ladder_pole(&f->stage[0], g, u);
    double y2  = ladder_pole(&f->stage[1], g, y1);
    double y3  = ladder_pole(&f->stage[2], g, y2);
    double y4  = ladder_pole(&f->stage[3], g, y3);

    double out = (f->mix[0] * x) + (f->mix[1] * u) + (f->mix[2] * y1) + (f->mix[3] * y2) + (f->mix[4] * y3) + (f->mix[5] * y4);

    return tanh(OUTPUT_DRIVE * out) / OUTPUT_DRIVE;
}
