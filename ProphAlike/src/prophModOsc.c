/*
 * ProphAlike - the MOD oscillator (Ring, Cross, Sync), in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/prophModOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "prophModOsc.h"

#define ONE          ((int32_t)0x7FFFFFFF)
#define HALF         ((int32_t)0x3FFFFFFF)
#define Q31          (2147483648.0)
#define Q23          (8388608.0)
#define GLIDE        ((int32_t)0x00FFFFFF)   // notes §3: the depth moves 1/128 of the way a sample
#define KEEP         ((int32_t)0x7F000000)
#define EDGE_STEP    (7724)                  // notes §2: Sync's edge word per 15-bit step of the shape
#define FADE_TOP     (128.125)               // notes §2: the pitch at which the phase fade vanishes
#define M52          ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP      ((int64_t)0x7FFFFFFFFFFF)

// ---- the words - notes §2 ------------------------------------------------------------------------------------------

static int32_t dial(double v, int low, int top) {
    long d = lround(v);

    return (int32_t)((d < low) ? low : ((d > top) ? top : d));
}

static int32_t fraction15(int32_t v) {
    return (v == 50) ? 0x4000 : ((v * 32767) / 99);
}

static int32_t signed15(double v) {
    int32_t d = dial(v, -99, 99);

    return (d < 0) ? -fraction15(-d) : fraction15(d);
}

static int32_t moved(int32_t amount, int32_t value) {
    return (int32_t)floor(((double)amount * value) / 32768.0);
}

static int32_t word15(int32_t h) {
    return (h >= 0x7FFF) ? ONE : ((h <= 0) ? 0 : (h * 0x10002));
}

tProphModOscWords proph_mod_osc_words(const tProphModOscSound * s, double increment, double note, int32_t egValue, int32_t sourceValue) {
    int32_t           shape = fraction15(dial(s->syncShape, 1, 99));   // notes §2: 0 acts as 1
    double            fade  = floor(pow(fmax(0.0, (FADE_TOP - note) / 8.0), 4.0));
    tProphModOscWords w;

    w.inc          = (int32_t)lround(fmin(fmax(increment * Q31, 1.0), 2147483647.0));
    w.depth        = word15(fraction15(dial(s->depth, 0, 99)) + moved(signed15(s->depthEgAmount), egValue) + moved(signed15(s->depthAmount), sourceValue));
    w.edge         = EDGE_STEP * shape;
    w.fade         = (int32_t)fmin(fade * shape, 2147483647.0);
    w.type         = dial(s->type, 0, 2);
    w.input        = dial(s->input, 0, 2);
    w.ringCarrier  = dial(s->ringCarrier, 0, 2);
    w.crossCarrier = dial(s->crossCarrier, 0, 2);
    w.slaveWave    = dial(s->slaveWave, 0, 1);
    return w;
}

// ---- the instrument's arithmetic - notes §1 ------------------------------------------------------------------------

static int64_t wrap52(int64_t m) {
    return (int64_t)((uint64_t)m << 12) >> 12;
}

static int32_t wrap(int64_t v) {
    return (int32_t)(uint32_t)(uint64_t)v;
}

static int32_t signed24(int64_t v) {
    return (int32_t)((uint32_t)(uint64_t)v << 8) >> 8;
}

static int64_t times(int32_t c, int32_t a) {
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15);
}

static int64_t times24(int32_t c, int32_t d) {
    return wrap52(((int64_t)c * d) >> 7);
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated
    int64_t before = (shift == 0) ? 0xF800000000000 : ((shift == 2) ? 0xFE00000000000 : 0xFF80000000000);
    int64_t u      = wrap52(m) & M52;
    int64_t r      = wrap52(m) * ((int64_t)1 << shift);
    bool    over   = ((u & before) != 0) && ((u & before) != before);

    over |= ((r & 0xF800000000000) != 0) && ((r & 0xF800000000000) != 0xF800000000000);
    return over ? ((wrap52(m) < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m, int shift) {
    return wrap(read_out(m, shift) >> 16);
}

static int32_t magnitude(int32_t a) {
    return ((a < 0) && (a != INT32_MIN)) ? -a : a;
}

static int32_t fourth_off(int32_t b) {   // 1 - (1 - b)^4
    int32_t a  = wrap((int64_t)ONE - b);
    int32_t sq = high(times(a, a), 0);

    return wrap((int64_t)ONE - high(times(sq, sq), 0));
}

static int32_t steep(int32_t c, int32_t x) {   // 256 c x, saturated
    return high((int64_t)high(times(c, x), 4) * 65536, 4);
}

static int32_t sine(int32_t phase) {   // notes §1: 4 p (1 - |p|)
    return high(times(phase, wrap((int64_t)ONE - magnitude(phase))), 2);
}

static int32_t sample24(double v) {
    return (int32_t)floor(fmin(fmax(v, -1.0), 1.0 - (1.0 / Q23)) * Q23);
}

static int32_t input24(const tProphModOscWords * w, const tProphModOscInputs * in) {
    return sample24((w->input == 1) ? in->feedback : ((w->input == 2) ? in->noise : in->osc1));
}

static void start(tProphModOsc * o, const tProphModOscWords * w) {
    if (!o->started) {
        o->started = true;
        o->depth   = w->depth;
        o->fdepth  = w->depth / Q31;
    }
}

double proph_mod_osc_fixed(tProphModOsc * o, const tProphModOscWords * w, const tProphModOscInputs * in) {
    start(o, w);

    int32_t x      = input24(w, in);
    int32_t master = ((w->input == 0) ? sample24(in->osc1Phase) : x) * 256;   // notes §4: Sync follows OSC 1's phase

    // Sync - notes §1
    bool    reset  = (master >= 0) && (high(times(o->last, master), 0) <= 0);
    int32_t edge   = fourth_off(steep(w->edge, magnitude(o->last)));

    o->last       = master;
    o->syncPhase  = reset ? 0 : wrap((int64_t)o->syncPhase + w->inc);

    int32_t fade   = fourth_off(steep(w->fade, wrap((int64_t)ONE - magnitude(o->syncPhase))));
    int32_t saw0   = high(times(edge, o->syncPhase), 0);
    int32_t sync   = (w->slaveWave == 1) ? wrap((int64_t)HALF - magnitude(saw0)) : high(times(saw0, fade) >> 1, 0);

    // Cross
    int64_t pushed = times24(o->depth, x);

    o->depth      = high(times(w->depth, GLIDE) + times(o->depth, KEEP), 0);
    o->crossPhase = wrap((int64_t)w->inc + wrap((int64_t)o->crossPhase + high(pushed, 0)));

    int32_t csin   = sine(o->crossPhase);
    int32_t cross  = (w->crossCarrier == 1) ? o->crossPhase : ((w->crossCarrier == 0) ? csin : high((int64_t)csin * 65536, 4));

    // Ring
    o->ringPhase  = wrap((int64_t)o->ringPhase + w->inc);

    int32_t rsin   = sine(o->ringPhase);
    int32_t car    = (w->ringCarrier == 1) ? o->ringPhase : ((w->ringCarrier == 0) ? rsin : high((int64_t)rsin * 65536, 4));
    int32_t r      = high(times24(car, x), 0);
    int32_t ring   = signed24(read_out(times(r, wrap((int64_t)ONE - magnitude(r))), 2) >> 24);

    int32_t out    = (w->type == 0) ? ring : (signed24((uint32_t)((w->type == 1) ? cross : sync) >> 8));

    return out / Q23;
}

// ---- floating point - notes §5 -------------------------------------------------------------------------------------

static double wrapped(double v) {
    return v - (2.0 * floor((v + 1.0) * 0.5));
}

static double held(double v) {
    return fmin(fmax(v, -1.0), 1.0);
}

static double ffourth_off(double b) {
    double a = 1.0 - b;

    return 1.0 - (a * a * a * a);
}

static double fsine(double p) {
    return held(4.0 * p * (1.0 - fabs(p)));
}

double proph_mod_osc_float(tProphModOsc * o, const tProphModOscWords * w, const tProphModOscInputs * in) {
    start(o, w);

    double x      = held((w->input == 1) ? in->feedback : ((w->input == 2) ? in->noise : in->osc1));
    double master = (w->input == 0) ? held(in->osc1Phase) : x;
    bool   reset  = (master >= 0.0) && ((o->flast * master) < (1.0 / Q31));
    double edge   = ffourth_off(fmin(1.0, 256.0 * (w->edge / Q31) * fabs(o->flast)));

    o->flast       = master;
    o->fsyncPhase  = reset ? 0.0 : wrapped(o->fsyncPhase + (w->inc / Q31));

    double fade   = ffourth_off(fmin(1.0, 256.0 * (w->fade / Q31) * (1.0 - fabs(o->fsyncPhase))));
    double saw0   = edge * o->fsyncPhase;
    double sync   = (w->slaveWave == 1) ? (0.5 - fabs(saw0)) : (0.5 * saw0 * fade);
    double pushed = o->fdepth * x;

    o->fdepth      = ((GLIDE / Q31) * (w->depth / Q31)) + ((KEEP / Q31) * o->fdepth);
    o->fcrossPhase = wrapped(o->fcrossPhase + (w->inc / Q31) + pushed);

    double csin   = fsine(o->fcrossPhase);
    double cross  = (w->crossCarrier == 1) ? o->fcrossPhase : ((w->crossCarrier == 0) ? csin : held(16.0 * csin));

    o->fringPhase  = wrapped(o->fringPhase + (w->inc / Q31));

    double rsin   = fsine(o->fringPhase);
    double car    = (w->ringCarrier == 1) ? o->fringPhase : ((w->ringCarrier == 0) ? rsin : held(16.0 * rsin));
    double r      = car * x;
    double ring   = held(4.0 * r * (1.0 - fabs(r)));

    return (w->type == 0) ? ring : ((w->type == 1) ? cross : sync);
}

void proph_mod_osc_reset(tProphModOsc * o) {
    memset(o, 0, sizeof(*o));
}

void proph_mod_osc_restart(tProphModOsc * o) {
    o->last  = o->syncPhase = o->crossPhase = o->ringPhase = 0;
    o->flast = o->fsyncPhase = o->fcrossPhase = o->fringPhase = 0.0;
}
