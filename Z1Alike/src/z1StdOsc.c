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
#define HAND_FROM        (78.97)               // notes §10: above this key a sine grows against the triangle
#define HAND_SPAN        (21.0)                // semitones
#define HAND_SINE        (1.63)                // the sine across HAND_SPAN, of the triangle's scale
#define HAND_TRIANGLE    (0.7)                 // what the triangle gives up across it
#define SINE_GAIN        (1.072 / 2.0)         // notes §6: the Sine Level's scale, at half so the word holds it
#define TRIANGLE_GAIN    (1.07 / 2.0)          // and the Triangle Level's
#define Q31              (2147483648.0)
#define LIFT             (0.0328)              // notes §8: the wave's level against pitch, (1 - LIFT) / (1 - LIFT x step / middle C's)
#define LIFT_BEND        (0.65)                // and how it eases off near the top
#define LIFT_FLOOR       (0.5)                 // the denominator goes no lower
#define MIDDLE_C_HZ      (261.663)
#define MIDDLE_C_STEP    (2.0 * Q31 * MIDDLE_C_HZ / 48000.0)
#define ACC_TOP          (((int64_t)1 << 47) - 1)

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

#define EDGE_LOW        (9.97)          // notes §13: an edge's steepness per Edge step in the lowest keys
#define EDGE_LOW_HZ     (605.6)         // above them it falls as the pitch, in hertz
#define EDGE_LOW_TOP    (48.5)          // to this note
#define EDGE_CURVE      (0.514)         // then its logarithm bends down with the octaves above middle C
#define EDGE_CURVE_1    (-0.9494)
#define EDGE_CURVE_2    (-0.0443)
#define EDGE_HIGH_HZ    (62.0)                                       // and falls as the pitch again at the very top
#define EDGE_OFFSET     (2.0)                                        // Edge 0 is two steps

static int32_t edge_word(double edge, double octave, double hertz) { // notes §13: a value of 1 is 1024
    double low   = fmin(EDGE_LOW, EDGE_LOW_HZ / hertz);
    double high  = fmax(exp(EDGE_CURVE + (EDGE_CURVE_1 * octave) + (EDGE_CURVE_2 * octave * octave)), EDGE_HIGH_HZ / hertz);
    double steps = fmin(99.0, fmax(0.0, edge)) + EDGE_OFFSET;

    return (int32_t)fmin(2147483647.0, steps * ((octave < ((EDGE_LOW_TOP - 60.0) / 12.0)) ? low : high) * Q31 / 1024.0);
}

tZ1StdOscWords z1_std_osc_words(const tZ1StdOscSound * s, double increment) {
    double         inc    = fmin(fmax(increment * Q31, 1.0), 2147483647.0);
    double         octave = log2(inc / MIDDLE_C_STEP);                                       // above middle C
    int32_t        ramp   = (lround(s->rampLevel) == 50) ? 16384 : fraction16(fmax(0.0, s->rampLevel));
    double         hand   = fmax(0.0, (60.0 + (12.0 * octave) - HAND_FROM) / HAND_SPAN);     // notes §10
    tZ1StdOscWords w;

    w.inc       = (int32_t)lround(inc);
    w.edge      = edge_word(s->edge, octave, MIDDLE_C_HZ * inc / MIDDLE_C_STEP);
    w.half      = s->pulse ? MINUS_HALF : HALF;
    w.sine      = word16((int32_t)lround(ramp * HAND_SINE * TRIANGLE_GAIN * hand / 2.0));   // at a quarter, read x4
    w.sineLevel = word16((int32_t)lround(SINE_GAIN * fraction16(fmin(99.0, fmax(0.0, s->sineLevel)))));
    w.ramp      = word16((int32_t)lround(TRIANGLE_GAIN * ramp * fmax(0.0, 1.0 - (HAND_TRIANGLE * hand))));
    double         rise   = LIFT * inc / MIDDLE_C_STEP;
    double         lift   = (1.0 - LIFT) / fmax(LIFT_FLOOR, 1.0 - (rise / (1.0 + (LIFT_BEND * rise * rise)))); // notes §8

    w.wave      = (int32_t)floor(lift * fmin(99.0, fmax(0.0, s->waveLevel)) * (double)ONE / 99.0 / 2.0);       // at half: a saw is two saws summed, a pulse's products are doubled
    w.doubled   = s->pulse ? 1 : 0;
    w.form      = word16(form16(fmin(99.0, fmax(-99.0, s->waveForm))));
    w.shift     = (int32_t)lround(copysign(fraction_of(fabs(fmin(99.0, fmax(-99.0, s->phaseShift)))), s->phaseShift) * (double)ONE); // notes §7: 50 a quarter cycle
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

static int32_t shaped(int32_t phase, int32_t edge) {   // notes §1: phase x (1 - (1 - E)^2), E rising from the wrap
    int32_t towards = wrap((int64_t)ONE - magnitude(phase));
    int32_t e1      = high(times(edge, towards), 4);
    int32_t e2      = high((int64_t)e1 * 65536, 4);
    int32_t y       = wrap((int64_t)ONE - high((int64_t)e2 * 65536, 2));

    return high(times(phase, wrap((int64_t)ONE - high(times(y, y), 0))), 0);
}

void z1_std_osc_glide(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    o->form  = high(times(FORM_K1, w->form) + times(FORM_K2, o->form), 0);
    o->fform = clip1(((FORM_K1 / Q31) * (w->form / Q31)) + ((FORM_K2 / Q31) * o->fform));
}

double z1_std_osc_fixed(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    o->phase = wrap((int64_t)o->phase + w->inc);

    int32_t p      = o->phase;
    int32_t saw1   = sample24(times(HALF, shaped(p, w->edge)));
    int32_t p2     = wrap((int64_t)wrap((int64_t)wrap((int64_t)o->form + p) + w->half) + MINUS_HALF);
    int32_t saw2   = sample24(times(w->half, shaped(p2, w->edge)));
    int32_t at     = wrap((int64_t)p + w->shift);     // notes §7: the triangle and the sine, moved against the saws
    int32_t at2    = wrap((int64_t)p2 + w->shift);
    int32_t square = high(times(at, at), 0);
    int32_t corner = wrap((int64_t)HALF - magnitude(at2));
    int32_t ramp   = wrap((int64_t)RAMP_OFFSET - wrap((int64_t)square - high(times(corner, corner), 0))) >> 8;
    int32_t q      = wrap((int64_t)at + MINUS_HALF);
    int32_t sine   = high(times(q, wrap((int64_t)ONE - magnitude(q))), 0);
    int64_t under  = (4 * times(w->sine, sine)) + (4 * times(w->sineLevel, sine)) + (2 * times24(w->ramp, ramp));
    int64_t m      = ((times24(w->wave, saw2) + times24(w->wave, saw1)) * ((int64_t)1 << w->doubled)) - under;   // notes §7: they enter inverted

    return sample24(m) / 8388608.0;
}

// ---- floating point - notes §4 ---------------------------------------------------------------------------------

static double wrap1(double x) {
    return x - (2.0 * floor((x + 1.0) / 2.0));
}

static double shaped_float(double phase, double edge) {
    double y = 1.0 - clip1(1024.0 * edge * (1.0 - fabs(phase)));

    return phase * (1.0 - (y * y));
}

double z1_std_osc_float(tZ1StdOsc * o, const tZ1StdOscWords * w) {
    double edge  = w->edge / Q31;
    double half  = w->half / Q31;

    o->fphase = wrap1(o->fphase + (w->inc / Q31));

    double p     = o->fphase;
    double p2    = wrap1(p + o->fform + half - 0.5);
    double at    = wrap1(p + (w->shift / Q31));
    double at2   = wrap1(p2 + (w->shift / Q31));
    double ramp  = (RAMP_OFFSET / Q31) - (at * at) + ((0.5 - fabs(at2)) * (0.5 - fabs(at2)));
    double q     = wrap1(at - 0.5);
    double under = ((4.0 * (w->sine + (double)w->sineLevel) / Q31) * q * (1.0 - fabs(q))) + ((2.0 * w->ramp / Q31) * ramp);

    return clip1(((w->wave / Q31) * (w->doubled ? 2.0 : 1.0) * ((0.5 * shaped_float(p, edge)) + (half * shaped_float(p2, edge)))) - under);
}

void z1_std_osc_reset(tZ1StdOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_std_osc_restart(tZ1StdOsc * o) {
    o->phase  = 0;
    o->fphase = 0.0;
}
