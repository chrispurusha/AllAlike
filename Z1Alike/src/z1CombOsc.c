/*
 * Z1Alike - the Comb Filter oscillator.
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
// Notes: Docs/code-notes/z1CombOsc.md - "// notes §k" refers there.

#include <string.h>

#include "../../Shared/pzParts.h"
#include "z1CombOsc.h"

#define FEEDBACK_GLIDE      (1.0 / 241.0)
#define LENGTH_GLIDE        (1.0 / 410.0)
#define FEEDBACK_MOST       (0.88)                  // notes §11: with an input playing on
#define GAIN_SCALE          (0.31)                  // notes §11: the input's gain, times the cube root of what the feedback leaves
#define HIGH_DAMP_TOP       (0.94)                  // notes §14: 1 - the loop low-pass's centre tap, at High Damp 99, and its curve
#define HIGH_DAMP_CURVE     (2.25)
#define COMB_SCALE          (4.0)                   // notes §15: how far under full scale the loop runs
#define WAVE_HEIGHT         (0.0526 / COMB_SCALE)
#define NOISE_LEVEL         (0.25 / COMB_SCALE)
#define OUTPUT_GAIN         (37.5 * COMB_SCALE)
#define KICK_LOSS           (0.219)                 // notes §13: a kicked loop's loss a period, in dB
#define KICK_LOSS_POWER     (1.467)
#define IMPULSE_SPAN        (1.3)                   // notes §13: the Impulse's span in samples at Width 0, and the octaves Width adds
#define IMPULSE_OCTAVES     (5.3)
#define IMPULSE_LIFT        (0.13)                  // its shape, IMPULSE_LIFT - u^IMPULSE_SHAPE over the span
#define IMPULSE_SHAPE       (2.8)
#define IMPULSE_RISE        (2.8)                   // its height, 1 + IMPULSE_RISE w^4
#define IMPULSE_HEIGHT      (0.18 / COMB_SCALE)
#define PULSE_LENGTH        (2.6)                   // notes §13: the Pulse Noise's span in octaves of samples, at Width 0
#define PULSE_OCTAVES       (8.5)
#define PULSE_SHAPE         (1.75)                  // its envelope, 1 - u^PULSE_SHAPE over the span
#define PULSE_RISE          (21.0)                  // its height from Width 0 to PULSE_RISE_END, dB, and the curve of it
#define PULSE_RISE_CURVE    (1.6)
#define PULSE_RISE_END      (0.75)
#define PULSE_HEIGHT        (0.19 / COMB_SCALE)
#define LINE_MASK           (Z1_COMB_LINE - 1)

enum {
    INPUT_OSC,
    INPUT_SUB,
    INPUT_FILTER1,
    INPUT_FILTER2,
    INPUT_PULSE,
    INPUT_IMPULSE
};

static double kicked_feedback(double dial) {   // notes §13
    return (dial > 0.0) ? pow(10.0, -KICK_LOSS * pow((1.0 - dial) / dial, KICK_LOSS_POWER) / 20.0) : 0.0;
}

static double level_moved(const tZ1CombOscSound * s, double by) {   // notes §11: it scales the levels and the kicks
    double depth = pz_share(s->levelAmount);

    return (s->levelSource == 0) ? 1.0 : pz_limit((depth >= 0.0) ? (1.0 - (depth * (1.0 - by))) : (1.0 + (depth * by)), 0.0, 1.0);
}

tZ1CombOscSet z1_comb_osc_set(const tZ1CombOscSound * s, double increment, double rate, const tZ1CombOscMods * m) {
    double        step     = pz_limit(increment, 1e-9, 1.0);
    bool          kicked   = (s->input >= INPUT_PULSE);
    double        dial     = pz_limit(pz_share_up(s->feedback) + (pz_share(s->feedbackAmount[0]) * m->feedback[0]) + (pz_share(s->feedbackAmount[1]) * m->feedback[1]), 0.0, 1.0);
    double        feedback = kicked ? kicked_feedback(dial) : fmin(pz_ease(dial), FEEDBACK_MOST);
    double        width    = pz_limit(round(s->width), 0.0, 99.0) / 99.0;
    double        level    = level_moved(s, m->level);
    double        damp     = pz_limit(pz_share_up(s->highDamp) + (pz_share(s->highDampAmount) * m->highDamp), 0.0, 1.0);
    double        sides    = 0.5 * HIGH_DAMP_TOP * pow(damp, HIGH_DAMP_CURVE);
    double        wave     = level * pz_limit(round(s->waveLevel), 0.0, 99.0) / 99.0;
    tZ1CombOscSet set      = {
        .step       = step,
        .length     = pz_limit((2.0 / step) - 1.0,                                              1.0, Z1_COMB_LINE - 2),
        .feedback   = feedback,
        .gain       = kicked ? GAIN_SCALE : fmin(GAIN_SCALE * cbrt(1.0 - feedback), 1.0 - feedback),
        .waveLevel  = WAVE_HEIGHT * wave,
        .noiseLevel = NOISE_LEVEL * level * pz_limit(round(s->noiseLevel),                      0.0,      99.0) / 99.0,
        .centre     =                                          1.0 - (2.0 * sides),
        .sides      = sides,
        .input      = (int)pz_limit(s->input,                                      INPUT_OSC,        INPUT_IMPULSE)
    };

    if (set.input == INPUT_IMPULSE) {
        set.kick     = IMPULSE_HEIGHT * wave * (1.0 + (IMPULSE_RISE * pow(width, 4.0)));
        set.kickSpan = IMPULSE_SPAN * exp2(IMPULSE_OCTAVES * pow(width, 0.75));
    } else {
        set.kick     = PULSE_HEIGHT * wave * pow(10.0, -PULSE_RISE * (1.0 - pow(fmin(1.0, width / PULSE_RISE_END), PULSE_RISE_CURVE)) / 20.0);
        set.kickSpan = exp2(PULSE_LENGTH + (PULSE_OCTAVES * width));
    }
    set.kickSpan = fmax(1.0, set.kickSpan * rate / 48000.0);
    return set;
}

// notes §1: what comes round a comb's loop: the line read between two samples by an all-pass, then the loop low-pass
static double comb_read(tZ1Comb * c, uint32_t near, double allpass, const tZ1CombOscSet * s) {
    double now = pz_clip(c->line[(near + 1) & LINE_MASK] + (allpass * (c->line[near & LINE_MASK] - c->last)));
    double low = (s->centre * c->last) + (s->sides * (now + c->before));

    c->before = c->last;
    c->last   = now;
    return low;
}

static double kick(tZ1CombOsc * o, const tZ1CombOscSet * s, double noise) {   // notes §13: once as the note starts, then nothing
    if (o->kickLeft <= 0) {
        return 0.0;
    }
    double u = (ceil(s->kickSpan) - o->kickLeft) / s->kickSpan;

    o->kickLeft--;
    return s->kick * ((s->input == INPUT_IMPULSE) ? (IMPULSE_LIFT - pow(u, IMPULSE_SHAPE)) : (2.0 * noise * (1.0 - pow(u, PULSE_SHAPE))));
}

double z1_comb_osc_next(tZ1CombOsc * o, const tZ1CombOscSet * s, const tZ1CombOscInputs * in) {
    if (!o->started) {
        o->started  = true;
        o->feedback = s->feedback;
        o->length   = s->length;
    }

    if (o->armed) {
        o->armed    = false;
        o->kickLeft = (int32_t)ceil(s->kickSpan);
    }
    pz_glide(&o->feedback, s->feedback, FEEDBACK_GLIDE);
    pz_glide(&o->length, s->length, LENGTH_GLIDE);
    pz_step(&o->phase, s->step);

    bool     kicked  = (s->input >= INPUT_PULSE);
    double   source  = (s->input == INPUT_OSC) ? in->other : ((s->input == INPUT_SUB) ? in->sub : in->filtered);
    double   x       = kicked ? kick(o, s, in->noise) : ((s->waveLevel * pz_clip(source)) + (s->noiseLevel * pz_clip(in->noise)));
    double   whole   = floor(o->length);
    double   part    = o->length - whole;
    double   allpass = (1.0 - part) / (1.0 + part);
    uint32_t near    = o->at + (uint32_t)whole;
    double   out     = pz_clip((s->gain * x) + (o->feedback * comb_read(&o->first, near, allpass, s)));
    double   round2  = comb_read(&o->second, near, allpass, s);

    o->first.line[o->at]  = (float)out;

    if (!kicked) {   // notes §13: one comb rings a kick
        out = pz_clip((s->gain * out) + (o->feedback * round2));
    }
    o->second.line[o->at] = (float)out;
    o->at                 = (o->at - 1) & LINE_MASK;
    return OUTPUT_GAIN * out;
}

void z1_comb_osc_reset(tZ1CombOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_comb_osc_trigger(tZ1CombOsc * o) {
    o->armed = true;
}
