/*
 * Z1Alike - the MOD oscillator (Ring, Cross, Sync), in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/z1ModOsc.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "z1ModOsc.h"
#include "z1StdOsc.h"

#define ONE                ((int32_t)0x7FFFFFFF)
#define HALF               ((int32_t)0x3FFFFFFF)
#define Q31                (2147483648.0)
#define Q23                (8388608.0)
#define GLIDE              ((int32_t)0x00FFFFFF) // notes §3: the depth moves 1/128 of the way a sample
#define KEEP               ((int32_t)0x7F000000)
#define EDGE_STEP          (7724)                // notes §2: Sync's edge word per 15-bit step of the shape
#define FADE_TOP           (128.125)             // notes §2: the pitch at which the phase fade vanishes
#define FADE_GAIN          (64.0)                // notes §2: the Z1's fade word against the Prophecy's
#define M52                ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP            ((int64_t)0x7FFFFFFFFFFF)
#define RING_CARRIER       (2.0)             // notes §7: the carrier at no depth, Type 1, against the Cross carrier
#define RING_CARRIER_2     (0.5)             // Type 2's carrier, of Type 1's
#define RING_PRODUCT_1     (0.77)            // notes §7: the product's weight at full depth, Type 1
#define RING_PRODUCT_2     (1.02)            // and Type 2
#define RING_EDGE_ZERO     (1.2)             // notes §7, §8: Wave Edge 0 as a share of Edge 1's word, Ring
#define CROSS_EDGE_ZERO    (0.155)           // Cross
#define MOD_LEVEL          (0.55)            // notes §9: Ring, Cross and Sync against the Standard oscillator
#define CROSS_SWING        (16800.0)         // notes §8: Cross's deviation in hertz at full depth, against this engine's OSC 2 sine
#define CROSS_START        (0.25)            // and where its carrier starts, OSC 2 starting at 0
#define CROSS_CURVE        (2.75)            // and the power of the depth it grows by
#define MIDDLE_C           (261.6255653)
#define SYNC_EDGE_ZERO     (0.69)            // and Sync's shape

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

tZ1ModOscWords z1_mod_osc_words(const tZ1ModOscSound * s, double increment, double note, int32_t egValue, int32_t sourceValue) {
    int32_t        shape = (s->syncShape < 0.5) ? (int32_t)lround(SYNC_EDGE_ZERO * fraction15(1)) : fraction15(dial(s->syncShape, 1, 99));   // notes §2, §8
    double         fade  = floor(FADE_GAIN * pow(fmax(0.0, (FADE_TOP - note) / 8.0), 4.0));
    tZ1ModOscWords w;

    w.inc          = (int32_t)lround(fmin(fmax(increment * Q31, 1.0), 2147483647.0));
    w.depth        = word15(fraction15(dial(s->depth, 0, 99)) + moved(signed15(s->depthEgAmount), egValue) + moved(signed15(s->depthAmount), sourceValue));
    w.edge         = EDGE_STEP * shape;
    w.fade         = (int32_t)fmin(fade * shape, 2147483647.0);
    w.type         = dial(s->type, 0, 2);
    w.input        = dial(s->input, 0, 3);
    w.ringCarrier  = dial(s->ringCarrier, 0, 3);
    w.crossCarrier = dial(s->crossCarrier, 0, 3);
    w.slaveWave    = dial(s->slaveWave, 0, 3);
    w.perHz        = increment / (MIDDLE_C * pow(2.0, (note - 60.0) / 12.0));
    w.ringType     = dial(s->ringType, 0, 1);
    w.sawEdge      = (s->sawEdge < 0.5) ? (int32_t)lround(((s->type == 0) ? RING_EDGE_ZERO : CROSS_EDGE_ZERO) * z1_std_osc_edge_word(1.0, increment)) : z1_std_osc_edge_word(s->sawEdge, increment);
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

static double input_of(const tZ1ModOscWords * w, const tZ1ModOscInputs * in) {
    return (w->input == 1) ? in->feedback : ((w->input == 2) ? in->noise : ((w->input == 3) ? in->sub : in->osc1));
}

static double master_of(const tZ1ModOscWords * w, const tZ1ModOscInputs * in) {   // notes §4, §6: an oscillator's phase, else the signal
    return (w->input == 0) ? in->osc1Phase : ((w->input == 3) ? in->subPhase : input_of(w, in));
}

static int32_t input24(const tZ1ModOscWords * w, const tZ1ModOscInputs * in) {
    return sample24(input_of(w, in));
}

static int32_t triangle(int32_t phase) {   // notes §6
    int64_t t = 2 * ((int64_t)HALF - llabs((int64_t)phase));

    return (int32_t)((t < -ONE) ? -ONE : ((t > ONE) ? ONE : t));
}

static int32_t carrier(int choice, int32_t phase) {   // 0 Sin, 1 Saw, 2 Squ, 3 Tri
    int32_t s = sine(phase);

    return (choice == 1) ? phase : ((choice == 0) ? s : ((choice == 2) ? high((int64_t)s * 65536, 4) : triangle(phase)));
}

// notes §7: the Z1's Ring - the carrier faded into its product with the input as the depth rises
static double z1_ring(const tZ1ModOscWords * w, double car, double x) {
    double d = w->depth / Q31;
    double y = (w->ringType == 0) ? (((1.0 - d) * car) + (d * RING_PRODUCT_1 * car * x)) : (((1.0 - d) * RING_CARRIER_2 * car) + (d * RING_PRODUCT_2 * car * x));

    return RING_CARRIER * y / Z1_MOD_RING_HEADROOM;
}

// notes §8: the Z1's Cross - linear FM whose deviation in hertz, whatever the pitch, grows as a power of the depth
static double z1_cross_push(const tZ1ModOscWords * w, double depth, double x) {
    return CROSS_SWING * pow(fmax(depth, 0.0), CROSS_CURVE) * w->perHz * x;
}

static void start(tZ1ModOsc * o, const tZ1ModOscWords * w) {
    if (!o->started) {
        o->started     = true;
        o->depth       = w->depth;
        o->fdepth      = w->depth / Q31;
        o->crossPhase  = (int32_t)(CROSS_START * Q31);   // notes §8
        o->fcrossPhase = CROSS_START;
    }
}

double z1_mod_osc_fixed(tZ1ModOsc * o, const tZ1ModOscWords * w, const tZ1ModOscInputs * in) {
    start(o, w);

    int32_t x      = input24(w, in);
    int32_t master = sample24(master_of(w, in)) * 256;   // notes §4: Sync follows the other OSC's phase

    // Sync - notes §1
    bool    reset  = (master >= 0) && (high(times(o->last, master), 0) <= 0);
    int32_t edge   = fourth_off(steep(w->edge, magnitude(o->last)));

    o->last       = master;
    o->syncPhase  = reset ? 0 : wrap((int64_t)o->syncPhase + w->inc);

    int32_t fade   = fourth_off(steep(w->fade, wrap((int64_t)ONE - magnitude(o->syncPhase))));
    int32_t saw0   = high(times(edge, o->syncPhase), 0);
    int32_t sync   = (w->slaveWave == 1) ? wrap((int64_t)HALF - magnitude(saw0))   // notes §10: the Square starts low
                     : ((w->slaveWave == 2) ? ((saw0 >= 0) ? -HALF : HALF) : ((w->slaveWave == 3) ? (sine(saw0) / 2) : high(times(saw0, fade) >> 1, 0)));

    // Cross
    double  pushed = z1_cross_push(w, o->depth / Q31, x / Q23);   // notes §8

    o->depth      = high(times(w->depth, GLIDE) + times(o->depth, KEEP), 0);
    o->crossPhase = wrap((int64_t)w->inc + wrap((int64_t)o->crossPhase + (int64_t)llround(fmod(pushed, 2.0) * Q31)));

    int32_t cross  = (w->crossCarrier == 1) ? z1_std_osc_shaped(o->crossPhase, w->sawEdge) : carrier(w->crossCarrier, o->crossPhase);   // notes §8

    // Ring
    o->ringPhase  = wrap((int64_t)o->ringPhase + w->inc);

    int32_t car    = (w->ringCarrier == 1) ? z1_std_osc_shaped(o->ringPhase, w->sawEdge) : carrier(w->ringCarrier, o->ringPhase);
    int32_t ring   = sample24(z1_ring(w, car / Q31, x / Q23)); // notes §7

    int64_t full   = 2 * (int64_t)sync;                        // notes §8: the Z1's slave at full scale
    int32_t synced = (int32_t)((full > ONE) ? ONE : ((full < -ONE) ? -ONE : full));
    int32_t out    = (w->type == 0) ? ring : (signed24((uint32_t)((w->type == 1) ? cross : synced) >> 8));

    return MOD_LEVEL * (out / Q23);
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

static double fcarrier(int choice, double p) {
    double s = fsine(p);

    return (choice == 1) ? p : ((choice == 0) ? s : ((choice == 2) ? held(16.0 * s) : (1.0 - (2.0 * fabs(p)))));
}

double z1_mod_osc_float(tZ1ModOsc * o, const tZ1ModOscWords * w, const tZ1ModOscInputs * in) {
    start(o, w);

    double x      = held(input_of(w, in));
    double master = held(master_of(w, in));
    bool   reset  = (master >= 0.0) && ((o->flast * master) < (1.0 / Q31));
    double edge   = ffourth_off(fmin(1.0, 256.0 * (w->edge / Q31) * fabs(o->flast)));

    o->flast       = master;
    o->fsyncPhase  = reset ? 0.0 : wrapped(o->fsyncPhase + (w->inc / Q31));

    double fade   = ffourth_off(fmin(1.0, 256.0 * (w->fade / Q31) * (1.0 - fabs(o->fsyncPhase))));
    double saw0   = edge * o->fsyncPhase;
    double sync   = (w->slaveWave == 1) ? (0.5 - fabs(saw0))
                    : ((w->slaveWave == 2) ? ((saw0 >= 0.0) ? -0.5 : 0.5) : ((w->slaveWave == 3) ? (0.5 * fsine(saw0)) : (0.5 * saw0 * fade)));
    double pushed = z1_cross_push(w, o->fdepth, x);   // notes §8

    o->fdepth      = ((GLIDE / Q31) * (w->depth / Q31)) + ((KEEP / Q31) * o->fdepth);
    o->fcrossPhase = wrapped(o->fcrossPhase + (w->inc / Q31) + pushed);

    double cross  = (w->crossCarrier == 1) ? z1_std_osc_shaped_float(o->fcrossPhase, w->sawEdge / Q31) : fcarrier(w->crossCarrier, o->fcrossPhase);   // notes §8

    o->fringPhase  = wrapped(o->fringPhase + (w->inc / Q31));

    double car    = (w->ringCarrier == 1) ? z1_std_osc_shaped_float(o->fringPhase, w->sawEdge / Q31) : fcarrier(w->ringCarrier, o->fringPhase);
    double ring   = held(z1_ring(w, car, x));                                                 // notes §7

    return MOD_LEVEL * ((w->type == 0) ? ring : ((w->type == 1) ? cross : held(2.0 * sync))); // notes §8, §9
}

void z1_mod_osc_reset(tZ1ModOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_mod_osc_restart(tZ1ModOsc * o) {
    o->last        = o->syncPhase = o->ringPhase = 0;
    o->flast       = o->fsyncPhase = o->fringPhase = 0.0;
    o->crossPhase  = (int32_t)(CROSS_START * Q31);   // notes §8
    o->fcrossPhase = CROSS_START;
}
