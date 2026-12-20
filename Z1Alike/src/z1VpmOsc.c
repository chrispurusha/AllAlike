/*
 * Z1Alike - the VPM oscillator, in the instrument's fixed point and in floating point.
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

// Notes: Docs/code-notes/z1VpmOsc.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "z1VpmOsc.h"

#define ONE               ((int32_t)0x7FFFFFFF)
#define HALF              ((int32_t)0x3FFFFFFF)
#define Q31               (2147483648.0)
#define Q23               (8388608.0)
#define GLIDE             ((int32_t)0x00FFFFFF)  // notes §3: levels and shape move 1/128 of the way a sample
#define KEEP              ((int32_t)0x7F000000)
#define SHAPE_FLOOR       ((int32_t)0x09000000)  // notes §2: Table Shape 0
#define SHAPE_STEP        (60926)
#define SHAPE_ONE         ((int32_t)0x08000000)  // notes §8: Type1, one table cycle at 0 to 16 at 99
#define SHAPE_ONE_STEP    (61441)
#define MODULATOR_TOP     (0x46DC06D3)           // notes §2: the modulator's highest step
#define NOTE_60_INC       (16530145.0)           // the instrument's step for note 60, against which that top is set
#define FM_TOP_HZ         (19200.0)              // notes §7: the peak deviation at Mod Level 99, rising as its square
#define HZ_STEP           (Q31 / 48000.0)        // a hertz as a step of the phase, at the voice's rate
#define SINE_A            ((int32_t)0x490041AE)  // notes §1: the sine's polynomial
#define SINE_B            ((int32_t)0xADCF3318)
#define SINE_C            ((int32_t)0x0932C2B5)
#define M52               ((int64_t)0xFFFFFFFFFFFFF)
#define ACC_TOP           ((int64_t)0x7FFFFFFFFFFF)

// ---- the words - notes §2 ------------------------------------------------------------------------------------------

static int32_t dial(double v, int low, int top) {
    long d = lround(v);

    return (int32_t)((d < low) ? low : ((d > top) ? top : d));
}

static int32_t fraction15(int32_t v) {   // a dial as a 15-bit fraction, its centre exactly a half
    return (v == 50) ? 0x4000 : ((v * 32767) / 99);
}

static int32_t signed15(double v) {
    int32_t d = dial(v, -99, 99);

    return (d < 0) ? -fraction15(-d) : fraction15(d);
}

static int32_t moved(int32_t amount, int32_t value) {   // notes §4: an intensity times a modulator, rounded down
    return (int32_t)floor(((double)amount * value) / 32768.0);
}

static int32_t held15(int32_t t) {
    return (t < 0) ? 0 : ((t > 32767) ? 32767 : t);
}

static int32_t word15(int32_t h) {
    return (h >= 0x7FFF) ? ONE : (h * 0x10002);
}

static int32_t level(double v, double egAmount, int32_t eg, double amount, int32_t source, double amount2, int32_t source2) {   // notes §4, §4b
    return held15(fraction15(dial(v, 0, 99)) + moved(signed15(egAmount), eg) + moved(signed15(amount), source) + moved(signed15(amount2), source2));
}

tZ1VpmOscWords z1_vpm_osc_words(const tZ1VpmOscSound * s, double increment, double note, const tZ1VpmOscMods * m) {
    double         carrier  = fmin(fmax(increment * Q31, 1.0), 2147483647.0);
    double         track    = fmin(12.0, fmax(-12.0, (dial(s->keyTrack, -99, 99) / 99.0) * (note - 67.0)));
    double         pitch    = 128.0 * (((signed15(s->pitchAmount) / 32768.0) * (m->pitchSource / 32768.0)) + ((signed15(s->pitchAmount2) / 32768.0) * (m->pitchSource2 / 32768.0)));
    double         semis    = dial(s->semitone, -12, 96) + (((dial(s->fine, -50, 50) * 128) / 100) / 128.0) + track + pitch;
    tZ1VpmOscWords w;

    w.carrierInc     = (int32_t)lround(carrier);
    semis            = fmin(semis, 60.0 + (12.0 * log2(MODULATOR_TOP / NOTE_60_INC)) - note);   // notes §2: the top as a pitch
    w.modulatorInc   = (int32_t)lround(fmin(fmax(carrier * pow(2.0, semis / 12.0), 1.0), 2147483647.0));
    w.carrierLevel   = word15(level(s->carrierLevel, s->carrierEgAmount, m->carrierEg, s->carrierAmount, m->carrierSource, s->carrierAmount2, m->carrierSource2));
    double         egAmount = fmin(99.0, fmax(-99.0, s->modulatorEgAmount + (s->modulatorEgKeyTrack * (note - 67.0) / 12.0)));    // notes §4a

    w.modulatorLevel = word15(level(s->modulatorLevel, egAmount, m->modulatorEg, s->modulatorAmount, m->modulatorSource, s->modulatorAmount2, m->modulatorSource2));
    w.windowed       = s->shapeType != 0;
    w.shape          = (w.windowed ? SHAPE_FLOOR : SHAPE_ONE) + (level(s->tableShape, s->shapeLfoAmount, m->shapeLfo, s->shapeAmount, m->shapeSource, s->shapeAmount2, m->shapeSource2)
                                                                 * (w.windowed ? SHAPE_STEP : SHAPE_ONE_STEP));
    w.feedback       = (int32_t)(((int64_t)HALF * dial(s->feedback, 0, 99)) / 99); // notes §2
    w.carrierWave    = dial(s->carrierWave, 0, 3);
    w.modulatorWave  = dial(s->modulatorWave, 0, 7);                               // notes §10: 4-7 an input, chosen by the voice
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

static int64_t times(int32_t c, int32_t a) {   // a word through the multiplier's A port
    return wrap52(((int64_t)c * (int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15);
}

static int64_t times24(int32_t c, int32_t d) {   // a coefficient times a 24-bit sample
    return wrap52(((int64_t)c * d) >> 7);
}

static int64_t read_out(int64_t m, int shift) {   // the accumulator shifted up and saturated
    int64_t before = (shift == 0) ? 0xF800000000000 : 0xFF80000000000;
    int64_t u      = wrap52(m) & M52;
    int64_t r      = wrap52(m) * ((int64_t)1 << shift);
    bool    over   = ((u & before) != 0) && ((u & before) != before);

    over |= ((r & 0xF800000000000) != 0) && ((r & 0xF800000000000) != 0xF800000000000);
    return over ? ((wrap52(m) < 0) ? (-ACC_TOP - 1) : ACC_TOP) : r;
}

static int32_t high(int64_t m) {   // a store of the accumulator's high word
    return wrap(read_out(m, 0) >> 16);
}

static int32_t sample24(int64_t m, int shift) {   // a store as a 24-bit sample
    return signed24(read_out(m, shift) >> 24);
}

static int64_t from24(int32_t d) {
    return (int64_t)d * ((int64_t)1 << 24);
}

static int32_t fold(int32_t a) {   // notes §1: a phase to its triangle, -1..1
    int32_t up    = wrap((int64_t)a + HALF);
    int32_t mag   = ((up < 0) && (up != INT32_MIN)) ? -up : up;
    int32_t top24 = (mag == INT32_MIN) ? 0x7FFFFF : (mag >> 8);

    return wrap(2 * (int64_t)wrap((int64_t)top24 * 256 - HALF));
}

static int32_t sine(int32_t x) {   // notes §1: x (a + b x^2 + c x^4) + x, from the triangle
    int32_t x24 = x >> 8;
    int32_t sq  = sample24(times(x, x), 0);
    int32_t p   = high(((int64_t)SINE_B * 65536) + times24(SINE_C, sq));

    p = high(((int64_t)SINE_A * 65536) + times24(p, sq));
    return sample24(from24(x24) + times(p, x24 * 256), 0);
}

static void start(tZ1VpmOsc * o, const tZ1VpmOscWords * w) {
    if (!o->started) {
        o->started         = true;
        o->carrierLevel    = w->carrierLevel;
        o->modulatorLevel  = w->modulatorLevel;
        o->shape           = w->shape;
        o->fcarrierLevel   = w->carrierLevel / Q31;
        o->fmodulatorLevel = w->modulatorLevel / Q31;
        o->fshape          = w->shape / Q31;
    }
}

double z1_vpm_osc_fixed(tZ1VpmOsc * o, const tZ1VpmOscWords * w, double other) {
    start(o, w);
    o->modulatorLevel = high(times(GLIDE, w->modulatorLevel) + times(KEEP, o->modulatorLevel));
    o->carrierLevel   = high(times(GLIDE, w->carrierLevel) + times(KEEP, o->carrierLevel));
    o->shape          = high(times(GLIDE, w->shape) + times(KEEP, o->shape));
    o->modulatorPhase = wrap((int64_t)o->modulatorPhase + w->modulatorInc);

    int32_t p      = o->modulatorPhase;
    int32_t x      = fold(wrap((int64_t)p & ~0xFF));
    int32_t mod    = (w->modulatorWave == 1) ? (p >> 8) : (w->modulatorWave == 2) ? (x >> 8) : (w->modulatorWave == 3) ? ((x >= 0) ? 0x7FFFFF : -0x800000)
                     : (w->modulatorWave >= 4) ? (int32_t)lround(fmin(fmax(other, -1.0), 1.0 - (1.0 / Q23)) * Q23) : sine(x);

    double  depth  = o->modulatorLevel / Q31;   // notes §7: FM, a deviation in hertz
    int64_t dev    = llround(FM_TOP_HZ * HZ_STEP * depth * depth);

    o->carrierPhase   = wrap((int64_t)o->carrierPhase + w->carrierInc + ((dev * mod) >> 23));

    int64_t m      = ((int64_t)o->carrierPhase * 65536) + times24(w->feedback, o->out);
    int32_t ph     = wrap(wrap52(m) >> 16);
    int32_t shaped = signed24((wrap52(times(o->shape, ph)) * 16) >> 24);   // notes §1: wraps, unsaturated
    int32_t y      = fold(shaped * 256);
    int32_t s      = sine(y);
    int32_t square = sample24(from24(sample24(from24(s), 4)), 4);
    int32_t wave   = (w->carrierWave == 1) ? shaped : (w->carrierWave == 2) ? (y >> 8) : (w->carrierWave == 3) ? square : s;
    int32_t u      = wrap((int64_t)ph + HALF);
    int32_t rest   = wrap((int64_t)ONE - llabs((int64_t)u));
    int32_t window = w->windowed ? high(((int64_t)HALF * 65536) + times(u, rest) + times(u, rest)) : ONE;   // notes §1, §8

    o->out            = sample24(times24(o->carrierLevel, sample24(times(window, wave * 256), 0)), 0);
    return o->out / Q23;
}

// ---- floating point - notes §5 -------------------------------------------------------------------------------------

static double wrapped(double v) {   // into -1..1
    return v - (2.0 * floor((v + 1.0) * 0.5));
}

static double ffold(double a) {
    return 2.0 * (fabs(wrapped(a + 0.5)) - 0.5);
}

static double fsine(double x) {
    double sq = x * x;

    return x + (x * ((SINE_A / Q31) + (sq * ((SINE_B / Q31) + (sq * (SINE_C / Q31))))));
}

static double held(double v) {
    return fmin(fmax(v, -1.0), 1.0);
}

double z1_vpm_osc_float(tZ1VpmOsc * o, const tZ1VpmOscWords * w, double other) {
    const double glide = GLIDE / Q31, keep = KEEP / Q31;

    start(o, w);
    o->fmodulatorLevel = (glide * (w->modulatorLevel / Q31)) + (keep * o->fmodulatorLevel);
    o->fcarrierLevel   = (glide * (w->carrierLevel / Q31)) + (keep * o->fcarrierLevel);
    o->fshape          = (glide * (w->shape / Q31)) + (keep * o->fshape);
    o->fmodulatorPhase = wrapped(o->fmodulatorPhase + (w->modulatorInc / Q31));

    double       p      = o->fmodulatorPhase;
    double       x      = ffold(p);
    double       mod    = (w->modulatorWave == 1) ? p : (w->modulatorWave == 2) ? x : (w->modulatorWave == 3) ? ((x >= 0.0) ? 1.0 : -1.0)
                 : (w->modulatorWave >= 4) ? held(other) : fsine(x);

    o->fcarrierPhase   = wrapped(o->fcarrierPhase + ((w->carrierInc + (FM_TOP_HZ * HZ_STEP * o->fmodulatorLevel * o->fmodulatorLevel * mod)) / Q31));   // notes §7

    double       ph     = wrapped(o->fcarrierPhase + ((w->feedback / Q31) * o->fout));
    double       shaped = wrapped(16.0 * o->fshape * ph);
    double       y      = ffold(shaped);
    double       s      = fsine(y);
    double       wave   = (w->carrierWave == 1) ? shaped : (w->carrierWave == 2) ? y : (w->carrierWave == 3) ? held(256.0 * s) : s;
    double       u      = wrapped(ph + 0.5);
    double       window = w->windowed ? fmin(1.0, 0.5 + (2.0 * u * (1.0 - fabs(u)))) : 1.0;

    o->fout            = held(o->fcarrierLevel * held(window * wave));
    return o->fout;
}

void z1_vpm_osc_reset(tZ1VpmOsc * o) {
    memset(o, 0, sizeof(*o));
}

void z1_vpm_osc_start(tZ1VpmOsc * o, uint32_t phase) {
    z1_vpm_osc_reset(o);
    o->modulatorPhase  = (int32_t)phase;
    o->fmodulatorPhase = o->modulatorPhase / Q31;
}

void z1_vpm_osc_restart(tZ1VpmOsc * o, uint32_t phase) {
    o->carrierPhase    = 0;
    o->fcarrierPhase   = 0.0;
    o->modulatorPhase  = (int32_t)phase;
    o->fmodulatorPhase = o->modulatorPhase / Q31;
    o->out             = 0;
    o->fout            = 0.0;
}
