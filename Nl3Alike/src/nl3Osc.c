/*
 * Nl3Alike - the oscillator.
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
// Notes: Docs/code-notes/nl3Osc.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>

#include "nl3Osc.h"

#define STEP_OVERSAMPLE    (64)       // notes §5: integration points a table point
#define CLEAN_CUTOFF       (0.92)     // notes §7: of the Nyquist frequency
#define SAW_TILT           (256.0)    // notes §5
#define INDEX_LAST         (NL3_STEP_POINTS - 1)
#define CORNER_SCALE       (4.0)      // notes §9
#define CORNER_AT_ZERO     (0x3750DA) // notes §9: the instrument's own word at the corner
#define TRIANGLE_LIFT      (0x0D5F85) // notes §9: times the increment squared

static double blackman(double u) {
    return 0.42 + (0.5 * cos(M_PI * u)) + (0.08 * cos(2.0 * M_PI * u));
}

static double sinc(double x) {
    return (x == 0.0) ? 1.0 : (sin(M_PI * x) / (M_PI * x));
}

// notes §5: the integral of a windowed sinc, as what remains of a jump of 2 at each table point
static void step_build(double * table, int samples, double cutoff) {
    int    points = samples * NL3_STEP_RESOLUTION;
    int    half   = points * STEP_OVERSAMPLE;
    double total = 0.0, below = 0.0;

    for (int j = -half; j < half; j++) {
        double x = (j + 0.5) / STEP_OVERSAMPLE;

        total += sinc(cutoff * x / NL3_STEP_RESOLUTION) * blackman(x / points);
    }

    for (int j = -half, i = 0; i < points; j++) {
        if (j == (i * STEP_OVERSAMPLE)) {
            table[i++] = 2.0 * (1.0 - (below / total));
        }
        double x = (j + 0.5) / STEP_OVERSAMPLE;

        below += sinc(cutoff * x / NL3_STEP_RESOLUTION) * blackman(x / points);
    }

    table[points] = 0.0;
}

// notes §9: four times the integral, from each table point on, of what is left of the jump - in samples
static void corner_build(double * table) {
    int           points = NL3_STEP_POINTS;
    int           half   = points * STEP_OVERSAMPLE;
    double        total = 0.0, below = 0.0, after = 0.0;
    static double left[NL3_STEP_POINTS * STEP_OVERSAMPLE];

    for (int j = -half; j < half; j++) {
        double x = (j + 0.5) / STEP_OVERSAMPLE;

        total += sinc(x / NL3_STEP_RESOLUTION) * blackman(x / points);
    }

    for (int j = -half; j < half; j++) {
        double x = (j + 0.5) / STEP_OVERSAMPLE;

        below += sinc(x / NL3_STEP_RESOLUTION) * blackman(x / points);

        if (j >= 0) {
            left[j] = 1.0 - (below / total);
        }
    }

    for (int j = half - 1; j >= 0; j--) {
        after += left[j];

        if ((j % STEP_OVERSAMPLE) == 0) {
            table[j / STEP_OVERSAMPLE] = CORNER_SCALE * after / (STEP_OVERSAMPLE * NL3_STEP_RESOLUTION);
        }
    }

    table[points] = 0.0;
}

void nl3_steps_build(tNl3Steps * s) {
    step_build(s->step, NL3_STEP_SAMPLES, 1.0);
    step_build(s->clean, NL3_CLEAN_SAMPLES, CLEAN_CUTOFF);
    corner_build(s->corner);

    for (int i = 0; i < NL3_STEP_POINTS; i++) {
        s->stepWord[i]   = synthlib_word(s->step[i]);
        s->cornerWord[i] = synthlib_word(s->corner[i]);
    }

    s->cornerWord[0] = CORNER_AT_ZERO;
}

static double step_at(const double * table, int points, double distance) {
    double place = fabs(distance) * NL3_STEP_RESOLUTION;

    if (place >= points) {
        return 0.0;
    }
    int    i     = (int)place;
    double v     = table[i] + ((place - i) * (table[i + 1] - table[i]));

    return (distance < 0.0) ? -v : v;
}

double nl3_saw(const tNl3Steps * s, double phase, double increment, bool clean) {
    if (increment <= 0.0) {
        return 0.5 * phase;
    }
    double from = phase + 1.0;    // notes §5: the signed distance to the jump, in phase

    from = (from >= 1.0) ? (from - 2.0) : from;
    double near = from / increment;
    double step;

    if (!clean) {
        step = step_at(s->step, NL3_STEP_POINTS, near);
    } else {
        // notes §7: every jump within reach
        double period = 2.0 / increment;
        int    reach  = (int)ceil(NL3_CLEAN_SAMPLES / period);

        step = 0.0;

        for (int k = -reach; k <= reach; k++) {
            step += step_at(s->clean, NL3_CLEAN_POINTS, near + (k * period));
        }
    }
    return (0.5 * (phase + step)) - (clean ? 0.0 : (increment / SAW_TILT));
}

// notes §9: falls from 1 at phase -1 to -1 at 0 and back; the corner nearer the phase is band-limited. Width (notes §24)
// brings the two halves together, which flattens the top and bottom and lowers it, to nothing at full
double nl3_triangle(const tNl3Steps * s, double phase, double increment, double width) {
    double other  = phase + width - 1.0;

    other = (other < -1.0) ? (other + 2.0) : other;
    double raw    = fabs(phase) - fabs(other);

    if (increment <= 0.0) {
        return 0.5 * raw;
    }
    bool   valley = fabs(phase) < fabs(other);
    double place  = fmin(fmax(0.0, 1.0 - fmax(fabs(phase), fabs(other))) / increment * NL3_STEP_RESOLUTION, INDEX_LAST);
    int    i      = (int)place;
    double corner = s->corner[i] + ((place - i) * (s->corner[i + 1] - s->corner[i]));

    return (0.5 * (raw - ((valley ? -corner : corner) * increment))) + (increment * increment * synthlib_word_value(TRIANGLE_LIFT));
}

tSynthLibWord nl3_triangle_fixed(const tNl3Steps * s, tSynthLibWord phase, tSynthLibWord increment, tSynthLibWord width) {
    int64_t      other  = nl3_phase_advance(phase, width - 0x800000);
    int64_t      raw    = llabs((int64_t)phase) - llabs(other);

    if (increment <= 0) {
        return (tSynthLibWord)(raw / 2);
    }
    int          shift  = 0;

    while ((increment << shift) < 0x400000) {
        shift++;
    }
    int64_t      scale  = (INT64_C(0x200000) << 9) / ((int64_t)increment << shift); // notes §6, as the saw's
    bool         valley = llabs((int64_t)phase) < llabs(other);
    int64_t      near   = 0x800000 - (valley ? llabs(other) : llabs((int64_t)phase));
    // notes §9: on the valley's side the index is formed negative, so the shift rounds it up
    int64_t      index  = valley ? -((-2 * near * scale) >> (24 - shift)) : ((2 * near * scale) >> (24 - shift));

    index = (index > INDEX_LAST) ? INDEX_LAST : index;
    int64_t      corner = (valley && (index > 0)) ? -s->cornerWord[index] : s->cornerWord[index];
    tSynthLibAcc acc    = (raw * (INT64_C(1) << 24)) - synthlib_mul((tSynthLibWord)corner, increment);

    acc >>= 1;
    acc  += synthlib_mul((tSynthLibWord)(synthlib_mul(increment, increment) >> 24), TRIANGLE_LIFT);

    return synthlib_move(acc);
}

#define SINE_C1    (0x648035)    // notes §10: u, u^3, u^5
#define SINE_C3    (-0x522B2B)
#define SINE_C5    (0x092AA9)

// notes §10: -cos(pi phase) / 2, as an odd polynomial in 2|phase| - 1
double nl3_sine(double phase) {
    double u  = (2.0 * fabs(phase)) - 1.0;
    double u2 = u * u;

    return u * (synthlib_word_value(SINE_C1) + (0.5 * u2 * (synthlib_word_value(SINE_C3) + (u2 * synthlib_word_value(SINE_C5)))));
}

tSynthLibWord nl3_sine_fixed(tSynthLibWord phase) {
    tSynthLibWord u  = synthlib_move(synthlib_acc(phase < 0 ? -phase : phase) * 2 - SYNTHLIB_ACC_ONE);
    tSynthLibWord u2 = synthlib_move(synthlib_mul(u, u));
    tSynthLibWord u3 = synthlib_move(synthlib_mul(u2, u));
    tSynthLibWord u5 = synthlib_move(synthlib_mul(u2, u3));
    tSynthLibAcc  b  = synthlib_mul(u, SINE_C1) * 2;

    b += synthlib_mul(u3, SINE_C3);
    b  = synthlib_round(b + synthlib_mul(u5, SINE_C5));

    return synthlib_move(b >> 1);
}

#define SINE_FEEDBACK    (0x5851EC)  // notes §12: 0.69

// notes §12: the Sine's Shape, its phase moved on by 0.69 x Shape x (the last sample - this one)
tSynthLibWord nl3_sine_feedback_fixed(tSynthLibWord phase, tSynthLibWord shape, tSynthLibWord last, tSynthLibWord out) {
    tSynthLibWord k = synthlib_move(synthlib_mul(SINE_FEEDBACK, shape));
    tSynthLibAcc  a = synthlib_acc(phase) + synthlib_mul(k, synthlib_move(synthlib_acc(last) - synthlib_acc(out)));

    return nl3_phase_advance(0, (tSynthLibWord)((a >> 24) & 0xFFFFFF));
}

double nl3_sine_feedback(double phase, double shape, double last, double out) {
    phase += synthlib_word_value(SINE_FEEDBACK) * shape * (last - out);
    return phase - ((phase >= 1.0) ? 2.0 : ((phase < -1.0) ? -2.0 : 0.0));
}

#define TUNE_WORD         (0x3D376D)  // notes §8: the instrument's tuning word
#define PITCH_E           (64.0)      // the note whose mantissa is 0.25
#define MANTISSA_ONE      (32768.0)   // 0.25 in the 16-bit mantissa
#define MANTISSA_SHIFT    (6)
#define PITCH_SHIFT       (3)         // the exponent at the octave from E4

// notes §8a: held below Nyquist as the word is - beyond it the phase would outrun its wrap
double nl3_pitch_increment(double note) {
    return fmin(synthlib_word_value(SYNTHLIB_WORD_MAX), synthlib_word_value(TUNE_WORD) * pow(2.0, ((note - PITCH_E) / 12.0) - PITCH_SHIFT - 2.0));
}

tSynthLibWord nl3_pitch_increment_fixed(double note) {
    double       octave   = floor((note - PITCH_E) / 12.0);
    double       semis    = note - PITCH_E - (12.0 * octave);
    int64_t      mantissa = (int64_t)floor(MANTISSA_ONE * pow(2.0, semis / 12.0)) << MANTISSA_SHIFT;
    int          shift    = PITCH_SHIFT - (int)octave;
    tSynthLibAcc product  = synthlib_mul((tSynthLibWord)mantissa, TUNE_WORD);

    product = (shift >= 0) ? (product >> shift) : synthlib_asl(product, -shift);

    return synthlib_word_limit(product >> 24);
}

tSynthLibWord nl3_phase_advance(tSynthLibWord phase, tSynthLibWord increment) {
    return (tSynthLibWord)((((uint32_t)phase + (uint32_t)increment) & 0xFFFFFFu) ^ 0x800000u) - 0x800000;
}

// notes §6: what is left of the jump at a signed distance `from`, through the increment's reciprocal to nine bits
static int64_t step_word_at(const tNl3Steps * s, tSynthLibWord from, tSynthLibWord increment) {
    int     shift = 0;

    while ((increment << shift) < 0x400000) {
        shift++;
    }
    int64_t scale = (INT64_C(0x200000) << 9) / ((int64_t)increment << shift);
    int64_t index = (2 * (int64_t)from * scale) >> (24 - shift);

    if ((index > INDEX_LAST) || (index < -INDEX_LAST)) {
        index = (from >= 0) ? INDEX_LAST : -INDEX_LAST;
    }
    return (index >= 0) ? s->stepWord[index] : -s->stepWord[-index];
}

tSynthLibWord nl3_saw_fixed(const tNl3Steps * s, tSynthLibWord phase, tSynthLibWord increment) {
    if (increment <= 0) {
        return phase / 2;
    }
    int64_t      step = step_word_at(s, nl3_phase_advance(phase, 0x800000), increment);
    tSynthLibAcc acc  = ((((tSynthLibAcc)phase + step) * (INT64_C(1) << 24)) >> 1) - ((tSynthLibAcc)increment * (INT64_C(1) << 16));

    return synthlib_move(acc);
}

// notes §11: the phase less a second phase offset by the width; one jump band-limited, the one nearer
tSynthLibWord nl3_pulse_fixed(const tNl3Steps * s, tSynthLibWord phase, tSynthLibWord increment, tSynthLibWord width) {
    tSynthLibWord second = nl3_phase_advance(phase, (tSynthLibWord)(width + 0x800000));
    int64_t       step   = 0;

    if (increment > 0) {
        bool          nearSecond = llabs((int64_t)phase) <= llabs((int64_t)second);
        tSynthLibWord nearest    = nearSecond ? second : phase;
        tSynthLibWord from       = nl3_phase_advance(nearSecond ? -nearest : nearest, 0x800000);

        step = step_word_at(s, from, increment);
    }
    return synthlib_move((((tSynthLibAcc)phase - second + step) * (INT64_C(1) << 24)) >> 1);
}

// notes §11: the same in floating point; Anti-alias On band-limits both jumps, every one within reach
double nl3_pulse(const tNl3Steps * s, double phase, double increment, double width, bool clean) {
    double second     = phase + width + 1.0;

    second -= (second >= 1.0) ? 2.0 : 0.0;
    second -= (second >= 1.0) ? 2.0 : 0.0;

    if (increment <= 0.0) {
        return 0.5 * (phase - second);
    }

    if (clean) {
        return nl3_saw(s, phase, increment, true) - nl3_saw(s, second, increment, true);
    }
    bool   nearSecond = fabs(phase) <= fabs(second);
    double nearest    = nearSecond ? second : phase;
    double from       = (nearSecond ? -nearest : nearest) + 1.0;

    from    = (from >= 1.0) ? (from - 2.0) : from;
    return 0.5 * ((phase - second) + step_at(s->step, NL3_STEP_POINTS, from / increment));
}

// notes §11: the Shape dial as the width word
tSynthLibWord nl3_pulse_width_word(double shape) {
    long v = lround(fmin(127.0, fmax(0.0, shape)));

    return (v >= 127) ? SYNTHLIB_WORD_MAX : (tSynthLibWord)(v << 16);
}

#define EDGE_LAST        (1007.0)    // notes §1
#define PITCH_STRETCH    (30.0)      // notes §2
#define PITCH_TRIM       (25.0)
#define SOFT_LEAST       (29.0)
#define SOFT_SCALE       (61.0)
#define SOFT_STEP        (0.96)

// notes §1: a saw's ramp, shaped by the table towards its jump
static double ramp(const double * edge, double phase, double stretch) {
    double place = fmin((1.0 - fabs(phase)) * stretch, EDGE_LAST);
    int    i     = (int)place;
    double f     = place - i;

    return phase * (edge[i] + (f * (edge[i + 1] - edge[i])));
}

double nl3_osc_stretch(double increment, double soften) {
    double pitch = (PITCH_STRETCH / increment) - PITCH_TRIM;
    double whole = floor(soften / 16.0);
    double soft  = SOFT_LEAST + (SOFT_SCALE * ((pow(2.0, whole) * (1.0 + (SOFT_STEP * ((soften / 16.0) - whole)))) - 1.0));

    return fmax(fmin(pitch, soft), 1.0);
}

double nl3_osc_sample(const double * edge, tNl3OscShape shape, double phase, double stretch, double offset) {
    double out = ramp(edge, phase, stretch);

    if (shape != eNl3OscSaw) {
        double other  = phase + ((shape == eNl3OscSquare) ? offset : (offset - 1.0));

        other = (other >= 1.0) ? (other - 2.0) : ((other < -1.0) ? (other + 2.0) : other);
        double second = ramp(edge, other, stretch);

        out  += (shape == eNl3OscSquare) ? -second : second;
    }
    return out / 2.0;
}
