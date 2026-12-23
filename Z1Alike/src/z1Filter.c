/*
 * Z1Alike - the filter: one state-variable filter, as the instrument's, in its fixed point and in floating point.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/z1Filter.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1Filter.h"

// notes §5: the cutoff word's target at each Cutoff step, resonance 0

static const uint16_t      kCutoffBase[100] = {
    0x0000, 0x0021, 0x0027, 0x0029, 0x002A, 0x002C, 0x002E, 0x0030, 0x0031, 0x0033, 0x0035, 0x0037,
    0x003A, 0x003D, 0x0041, 0x0045, 0x0049, 0x004D, 0x0052, 0x0057, 0x005C, 0x0061, 0x0067, 0x006D,
    0x0074, 0x007A, 0x0082, 0x008A, 0x0092, 0x009B, 0x00A4, 0x00AE, 0x00B8, 0x00C3, 0x00CF, 0x00DB,
    0x00E8, 0x00F6, 0x0104, 0x0114, 0x0124, 0x0136, 0x0148, 0x015C, 0x0171, 0x0187, 0x019E, 0x01B6,
    0x01D1, 0x01EC, 0x020A, 0x0229, 0x0249, 0x026C, 0x0291, 0x02B8, 0x02E2, 0x030E, 0x033C, 0x036D,
    0x03A2, 0x03D9, 0x0414, 0x0452, 0x0494, 0x04D9, 0x0523, 0x0571, 0x05C4, 0x061C, 0x0679, 0x06DB,
    0x0744, 0x07B3, 0x0828, 0x08A4, 0x0928, 0x09B3, 0x0A47, 0x0AE3, 0x0B89, 0x0C39, 0x0CF3, 0x0DB7,
    0x0E89, 0x0F66, 0x1050, 0x1149, 0x1250, 0x1366, 0x148F, 0x15C7, 0x1712, 0x1873, 0x19E6, 0x1B6F,
    0x1D13, 0x1ECD, 0x20A0, 0x2293,
};

// notes §6, §12: Resonance 0, 10 .. 90, 99 - the cutoff's lift, the input gain's and the damping's targets, the Z1's
typedef struct {
    double   scale;          // the cutoff against the table
    double   least;          // the lowest cutoff, which modulation stops at; 0 closes the filter
    double   floor;          // notes §14: or a floor the cutoff bends onto
    double   lift[11];
    uint32_t gain[11], damp[11];
} tResonanceLaw;

static const tResonanceLaw kFilterLaw = {
    1.893,// notes §12
    0.0,
    0.0,
    {1.0000, 1.1097,     1.2235,     1.3372,     1.4469,     1.5435,     1.6367,     1.7092,     1.7621,     1.7939,     1.8036},
    {0x7FFFFFFF,0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x6CF2175B, 0x2B5F3ECD, 0x08138562},
    {0xAF3C05E6,0xBEB9591A, 0xCC91C881, 0xD8C41106, 0xE350D434, 0xEBCF523F, 0xF377445F, 0xF9123472, 0xFD065C19, 0xFF559FF3, 0xFFEEEA93},
};
// notes §13: the noise filter's
static const tResonanceLaw kNoiseLaw  = {         // z1Voices notes §51
    1.0,
    14.0,
    0.0,
    {1.0000,  1.2500,     1.5000,     1.7500,     1.9800,     2.2000,     2.3200,     2.3800,     2.4100,     2.4250,     2.4360},
    {0x74000000,0x74000000, 0x74000000, 0x74000000, 0x74000000, 0x74000000, 0x6A000000, 0x5C000000, 0x44000000, 0x24000000, 0x07840000},
    {0xC3D70A3E,0xD1EB851F, 0xDF000000, 0xEA000000, 0xF3000000, 0xFAE147AE, 0xFD800000, 0xFF000000, 0xFFA00000, 0xFFE00000, 0xFFF2E48F},
};

// notes §14: each band of a 2 Band Pass, the Z1's - no lift, a damping that falls faster and a gain that falls with it,
// over Z1_BAND_LEVEL (the voice puts that back on the two bands' sum)
static const tResonanceLaw kBandLaw   = {
    1.893 * 1.276,
    0.0,
    80.0,
    {1.0,                 1.0,        1.0,        1.0,        1.0,        1.0,        1.0,        1.0,        1.0,        1.0,        1.0},
    {0x7B439581,   0x6C49BA5E, 0x5AE147AE, 0x478D4FDF, 0x383126E9, 0x2CAC0831, 0x20D4FDF4, 0x195182AA, 0x128F5C29, 0x0DD2F1AA, 0x09FF2E49},
    {0xB6C8B439,   0xCB645A1D, 0xDA1CAC08, 0xE954C986, 0xF2786C22, 0xF7F2E48F, 0xFBEDFA44, 0xFE76C8B4, 0xFF63199D, 0xFFD42CA9, 0xFFF822BC},
};

#define CUTOFF_CEILING    (9067.0)              // notes §11: the highest target modulation reaches
#define NOISE_CEILING     (7000.0)              // z1Voices notes §51: the noise filter's, below the table's top
#define NOTCH_LOW         ((int32_t)0x80000001) // notes §4: the low-pass taken from the notch at -1
#define GAIN_K1           ((int32_t)0x008FFFFF) // notes §7: the input gain's glide
#define GAIN_K2           ((int32_t)0x7F700000)
#define DAMP_K1           ((int32_t)0x00FFFFFF) // the damping's
#define DAMP_K2           ((int32_t)0x7F000000)
#define STEP_SAMPLES      (128)                 // notes §2: a cutoff change glides over this many samples
#define Q31               (2147483648.0)

// ---- the instrument's arithmetic - notes §8 ---------------------------------------------------------------------

#define ACC_TOP    (((int64_t)1 << 47) - 1)

static int64_t clip_acc(int64_t m) {   // the accumulator read out saturates past 48 bits
    return (m > ACC_TOP) ? ACC_TOP : ((m < -ACC_TOP - 1) ? (-ACC_TOP - 1) : m);
}

static int32_t word(int64_t m) {        // a store of the accumulator's high part: >> 16, to 32 bits
    return (int32_t)(uint32_t)((uint64_t)(clip_acc(m) >> 16));
}

static int64_t times(int32_t c, int32_t a) {   // a coefficient times a word through the multiplier's A port
    return ((int64_t)c * (int64_t)(int32_t)((uint32_t)a & 0xFFFFFF00u)) >> 15;
}

static int32_t glide_word(int32_t x, int32_t target, int32_t k1, int32_t k2) {
    return word(times(k1, target) + times(k2, x));
}

// ---- control ------------------------------------------------------------------------------------------------------

static double table11(const double * t, double r) {   // the points sit at Resonance 0, 10 .. 90, 99
    static const double at[11] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 99};

    for (int i = 0; i < 10; i++) {
        if (r <= at[i + 1]) {
            return t[i] + ((t[i + 1] - t[i]) * (r - at[i]) / (at[i + 1] - at[i]));
        }
    }

    return t[10];
}

static double word11(const uint32_t * t, double r) {
    double v[11];

    for (int i = 0; i < 11; i++) {
        v[i] = (double)(int32_t)t[i];
    }

    return table11(v, r);
}

static int32_t damping11(const uint32_t * t, double r) {   // notes §12: even steps of ratio between the points
    int    i = (int)fmin(9.0, floor(r / 10.0));
    double lo = (double)(int32_t)t[i], hi = (double)(int32_t)t[i + 1];

    return (int32_t)lround(lo * pow(hi / lo, (r - (10.0 * i)) / ((i == 9) ? 9.0 : 10.0)));
}

// notes §10: a 0..99 level in 32767ths, 50 exactly a half
static int64_t level16(double v) {
    double l = fmin(99.0, fmax(0.0, v));

    return (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);
}

// notes §10: Input Trim scales the resonance's input gain, rounded up
static int32_t trimmed_gain(int32_t gain, double trim) {
    int64_t x = ((level16(trim) * (int64_t)gain) + 0x7FFFFFFF) >> 31;

    return (x >= 32767) ? 0x7FFFFFFF : (int32_t)(x * 0x10002);
}

// notes §5: the table, interpolated, a semitone a step past 99
static double cutoff_base(double c) {
    int i = (int)floor(fmin(98.0, fmax(0.0, c)));

    if (c <= 0.0) {
        return 0.0;
    }
    return (c >= 99.0) ? (kCutoffBase[99] * pow(2.0, (c - 99.0) / 12.0)) : (kCutoffBase[i] + ((kCutoffBase[i + 1] - kCutoffBase[i]) * (c - i)));
}

static void set_by_law(tZ1Filter * f, tZ1FilterSet * s, const tResonanceLaw * law, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim) {
    double  top  = (law == &kNoiseLaw) ? NOISE_CEILING : CUTOFF_CEILING;
    double  base = fmin(top, cutoff_base(cutoff + steps)) * pow(2.0, keys / 12.0);   // notes §5, §11, §11a: modulation adds steps through the table to the ceiling; key tracking semitones after

    base          = fmax(law->least, floor(base));
    base          = fmin(top, (law->floor > 0.0) ? pow(pow(fmax(0.0, base), 4.0) + pow(law->floor, 4.0), 0.25) : base);
    double  r    = fmin(99.0, fmax(0.0, resonance));
    int32_t t    = (int32_t)fmin(32767.0, lround(base * law->scale * table11(law->lift, r)));

    s->type       = (type < Z1_FILTER_TYPES) ? type : 1;
    s->target     = t << 16;
    s->gainTarget = trimmed_gain((int32_t)lround(word11(law->gain, r)), trim);
    s->dampTarget = damping11(law->damp, r);

    if (t != f->lastTarget) {   // notes §2: the step is set once, from the last target to the new one
        int32_t delta = t - f->lastTarget;
        int32_t step  = (delta >= 0) ? (delta / STEP_SAMPLES) : -((-delta) / STEP_SAMPLES);

        f->step       = (step != 0) ? step : ((delta > 0) ? 1 : -1);
        f->lastTarget = t;
    }

    if (!f->primed) {   // a fresh filter starts where it is asked to be
        f->f      = s->target;
        f->gain   = s->gainTarget;
        f->damp   = s->dampTarget;
        f->ff     = (double)s->target / Q31;
        f->fgain  = (double)s->gainTarget / Q31;
        f->fdamp  = (double)s->dampTarget / Q31;
        f->primed = true;
    }
}

void z1_filter_set(tZ1Filter * f, tZ1FilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim) {
    set_by_law(f, s, &kFilterLaw, type, cutoff, steps, keys, resonance, trim);
}

void z1_filter_set_band(tZ1Filter * f, tZ1FilterSet * s, double cutoff, double steps, double keys, double resonance, double trim) {   // notes §14
    set_by_law(f, s, &kBandLaw, Z1_FILTER_BPF, cutoff, steps, keys, resonance, trim);
}

void z1_filter_set_noise(tZ1Filter * f, tZ1FilterSet * s, uint32_t type, double cutoff, double steps, double resonance, double trim) {
    set_by_law(f, s, &kNoiseLaw, type, cutoff, steps, 0.0, resonance, trim);
}

void z1_filter_reset(tZ1Filter * f) {
    int32_t   target = f->lastTarget;
    bool      primed = f->primed;
    tZ1Filter keep   = *f;

    memset(f, 0, sizeof(*f));
    f->lastTarget = target;
    f->primed     = primed;
    f->f          = keep.f;
    f->gain       = keep.gain;
    f->damp       = keep.damp;
    f->step       = keep.step;
    f->ff         = keep.ff;
    f->fgain      = keep.fgain;
    f->fdamp      = keep.fdamp;
}

// notes §2: the working cutoff moves by the step, and stops at the target rather than pass it
static void slew(tZ1Filter * f, const tZ1FilterSet * s) {
    int32_t moved = (int32_t)((uint32_t)f->f + ((uint32_t)f->step << 16));
    int32_t ahead = (int32_t)((uint32_t)s->target - (uint32_t)moved) ^ (int32_t)((uint32_t)f->step << 16);

    f->f = (ahead > 0) ? moved : s->target;
}

static double process_fixed(tZ1Filter * f, const tZ1FilterSet * s, double x) {
    double  scaled = fmin(8388607.0, fmax(-8388608.0, round(x * 8388608.0)));
    int32_t in     = (int32_t)scaled;   // a 24-bit sample
    int64_t m;

    slew(f, s);
    m        = ((int64_t)f->gain * in) >> 7;  // notes §4
    m       += times(f->damp, f->band);
    m       += times(f->damp, f->band);
    f->notch = word(m);
    m       += times(NOTCH_LOW, f->low);
    f->high  = word(m);
    m        = (int64_t)f->band * 65536;
    m       += times(f->f, f->high);
    m       += times(f->f, f->high);
    f->band  = word(m);
    f->thru  = (int32_t)((uint32_t)in << 8);
    m        = (int64_t)f->low * 65536;
    m       += times(f->f, f->band);
    m       += times(f->f, f->band);
    f->low   = word(m);

    // notes §7: after the filter, the gain and damping glide on toward their targets
    f->gain  = glide_word(f->gain, s->gainTarget, GAIN_K1, GAIN_K2);
    f->damp  = glide_word(f->damp, s->dampTarget, DAMP_K1, DAMP_K2);

    int32_t out;

    switch (s->type) {   // notes §3: THRU, LPF, HPF, BPF, BRF
        case 0:  out = f->thru;
            break;
        case 1:  out = f->low;
            break;
        case 2:  out = f->high;
            break;
        case 3:  out = f->band;
            break;
        default: out = f->notch;
            break;
    }
    return (double)(out >> 8) / 8388608.0;   // the top 24 bits
}

static double word_float(double v) {
    return fmin(1.0, fmax(-1.0, v));
}

static double process_float(tZ1Filter * f, const tZ1FilterSet * s, double x) {
    double target = (double)s->target / Q31;
    double step   = (double)f->step * 65536.0 / Q31;

    f->ff    += step;
    f->ff     = ((step >= 0.0) ? (f->ff >= target) : (f->ff <= target)) ? target : f->ff;

    double sum    = (f->fgain * x) + (2.0 * f->fdamp * f->fband);   // notes §8: every stored word saturates at 1.0, as the fixed path's do
    double notch  = word_float(sum);
    double high   = word_float(sum - f->flow);

    f->fband  = word_float(f->fband + (2.0 * f->ff * high));
    f->flow   = word_float(f->flow + (2.0 * f->ff * f->fband));
    f->fgain += ((double)s->gainTarget / Q31 - f->fgain) * ((double)GAIN_K1 / Q31);
    f->fdamp += ((double)s->dampTarget / Q31 - f->fdamp) * ((double)DAMP_K1 / Q31);

    switch (s->type) {
        case 0:  return x;

        case 1:  return f->flow;

        case 2:  return high;

        case 3:  return f->fband;

        default: return notch;
    }
}

double z1_filter_process(tZ1Filter * f, const tZ1FilterSet * s, double x, bool fixedPoint) {
    return fixedPoint ? process_fixed(f, s, x) : process_float(f, s, x);
}
