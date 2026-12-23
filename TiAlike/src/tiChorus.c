/*
 * TiAlike - the Chorus types after Classic.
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

// Notes: Docs/code-notes/tiEffects.md; § refers there

#include <math.h>
#include <string.h>

#include "tiChorus.h"

#ifndef TI_CHORUS_CLOCK
#define TI_CHORUS_CLOCK    (48000.0)   // the rate at which the delays' sample counts are taken, as Classic's (§13)
#endif
#define TAPS_MASK          (TI_CHORUS_TAPS - 1u)
#define SLOW_HZ            (0.0999)    // Hyper Chorus and Air Chorus have no Rate
#define TONE_HZ            (4200.0)
#define DELAY_UNIT         (65536.0)   // samples

enum {
    eDry,
    eWet1,
    eWet2,
    eWet3
};
enum {
    eHornFeed,
    eHornSwell,
    eDrumFeed,
    eDrumPeak,
    eDrumDip,
    eDrumSwell,
    eRotaryDry,
    eSwellFar
};

static double step_seconds(void) {
    return 64.0 / 44100.0;
}

static double lerp(double from, double to, double along) {
    return from + (along * (to - from));
}

static double wrap(double phase) {
    return phase - floor(phase);
}

// §26: -0.5..0.5, a sine crossfading to a triangle by shape
static double wobble(double phase, double shape) {
    double p   = wrap(phase + 0.5) - 0.5;                                      // -0.5..0.5 of a cycle
    double tri = (fabs(p) <= 0.25) ? (4.0 * p) : (((p > 0.0) ? 2.0 : -2.0) - (4.0 * p));

    return 0.5 * lerp(sin(2.0 * M_PI * p), tri, shape);
}

// First order, both halves of one split: low + high is the input
static double split_for(double hz, double rate) {
    return tan(M_PI * fmin(hz, 0.49 * rate) / rate);
}

static double pole_low(tTiChorusPole * p, double t, double x) {
    double y = ((t * (x + p->in)) + ((1.0 - t) * p->out)) / (1.0 + t);

    p->in  = x;
    p->out = y;
    return y;
}

static double pole_high(tTiChorusPole * p, double t, double x) {
    double y = ((x - p->in) + ((1.0 - t) * p->out)) / (1.0 + t);

    p->in  = x;
    p->out = y;
    return y;
}

static void set_section(tTiChorusSection * s, double hz, double q, bool high, double rate) {
    double w  = 2.0 * M_PI * hz / rate;
    double c  = cos(w);
    double al = sin(w) / (2.0 * q);
    double g  = 1.0 / (1.0 + al);

    s->b0 = 0.5 * g * (high ? (1.0 + c) : (1.0 - c));
    s->b1 = high ? (-2.0 * s->b0) : (2.0 * s->b0);
    s->a1 = 2.0 * c * g;
    s->a2 = (1.0 - al) * g;
}

static double section(tTiChorusSection * s, double x) {
    double y = (s->b0 * x) + s->z[0];

    s->z[0] = (s->b1 * x) + (s->a1 * y) + s->z[1];
    s->z[1] = (s->b0 * x) - (s->a2 * y);
    return y;
}

static void aim(tTiChorusTap * t, double samples, uint32_t over, bool jump) {
    if (jump) {
        t->at = samples;
    }
    t->step = (samples - t->at) / over;
}

// §26: a first-order allpass between two neighbours, as the instrument reads
static double read_tap(tTiChorusTap * t, const float * line, uint32_t at) {
    t->at  += t->step;

    double   from  = (double)at + (2.0 * TI_CHORUS_TAPS) - fmin(fmax(t->at, 0.0), TI_CHORUS_TAPS - 4.0);
    uint32_t i     = (uint32_t)from;
    double   f     = from - i;
    double   newer = (f > 0.0) ? line[(i + 1u) & TAPS_MASK] : 0.0;

    t->last = line[i & TAPS_MASK] + (f * (newer - t->last));
    return t->last;
}

static void glide_to(double * now, double * step, double target, uint32_t over, bool jump) {
    if (jump) {
        *now = target;
    }
    *step = (target - *now) / over;
}

void ti_chorus_reset(tTiChorus * c) {
    double rate = c->rate;

    memset(c, 0, sizeof(*c));
    c->rate      = rate;
    c->stride    = (uint32_t)fmax(1.0, floor((rate / 22050.0) + 0.1));

    double slow = rate / c->stride;

    // §26: the instrument's sweeps start anywhere; these are one such start
    c->phase[0]  = 0.603;
    c->phase[1]  = 0.363;
    c->phase[2]  = 0.608;
    c->lowSplit  = split_for(400.0, slow);
    c->highSplit = split_for(800.0, slow);
    set_section(&c->tone[0], TONE_HZ, M_SQRT1_2, false, rate);
    set_section(&c->tone[1], TONE_HZ, M_SQRT1_2, false, rate);
    set_section(&c->band[0], TONE_HZ, 0.541196, false, rate);
    set_section(&c->band[1], TONE_HZ, 1.306563, false, rate);
    set_section(&c->drumHigh, 300.0, 0.5, true, slow);
}

void ti_chorus_init(tTiChorus * c, double rate) {
    c->rate = rate;
    ti_chorus_reset(c);
}

bool ti_chorus_runs(const uint8_t * a) {
    uint8_t type = a[103];

    if ((type == eTiChorusHyper) || (type == eTiChorusAir) || (type == eTiChorusVibrato)) {
        return a[107] != 0;
    }
    return (type == eTiChorusVintage) || (type == eTiChorusRotary);
}

// §26: a word of the instrument's in hertz
static double rate_hz(double word) {
    return 25000.0 * exp2((32.0 / 3.0) * (word - 1.0));
}

static double corner_hz(double word) {
    return 61.504 * exp2((32.0 / 3.0) * word);
}

double ti_chorus_type_rate(uint8_t type, double dial) {
    double p = dial / 128.0;

    switch (type) {
        case eTiChorusVintage: return rate_hz(lerp(-0.557154, -0.057145, p));

        case eTiChorusVibrato: return rate_hz(lerp(-0.369654, 0.005346, p));

        case eTiChorusRotary:  return rate_hz(lerp(-0.408564, -0.114423, p));

        default:               return SLOW_HZ;
    }
}

// §26a: Distance's delay; Hyper Chorus, Air Chorus and Vibrato turn it into a swing
static double distance_delay(double p) {
    double i = 32.0 * p;

    return (i <= 7.0) ? (i * 128.1875 / 32768.0) : exp2((i - 32.0) * 0.2076205);
}

// §26a: the slower or shallower the sweep, the same bend of the pitch: swing x rate stays put
static double swing_for(double delay, double bend, double most, double * hz) {
    double swing = delay * bend / (16.0 * *hz) * TI_CHORUS_CLOCK / DELAY_UNIT;

    if (swing > most) {
        *hz  *= floor(8.0 * swing / most) / 8.0;
        swing = most;
    }
    return swing;
}

double ti_chorus_split_hz(double dial) {
    return corner_hz((dial / 128.0) - 0.147964);
}

static double chase(double now, double target, double hz, double seconds) {
    return now + ((target - now) * fmin(1.0, 2.0 * M_PI * hz * seconds));
}

static void turn(double * phase, double hz, double seconds) {
    *phase = wrap(*phase + (hz * seconds));
}

// One control step of the types that sweep a delay line
static void step_lines(tTiChorus * c, const uint8_t * a, uint32_t over) {
    uint8_t type    = a[103];
    bool    jump    = !c->set;
    double  seconds = over / c->rate;
    double  unit    = DELAY_UNIT * c->rate / TI_CHORUS_CLOCK;
    double  dist    = a[107] / 128.0;
    double  corner  = ti_chorus_split_hz(a[111]);
    double  mix     = a[104] / 128.0;
    double  gain[4] = {0.0, 1.0, 0.0, 0.0};

    c->distance = jump ? distance_delay(dist) : chase(c->distance, distance_delay(dist), 0.25, seconds);

    if (type == eTiChorusVintage) {
        static const double kBase[3]  = {0.002014160, 0.001144409, 0.001037598};
        static const double kSwing[3] = {0.0, 0.001586914, 0.002746582};
        int                 i         = (dist < 0.5) ? 0 : 1;
        double              base      = lerp(kBase[i], kBase[i + 1], (2.0 * dist) - i);
        double              swing     = lerp(kSwing[i], kSwing[i + 1], (2.0 * dist) - i);

        unit        = DELAY_UNIT; // §26f: in samples, whatever the rate
        turn(&c->phase[0], ti_chorus_type_rate(type, a[106]), seconds);
        double              w         = wobble(c->phase[0], 1.0);

        aim(&c->tap[0][0], unit * (base + (swing * (0.5 + w))), over, jump);
        aim(&c->tap[1][0], unit * (base + (swing * (0.5 - w))), over, jump);
        gain[eDry]  = lerp(1.0, M_SQRT1_2, mix);
        gain[eWet1] = mix;
    } else if (type == eTiChorusHyper) {
        double              hz           = SLOW_HZ;
        double              swing        = swing_for(c->distance, 0.237852, 0.007324219, &hz);
        double              depth        = a[108] / 128.0;
        static const double kSpeed[3][3] = {{1.0, 0.84, 0.7}, {1.4, 1.16, 1.0}, {2.0, 1.6, 1.4}};
        static const double kLoud[3][2]  = {{0.5, M_SQRT1_2}, {0.5, 0.57735}, {0.5, 0.5}};
        int                 i            = (depth < 0.5) ? 0 : 1;
        double              f            = (2.0 * depth) - i;

        for (int v = 0; v < 3; v++) {
            turn(&c->phase[v], hz * lerp(kSpeed[v][i], kSpeed[v][i + 1], f), seconds);

            for (int ch = 0; ch < 2; ch++) {
                aim(&c->tap[ch][v], unit * swing * (0.5625 + wobble(c->phase[v] + (0.25 * ch), 0.5)), over, jump);
            }
        }

        double              loud         = lerp(lerp(kLoud[i][0], kLoud[i][1], mix), lerp(kLoud[i + 1][0], kLoud[i + 1][1], mix), f);

        gain[eDry]  = loud * (2.0 - mix);
        gain[eWet1] = loud * mix;
        gain[eWet2] = loud * mix * fmin(1.0, 2.0 * depth);
        gain[eWet3] = loud * mix * fmax(0.0, (2.0 * depth) - 1.0);
        corner      = fmax(corner, 1.445 * TI_CHORUS_CLOCK / (DELAY_UNIT * swing));
    } else {
        bool   air   = (type == eTiChorusAir);

        c->speed[0] = jump ? a[106] : chase(c->speed[0], a[106], 0.25, seconds);

        double hz    = air ? SLOW_HZ : ti_chorus_type_rate(type, c->speed[0]);
        double swing = swing_for(c->distance, air ? 0.118926 : 0.237852, 0.0078125, &hz);

        turn(&c->phase[0], hz, seconds);
        double w     = wobble(c->phase[0], air ? 0.5 : 0.0);

        aim(&c->tap[0][0], unit * swing * (0.5 + w), over, jump);
        aim(&c->tap[1][0], unit * swing * (0.5 + (air ? -w : w)), over, jump);
    }

    for (int g = 0; g < 4; g++) {
        glide_to(&c->gain[g], &c->gainStep[g], gain[g], over, jump);
    }

    c->split = split_for(corner, c->rate);
}

static void run_lines(tTiChorus * c, const uint8_t * a, float * left, float * right, uint32_t frames) {
    bool vintage = (a[103] == eTiChorusVintage);
    int  voices  = (a[103] == eTiChorusHyper) ? 3 : 1;

    for (uint32_t f = 0; f < frames; f++) {
        for (int g = 0; g < 4; g++) {
            c->gain[g] += c->gainStep[g];
        }

        for (int ch = 0; ch < 2; ch++) {
            float * io  = (ch == 0) ? left : right;
            double  x   = io[f];
            double  wet = c->gain[eDry] * x;

            c->line[ch][c->at] = (float)(vintage ? section(&c->tone[ch], x) : x);

            for (int v = 0; v < voices; v++) {
                wet += c->gain[eWet1 + v] * read_tap(&c->tap[ch][v], c->line[ch], c->at);
            }

            io[f]              = (float)(pole_low(&c->low[ch], c->split, x) + pole_high(&c->high[ch], c->split, wet));
        }

        c->at = (c->at + 1u) & TAPS_MASK;
    }
}

// §26e: how far each place on the turning horn stands from the microphone, squared twice
static double swell(double w) {
    double u = 0.5 - w;
    double v = u * u * u * u;

    return 0.5 * (v + (v * v));
}

static const double kEchoTurn[5]  = {-0.5, 0.375, -0.375, 0.3125, -0.3125};
static const double kHornSwing[5] = {26.0, 28.0, 23.0, 26.0, 25.0};
static const double kHornDelay[5] = {31.0, 36.0, 35.0, 42.0, 39.0};
static const double kDrumSwing[3] = {23.0, 26.0, 25.0};
static const double kDrumDelay[3] = {35.0, 42.0, 39.0};
#define ROTARY_CLOCK    (25000.0)   // the delays above and below count these
#define ROTARY_SWING    (22.0)
#define ROTARY_ROOM     (43.0)
#define ROTARY_SHAPE    (0.25)

static void step_rotary(tTiChorus * c, const uint8_t * a, uint32_t over) {
    bool   jump    = !c->set;
    double seconds = over * c->stride / c->rate;
    double unit    = c->rate / (ROTARY_CLOCK * c->stride);
    double hz      = ti_chorus_type_rate(eTiChorusRotary, a[106]);
    double drum    = rate_hz(lerp(-0.425853, -0.120715, a[106] / 128.0));
    double d       = a[107] / 128.0;
    double away    = d * (1.5 - (0.5 * d));
    double mix     = a[104] / 128.0;
    double tilt    = a[109] / 128.0;

    // §26e: the rotors take their time to change speed
    c->speed[0] = jump ? hz : (c->speed[0] + ((hz - c->speed[0]) * (1.0 - exp(-seconds / 0.473))));
    c->speed[1] = jump ? drum : (c->speed[1] + ((drum - c->speed[1]) * (1.0 - exp(-seconds / 2.52))));
    turn(&c->phase[0], c->speed[0], seconds);
    turn(&c->phase[1], c->speed[1], seconds);

    for (int m = 0; m < 2; m++) {
        double          at = c->phase[0] - ((m == 0) ? 0.0 : ((a[108] / 128.0) - 0.5));
        double          w  = wobble(at, ROTARY_SHAPE);
        tTiRotarySide * s  = &c->side[m];

        aim(&s->direct, unit * ROTARY_SWING * (0.5 + w), over, jump);
        glide_to(&c->level[(m == 0) ? eHornSwell : eSwellFar], &c->levelStep[(m == 0) ? eHornSwell : eSwellFar], (1.0 - away) * swell(w), over, jump);

        for (int i = 0; i < 5; i++) {
            aim(&s->echo[i], unit * (kHornDelay[i] + (kHornSwing[i] * (0.5 + wobble(at + kEchoTurn[i], ROTARY_SHAPE)))), over, jump);
        }
    }

    double w   = wobble(c->phase[1], ROTARY_SHAPE);

    aim(&c->drumDirect, unit * ROTARY_SWING * (0.5 + w), over, jump);

    for (int i = 0; i < 3; i++) {
        aim(&c->drumEcho[i], unit * (kDrumDelay[i] + (kDrumSwing[i] * (0.5 + wobble(c->phase[1] + kEchoTurn[i], ROTARY_SHAPE)))), over, jump);
    }

    double power[2];   // §26e: a crossfade of equal power
    double wet = (mix <= 0.5) ? (M_SQRT2 * mix) : sqrt(1.0 - (2.0 * (1.0 - mix) * (1.0 - mix)));

    power[0] = (tilt >= 0.5) ? (M_SQRT2 * (1.0 - tilt)) : sqrt(1.0 - (2.0 * tilt * tilt));
    power[1] = (tilt <= 0.5) ? (M_SQRT2 * tilt) : sqrt(1.0 - (2.0 * (1.0 - tilt) * (1.0 - tilt)));
    glide_to(&c->level[eRotaryDry], &c->levelStep[eRotaryDry], (mix >= 0.5) ? (M_SQRT2 * (1.0 - mix)) : sqrt(1.0 - (2.0 * mix * mix)), over, jump);
    glide_to(&c->level[eDrumFeed], &c->levelStep[eDrumFeed], wet * power[0], over, jump);
    glide_to(&c->level[eHornFeed], &c->levelStep[eHornFeed], wet * power[1], over, jump);
    glide_to(&c->level[eDrumPeak], &c->levelStep[eDrumPeak], lerp(7.0, 1.0, away), over, jump);
    glide_to(&c->level[eDrumDip], &c->levelStep[eDrumDip], lerp(-1.0 / 14.0, 0.0, away), over, jump);
    glide_to(&c->level[eDrumSwell], &c->levelStep[eDrumSwell], swell(w), over, jump);
}

// §26e: a first-order shelf, its lows and its highs each at their own level
static double shelf(tTiChorusPole * p, double t, double low, double high, double x) {
    double l = pole_low(p, t, x);

    return (low * l) + (high * (x - l));
}

static void room(tTiRotarySide * s, double x, uint32_t at, uint32_t delay) {
    double y = x - (0.3125 * s->room[(at + TI_CHORUS_TAPS - delay) & TAPS_MASK]);

    s->room[at] = (float)y;
    s->before   = s->now;
    s->now      = y;
}

static void rotary_sample(tTiChorus * c, double x) {
    double   rate = c->rate / c->stride;
    double   t400 = c->lowSplit;
    double   t800 = c->highSplit;
    double * l    = c->level;

    for (int g = 0; g < 8; g++) {
        l[g] += c->levelStep[g];
    }

    double   low  = pole_low(&c->drumLow, t800, shelf(&c->drumShelf, t400, l[eDrumFeed], 0.5 * l[eDrumFeed], x));
    double   edge = l[eDrumPeak] * section(&c->drumHigh, low);

    low           += l[eDrumDip] * edge;
    c->drum[c->at] = (float)low;

    double   drum = read_tap(&c->drumDirect, c->drum, c->at) + (l[eDrumSwell] * edge);
    double   echo = 0.0;

    for (int i = 0; i < 3; i++) {
        echo += read_tap(&c->drumEcho[i], c->drum, c->at);
    }

    drum          += 0.57735 * echo;

    for (int m = 0; m < 2; m++) {
        tTiRotarySide * s    = &c->side[m];
        double          horn = pole_high(&s->high, t400, shelf(&s->shelf, t800, 0.5 * l[eHornFeed], l[eHornFeed], x));

        s->line[c->at] = (float)horn;

        double          near = read_tap(&s->direct, s->line, c->at) * (1.0 + (2.0 * l[(m == 0) ? eHornSwell : eSwellFar]));

        echo           = 0.0;

        for (int i = 0; i < 5; i++) {
            echo += read_tap(&s->echo[i], s->line, c->at);
        }

        room(s, near + (0.447214 * echo) + drum, c->at, (uint32_t)lround(ROTARY_ROOM * rate / ROTARY_CLOCK));
    }

    c->at          = (c->at + 1u) & TAPS_MASK;
}

static void run_rotary(tTiChorus * c, float * left, float * right, uint32_t frames) {
    for (uint32_t f = 0; f < frames; f++) {
        double x     = 0.5 * ((double)left[f] + right[f]);

        x        = section(&c->band[1], section(&c->band[0], x));
        c->skip++;

        if (c->skip >= c->stride) {
            c->skip = 0u;
            rotary_sample(c, x);
        }
        double along = (double)(c->skip + 1u) / c->stride;

        left[f]  = (float)((c->level[eRotaryDry] * left[f]) + lerp(c->side[0].before, c->side[0].now, along));
        right[f] = (float)((c->level[eRotaryDry] * right[f]) + lerp(c->side[1].before, c->side[1].now, along));
    }
}

void ti_chorus_render(tTiChorus * c, const uint8_t * a, float * left, float * right, uint32_t frames) {
    bool rotary = (a[103] == eTiChorusRotary);

    while (frames > 0u) {
        if (c->left == 0u) {
            uint32_t over = (uint32_t)lround(step_seconds() * c->rate / (rotary ? c->stride : 1u));

            if (rotary) {
                step_rotary(c, a, over);
                c->left = over * c->stride;
            } else {
                step_lines(c, a, over);
                c->left = over;
            }
            c->set = true;
        }
        uint32_t n = (frames < c->left) ? frames : c->left;

        if (rotary) {
            run_rotary(c, left, right, n);
        } else {
            run_lines(c, a, left, right, n);
        }
        left    += n;
        right   += n;
        frames  -= n;
        c->left -= n;
    }
}
