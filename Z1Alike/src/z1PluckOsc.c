/*
 * Z1Alike - the Pluck oscillator.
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

// Notes: Docs/code-notes/z1PluckOsc.md - "// notes §k" refers there.

#include <string.h>

#include "z1PluckOsc.h"

#define LINE_MASK           (PZ_PLUCK_LINE - 1)
#define PERIOD_TOP          (5869.757)                                  // notes §10: the longest period
#define PERIOD_KEY          (60.0)
#define PERIOD_AT_KEY       (733.877)                                   // the period at that note
#define FIXED_DELAY         (3.0)                                       // notes §10: the loop's own samples besides its lines and filters
#define SPREAD_TOP          (0.95)
#define SPREAD_SLOPE        (1.0)                                       // notes §18a: the allpasses' coefficient falls with the pitch
#define LOW_LOSS_LIFT       (0.09)                                      // notes §12d: a Damping below the top of the fade loses as if this much higher
#define LOW_LOSS_FULL       (0.30)                                      // all of it up to here
#define LOW_LOSS_TOP        (0.45)                                      // none of it from here
#define LOSS_KEY            (84)                                        // notes §10a: where the Loss and Inharmonicity Keyboard Tracks cross, on the pitch's scale (key 60)
#define GAIN_KEY            (60)                                        // notes §10a: the Decay and Release Keyboard Tracks turn about this key
#define TRACK_SPAN          (0.912)                                     // and scale the decay rate by 2^(octaves x span (1 - e^(-bend x track)))
#define TRACK_BEND          (1.525)
#define TRACK_TOP           (9.0)                                       // up to this many times
#define DOWN_FLOOR          (1.0 / 4096.0)
#define EDGE_RATE           (0.00327)                                   // notes §17a: an edge's rate at Curve 20, per sample
#define EDGE_POWER          (1.73)                                      // and its growth with the Curve past 10
#define EDGE_LOW_STEP       (4.6)                                       // notes §17i: below Curve 20 it halves every this many steps
#define REFLECT_GAIN        (6.5)                                       // notes §17b, §17e, §17h: the push less its near-end reflection, into the string
#define REFLECT_PERIOD      (183.4)                                     // as the string's length to this
#define REFLECT_BACK        (46.0)                                      // and as the near-end round trip to this, to a power
#define REFLECT_POWER       (0.3)
#define REFLECT_LENGTH      (-0.15)                                     // notes §17f, §17h: the power of the string's length
#define SLOW_EDGE           (30.0)                                      // notes §17f: edges at this Curve and below run at
#define SLOW_RATE           (0.75)                                      // this share of their rate, up to a full one by
#define SLOW_EDGE_TOP       (50.0)
#define STRIKE_TAU          (0.72e-3)                                   // notes §17e: the strike's high-pass, seconds
#define FAR_FROM            (0.52)                                      // notes §17k, §17l: one side past the other (the allpasses on B's) by this share of the string
#define FAR_SPAN            (0.11)                                      // eases the strike's high-pass over this share more
#define FAR_ALLPASS         (4.0)                                       // the allpasses counted this many times
#define FAR_TAU             (3.0e-3)                                    // to this time constant, seconds
#define PICKUP_NOISE        (0.5)                                       // notes §5b: what the Pickup leaves of the Noise Level
#define NOISE_GAIN          (1.3)                                       // notes §17h: the noise beside it
#define GENERATOR_GAIN      (4.0)                                       // notes §5a: past the noise filter, as Thru reaches the mixer at a quarter
#define STRING_DOWN         (16)                                        // the string this far below full scale
#define OUT_GAIN            (4.2)                                       // and its output raised again
#define EDGE_FLOOR          (1.0 / 128.0)
#define PLACE_END           (0.045)                                     // notes §14: where Position 0 strikes, as a share of the string
#define PLACE_SPAN          (0.91)                                      // and how far Position 99 moves it
#define PLACE_NEAR          (1.6)                                       // notes §14a: samples more at Position 0, none at 99
#define TOUCH_EXTRA         (1.0)                                       // notes §19: the Harmonics' place is a share of the lines' length and a sample more
#define DAMP_PERIOD         (183.4)                                     // notes §12: middle C's period, where the damping table is set
#define DAMP_POWER          (1.6)
#define DAMP_HIGH_KEY       (66.0)                                      // notes §12a: above this key the loss grows by
#define DAMP_CLIFF          (32.28)                                     // notes §12a: the key below which the note dies, at Damping 80
#define DAMP_CLIFF_STEP     (1.569)                                     // keys a Damping step
#define DAMP_CLIFF_WIDTH    (2.3)                                       // keys a doubling
#define DAMP_CLIFF_RATE     (94.24)                                     // dB a second at the cliff
#define GAIN_RATE           (31.9)                                      // notes §12, §12b: the gain word acts this many times a second, whatever the pitch
#define RELEASE_FASTEST     (0.30)                                      // notes §12e: what the gain keeps at Release 0
#define LOSS_STEP           (1.0 / 1024.0)                              // notes §12b: its loss a pass, in whole steps of this

// ---- the settings - notes §10 -------------------------------------------------------------------------------------

static double cubed(double v) {
    return v * v * v;
}

static double by_velocity(double control, double curve) {   // notes §10: what a Velocity Control leaves of its dial
    return 1.0 - (fabs(pz_share(control)) * ((control >= 0.0) ? (1.0 - curve) : curve));
}

static double curve_velocity(double control, double v) {   // notes §17c: what a Curve's velocity leaves of its edge's rate
    return 1.0 - (fabs(pz_share(control)) * (1.0 - cubed((control >= 0.0) ? v : (1.0 - v))));
}

static double slow_edge(double curve) {   // notes §17f
    return SLOW_RATE + ((1.0 - SLOW_RATE) * pz_limit((curve - SLOW_EDGE) / (SLOW_EDGE_TOP - SLOW_EDGE), 0.0, 1.0));
}

static double edge_rate(double curve) {   // notes §17a, §17i: an edge's rate a sample
    double shape = (curve >= 20.0) ? pow((curve - 10.0) / 10.0, EDGE_POWER) : pow(2.0, (curve - 20.0) / EDGE_LOW_STEP);

    return EDGE_RATE * shape * slow_edge(curve);
}

static double by_points(const double * at, const double * v, int n, double x) {   // linear between points, flat past the ends
    int i = 0;

    if (x <= at[0]) {
        return v[0];
    }

    if (x >= at[n - 1]) {
        return v[n - 1];
    }

    while (x > at[i + 1]) {
        i++;
    }
    return v[i] + ((v[i + 1] - v[i]) * (x - at[i]) / (at[i + 1] - at[i]));
}

// notes §12a, §12c: doublings of the loss over the two octaves above DAMP_HIGH_KEY, by L
static double high_slope(double loss) {
    static const double kAt[10]    = {0.0, 0.4, 0.6, 0.7, 0.76, 0.81, 0.85, 0.89, 0.93, 0.97};
    static const double kSlope[10] = {0.8, 0.8, 1.43, 1.35, 1.17, 0.88, 0.54, 0.311, -0.117, -0.945};

    return by_points(kAt, kSlope, 10, loss);
}

// notes §12c: doublings taken off the loss at the top of the dial
static double top_cut(double loss) {
    static const double kAt[4]  = {0.85, 0.89, 0.93, 0.97};
    static const double kCut[4] = {0.0, -0.424, -0.974, -2.403};

    return by_points(kAt, kCut, 4, loss);
}

// notes §12d: the Z1's string never loses as little as the low end of the dial says
static double low_loss_lifted(double loss) {
    return loss + (LOW_LOSS_LIFT * pz_limit((LOW_LOSS_TOP - loss) / (LOW_LOSS_TOP - LOW_LOSS_FULL), 0.0, 1.0));
}

// notes §12: the Z1's Damping, a loss set per second; the program's low-pass loses per pass
static double damping_by_time(double loss, double period) {
    static const double kAt[5]       = {0.0, 0.2, 0.4, 0.7, 1.0};
    static const double kStrength[5] = {0.0, 0.023, 0.065, 0.10, 0.13};

    if ((loss <= 0.0) || (loss >= 1.0)) {
        return loss;
    }
    int                 i            = 0;

    while ((i < 3) && (loss > kAt[i + 1])) {
        i++;
    }
    double              strength     = kStrength[i] + ((kStrength[i + 1] - kStrength[i]) * (loss - kAt[i]) / (kAt[i + 1] - kAt[i]));
    double              q            = (loss / ((1.0 - loss) * (1.0 - loss))) * strength * pow(period / DAMP_PERIOD, DAMP_POWER);
    double              key          = 60.0 + (12.0 * log2(DAMP_PERIOD / period));   // notes §12a
    double              cliff        = DAMP_CLIFF + (DAMP_CLIFF_STEP * (loss - (80.0 / 99.0)) * 99.0);
    double              perPass      = DAMP_CLIFF_RATE * pow(2.0, (cliff - key) / DAMP_CLIFF_WIDTH) * period / 48000.0;
    double              w0           = 2.0 * M_PI / period;

    q = (q * pow(2.0, top_cut(loss) + (high_slope(loss) * fmax(0.0, key - DAMP_HIGH_KEY) / 24.0))) + ((pow(10.0, perPass / 10.0) - 1.0) / (w0 * w0));

    return (q > 1e-9) ? (((2.0 * q) + 1.0 - sqrt((4.0 * q) + 1.0)) / (2.0 * q)) : 0.0;
}

// notes §10: the stiffness's own delay, in samples: its all-passes', less a little that grows with it and turns uneven near the top
static double stiff_delay(double stiffness) {
    static const double kAt[7]   = {0.850, 0.880, 0.900, 0.915, 0.930, 0.940, 0.950};
    static const double kMore[7] = {0.0, 2.0, 1.2, 4.2, 9.3, 3.2, 9.9};

    return (PZ_PLUCK_STIFF * pz_pluck_stiff_delay(stiffness)) - (0.5 * stiffness * stiffness) + by_points(kAt, kMore, 7, stiffness);
}

tZ1PluckOscSet z1_pluck_osc_set(const tZ1PluckOscSound * s, double increment, int note, double velocity, bool held,
                                double positionMod, double lossMod, double inharmonicityMod, double harmonicsMod, double noiseShare) {
    double period    = (increment > 0.0) ? fmin(2.0 / increment, PERIOD_TOP) : PERIOD_TOP;
    double pitch     = (increment > 0.0) ? (PERIOD_KEY + (12.0 * log2(PERIOD_AT_KEY * increment / 2.0))) : note;   // notes §10: the tracks follow the sounding pitch
    double track     = (pitch - LOSS_KEY) / 128.0;
    double attack    = pz_share_up(s->attackLevel) * pz_share_up(s->attackLevel) * by_velocity(s->attackLevelVelocity, velocity);
    double noise     = pz_share_up(s->noiseLevel) * (s->pickup ? PICKUP_NOISE : 1.0);
    double position  = pz_limit((pz_share_up(s->position) * by_velocity(s->positionVelocity, velocity * velocity)) + (pz_share(s->positionAmount) * positionMod), 0.0, 1.0);
    double dial      = pz_limit(pz_share_up(s->loss) + (pz_share(s->lossTrack) * track), 0.0, 1.0);
    double loss      = damping_by_time(pz_limit(low_loss_lifted(dial) + (pz_share(s->lossAmount) * lossMod), 0.0, 1.0), period);
    double stiffness = pz_limit(pz_share_up(s->inharmonicity) + ((pz_share(s->inharmonicityTrack) - SPREAD_SLOPE) * track)
                                + (pz_share(s->inharmonicityAmount) * inharmonicityMod), 0.0, SPREAD_TOP);   // notes §18, §18a
    double spread    = stiff_delay(stiffness);
    double length    = fmax(2.0, period - FIXED_DELAY - pz_pluck_dull_delay(1.0 - loss) - spread);
    double struck    = fmax(1.0, (length * (PLACE_END + (PLACE_SPAN * position))) + (PLACE_NEAR * (1.0 - position)));   // notes §14, §14a: the near side is the struck one
    double far       = fmin(ceil(length - struck), floor(length - 1.0));                                                // notes §12, §19: the far side whole, the near side the rest
    double near      = length - far;
    double past      = fabs(length - (2.0 * far) - (FAR_ALLPASS * spread)) / length;                                    // notes §17k, §17l
    double tau       = STRIKE_TAU * pow(FAR_TAU / STRIKE_TAU, pz_limit((past - FAR_FROM) / FAR_SPAN, 0.0, 1.0));
    double left      = held ? pz_ease(pz_share_up(s->decay)) : fmax(RELEASE_FASTEST, 1.0 - cubed(1.0 - pz_share_up(s->release)));   // notes §12e
    double rate      = fmin(TRACK_TOP, exp2((note - GAIN_KEY) / 12.0 * TRACK_SPAN * (1.0 - exp(-TRACK_BEND * pz_share(held ? s->decayTrack : s->releaseTrack)))));   // notes §10a: by the key played
    double lost      = 1.0 - pow(left, rate * GAIN_RATE * period / 48000.0);
    double harmonics = (s->harmonicsPosition < 99.0) ? fmin(1.0, fabs(pz_share(s->harmonicsAmount) * harmonicsMod)) : 0.0;
    double up        = 99.0 * pz_share_up(s->curveUp);
    double down      = 99.0 * pz_share_up(s->curveDown);
    double back      = fmin(near, far + spread);

    return (tZ1PluckOscSet){
        .string   = {
            .near         = near,
            .far          = far,
            .loop         =                                        1.0 - (LOSS_STEP * floor(lost / LOSS_STEP)),// notes §12, §12b, §10a
            .stiffness    = stiffness,
            .brightness   =                                                                         1.0 - loss,
            .noiseLevel   = attack * noise * by_velocity(s->noiseLevelVelocity,                                velocity),
            .level        =                                                       0.5 * attack * (1.0 - noise),
            .noiseType    = (tPzPluckNoiseType)pz_limit(s->noiseFilterType,                                             0,            2),
            .noiseTuning  = pz_share_up(s->noiseFc) * pz_share_up(s->noiseFc) * by_velocity(s->noiseFcVelocity, velocity),
            .noiseDamping =                                                  1.0 - (pz_limit(s->noiseResonance,       0.0, 99.0) / 99.0),
            .edge         = EDGE_FLOOR + ((0.75 - EDGE_FLOOR) * cubed(pz_share_up(s->edge))),
            .noiseShare   = noiseShare
        },
        .up       = (up > 10.0) ? fmax(1e-9, curve_velocity(s->curveUpVelocity, velocity) * edge_rate(up)) : 0.0,                    // notes §17a, §17c
        .down     = (down > 10.0) ? fmax(DOWN_FLOOR, curve_velocity(s->curveDownVelocity, velocity) * edge_rate(down)) : DOWN_FLOOR, // notes §17g
        .held     = held,
        .touchMix = harmonics * harmonics,                                                                                           // notes §15: the read at the touch, short of the struck end by its place, never past the strike
        .touchAge = fmax(0.0, near - ((length + TOUCH_EXTRA) * (99.0 - s->harmonicsPosition) / 99.0)),
        .back     = back,
        .reflect  = REFLECT_GAIN * pow(fmax(1.0, REFLECT_PERIOD / length), REFLECT_LENGTH) * pow(REFLECT_BACK / fmax(1.0, back), REFLECT_POWER),                  // notes §17b, §17e, §17f
        .pole     = tau / (tau + (1.0 / 48000.0))
    };
}

// ---- a sample - notes §1 ------------------------------------------------------------------------------------------

static void push(tZ1PluckOsc * o, const tZ1PluckOscSet * s) {   // notes §17a: up while it climbs, then down
    bool struck = s->held && !o->held;

    o->held  = s->held;

    if (struck) {
        o->push       = (s->up == 0.0) ? 1.0 : 0.0;   // an up of 0 starts it at its top
        o->climb      = o->push;
        o->strikeBase = o->push;
        o->since      = 0;
        o->strikeIn   = 0.0;
        o->strikeOut  = 0.0;
    } else {
        o->since++;
    }
    o->climb = fmin(1.0, o->climb + s->up);

    if (s->held) {   // it holds when the key is let go
        o->push = pz_limit(o->push + ((o->climb >= 1.0) ? -s->down : s->up), 0.0, 1.0);
    }
}

// notes §17a, §17b: the push less itself one near-end round trip ago, through a high-pass (notes §17e)
static double strike(tZ1PluckOsc * o, const tZ1PluckOscSet * s) {
    uint32_t at   = o->string.at;
    uint32_t back = (uint32_t)lround(s->back);
    double   bent = 0.5 * (o->push + (o->push * o->push));   // notes §17f: the push, half bent
    double   ago  = (o->since >= back) ? o->pushAgo[(at + back) & LINE_MASK] : o->strikeBase;
    double   in   = s->reflect * s->string.level * (bent - ago);

    o->strikeOut   = s->pole * (o->strikeOut + in - o->strikeIn);
    o->strikeIn    = in;
    o->pushAgo[at] = (float)bent;
    return o->strikeOut;
}

// notes §15: the Harmonics' second read of the near side, between two samples; at age 0 the newest is not written yet
static double touched(tPzPluck * p, const tZ1PluckOscSet * s, double near) {
    uint32_t age   = (uint32_t)s->touchAge;
    double   newer = (age == 0) ? p->fromFar : (double)p->line[0][(p->at + age) & LINE_MASK];
    double   older = p->line[0][(p->at + age + 1) & LINE_MASK];

    p->read = near + (s->touchMix * (newer + ((s->touchAge - age) * (older - newer)) - near));
    return p->read;
}

double z1_pluck_osc_next(tZ1PluckOsc * o, const tZ1PluckOscSet * s) {
    tPzPluck * p     = &o->string;

    if (!p->started) {   // notes §3a
        p->loop      = s->string.loop;
        p->stiffness = s->string.stiffness;
    }
    pz_pluck_follow(p, &s->string);

    double     white = pz_pluck_white(p, &s->string);
    double     noise = NOISE_GAIN * pz_pluck_attack(p, &s->string, o->generatorFiltered ? pz_clip(o->generator) : white);   // notes §5a

    push(o, s);

    double     edge  = pz_pluck_rounded(p, &s->string, o->push);
    double     own   = s->held ? pz_clip((((o->generatorFiltered ? GENERATOR_GAIN : 1.0) * noise) + s->string.level) * edge) : 0.0;

    pz_pluck_strike(p, pz_clip((own + strike(o, s)) / STRING_DOWN));

    double     far   = fmax(0.0, floor(p->far + 0.5));   // notes §12
    double     near  = pz_pluck_read(p, fmax(1.0, p->near + p->far - far));

    if (s->touchMix > 0.0) {
        near = touched(p, s, near);
    }
    return OUT_GAIN * pz_pluck_round(p, &s->string, near, far);
}

void z1_pluck_osc_strike(tZ1PluckOsc * o) {
    o->held = false;
}

void z1_pluck_osc_reset(tZ1PluckOsc * o, uint32_t seed) {
    memset(o, 0, sizeof(*o));
    pz_pluck_reset(&o->string, seed);
}
