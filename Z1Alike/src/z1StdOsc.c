/*
 * Z1Alike - the Standard oscillator (saw and pulse), in the instrument's fixed point and in floating point.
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
// Notes: Docs/code-notes/z1StdOsc.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "z1StdOsc.h"

#define ONE              ((int32_t)0x7FFFFFFF)
#define HALF             ((int32_t)0x3FFFFFFF)
#define MINUS_HALF       ((int32_t)0xC0000001)
#define RAMP_OFFSET      ((int32_t)0x26666666) // notes §1: the ramp's offset
#define FORM_K1          ((int32_t)0x00FFFFFF) // notes §1: Wave Form's glide
#define FORM_K2          ((int32_t)0x7F000000)
#define NOTE_60_INC      (16530145.0)          // notes §2: the step that is the edge table's note 60
#define HAND_FROM        (85.0)                // notes §10: above this note a sine grows against the triangle
#define HAND_SPAN        (21.0)                // semitones
#define HAND_SINE        (1.63)                // the sine across HAND_SPAN, of the triangle's scale
#define HAND_TRIANGLE    (0.7)                 // what the triangle gives up across it
#define SINE_GAIN        (1.072 / 2.0)         // notes §6: the Sine Level's scale, at half so the word holds it
#define Q31              (2147483648.0)
#define LIFT             (0.0328)              // notes §8: the wave's level against pitch, (1 - LIFT) / (1 - LIFT x step / middle C's)
#define LIFT_FLOOR       (0.5)                 // the denominator goes no lower
#define MIDDLE_C_STEP    (2.0 * Q31 * 261.663 / 48000.0)
#define SHIFT_SIGN       (-1.0)                // notes §7: which way a positive Triangle Phase Shift moves the sine
#define ACC_TOP          (((int64_t)1 << 47) - 1)

// notes §2: the edge table, a word's scale per note at Edge 99
static const uint16_t kEdge[128] = {
    32764, 32764, 32764, 32764, 32764, 32764, 32764, 32764, 31752, 30763, 29798, 28856, 27936, 27039, 26163, 25308,
    24475, 23663, 22871, 22099, 21346, 20614, 19900, 19204, 18528, 17869, 17228, 16604, 15998, 15408, 14835, 14277,
    13736, 13210, 12700, 12204, 11723, 11257, 10804, 10365,  9940,  9528,  9129,  8742,  8368,  8007,  7657,  7318,
    6991,   6675,  6370,  6075,  5791,  5517,  5253,  4998,  4753,  4516,  4289,  4071,  3861,  3659,  3465,  3279,
    3100,   2929,  2765,  2608,  2458,  2315,  2178,  2047,  1922,  1803,  1689,  1581,  1478,  1380,  1288,  1200,
    1116,   1037,   962,   892,   825,   762,   703,   647,   595,   546,   500,   457,   417,   379,   344,   312,
    282,     254,   228,   204,   183,   162,   144,   127,   112,    98,    86,    74,    64,    55,    47,    40,
    34,       28,    23,    19,    15,    12,    10,     7,     6,     4,     3,     2,     1,     1,     0,     0,
};

// ---- the controls' words - notes §2 ---------------------------------------------------------------------------

static int32_t word16(int32_t x) {   // a 16-bit fraction as a word: x.x
    return (x >= 32767) ? ONE : ((x <= -32767) ? -ONE : (int32_t)(x * 0x10002));
}

static double fraction_of(double v) {   // a 0..99 control as a fraction, 50 exactly a half
    return (lround(v) == 50) ? 0.5 : (v / 99.0);
}

static int32_t fraction16(double v) {   // a 0..99 control in 32767ths, toward zero
    return (int32_t)((v < 0.0) ? -floor(-v * 32767.0 / 99.0) : floor(v * 32767.0 / 99.0));
}

static int32_t form16(double v) {   // notes §6: Wave Form in hundredths, so 50 is exactly a half; 99 is full scale
    if (fabs(v) >= 99.0) {
        return (v < 0.0) ? -32767 : 32767;
    }
    return (int32_t)((v < 0.0) ? -floor(-v * 32767.0 / 100.0) : floor(v * 32767.0 / 100.0));
}

#define EDGE_FLOOR_STEP     (3380.0) // notes §9: the Z1's Edge 0 and 1
#define EDGE_FLOOR_POWER    (0.29)
#define EDGE_TOP_WORD       (36.0)   // notes §11: the table's floor at EDGE_TOP_AT, halving an octave up
#define EDGE_TOP_AT         (111.0)
#define EDGE_BASE_WORD      (27386.0) // notes §12: the Standard oscillator's edge word under its Edge, base + scale x table^rise
#define EDGE_BASE_SCALE     (353.8)
#define EDGE_BASE_RISE      (1.16)

static int32_t edge_step(int e) {   // Edge's 16-bit scale, in two straight halves meeting at a half
    e = (e < 1) ? 1 : ((e > 99) ? 99 : e);
    return (e == 50) ? 32768 : ((662 * e) - ((e < 50) ? 2 : 4));
}

static double edge_note(double increment) {   // notes §2: the edge table's note, to the cent
    double inc = fmin(fmax(increment * Q31, 1.0), 2147483647.0);

    return round(100.0 * (60.0 + (12.0 * log2(inc / NOTE_60_INC)))) / 100.0;
}

static double edge_table(double note) {   // notes §11: the table, held at its top line past where it runs out
    int at = (int)fmin(127.0, fmax(0.0, ceil(note)));

    return fmax((double)kEdge[at], EDGE_TOP_WORD * pow(2.0, -(ceil(note) - EDGE_TOP_AT) / 12.0));
}

int32_t z1_std_osc_edge_word(double edge, double increment) {   // notes §2; the Ring, Cross and Sync oscillators' law
    double h    = edge_table(edge_note(increment));
    double step = fmax(edge_step((int)lround(edge)), EDGE_FLOOR_STEP * pow(h / 32768.0, EDGE_FLOOR_POWER));   // notes §9

    return (int32_t)(h * step);
}

static int32_t std_edge_word(double edge, double increment) {   // notes §12
    double note = edge_note(increment);
    int    at   = (int)fmin(127.0, fmax(0.0, ceil(note)));
    double step = (lround(edge) < 1) ? 0.0 : edge_step((int)lround(edge));

    return (int32_t)fmin(2147483647.0, (edge_table(note) * step) + EDGE_BASE_WORD + (EDGE_BASE_SCALE * pow((double)kEdge[at], EDGE_BASE_RISE)));
}

tZ1StdOscWords z1_std_osc_words(const tZ1StdOscSound * s, double increment) {
    double         inc  = fmin(fmax(increment * Q31, 1.0), 2147483647.0);
    double         note = round(100.0 * (60.0 + (12.0 * log2(inc / NOTE_60_INC)))) / 100.0; // notes §2: to the cent
    int32_t        ramp = (lround(s->rampLevel) == 50) ? 16384 : fraction16(fmax(0.0, s->rampLevel));
    double         hand = fmax(0.0, (note - HAND_FROM) / HAND_SPAN);                        // notes §10
    tZ1StdOscWords w;

    w.inc       = (int32_t)lround(inc);
    w.edge      = std_edge_word(s->edge, increment);
    w.half      = s->pulse ? MINUS_HALF : HALF;
    w.sine      = word16((int32_t)lround(ramp * HAND_SINE * hand / 4.0));   // at a quarter, read x4
    w.sineLevel = word16((int32_t)lround(SINE_GAIN * fraction16(fmin(99.0, fmax(0.0, s->sineLevel)))));
    w.ramp      = word16((int32_t)lround(ramp * fmax(0.0, 1.0 - (HAND_TRIANGLE * hand))));
    double         lift = (1.0 - LIFT) / fmax(LIFT_FLOOR, 1.0 - (LIFT * inc / MIDDLE_C_STEP));             // notes §8

    w.wave      = (int32_t)floor(lift * fmin(99.0, fmax(0.0, s->waveLevel)) * (double)ONE / 99.0 / 2.0);   // at half: a saw is two saws summed, a pulse's products are doubled
    w.doubled   = s->pulse ? 1 : 0;
    w.form      = word16(form16(fmin(99.0, fmax(-99.0, s->waveForm))));
    w.shift     = (int32_t)lround(SHIFT_SIGN * copysign(fraction_of(fabs(fmin(99.0, fmax(-99.0, s->phaseShift)))), s->phaseShift) * (double)ONE); // notes §7: 50 a quarter cycle
    return w;
}

static double clip1(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

// ---- the instrument's arithmetic - notes §3 --------------------------------------------------------------------

static int64_t times(int32_t c, int32_t a) {   // a word through the multiplier's A port
    return ((int64_t)c * (int64_t)(int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15;
}

static int64_t times24(int32_t c, int32_t d) {   // a coefficient times a 24-bit sample
    return ((int64_t)c * d) >> 7;
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated at 48 bits
    static const int64_t before[5] = {0xF800000000000, 0, 0xFE00000000000, 0, 0xFF80000000000};
    int64_t              top       = m & before[shift];
    bool                 over      = (top != 0) && (top != before[shift]);
    int64_t              r         = m * ((int64_t)1 << shift);
    int64_t              after     = r & 0xF800000000000;

    over |= (after != 0) && (after != 0xF800000000000);
    return over ? ((m < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m, int shift) {   // a store of the accumulator's high word
    return (int32_t)(uint32_t)(uint64_t)(read_out(m, shift) >> 16);
}

static int32_t sample24(int64_t m) {   // a store as a 24-bit sample
    return (int32_t)(read_out(m, 0) >> 24);
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int32_t magnitude(int32_t a) {
    return ((a < 0) && (a != INT32_MIN)) ? -a : a;
}

int32_t z1_std_osc_shaped(int32_t phase, int32_t edge) {   // notes §1: phase x (1 - (1 - E)^4), E rising from the wrap
    int32_t towards = wrap((int64_t)ONE - magnitude(phase));
    int32_t e1      = high(times(edge, towards), 4);
    int32_t e2      = high((int64_t)e1 << 16, 4);
    int32_t y       = wrap((int64_t)ONE - high((int64_t)e2 << 16, 2));
    int32_t y2      = high(times(y, y), 0);
    int32_t z       = wrap((int64_t)ONE - high(times(y2, y2), 0));

    return high(times(phase, z), 0);
}

void z1_std_osc_glide(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    o->form  = high(times(FORM_K1, w->form) + times(FORM_K2, o->form), 0);
    o->fform = clip1(((FORM_K1 / Q31) * (w->form / Q31)) + ((FORM_K2 / Q31) * o->fform));
}

double z1_std_osc_fixed(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    o->phase = wrap((int64_t)o->phase + w->inc);

    int32_t p      = o->phase;
    int32_t saw1   = sample24(times(HALF, z1_std_osc_shaped(p, w->edge)));
    int32_t p2     = wrap((int64_t)wrap((int64_t)wrap((int64_t)o->form + p) + w->half) + MINUS_HALF);
    int32_t saw2   = sample24(times(w->half, z1_std_osc_shaped(p2, w->edge)));
    int32_t square = high(times(p, p), 0);
    int32_t corner = wrap((int64_t)HALF - magnitude(p2));
    int32_t ramp   = wrap((int64_t)RAMP_OFFSET - wrap((int64_t)square - high(times(corner, corner), 0))) >> 8;
    int32_t q      = wrap((int64_t)wrap((int64_t)p + MINUS_HALF) + w->shift);
    int32_t sine   = high(times(q, wrap((int64_t)ONE - magnitude(q))), 0);
    int32_t q0     = wrap((int64_t)p + MINUS_HALF);   // notes §10: the handover's sine, unshifted
    int32_t sine0  = high(times(q0, wrap((int64_t)ONE - magnitude(q0))), 0);
    int64_t m      = (4 * times(w->sine, sine0)) + (4 * times(w->sineLevel, sine)) + times24(w->ramp, ramp) + ((times24(w->wave, saw2) + times24(w->wave, saw1)) << w->doubled);

    return sample24(m) / 8388608.0;
}

// ---- floating point - notes §4 ---------------------------------------------------------------------------------

static double wrap1(double x) {
    return x - (2.0 * floor((x + 1.0) / 2.0));
}

double z1_std_osc_shaped_float(double phase, double edge) {
    double e = clip1(1024.0 * edge * (1.0 - fabs(phase)));
    double y = 1.0 - e;

    return phase * (1.0 - (y * y * y * y));
}

double z1_std_osc_float(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    double edge = w->edge / Q31;
    double half = w->half / Q31;

    o->fphase = wrap1(o->fphase + (w->inc / Q31));

    double p    = o->fphase;
    double p2   = wrap1(p + o->fform + half - 0.5);
    double ramp = (RAMP_OFFSET / Q31) - (p * p) + ((0.5 - fabs(p2)) * (0.5 - fabs(p2)));
    double q    = wrap1(p - 0.5 + (w->shift / Q31));
    double q0   = wrap1(p - 0.5);

    return clip1(((4.0 * w->sine / Q31) * q0 * (1.0 - fabs(q0))) + ((4.0 * w->sineLevel / Q31) * q * (1.0 - fabs(q))) + ((w->ramp / Q31) * ramp)
                 + ((w->wave / Q31) * (w->doubled ? 2.0 : 1.0) * ((0.5 * z1_std_osc_shaped_float(p, edge)) + (half * z1_std_osc_shaped_float(p2, edge)))));
}

void z1_std_osc_reset(tZ1StdOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_std_osc_restart(tZ1StdOsc * o) {
    o->phase  = 0;
    o->fphase = 0.0;
}
