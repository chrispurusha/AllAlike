/*
 * Z1Alike - the voices.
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
// Notes: Docs/code-notes/z1Voices.md - "// notes §k" refers there.

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "z1Voices.h"

#define SMOOTH_S            (2048.0 / 46875.0)      // notes §5
#define MIDDLE_C_HZ         (261.663)
#define COUNT(a)    (sizeof(a) / sizeof((a)[0]))
#define PITCH_TOP_HZ        (13283.6)   // notes §38: the instrument's pitch words stop here
#define PITCH_BOTTOM_HZ     (8.177)
#define VELOCITY_FLOOR      (0.0157)
#define VELOCITY_RANGE      (0.98)
#define RING_GAIN           (2.0)
#define NOISE_TRACK_KEY     (63.0)
#define NOISE_TRACK_STEP    (2.0 / 127.0)
#define GLIDE_AT_64         (0.183)      // voices notes §12
#define GLIDE_DOUBLING      (11.2)
#define GLIDE_CURVE         (0.41)
#define GLIDE_LANDING       (2.5)
#define ENV_TO_CUTOFF       (2.2146)
#define FILTER_IN           (0.25)                                   // filter notes §9: a mixer level's word at 99
#define FILTER_OUT          (0.845)                                  // filter notes §9: the stages after the filter, calibrated to the instrument's level
#define SHAPE_FLOOR_CLIP    (4272.0)                                 // notes §29: the Wave Shape word at 0, of 32768
#define SHAPE_FLOOR_RESO    (1792.0)
#define SHAPE_DRIVE         (16.0)                                   // notes §29: the shaper's output shift
#define LFO_FADE_HOLD       (0.0125)
#define LFO_FADE_FALL       (5.7)
#define KEY_TRACK_STEEP     (0.1017)                  // notes §23: a key's steps per unit of intensity above 50
#define FILTER_MOD_STEP     (1.0)                     // notes §23: Cutoff steps a unit of intensity x source
#define DC_POLE             (1.0 - (1.0 / 2048.0))    // notes §27: the highpass after the voices, at 48 kHz
#define AMP_KEYS            (64.0)                    // notes §24: keys over which full key tracking takes an Amp to nothing
#define AMP_GLIDE           (128.0)                   // notes §24: samples the DSP takes to reach a new Amp gain
#define FILTER_TICK         (195.0)                   // notes §23: samples between the instrument's cutoff updates
#define SUB_BLOCK           (32u)                     // notes §4

// filter notes §9: a 0..99 mixer level as the instrument's word, in quarters of full scale (1 at 99)
static double mixer_level(double v) {
    double  l = fmin(99.0, fmax(0.0, v));
    int64_t x = (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);

    return (double)((x >> 2) * 0x10002) / 2147483648.0 / FILTER_IN;
}

// notes §21: the sub oscillator's level is an eighth of full scale at 99, not a quarter
static double sub_level(double v) {
    double  l = fmin(99.0, fmax(0.0, v));
    int64_t x = (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);

    return (double)((x >> 3) * 0x10002) / 2147483648.0 / FILTER_IN;
}

// notes §30: the Feedback level's word is the level itself, four times an oscillator's
static double feedback_level(double v) {
    double  l = fmin(99.0, fmax(0.0, v));
    int64_t x = (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);

    return (double)(x * 0x10002) / 2147483648.0 / FILTER_IN;
}

// notes §29: a 0..99 level as a full 31-bit fraction, v/99
static double fraction_word(double v) {
    return floor(fmin(99.0, fmax(0.0, v)) * 2147483647.0 / 99.0) / 2147483648.0;
}

static double clamp_word(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

#define SHAPER_OUT_GAIN    (2.163) // notes §45: +6.7 dB, the Z1's shaped output against the Prophecy's
#define VPM_OUT_GAIN       (0.708) // notes §45: -3 dB, the Z1's VPM against the Prophecy's

typedef struct {
    double offset, gain, feedback, cross, shape, thru, out;
    bool   reso;
} tShaperWords;

void z1_voices_init(tZ1Voices * v) {
    memset(v, 0, sizeof(*v));
    v->limit    = 24;
    v->rate     = Z1_ENGINE_HZ;
    v->lastNote = -1;
    z1_edge_build(v->edge);
}

#define CLEAN_FACTOR      (4)      // notes §17
#define BYPASS_GAIN       (0.360)  // notes §20: 0.771 of the open filter's level
#define FREE_LFO_START    (0.5)    // notes §15: a free LFO restarts half a cycle in when a note finds no voice sounding
#define LFO_TO_LEVEL      (0.5)    // notes §19: an LFO moves a level half as far as the wheel
#define FM_DEPTH          (5.2e-3) // notes §18: the change in Osc 3's phase step, a fraction of it, per level squared per unit of modulator
#define FM_SAW            (0.82)   // a saw modulates 0.82 as hard, against the square the depth is measured with

static double gCleanFir[Z1_CLEAN_TAPS];   // a windowed sinc, built once - the same for every instance

void z1_voices_set_fixed(tZ1Voices * v, bool fixedPoint) {
    v->fixedPoint = fixedPoint;
}

void z1_voices_set_clean(tZ1Voices * v, bool clean) {
    if (gCleanFir[Z1_CLEAN_TAPS / 2] == 0.0) {
        double sum = 0.0;

        for (int n = 0; n < Z1_CLEAN_TAPS; n++) {
            double x = n - ((Z1_CLEAN_TAPS - 1) / 2.0);
            double c = 0.45 / CLEAN_FACTOR;     // cycles a sample at four times the rate: 0.45 of the engine's
            double w = 0.42 - (0.5 * cos(2.0 * M_PI * n / (Z1_CLEAN_TAPS - 1))) + (0.08 * cos(4.0 * M_PI * n / (Z1_CLEAN_TAPS - 1)));

            gCleanFir[n] = w * ((x == 0.0) ? (2.0 * c) : (sin(2.0 * M_PI * c * x) / (M_PI * x)));
            sum         += gCleanFir[n];
        }

        for (int n = 0; n < Z1_CLEAN_TAPS; n++) {
            gCleanFir[n] /= sum;
        }
    }
    v->clean = clean;
}

void z1_voices_set_limit(tZ1Voices * v, uint32_t limit) {
    limit    = (limit < 1u) ? 1u : ((limit > Z1_MAX_VOICES) ? Z1_MAX_VOICES : limit);
    v->limit = limit;

    // notes §2: voices above a lowered limit are released, not cut
    for (uint32_t i = limit; i < Z1_MAX_VOICES; i++) {
        v->voice[i].gate = false;
        z1_eg_gate(&v->voice[i].amp, &v->ampShape, false);
    }
}

// notes §22: EG 1-4 and LFO 1-4 started with a note, and let go with it
static void modulators_gate(tZ1Voice * vc, const tZ1Sound * sound, bool on) {
    for (int e = 0; e < Z1_MOD_EGS; e++) {
        z1_mod_eg_gate(&vc->eg[e], &sound->eg[e], on, vc->velocity, (double)vc->note);
    }

    bool   sounding = (vc->ampEg.stage != eZ1ModEgIdle) && (vc->ampEg.stage != eZ1ModEgDone);
    double was      = vc->ampEg.value;

    z1_mod_eg_gate(&vc->ampEg, &sound->ampEg, on, vc->velocity, (double)vc->note);

    if (on && sound->ampFromCurrent && sounding) {   // notes §48
        z1_mod_eg_start_at(&vc->ampEg, &sound->ampEg, was);
    }                                                                                  // notes §24
    z1_mod_eg_gate(&vc->pitchEg, &sound->pitchEg, on, vc->velocity, (double)vc->note); // notes §34

    if (on) {   // notes §34: KBD TRK Level, from the key
        vc->pitchEg.gain *= fmin(1.0, fmax(0.0, 1.0 + ((sound->pitchEgKeyLevel / 99.0) * ((double)vc->note - 60.0) / 12.0)));
    }

    for (int l = 0; on && (l < Z1_MOD_LFOS); l++) {
        z1_mod_lfo_start(&vc->modLfo[l], &sound->modLfo[l], (vc->noiseSeed * 2654435761u) + (uint32_t)l + 1u);
    }
}

static int32_t mod_source(const tZ1Voice * vc, const tZ1Sound * sound, int source);
static double level_fraction(double v);

// notes §26: an LFO's Amplitude Mod, in the instrument's 16-bit words
static double lfo_amplitude(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1ModLfoSound * l) {
    if (l->ampSource == 0) {
        return 1.0;
    }
    int32_t i = z1_mod_word(l->ampIntensity);
    int16_t a = (int16_t)(((mod_source(vc, sound, l->ampSource) * i * 2) >> 16) + 0x7FFF - ((i > 0) ? i : 0));

    return a / 32768.0;
}

// notes §22
static void modulators_advance(tZ1Voice * vc, const tZ1Sound * sound, double ms) {
    for (int e = 0; e < Z1_MOD_EGS; e++) {
        z1_mod_eg_advance(&vc->eg[e], &sound->eg[e], ms);
    }

    if (!vc->gate && !sound->oneShot && (vc->ampEg.stage >= eZ1ModEgAttack) && (vc->ampEg.stage <= eZ1ModEgSustain)) {
        z1_mod_eg_gate(&vc->ampEg, &sound->ampEg, false, vc->velocity, (double)vc->note);   // a voice let go without a note-off (a lowered limit)
    }
    z1_mod_eg_advance(&vc->ampEg, &sound->ampEg, ms);
    z1_mod_eg_advance(&vc->pitchEg, &sound->pitchEg, ms);

    for (int l = 0; l < Z1_MOD_LFOS; l++) {
        const tZ1ModLfoSound * f = &sound->modLfo[l];   // modulators notes §3a: Frequency modulation
        int32_t                m = z1_mod_lfo_key_track(f->keyTrack, (double)vc->note)
                                   + ((mod_source(vc, sound, 17) * z1_mod_word(f->freqCc1) * 2) >> 16)
                                   + ((f->freqSource ? mod_source(vc, sound, f->freqSource) : 0) * z1_mod_word(f->freqIntensity) * 2 >> 16);

        z1_mod_lfo_advance(&vc->modLfo[l], f, ms, (m > 0x7FFF) ? 0x7FFF : ((m < -0x7FFF) ? -0x7FFF : m));
        vc->modLfo[l].value *= lfo_amplitude(vc, sound, &sound->modLfo[l]);
    }

    for (int o = 0; o < 2; o++) {
        const tZ1PitchMod * m   = &sound->pitchMod[o];
        double              lfo = vc->modLfo[(m->lfo > 3) ? 3 : m->lfo].value;
        double              at  = fmin(99.0, fmax(-99.0, m->lfoIntensity + (m->lfoCc1 * sound->wheel) + (m->lfoAt * sound->aftertouch)));

        vc->pitchSemis[o] = (z1_pitch_intensity(at) * lfo) + (z1_pitch_intensity(m->intensity) * (mod_source(vc, sound, (int)m->source) / 32767.0));
    }

    const tZ1PitchMod * f  = &sound->formMod;  // notes §25

    vc->formShift  = (f->lfoIntensity * vc->modLfo[(f->lfo > 3) ? 3 : f->lfo].value) + (f->intensity * (mod_source(vc, sound, (int)f->source) / 32767.0));

    const tZ1PitchMod * f2 = &sound->formMod2;   // notes §33

    vc->formShift2 = (f2->lfoIntensity * vc->modLfo[(f2->lfo > 3) ? 3 : f2->lfo].value) + (f2->intensity * (mod_source(vc, sound, (int)f2->source) / 32767.0));
}

// notes §35: Resonance + fraction(Intensity) x 99 x the source, held to 0..99
static double resonance_moved(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1FilterMod * m, double res) {
    if ((m->resSource == 0) || (m->resIntensity == 0.0)) {
        return fmin(99.0, fmax(0.0, res));
    }
    double i = copysign(level_fraction(fabs(m->resIntensity)), m->resIntensity);

    return fmin(99.0, fmax(0.0, res + (i * 99.0 * (mod_source(vc, sound, (int)m->resSource) / 32767.0))));
}

// notes §23: Cutoff steps of key tracking - i/50 a key up to 50, then 1 + (i - 50) x 0.1017
static double key_track(double intensity, double keys) {
    double a = fabs(intensity);
    double f = (a <= 50.0) ? (a / 50.0) : (1.0 + ((a - 50.0) * KEY_TRACK_STEEP));

    return ((intensity < 0.0) ? -f : f) * keys;
}

// notes §23: a filter's cutoff modulation in Cutoff steps
static double filter_steps(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1FilterMod * m) {
    double eg   = mod_source(vc, sound, (int)m->eg + 1) / 32767.0;
    double lfo  = mod_source(vc, sound, (int)m->lfo + 7) / 32767.0;
    double src  = mod_source(vc, sound, (int)m->source) / 32767.0;
    double semi = FILTER_MOD_STEP * ((m->egIntensity * eg) + (m->lfoIntensity * lfo) + (m->intensity * src));

    if (vc->note > m->highKey) {
        semi += key_track(m->higherIntensity, (double)vc->note - m->highKey);
    } else if (vc->note < m->lowKey) {
        semi += key_track(m->lowerIntensity, (double)m->lowKey - vc->note);
    }
    return semi;
}

// notes §24: a 0..99 setting as the instrument's fraction - a straight line, but 50 is exactly a half
static double level_fraction(double v) {
    double l = fmin(99.0, fmax(0.0, v));

    return (fabs(l - 50.0) < 1e-9) ? 0.5 : (l / 99.0);
}

// notes §29: a wave shaper's words, its two modulations included
static tShaperWords shaper_words(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1ShaperSound * s) {
    double floor = (s->table == 1) ? SHAPE_FLOOR_RESO : SHAPE_FLOOR_CLIP;
    double gain  = level_fraction(s->inputGain) + (copysign(level_fraction(fabs(s->gainIntensity)), s->gainIntensity) * (mod_source(vc, sound, s->gainSource) / 32767.0));
    double shape = level_fraction(s->shape) + (copysign(level_fraction(fabs(s->shapeIntensity)), s->shapeIntensity) * (mod_source(vc, sound, s->shapeSource) / 32767.0));

    return (tShaperWords){
        .offset   = copysign(level_fraction(fabs(s->offset)), s->offset) / 4.0,
        .gain     = fmin(1.0, fmax(0.0, gain)),
        .feedback = 0.0,   // notes §45: the Z1's shaper has no Feedback or Cross Loop
        .cross    = 0.0,
        .shape    = SHAPE_DRIVE * (floor + (fmin(1.0, fmax(0.0, shape)) * (32767.0 - floor))) / 32768.0,
        .thru     = fraction_word(s->thruGain) / 2.0,
        .out      = SHAPER_OUT_GAIN * fraction_word(s->outputGain) / 4.0,   // notes §45
        .reso     = (s->table == 1),
    };
}

// notes §29: OSC 1 and OSC 2 through their shapers; `into` is what each sends the mixer
static void shaper_step(tZ1Voice * vc, const tShaperWords w[2], const double wave[2], double into[2]) {
    double last[2] = {vc->shaped[0], vc->shaped[1]};

    for (int o = 0; o < 2; o++) {
        double x = w[o].shape * clamp_word(w[o].offset + (w[o].gain * wave[o]) + (w[o].feedback * last[o]) + (w[o].cross * last[1 - o]));

        if (w[o].reso) {   // wraps, then the parabolic sine
            x -= 2.0 * floor((x + 1.0) / 2.0);
            x  = 4.0 * x * (1.0 - fabs(x));
        }
        vc->shaped[o] = clamp_word(x);
        into[o]       = clamp_word((w[o].thru * wave[o]) + (w[o].out * last[o]));
    }
}

// notes §24: Amp 1 or Amp 2's gain, before the DSP's glide
static double amp_target(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1Amp * a) {
    double eg  = (a->egIntensity > 0.0) ? ((mod_source(vc, sound, (int)a->eg + 1) / 32767.0) * level_fraction(a->egIntensity)) : 0.0;
    double src = mod_source(vc, sound, (int)a->source) / 32767.0;
    double c   = level_fraction(fabs(a->intensity));
    double g   = level_fraction(a->amplitude) * eg * ((a->intensity >= 0.0) ? (1.0 - (c * (1.0 - src))) : (1.0 - (c * src)));

    if (vc->note > a->highKey) {
        g *= 1.0 + (copysign(level_fraction(fabs(a->higherIntensity)), a->higherIntensity) * ((double)vc->note - a->highKey) / AMP_KEYS);
    } else if (vc->note < a->lowKey) {
        g *= 1.0 + (copysign(level_fraction(fabs(a->lowerIntensity)), a->lowerIntensity) * ((double)a->lowKey - vc->note) / AMP_KEYS);
    }
    g = fmin(1.0, fmax(0.0, g));
    return g * g;
}

static double osc_increment(const tZ1OscSound * o, double note, double bend, double wheel, double moved, double rate) {
    double semitones = note - 60.0 + (12.0 * o->octaves) + o->semitones + (o->cents / 100.0) + (bend * o->bendRange) + (wheel * o->wheelPitch) + moved;

    return 2.0 * MIDDLE_C_HZ * pow(2.0, semitones / 12.0) / rate;  // phase runs -1..1
}

static const double kScale[16][12] = {   // notes §39: semitones from equal temperament, Scale Key C
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.156, -0.137,  0.199,  0.308,  0.019,  0.136, -0.157,  0.179, -0.117,  0.000,  0.339,  0.039},
    {0.156,  0.488,  0.199,  0.308,  0.019,  0.136,  0.468,  0.179,  0.297,  0.000,  0.339,  0.039},
    {0.000,  0.000,  0.000,  0.000, -0.520,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000, -0.520},
    {0.000,  0.137,  0.039, -0.058,  0.078, -0.020,  0.117,  0.019,  0.156,  0.059, -0.039,  0.097},
    {0.000, -0.098, -0.078, -0.058, -0.098, -0.020, -0.117, -0.039, -0.078, -0.117, -0.039, -0.078},
    {0.000, -0.090, -0.067, -0.058, -0.130, -0.020, -0.090, -0.028, -0.078, -0.098, -0.039, -0.118},
    {0.000,  0.000,  0.629,  0.000,  0.000, -0.137,  0.000,  0.387,  0.000,  0.750,  0.000,  0.000},
    {0.000,  0.000, -0.328,  0.000,  0.000,  0.367,  0.000, -0.168,  0.000,  0.348,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
};

static const double kStretch[][2]  = {  // notes §39: the stretched tuning, semitones by key
    { 0, -0.122}, {24, -0.090}, {31, -0.078}, {38, -0.059}, { 45, -0.039}, { 52, -0.020}, { 59, -0.008}, {64, -0.008}, {65, 0.0},
    {73,    0.0}, {80,  0.007}, {87,  0.007}, {94,  0.027}, {101,  0.046}, {108,  0.066}, {127,  0.120},
};

// notes §39: the Scale Type's offset for a key, its table turned to the Scale Key
static double scale_offset(const tZ1Sound * sound, double key) {
    uint32_t type = sound->scaleType & 15;

    if (type >= 14) {   // Stretch, along the keyboard
        for (uint32_t i = 1; i < COUNT(kStretch); i++) {
            if (key <= kStretch[i][0]) {
                double u = (key - kStretch[i - 1][0]) / (kStretch[i][0] - kStretch[i - 1][0]);

                return kStretch[i - 1][1] + (u * (kStretch[i][1] - kStretch[i - 1][1]));
            }
        }

        return kStretch[COUNT(kStretch) - 1][1];
    }
    int      k    = (int)lround(key) - (int)sound->scaleKey;

    return kScale[type][((k % 12) + 12) % 12];
}

// notes §36: the bender held to its Step
static double bend_step(double semitones, uint32_t step) {
    static const double kStep[16] = {0.0, 0.125, 0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    double              q         = kStep[step & 15];

    return (q > 0.0) ? (copysign(floor((fabs(semitones) / q) + 0.5), semitones) * q) : semitones;
}

// notes §36: the bender in semitones, +X above the centre and -X below, in its Step
static double bend_semitones(const tZ1Sound * sound) {
    double b = sound->bend;
    double s = (b >= 0.0) ? (b * sound->bendUp) : (-b * sound->bendDown);

    return bend_step(s, (b >= 0.0) ? sound->bendStepUp : sound->bendStepDown);
}

// notes §38: the key as OSC o's Pitch Slope plays it
static double sloped_key(const tZ1Sound * sound, int o, double key) {
    double lo = sound->slopeLowKey[o], hi = sound->slopeHighKey[o];

    if (key < lo) {
        return lo + ((key - lo) * sound->slopeLower[o] / 50.0);
    }
    return (key > hi) ? (hi + ((key - hi) * sound->slopeHigher[o] / 50.0)) : key;
}

// notes §36-§39: OSC 1's or OSC 2's step a sample, the phase running -1..1
static double prophecy_increment(const tZ1Sound * sound, int o, double key, double glide, double moved, double rate) {
    const tZ1OscSound * os        = &sound->osc[o];
    double              semitones = sloped_key(sound, o, key + scale_offset(sound, key)) + glide - 60.0 + (12.0 * os->octaves) + os->semitones + (os->cents / 100.0)
                                    + bend_semitones(sound) + (sound->aftertouch * sound->atBend) + (sound->wheel * os->wheelPitch) + moved;
    double              hz        = (MIDDLE_C_HZ * pow(2.0, semitones / 12.0)) + sound->freqOffset[o];

    return 2.0 * fmin(PITCH_TOP_HZ, fmax(PITCH_BOTTOM_HZ, hz)) / rate;
}

// voices notes §12: seconds from one pitch to the next, whatever the interval
static double glide_seconds(double time) {
    return GLIDE_AT_64 * pow(2.0, (time - 64.0) / GLIDE_DOUBLING);
}

// notes §40: the portamento's Time, moved by velocity, in seconds whatever the interval
static double porta_seconds(const tZ1Sound * sound, double velocity) {
    static const double kMs[][2] = {{0, 0}, {25, 100}, {70, 1000}, {99, 5100}};
    double              c        = sound->portaVelocity / 99.0;
    double              w        = (c >= 0.0) ? (1.0 - (velocity * velocity)) : (velocity * velocity);
    double              p        = sound->portaTime - (fabs(c) * 49.5 * w);

    for (uint32_t i = 1; i < COUNT(kMs); i++) {
        if (p <= kMs[i][0]) {
            return (p <= 0.0) ? 0.0 : ((kMs[i - 1][1] + ((p - kMs[i - 1][0]) * (kMs[i][1] - kMs[i - 1][1]) / (kMs[i][0] - kMs[i - 1][0]))) / 1000.0);
        }
    }

    return kMs[COUNT(kMs) - 1][1] / 1000.0;
}

static double glide_heard(const tZ1Voice * vc, const tZ1Sound * sound) {
    return ((sound->glideStyle == 1) && !sound->portaOn) ? round(vc->glide) : vc->glide;
}

static void set_pitch(tZ1Voice * vc, const tZ1Sound * sound, double rate) {
    double note = (double)vc->note + glide_heard(vc, sound) + vc->randomSemis;

    for (int o = 0; o < Z1_OSCS; o++) {
        vc->increment[o] = (o < 2) ? prophecy_increment(sound, o, (double)vc->note, glide_heard(vc, sound), vc->lfoSemis[o] + vc->pitchSemis[o] + vc->randomSemis, rate)
                                   : osc_increment(&sound->osc[o], note, sound->bend, sound->wheel, vc->lfoSemis[o], rate);
    }
}

// voices notes §15
static double next_random(uint32_t * seed) {
    uint32_t x = *seed;

    x    ^= x << 13;
    x    ^= x >> 17;
    x    ^= x << 5;
    *seed = x;
    return ((double)x / 2147483648.0) - 1.0;
}

static void lfo_restart(tZ1Voice * vc, const tZ1Sound * sound) {
    vc->lfoAge = 0.0;

    for (int l = 0; l < Z1_LFOS; l++) {
        vc->lfoHeld[l] = next_random(&vc->noiseSeed);

        if (sound->lfo[l].keyed) {
            vc->lfoPhase[l] = 0.0;
        }
    }
}

static double lfo_wave(int shape, double phase, double held) {
    switch (shape) {
        case 0:
            return (phase < 0.5) ? 1.0 : -1.0;

        case 1:
            return (2.0 * phase) - 1.0;

        case 2:
            return (phase < 0.25) ? (4.0 * phase) : ((phase < 0.75) ? (2.0 - (4.0 * phase)) : ((4.0 * phase) - 4.0));

        default:
            return held;
    }
}

static double lfo_fade(const tZ1LfoSound * lfo, double age) {
    if (lfo->fadeOut) {
        return (lfo->delay > 0.0) ? exp(-fmax(age - LFO_FADE_HOLD, 0.0) * LFO_FADE_FALL / lfo->delay) : 0.0;
    }
    return (lfo->delay > 0.0) ? fmin(1.0, age / lfo->delay) : 1.0;
}

// voices notes §15: every LFO moved on by one sub-block, and what it does to this voice
static void lfo_advance(tZ1Voices * v, tZ1Voice * vc, const tZ1Sound * sound, double seconds, double * cutoff, double width[Z1_OSCS]) {
    *cutoff = 0.0;

    for (int o = 0; o < Z1_OSCS; o++) {
        vc->lfoSemis[o] = 0.0;
        width[o]        = sound->osc[o].width;
    }

    for (int l = 0; l < Z1_LFOS; l++) {
        const tZ1LfoSound * lfo   = &sound->lfo[l];
        double              phase = lfo->keyed ? vc->lfoPhase[l] : v->lfoFree[l];
        double              next  = phase + (lfo->hz * seconds);
        double              fade  = lfo_fade(lfo, vc->lfoAge);

        if (next >= 1.0) {
            next          -= floor(next);
            vc->lfoHeld[l] = next_random(&vc->noiseSeed);
        }
        vc->lfoPhase[l] = next;
        double              value = (lfo_wave(lfo->shape, next, vc->lfoHeld[l]) + lfo->offset) * fade;    // notes §15: the offset fades in too

        vc->lfoValue[l] = value;

        *cutoff        += value * sound->lfoCutoff[l];

        for (int o = 0; o < Z1_OSCS; o++) {
            vc->lfoSemis[o] += value * sound->osc[o].lfoPitch[l];
            width[o]        += value * sound->osc[o].lfoWidth[l];
        }
    }

    vc->lfoAge += seconds;
}

// voices notes §12
static void start_glide(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * pick, uint8_t note, bool over, double velocity) {
    static const double kFixed[8] = {-2.0, 2.0, -5.0, 5.0, -7.0, 7.0, -12.0, 12.0};
    bool                held      = over;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        held = held || (v->voice[i].gate && (&v->voice[i] != pick));
    }

    // voices notes §12a: from the pitch this voice had reached, mid-glide or not; a voice never played, from the last note
    double              from      = (pick->note > 0) ? ((double)pick->note + pick->glide) : (double)v->lastNote;
    double              left      = (pick->glideSpan != 0.0) ? fabs(pick->glide / pick->glideSpan) : 0.0;

    pick->glide     = 0.0;
    pick->glideSpan = 0.0;

    if (sound->portaOn) {   // notes §40, §40a: mid-glide the countdown goes on from where it was, or from its mirror below half
        double seconds = porta_seconds(sound, velocity);

        if ((seconds > 0.0) && (v->lastNote >= 0) && (!sound->portaFingered || held)) {
            pick->glideSpan = from - (double)note;
            pick->glide     = pick->glideSpan * ((left <= 0.0) ? 1.0 : ((left * 32767.0 >= 16383.0) ? left : (1.0 - left)));
        }
        pick->glideRate = (seconds > 0.0) ? (fabs(pick->glideSpan) / seconds) : 0.0;
        v->lastNote     = note;
        return;
    }

    if (sound->glideTime > 0.0) {
        if (sound->glideType >= 2) {
            pick->glide = kFixed[(sound->glideType - 2) & 7];
        } else if ((v->lastNote >= 0) && ((sound->glideType == 0) || held)) {
            pick->glide = from - (double)note;
        }
    }
    pick->glideSpan = pick->glide;
    pick->glideRate = fabs(pick->glide) / glide_seconds(sound->glideTime);
    v->lastNote     = note;
}

static void advance_glide(tZ1Voice * vc, const tZ1Sound * sound, double seconds) {
    double size = fabs(vc->glide);
    double move = vc->glideRate * seconds;

    if ((sound->glideCurve == 1) && !sound->portaOn) {
        move = (size + GLIDE_LANDING) * seconds / (GLIDE_CURVE * glide_seconds(sound->glideTime));
    }
    vc->glide = (move >= size) ? 0.0 : ((vc->glide > 0.0) ? (vc->glide - move) : (vc->glide + move));
}

static void held_remove(tZ1Voices * v, uint8_t note) {
    for (uint32_t i = 0; i < v->heldCount; i++) {
        if (v->heldNote[i] == note) {
            memmove(&v->heldNote[i], &v->heldNote[i + 1], (v->heldCount - i - 1) * sizeof(v->heldNote[0]));
            v->heldCount--;
            return;
        }
    }
}

// notes §41: each change of note steps the register; Random Pitch scales its top byte to 1/256 semitone
static void random_pitch(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc) {
    v->pitchRandom  = z1_mod_random(v->pitchRandom ? v->pitchRandom : 0xACE1u);
    vc->randomSemis = (double)((int16_t)(((int32_t)(int16_t)v->pitchRandom * z1_mod_word(sound->randomPitch) * 2) >> 16) >> 8) / 256.0;
}

// notes §42: whether a note played over a held one restarts the envelopes
static bool retriggers(const tZ1Sound * sound, float velocity) {
    int vel = (int)lroundf(velocity * 127.0f);

    if (sound->legato || (sound->triggerMode == 1)) {
        return false;
    }

    if (sound->triggerMode == 2) {
        return sound->thresholdBelow ? (vel <= (int)sound->thresholdVelocity) : (vel >= (int)sound->thresholdVelocity);
    }
    return true;
}

// notes §42: the held key the one voice plays - the newest, the highest or the lowest
static uint8_t mono_target(const tZ1Voices * v, const tZ1Sound * sound) {
    uint8_t pick = v->heldNote[v->heldCount - 1];

    for (uint32_t i = 0; (i < v->heldCount) && (sound->keyPriority != 0); i++) {
        if ((sound->keyPriority == 1) ? (v->heldNote[i] > pick) : (v->heldNote[i] < pick)) {
            pick = v->heldNote[i];
        }
    }

    return pick;
}

// notes §46: silent by the program's own amp, the test that ends a voice; the old amp EG says nothing about it
static bool voice_silent(const tZ1Voice * vc) {
    return !vc->active || (((vc->ampEg.stage == eZ1ModEgDone) || (vc->ampEg.stage == eZ1ModEgIdle)) && (vc->ampGain[0] <= 0.0) && (vc->ampGain[1] <= 0.0));
}

// voices notes §13: the one voice moves to a note; the envelopes restart when it was silent or `retrigger` says
static void mono_play(tZ1Voices * v, const tZ1Sound * sound, uint8_t note, float velocity, bool retrigger) {
    tZ1Voice * vc      = &v->voice[0];
    bool       over    = vc->active && vc->gate;
    bool       restart = !over || retrigger;
    bool       silent  = voice_silent(vc);   // notes §46

    v->monoVelocity = velocity;
    random_pitch(v, sound, vc);

    vc->active      = true;
    vc->gate        = true;
    start_glide(v, sound, vc, note, over, velocity);   // notes §12a: from the note it was on, so before taking the new one
    vc->note        = note;

    if (restart) {
        vc->velocity  = velocity;

        if (!sound->oscsFree && silent) {   // notes §8
            memset(vc->phase, 0, sizeof(vc->phase));
            z1_std_osc_reset(&vc->std);
            z1_std_osc_reset(&vc->std2);
            memset(vc->cleanHist, 0, sizeof(vc->cleanHist));   // notes §17: a restarted wave starts its filter clean
        }
        vc->started   = ++v->clock;
        vc->noiseSeed = vc->noiseSeed ? vc->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
        lfo_restart(vc, sound);
        modulators_gate(vc, sound, true);
        z1_eg_gate(&vc->amp, &v->ampShape, true);

        for (int e = 0; e < Z1_MOD_ENVS; e++) {
            z1_env_gate(&vc->env[e], true);
        }

        if (silent) {
            z1_filter_reset(&vc->filter);
            z1_filter_reset(&vc->filter2);
        }
    }
    set_pitch(vc, sound, v->rate);
}

// A key let go: the envelopes release, except a one-shot's (z1Envelope notes §9)
static void let_go(const tZ1Sound * sound, tZ1Voice * voice) {
    voice->gate = false;

    if (!sound->oneShot) {
        z1_eg_gate(&voice->amp, NULL, false);
        modulators_gate(voice, sound, false);

        for (int e = 0; e < Z1_MOD_ENVS; e++) {
            z1_env_gate(&voice->env[e], false);
        }
    }
}

void z1_voices_note_on(tZ1Voices * v, const tZ1Sound * sound, uint8_t note, float velocity) {
    tZ1Voice * pick   = NULL;
    bool       silent = true;

    v->pedalled[note & 0x7F] = false;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        silent = silent && !v->voice[i].active;
    }

    for (int l = 0; (l < Z1_LFOS) && silent; l++) {
        static const double kFreeStart[4] = {0.0, 0.5, 0.75, 0.0};   // notes §15: square, saw, triangle, S+H

        v->lfoFree[l] = kFreeStart[sound->lfo[l].shape & 3];
    }

    if (sound->mono) {   // notes §42
        held_remove(v, note);
        v->heldNote[v->heldCount++] = note;
        uint8_t target = mono_target(v, sound);

        if ((v->heldCount == 1) || (target != v->voice[0].note) || !v->voice[0].gate) {
            mono_play(v, sound, target, velocity, (v->heldCount == 1) || retriggers(sound, velocity));
        }
        return;
    }
    v->heldCount = 0;

    // notes §21: Piano restarts the key's own voice, Stack lets it go and takes another; else a free voice; else the oldest
    for (uint32_t i = 0; i < v->limit; i++) {
        if (v->voice[i].active && (v->voice[i].note == note)) {
            if (sound->piano && (pick == NULL)) {
                pick = &v->voice[i];
            } else if (v->voice[i].gate) {
                let_go(sound, &v->voice[i]);
            }
        }
    }

    for (uint32_t i = 0; (i < v->limit) && (pick == NULL); i++) {
        if (!v->voice[i].active) {
            pick = &v->voice[i];
        }
    }

    if (pick == NULL) {
        pick = &v->voice[0];

        for (uint32_t i = 1; i < v->limit; i++) {
            if (v->voice[i].started < pick->started) {
                pick = &v->voice[i];
            }
        }
    }
    bool fromSilence = voice_silent(pick);   // notes §46: before this note wakes it

    pick->active     = true;
    pick->gate       = true;
    start_glide(v, sound, pick, note, false, velocity);
    pick->note       = note;     // notes §12a: after the glide has read the note it was on
    pick->velocity   = velocity;

    if (fromSilence) {   // notes §8: the oscillators start afresh only from silence; a sounding voice's run on
        if (!sound->oscsFree) {
            memset(pick->phase, 0, sizeof(pick->phase));
            z1_std_osc_reset(&pick->std);
            z1_std_osc_reset(&pick->std2);
            memset(pick->cleanHist, 0, sizeof(pick->cleanHist));   // notes §17: a restarted wave starts its filter clean
        }
        z1_mod_osc_reset(&pick->mod);
        z1_sub_osc_reset(&pick->sub);
        pick->lastFiltered = 0.0;
        z1_vpm_osc_reset(&pick->vpm[0]);
        z1_vpm_osc_reset(&pick->vpm[1]);
        pick->vpmOther     = 0.0;
        z1_reed_osc_reset(&pick->reed);
    }
    pick->reedTicks  = 0.0;     // reedOsc notes §9: the first words land as the note starts
    pick->pluckTicks = 0.0;     // pluckOsc notes §11

    if (fromSilence) {   // pluckOsc notes §3: a sounding string is struck again, not cleared
        z1_pluck_osc_reset(&pick->pluck);
    }
    z1_pluck_osc_strike(&pick->pluck);
    random_pitch(v, sound, pick);
    set_pitch(pick, sound, v->rate);

    for (int c = 0; c < 2; c++) {
        if (fromSilence) {   // combOsc notes §7: a voice from silence, a comb that has run since the last note
            z1_comb_osc_reset(&pick->comb[c]);

            if (sound->combOn[c]) {
                z1_comb_osc_prime(&pick->comb[c], &sound->comb[c], pick->increment[c], v->fixedPoint);
            }
        }
    }

    if (sound->brassOn) {   // brassOsc notes §6: the bore keeps what the last note left
        if (!pick->brass.primed) {
            z1_brass_osc_prime(&pick->brass, &sound->brass);
        }
        z1_brass_osc_start(&pick->brass, &sound->brass, pick->increment[0] * pow(2.0, -bend_semitones(sound) / 12.0));
    }
    pick->started   = ++v->clock;
    pick->noiseSeed = pick->noiseSeed ? pick->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
    lfo_restart(pick, sound);
    modulators_gate(pick, sound, true);
    modulators_advance(pick, sound, 0.0);
    z1_eg_gate(&pick->amp, &v->ampShape, true);

    for (int e = 0; e < Z1_MOD_ENVS; e++) {
        z1_env_gate(&pick->env[e], true);
    }

    if (fromSilence) {
        z1_filter_reset(&pick->filter);    // a voice starting from silence starts with a quiet filter
        z1_filter_reset(&pick->filter2);
        memset(pick->ampGain, 0, sizeof(pick->ampGain));
    }
}

static void release_note(tZ1Voices * v, const tZ1Sound * sound, uint8_t note);

// A key let go with the pedal down waits for the pedal
void z1_voices_note_off(tZ1Voices * v, const tZ1Sound * sound, uint8_t note) {
    if (sound->pedal) {
        v->pedalled[note & 0x7F] = true;
        return;
    }
    release_note(v, sound, note);
}

static void release_note(tZ1Voices * v, const tZ1Sound * sound, uint8_t note) {
    if (sound->mono) {   // notes §42: back to a held key, retriggered only by Multi; Hold keeps the last one sounding
        held_remove(v, note);

        if (v->heldCount > 0) {
            uint8_t target = mono_target(v, sound);

            if (target != v->voice[0].note) {
                mono_play(v, sound, target, v->monoVelocity, !sound->legato && (sound->triggerMode == 0));
            }
            return;
        }

        if (sound->hold) {
            return;
        }
    }

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (v->voice[i].active && (v->voice[i].note == note)) {
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §22: every sounding note into its release, whatever holds it
void z1_voices_release_all(tZ1Voices * v, const tZ1Sound * sound) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (v->voice[i].active) {
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §47: what a set holds besides its voices - held keys, smoothing, the DC blocker - carried to another set
void z1_voices_carry(tZ1Voices * to, const tZ1Voices * from) {
    const size_t at = offsetof(tZ1Voices, cutoff);

    memcpy((char *)to + at, (const char *)from + at, sizeof(*to) - at);
}

void z1_voices_all_off(tZ1Voices * v) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        v->voice[i].active = false;
        v->voice[i].gate   = false;
        v->voice[i].amp    = (tZ1Eg){
            0
        };
        z1_filter_reset(&v->voice[i].filter);
        z1_filter_reset(&v->voice[i].filter2);
        memset(&v->voice[i].ampEg, 0, sizeof(v->voice[i].ampEg));
        memset(v->voice[i].ampGain, 0, sizeof(v->voice[i].ampGain));
        memset(v->voice[i].env, 0, sizeof(v->voice[i].env));
    }
}

static void smooth_toward(tZ1Smooth * s, double target, double rate) {
    if (!s->started) {
        s->started = true;
        s->current = s->target = target;
        s->left    = 0.0;
    } else if (target != s->target) {
        s->target = target;
        s->left   = SMOOTH_S * rate;
        s->step   = (target - s->current) / s->left;
    }
}

static double smooth_advance(tZ1Smooth * s, uint32_t frames) {
    if (s->left > (double)frames) {
        s->current += s->step * frames;
        s->left    -= frames;
    } else {
        s->current = s->target;
        s->left    = 0.0;
    }
    return s->current;
}

// voices notes §11: white noise in -1..1
static double next_white(tZ1Voice * vc) {
    uint32_t x = vc->noiseSeed;

    x            ^= x << 13;
    x            ^= x >> 17;
    x            ^= x << 5;
    vc->noiseSeed = x;
    return ((double)x / 2147483648.0) - 1.0;
}

// notes §32: the noise filter's one-pole coefficient, the note moving it about key 63
static double noise_corner(const tZ1Sound * sound, int note) {
    double track = (sound->noiseLpfTrack == 0.0) ? 1.0 : sound->noiseLpfTrack;
    double c     = level_fraction(sound->noiseLpf) + (copysign(level_fraction(fabs(track)), track) * (note - NOISE_TRACK_KEY) * NOISE_TRACK_STEP);

    return fmin(1.0, fmax(0.0, c));
}

// notes §32: the noise filter's coefficient as the DSP's word, for the oscillators that take the noise in
static int32_t noise_word(const tZ1Sound * sound, int note) {
    return (int32_t)fmin(2147483647.0, noise_corner(sound, note) * 2147483648.0);
}

static double next_noise(tZ1Voice * vc, double corner) {
    vc->noiseLow += corner * (next_white(vc) - vc->noiseLow);
    return vc->noiseLow;
}

// notes §31: a mixer level with its modulation, 0..99
static double mix_value(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1MixLevel * m) {
    double f = level_fraction(m->level) + (copysign(level_fraction(fabs(m->intensity)), m->intensity) * (mod_source(vc, sound, m->source) / 32767.0));

    return 99.0 * fmin(1.0, fmax(0.0, f));
}

// voices notes §10
static double velocity_level(double velocity, double amount) {
    double curve = VELOCITY_FLOOR + (VELOCITY_RANGE * velocity * velocity * velocity);

    if (amount >= 64.0) {
        double a = (amount - 64.0) / 63.0;

        return 1.0 - a + (a * curve);
    }
    return 1.0 - (((64.0 - amount) / 64.0) * curve);
}

// combOsc notes §9: one of the Prophecy's mod sources as a 15-bit signed value, from what the voices have
static int32_t mod_source(const tZ1Voice * vc, const tZ1Sound * sound, int source) {
    double x = 0.0;

    if ((source >= 1) && (source <= Z1_MOD_EGS)) {
        x = vc->eg[source - 1].value;                                         // EG1-4
    } else if (source == 6) {
        x = vc->ampEg.value;                                                  // A.EG
    } else if (source == 5) {
        x = vc->pitchEg.value;                                                // notes §34: P.EG
    } else if ((source >= 7) && (source < 7 + Z1_MOD_LFOS)) {
        x = vc->modLfo[source - 7].value;                                     // LFO1-4
    } else if (source == 11) {
        x = (vc->glideSpan != 0.0) ? (vc->glide / fabs(vc->glideSpan)) : 0.0; // notes §40a: Portamento, the glide still to go
    } else if (source == 12) {
        int32_t n = ((int32_t)vc->note - 63) * 516;                           // Note No.: 63 is the centre

        return (n < -32767) ? -32767 : ((n > 32767) ? 32767 : n);
    } else if (source == 13) {
        return (int32_t)lround(vc->velocity * 127.0) * 258;         // Velocity, as the note began
    } else if (source == 14) {
        x = sound->bend;
    } else if (source == 15) {
        return (int32_t)lround(sound->aftertouch * 127.0) * 258;      // notes §28: After Touch
    } else if ((source >= 16) && (source < 16 + Z1_SOURCE_CCS)) {
        return (int32_t)lround(sound->cc[source - 16] * 127.0) * 258; // notes §28: CC#0-95, 0 at rest
    }
    return (int32_t)lround(fmin(1.0, fmax(-1.0, x)) * 32767.0);
}

// pluckOsc notes §11: a source as the instrument's EGs will stand at the end of the next ms; the others as they are
static int32_t source_ahead(const tZ1Voice * vc, const tZ1Sound * sound, int source, double ms) {
    tZ1ModEg eg;

    if ((source >= 1) && (source <= Z1_MOD_EGS)) {
        eg = vc->eg[source - 1];
        z1_mod_eg_advance(&eg, &sound->eg[source - 1], ms);
    } else if (source == 5) {
        eg = vc->pitchEg;
        z1_mod_eg_advance(&eg, &sound->pitchEg, ms);
    } else if (source == 6) {
        eg = vc->ampEg;
        z1_mod_eg_advance(&eg, &sound->ampEg, ms);
    } else {
        return mod_source(vc, sound, source);
    }
    return (int32_t)lround(fmin(1.0, fmax(-1.0, eg.value)) * 32767.0);
}

// notes §43: Smooth Bending, semitones - Up adds the source, Down takes it away, Both makes a one-sided source two-sided
static double smooth_bend(const tZ1Voice * vc, const tZ1Sound * sound) {
    int    s = (int)sound->smoothSource;
    double x = (s > 0) ? (mod_source(vc, sound, s) / 32767.0) : 0.0;

    if (sound->smoothDirection == 1) {
        x = -x;
    } else if ((sound->smoothDirection == 2) && ((s == 13) || (s == 15) || (s >= 16))) {
        x = (2.0 * x) - 1.0;
    }
    return sound->smoothIntensity * x;
}

// modOsc notes §4: OSC 1's phase, -1..1, whichever model it is
static double osc1_phase(const tZ1Voice * vc, const tZ1Sound * sound, bool fixed) {
    if (sound->vpmOn[0]) {
        return fixed ? (vc->vpm[0].carrierPhase / 2147483648.0) : vc->vpm[0].fcarrierPhase;
    }

    if (sound->combOn[0]) {
        return fixed ? (vc->comb[0].phase / 2147483648.0) : vc->comb[0].fphase;
    }
    return fixed ? (vc->std.phase / 2147483648.0) : vc->std.fphase;
}

static void render_sub_block(tZ1Voices * v, const tZ1Sound * sound, double cutoff, double res, const tZ1EgShape * amp, const tZ1EnvShape * mods,
                             float * out, uint32_t frames, double gain) {
    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        tZ1Voice * vc    = &v->voice[i];

        if (!vc->active) {
            continue;
        }
        double     lfoCut;
        double     width[Z1_OSCS];

        lfo_advance(v, vc, sound, (double)frames / v->rate, &lfoCut, width);
        modulators_advance(vc, sound, 1000.0 * frames / v->rate);

        if (vc->glide != 0.0) {
            advance_glide(vc, sound, (double)frames / v->rate);
        }
        set_pitch(vc, sound, v->rate);
        double     stretch[Z1_OSCS];

        // voices notes §9
        double     moved = (sound->wheel * sound->wheelCutoff * ENV_TO_CUTOFF) + lfoCut;

        for (int e = 0; e < Z1_MOD_ENVS; e++) {
            moved += vc->env[e].level * sound->env[e].amount * ENV_TO_CUTOFF * velocity_level(vc->velocity, sound->env[e].velocity);
        }

        vc->filterTicks -= frames * 48000.0 / v->rate;

        if ((vc->filterTicks <= 0.0) || !vc->filter.primed || !vc->filter2.primed) {                                                                                                                                               // notes §23
            vc->filterTicks += FILTER_TICK;
            z1_filter_set(&vc->filter, &vc->filterSet, sound->filterType, cutoff + moved, filter_steps(vc, sound, &sound->filter1Mod),
                          resonance_moved(vc, sound, &sound->filter1Mod, res + (sound->wheel * sound->wheelResonance)), sound->filterTrim);    // filter notes §2
            z1_filter_set(&vc->filter2, &vc->filter2Set, sound->filter2Type, sound->filter2Cutoff, filter_steps(vc, sound, &sound->filter2Mod),
                          resonance_moved(vc, sound, &sound->filter2Mod, sound->filter2Resonance), sound->filter2Trim);

            for (int k = 0; k < 2; k++) {   // notes §24
                vc->ampTarget[k] = amp_target(vc, sound, &sound->amp[k]);
                vc->ampStep[k]   = (vc->ampTarget[k] - vc->ampGain[k]) / AMP_GLIDE;
            }
        }
        // notes §19: each mixer level moved by the wheel, Env 2, Env 3 and the LFOs
        const double    source[Z1_LEVEL_ROUTES] = {sound->wheel, vc->env[0].level * velocity_level(vc->velocity, sound->env[0].velocity), vc->env[1].level * velocity_level(vc->velocity, sound->env[1].velocity), LFO_TO_LEVEL * vc->lfoValue[0], LFO_TO_LEVEL * vc->lfoValue[1]};
        const double    base[Z1_LEVEL_SLOTS]    = {sound->osc1Mix / 99.0, sound->osc[1].level, sound->osc[2].level, sound->ring13, sound->ring23, sound->noiseLevel};
        double          slot[Z1_LEVEL_SLOTS];

        for (int s = 0; s < Z1_LEVEL_SLOTS; s++) {
            slot[s] = base[s];

            for (int r = 0; r < Z1_LEVEL_ROUTES; r++) {
                slot[s] += source[r] * sound->levelRoute[s][r];
            }

            slot[s] = fmin(1.0, fmax(0.0, slot[s]));
        }

        double          oscLevel[Z1_OSCS];

        for (int o = 0; o < Z1_OSCS; o++) {
            stretch[o]  = z1_osc_stretch(vc->increment[o], sound->osc[o].soften);
            oscLevel[o] = slot[o];
        }

        const tZ1MixLevel(*mx)[2] = sound->mix;   // notes §31

        oscLevel[0]               = mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc1][0]));
        oscLevel[1]               = mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc2][0]));

        tShaperWords    shapers[2]   = {shaper_words(vc, sound, &sound->shaper[0]), shaper_words(vc, sound, &sound->shaper[1])};
        double          fbLevel      = feedback_level(mix_value(vc, sound, &mx[eZ1MixFeedback][0]));
        double          fbLevel2     = feedback_level(mix_value(vc, sound, &mx[eZ1MixFeedback][1]));
        double          noiseOut     = mixer_level(mix_value(vc, sound, &mx[eZ1MixNoise][0]));
        double          noiseOut2    = mixer_level(mix_value(vc, sound, &mx[eZ1MixNoise][1]));
        double          corner       = noise_corner(sound, vc->note);

        tZ1SubOscWords  subWords     = z1_sub_osc_words(&sound->sub, vc->increment[(sound->sub.source == 1) ? 1 : 0]);
        double          subLevel     = sub_level(mix_value(vc, sound, &mx[eZ1MixSub][0]));
        double          subLevel2    = sub_level(mix_value(vc, sound, &mx[eZ1MixSub][1]));     // notes §24: Output2, Filter 2's input
        double          oscLevel2[2] = {mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc1][1])), mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc2][1]))};

        tZ1StdOscSound  std          = sound->std;

        std.waveForm              = round(std.waveForm + vc->formShift);          // notes §25
        tZ1StdOscWords  stdWords     = z1_std_osc_words(&std, vc->increment[0]);  // stdOsc notes §2
        tZ1StdOscWords  stdQuarter   = stdWords;                                  // stdOsc notes §5: the same words at four times the rate

        stdQuarter.inc           /= CLEAN_FACTOR;

        tZ1StdOscSound  std2         = sound->std2;                                  // notes §33: OSC 2, the same block

        std2.waveForm             = round(std2.waveForm + vc->formShift2);
        tZ1StdOscWords  std2Words    = z1_std_osc_words(&std2, vc->increment[1]);
        tZ1StdOscWords  std2Quarter  = std2Words;

        std2Quarter.inc          /= CLEAN_FACTOR;

        tZ1CombOscWords combWords[2];

        for (int c = 0; c < 2; c++) {
            combWords[c] = z1_comb_osc_words(&sound->comb[c], vc->increment[c], mod_source(vc, sound, sound->comb[c].feedbackEg + 1),
                                             mod_source(vc, sound, sound->comb[c].feedbackSource));
        }

        vc->reedTicks            -= sound->reedOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->reedOn && (vc->reedTicks <= 0.0)) {   // reedOsc notes §9, §5: the taps follow the note without its modulation
            vc->reedTicks += FILTER_TICK;
            const tZ1ReedOscSound * rs   = &sound->reed;
            tZ1ReedOscMods          rm   = {
                mod_source(vc, sound, rs->pressureEg),     mod_source(vc, sound, rs->pressureEgModSource), mod_source(vc,  sound, rs->pressureLfo),
                mod_source(vc, sound, rs->pressureSource), mod_source(vc, sound, rs->reedSource),          smooth_bend(vc, sound)
            };
            double                  base = prophecy_increment(sound, 0, (double)vc->note, glide_heard(vc, sound),
                                                              vc->randomSemis - bend_semitones(sound), v->rate);      // reedOsc notes §5

            vc->reedWords  = z1_reed_osc_words(&vc->reed, rs, base, vc->increment[0], &rm, noise_word(sound, vc->note));
        }
        vc->pluckTicks           -= sound->pluckOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->pluckOn && (vc->pluckTicks <= 0.0)) {   // pluckOsc notes §2, §11: held a tick, the EGs read where the tick ends
            const tZ1PluckOscSound * ps    = &sound->pluck;
            double                   ahead = (FILTER_TICK - (frames * 48000.0 / v->rate)) / 48.0;

            vc->pluckTicks += FILTER_TICK;
            vc->pluckWords  = z1_pluck_osc_words(ps, vc->increment[0], vc->note, vc->velocity, vc->gate, source_ahead(vc, sound, ps->positionSource, ahead),
                                                 source_ahead(vc, sound, ps->lossSource, ahead), noise_word(sound, vc->note));
        }
        tZ1BrassOscWords brassWords;

        if (sound->brassOn) {   // brassOsc notes §2
            const tZ1BrassOscSound * bs = &sound->brass;
            tZ1BrassOscMods          bm = {
                mod_source(vc, sound, bs->pressureEg),     mod_source(vc, sound, bs->pressureEgModSource), mod_source(vc,  sound, bs->pressureLfo),
                mod_source(vc, sound, bs->pressureSource), mod_source(vc, sound, bs->lipSource),           smooth_bend(vc, sound)
            };

            brassWords = z1_brass_osc_words(&vc->brass, bs, vc->increment[0], vc->increment[0] * pow(2.0, -bend_semitones(sound) / 12.0), &bm, noise_word(sound, vc->note));
        } else {
            vc->brass.primed = false;
        }
        tZ1VpmOscWords   vpmWords[2];

        for (int c = 0; c < 2; c++) {   // vpmOsc notes §4: the modulators by source number
            const tZ1VpmOscSound * vs   = &sound->vpm[c];
            tZ1VpmOscMods          m    = {
                mod_source(vc, sound, vs->carrierEg),   mod_source(vc, sound, vs->carrierSource), mod_source(vc, sound, vs->shapeLfo),
                mod_source(vc, sound, vs->shapeSource), mod_source(vc, sound, vs->pitchSource),   mod_source(vc, sound, vs->modulatorEg),
                mod_source(vc, sound, vs->modulatorSource)
            };
            double                 note = 60.0 + (12.0 * log2(vc->increment[c] * v->rate / (2.0 * MIDDLE_C_HZ)));

            vpmWords[c] = z1_vpm_osc_words(vs, vc->increment[c], note, &m);
        }

        double           modNote    = 60.0 + (12.0 * log2(vc->increment[1] * v->rate / (2.0 * MIDDLE_C_HZ)));
        tZ1ModOscWords   modWords   = z1_mod_osc_words(&sound->mod, vc->increment[1], modNote, mod_source(vc, sound, sound->mod.depthEg),
                                                       mod_source(vc, sound, sound->mod.depthSource));

        double           ring13     = slot[3];
        double           ring23     = slot[4];
        double           noiseLevel = slot[5];

        // notes §18: FM depth from each slot's level, squared; a slot set to FM is not heard as ring or noise
        double           fmD13      = sound->fm13 ? (FM_DEPTH * pow(ring13 * 128.0, 2.0)) : 0.0;
        double           fmD23      = sound->fm23 ? (FM_DEPTH * pow(ring23 * 128.0, 2.0)) : 0.0;
        double           fmDN       = sound->fmNoise ? (FM_DEPTH * pow(noiseLevel * 128.0, 2.0)) : 0.0;
        bool             fm         = (fmD13 != 0.0) || (fmD23 != 0.0) || (fmDN != 0.0);

        fmD13 *= (sound->osc[0].shape == eTiOscSquare) ? 1.0 : FM_SAW;
        fmD23 *= (sound->osc[1].shape == eTiOscSquare) ? 1.0 : FM_SAW;

        for (uint32_t f = 0; f < frames; f++) {
            double mix      = 0.0;
            double mix2     = 0.0; // notes §24: the mixer's Output2
            double noiseNow = next_noise(vc, corner);

            for (int e = 0; e < Z1_MOD_ENVS; e++) {
                (void)z1_env_next(&vc->env[e], &mods[e]);
            }

            double wave[Z1_OSCS];

            z1_std_osc_glide(&vc->std, &stdWords);

            if (sound->std2On) {
                z1_std_osc_glide(&vc->std2, &std2Words);
            }

            for (int o = 0; o < Z1_OSCS; o++) {
                const tZ1OscSound * os  = &sound->osc[o];

                double              wid = fmin(2.0, fmax(0.0, width[o]));

                bool                fm3 = fm && (o == 2);    // notes §18: Osc 3 is the one modulated

                if ((o == 1) && sound->modOn) {   // modOsc notes §4: OSC 2 only, at the host's rate
                    tZ1ModOscInputs in = {wave[0], osc1_phase(vc, sound, v->fixedPoint), vc->lastFiltered, noiseNow};

                    wave[o] = v->fixedPoint ? z1_mod_osc_fixed(&vc->mod, &modWords, &in) : z1_mod_osc_float(&vc->mod, &modWords, &in);
                } else if ((o < 2) && sound->vpmOn[o]) {   // vpmOsc notes §6: at the host's rate; OSC 1 hears OSC 2 a sample late
                    double other = (o == 0) ? vc->vpmOther : wave[0];

                    wave[o] = VPM_OUT_GAIN * (v->fixedPoint ? z1_vpm_osc_fixed(&vc->vpm[o], &vpmWords[o], other) : z1_vpm_osc_float(&vc->vpm[o], &vpmWords[o], other)); // notes §45
                } else if ((o == 1) && (sound->brassOn || sound->pluckOn || sound->reedOn)) {                                                                           // notes §44: one oscillator, OSC 2 silent
                    wave[o] = 0.0;
                } else if ((o == 0) && sound->brassOn) {                                                                                                                // brassOsc notes §1: the program itself, in both modes
                    wave[o] = z1_brass_osc_fixed(&vc->brass, &brassWords);
                } else if ((o == 0) && sound->pluckOn) {                                                                                                                // pluckOsc notes §1: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? z1_pluck_osc_fixed(&vc->pluck, &vc->pluckWords) : z1_pluck_osc_float(&vc->pluck, &vc->pluckWords);
                } else if ((o == 0) && sound->reedOn) {                                                                                                                 // reedOsc notes §1: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? z1_reed_osc_fixed(&vc->reed, &vc->reedWords) : z1_reed_osc_float(&vc->reed, &vc->reedWords);
                } else if ((o < 2) && sound->combOn[o]) {                                                                                                               // combOsc notes §8: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? z1_comb_osc_fixed(&vc->comb[o], &combWords[o]) : z1_comb_osc_float(&vc->comb[o], &combWords[o]);
                } else if (v->clean) {                                                                                                                                  // notes §17: the same law at four times the rate, then the low-pass back down
                    double * h = vc->cleanHist[o];

                    for (int k = 0; k < CLEAN_FACTOR; k++) {
                        if (o == 0) {   // OSC 1, the Standard oscillator
                            h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = v->fixedPoint ? z1_std_osc_fixed(&vc->std, &stdQuarter) : z1_std_osc_float(&vc->std, &stdQuarter);
                            continue;
                        }

                        if ((o == 1) && sound->std2On) {   // notes §33
                            h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = v->fixedPoint ? z1_std_osc_fixed(&vc->std2, &std2Quarter) : z1_std_osc_float(&vc->std2, &std2Quarter);
                            continue;
                        }
                        h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = z1_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
                        double sub = vc->increment[o];

                        if (fm3) {   // Osc 1's and Osc 2's own sub-steps, not their filtered output
                            uint32_t at = (vc->cleanAt + k) % Z1_CLEAN_TAPS;

                            sub = fmin(fmax(sub * (1.0 + (fmD13 * vc->cleanHist[0][at]) + (fmD23 * vc->cleanHist[1][at]) + (fmDN * noiseNow)), -1.0), 1.0);
                        }
                        vc->phase[o]                        += sub / CLEAN_FACTOR;
                        vc->phase[o]                        -= (vc->phase[o] >= 1.0) ? 2.0 : 0.0;
                        vc->phase[o]                        += (vc->phase[o] < -1.0) ? 2.0 : 0.0;    // a step through zero runs backwards
                    }

                    double   y    = 0.0;
                    uint32_t at   = (vc->cleanAt + CLEAN_FACTOR) % Z1_CLEAN_TAPS; // the oldest sample

                    uint32_t wrap = Z1_CLEAN_TAPS - at;                           // notes §17a: the ring in two straight runs, summed in the same order

                    for (uint32_t n = 0; n < wrap; n++) {
                        y += gCleanFir[n] * h[at + n];
                    }

                    for (uint32_t n = wrap; n < Z1_CLEAN_TAPS; n++) {
                        y += gCleanFir[n] * h[n - wrap];
                    }

                    wave[o] = y;
                } else if (o == 0) {
                    wave[o] = v->fixedPoint ? z1_std_osc_fixed(&vc->std, &stdWords) : z1_std_osc_float(&vc->std, &stdWords);
                } else if ((o == 1) && sound->std2On) {   // notes §33
                    wave[o] = v->fixedPoint ? z1_std_osc_fixed(&vc->std2, &std2Words) : z1_std_osc_float(&vc->std2, &std2Words);
                } else {
                    wave[o]       = z1_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
                    double inc = vc->increment[o];

                    if (fm3) {   // through zero, within a cycle a sample
                        inc = fmin(fmax(inc * (1.0 + (fmD13 * wave[0]) + (fmD23 * wave[1]) + (fmDN * noiseNow)), -1.0), 1.0);
                    }
                    vc->phase[o] += inc;

                    if (vc->phase[o] >= 1.0) {
                        vc->phase[o] -= 2.0;
                    } else if (vc->phase[o] < -1.0) {
                        vc->phase[o] += 2.0;
                    }
                }

                if (o >= 2) {
                    mix += wave[o] * oscLevel[o];
                }
            }

            double into[2];

            shaper_step(vc, shapers, wave, into);
            mix             += (into[0] * oscLevel[0]) + (into[1] * oscLevel[1]);
            mix2            += (into[0] * oscLevel2[0]) + (into[1] * oscLevel2[1]);

            vc->vpmOther     = wave[1];

            if ((subLevel > 0.0) || (subLevel2 > 0.0)) {   // notes §21
                double subNow = v->fixedPoint ? z1_sub_osc_fixed(&vc->sub, &subWords) : z1_sub_osc_float(&vc->sub, &subWords);

                mix  += subLevel * subNow;
                mix2 += subLevel2 * subNow;
            }
            double around = 0.0;   // notes §20: Filter OSCs Bypass

            if (sound->oscsAround) {
                around = mix;
                mix    = 0.0;
            }
            vc->cleanAt      = (vc->cleanAt + CLEAN_FACTOR) % Z1_CLEAN_TAPS;
            mix             += RING_GAIN * wave[2] * ((sound->fm13 ? 0.0 : (wave[0] * ring13)) + (sound->fm23 ? 0.0 : (wave[1] * ring23)));
            mix             += noiseNow * noiseOut;   // notes §32
            mix2            += noiseNow * noiseOut2;
            mix             += fbLevel * vc->lastOut; // notes §30
            mix2            += fbLevel2 * vc->lastOut;

            double f1     = (FILTER_OUT * z1_filter_process(&vc->filter, &vc->filterSet, mix * FILTER_IN, v->fixedPoint)) + (around * BYPASS_GAIN);
            double f2     = FILTER_OUT * z1_filter_process(&vc->filter2, &vc->filter2Set, ((sound->routing == 2) ? mix2 * FILTER_IN : f1 / FILTER_OUT), v->fixedPoint);
            double a1, a2;   // notes §24: SERI1 F1 -> F2 to Amp 1, Output2 to Amp 2; SERI2 Amp 2 hears F1; PARA side by side

            for (int k = 0; k < 2; k++) {
                vc->ampGain[k] += vc->ampStep[k];

                if (((vc->ampStep[k] >= 0.0) && (vc->ampGain[k] >= vc->ampTarget[k])) || ((vc->ampStep[k] < 0.0) && (vc->ampGain[k] <= vc->ampTarget[k]))) {
                    vc->ampGain[k] = vc->ampTarget[k];
                    vc->ampStep[k] = 0.0;
                }
            }

            a1               = (sound->routing == 2) ? f1 : f2;
            a2               = (sound->routing == 0) ? (mix2 * FILTER_IN * FILTER_OUT) : ((sound->routing == 1) ? f1 : f2);

            double y      = (a1 * vc->ampGain[0]) + (a2 * vc->ampGain[1]);

            z1_eg_next(&vc->amp, amp);   // the old amp EG still marks a voice starting from silence
            vc->lastFiltered = fmin(1.0, fmax(-1.0, y));
            vc->lastOut      = clamp_word(y / FILTER_OUT);

            out[f]          += (float)(y * gain);
        }

        if (((vc->ampEg.stage == eZ1ModEgDone) || (vc->ampEg.stage == eZ1ModEgIdle)) && (vc->ampGain[0] <= 0.0) && (vc->ampGain[1] <= 0.0)) {   // notes §24
            vc->active = false;
            vc->gate   = false;
        }
    }
}

void z1_voices_render(tZ1Voices * v, const tZ1Sound * sound, float * out, uint32_t frames, double gain) {
    if (v->pedal && !sound->pedal) {
        for (uint32_t n = 0; n < 128; n++) {
            if (v->pedalled[n]) {
                v->pedalled[n] = false;
                release_note(v, sound, (uint8_t)n);
            }
        }
    }
    v->pedal = sound->pedal;

    smooth_toward(&v->cutoff, sound->cutoff, v->rate);
    smooth_toward(&v->resonance, sound->resonance, v->rate);
    z1_eg_shape(sound->ampStart, sound->ampAttack, sound->ampAttackLevel, sound->ampDecay, sound->ampBreak, sound->ampSlope, sound->ampSustain,
                sound->ampRelease, v->rate, &v->ampShape);      // envelope notes §10
    tZ1EnvShape mods[Z1_MOD_ENVS];

    for (int e = 0; e < Z1_MOD_ENVS; e++) {
        const tZ1ModEnv * m = &sound->env[e];

        z1_env_shape(m->attack, m->decay, m->sustain, m->release, sound->oneShot ? -1.0 : m->sustainTime, m->sustainRate, false, v->rate, &mods[e]);
    }

    // notes §4: the coefficients every sub-block, the same for every voice until keyfollow and envelopes come
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t n      = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double   cutoff = smooth_advance(&v->cutoff, n);
        double   res    = smooth_advance(&v->resonance, n);

        render_sub_block(v, sound, cutoff, res, &v->ampShape, mods, out + done, n, gain);

        for (int l = 0; l < Z1_LFOS; l++) {
            v->lfoFree[l] += sound->lfo[l].hz * ((double)n / v->rate);
            v->lfoFree[l] -= floor(v->lfoFree[l]);
        }
    }

    for (uint32_t i = 0; i < frames; i++) {   // notes §27
        double x = out[i];

        v->dcOut = (x - v->dcIn) + (DC_POLE * v->dcOut);
        v->dcIn  = x;
        out[i]   = (float)v->dcOut;
    }
}

double z1_voices_mod_lfo(const tZ1Voices * v, uint32_t l) {
    const tZ1Voice * latest = NULL;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (v->voice[i].active && ((latest == NULL) || (v->voice[i].started > latest->started))) {
            latest = &v->voice[i];
        }
    }

    return ((latest != NULL) && (l < Z1_MOD_LFOS)) ? latest->modLfo[l].value : 0.0;
}

double z1_voices_mod_source(const tZ1Voices * v, const tZ1Sound * sound, int source) {
    const tZ1Voice *      latest = NULL;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (v->voice[i].active && ((latest == NULL) || (v->voice[i].started > latest->started))) {
            latest = &v->voice[i];
        }
    }

    static const tZ1Voice kNone;   // Pitch Bender on (14 and up) are the controllers, with or without a voice

    if (latest == NULL) {
        return (source >= 14) ? (mod_source(&kNone, sound, source) / 32767.0) : 0.0;
    }
    return mod_source(latest, sound, source) / 32767.0;
}

