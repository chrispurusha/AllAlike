/*
 * ProphAlike - the voices.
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
// Notes: Docs/code-notes/prophVoices.md - "// notes §k" refers there.

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "prophVoices.h"

#define MIDDLE_C_HZ         (261.663)
#define COUNT(a)    (sizeof(a) / sizeof((a)[0]))
#define PITCH_TOP_HZ        (13283.6)   // notes §38: the instrument's pitch words stop here
#define PITCH_BOTTOM_HZ     (8.177)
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
#define FILTER_MOD_STEP     (0.972)                     // notes §23: Cutoff steps a unit of intensity x source
#define DC_POLE             (1.0 - (1.0 / 2048.0))      // notes §27: the highpass after the voices, at 48 kHz
#define AMP_KEYS            (64.0)                      // notes §24: keys over which full key tracking takes an Amp to nothing
#define MIX_ARRIVED         (1e-6)
#define MIX_GLIDE           (128.0)                     // notes §53: a mixer level covers 1/128 of what is left each sample
#define AMP_GLIDE           (128.0)                     // notes §24: samples to reach a new Amp gain
#define FILTER_TICK         (195.0)                     // notes §23: samples between the instrument's cutoff updates
#define SUB_BLOCK           (32u)                       // notes §4

// filter notes §9: a 0..99 mixer level in quarters of full scale (1 at 99)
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

typedef struct {
    double offset, gain, feedback, cross, shape, thru, out;
    bool   reso;
} tShaperWords;

#define CLEAN_FACTOR    (4)        // notes §17

// notes §52: v comes zeroed, so that what no program has used is never touched
void proph_voices_init(tProphVoices * v) {
    v->limit    = 24;
    v->rate     = PROPH_ENGINE_HZ;
    v->lastNote = -1;
    edge_curve_build(v->edge);

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {   // notes §49
        tProphVoice * vc = &v->voice[i];

        for (int o = 0; o < PROPH_OSCS; o++) {
            synthlib_declick_init(&vc->declick[o], v->rate, SYNTHLIB_DECLICK_SECONDS);
            synthlib_declick_init(&vc->declickFast[o], v->rate * CLEAN_FACTOR, SYNTHLIB_DECLICK_SECONDS);
        }

        synthlib_declick_init(&vc->subDeclick, v->rate, SYNTHLIB_DECLICK_SECONDS);
    }
}

#define BYPASS_GAIN       (0.360)  // notes §20: 0.771 of the open filter's level
#define FREE_LFO_START    (0.5)    // notes §15: a free LFO restarts half a cycle in when a note finds no voice sounding
#define LFO_TO_LEVEL      (0.5)    // notes §19: an LFO moves a level half as far as the wheel
#define FM_DEPTH          (5.2e-3) // notes §18: the change in Osc 3's phase step, a fraction of it, per level squared per unit of modulator
#define FM_SAW            (0.82)   // a saw modulates 0.82 as hard, against the square the depth is measured with

static double gCleanFir[PROPH_CLEAN_TAPS];   // a windowed sinc, built once - the same for every instance

void proph_voices_set_fixed(tProphVoices * v, bool fixedPoint) {
    v->fixedPoint = fixedPoint;
}

void proph_voices_set_clean(tProphVoices * v, bool clean) {
    if (gCleanFir[PROPH_CLEAN_TAPS / 2] == 0.0) {
        double sum = 0.0;

        for (int n = 0; n < PROPH_CLEAN_TAPS; n++) {
            double x = n - ((PROPH_CLEAN_TAPS - 1) / 2.0);
            double c = 0.45 / CLEAN_FACTOR;     // cycles a sample at four times the rate: 0.45 of the engine's
            double w = 0.42 - (0.5 * cos(2.0 * M_PI * n / (PROPH_CLEAN_TAPS - 1))) + (0.08 * cos(4.0 * M_PI * n / (PROPH_CLEAN_TAPS - 1)));

            gCleanFir[n] = w * ((x == 0.0) ? (2.0 * c) : (sin(2.0 * M_PI * c * x) / (M_PI * x)));
            sum         += gCleanFir[n];
        }

        for (int n = 0; n < PROPH_CLEAN_TAPS; n++) {
            gCleanFir[n] /= sum;
        }
    }
    v->clean = clean;
}

void proph_voices_set_limit(tProphVoices * v, uint32_t limit) {
    limit    = (limit < 1u) ? 1u : ((limit > PROPH_MAX_VOICES) ? PROPH_MAX_VOICES : limit);
    v->limit = limit;

    // notes §2: voices above a lowered limit are released, not cut
    for (uint32_t i = limit; i < PROPH_MAX_VOICES; i++) {
        v->voice[i].gate = false;
        pz_eg_gate(&v->voice[i].amp, &v->ampShape, false);
    }
}

// notes §22: EG 1-4 and LFO 1-4 started with a note, and let go with it
static void modulators_gate(tProphVoice * vc, const tProphSound * sound, bool on) {
    for (int e = 0; e < PROPH_MOD_EGS; e++) {
        proph_mod_eg_gate(&vc->eg[e], &sound->eg[e], on, vc->velocity, (double)vc->note);
    }

    bool   sounding = (vc->ampEg.stage != eProphModEgIdle) && (vc->ampEg.stage != eProphModEgDone);
    double was      = vc->ampEg.value;

    proph_mod_eg_gate(&vc->ampEg, &sound->ampEg, on, vc->velocity, (double)vc->note);     // notes §24

    if (on && sound->ampFromCurrent && sounding) {   // notes §47
        proph_mod_eg_start_at(&vc->ampEg, &sound->ampEg, was);
    }
    proph_mod_eg_gate(&vc->pitchEg, &sound->pitchEg, on, vc->velocity, (double)vc->note); // notes §34

    if (on) {   // notes §34: KBD TRK Level, from the key
        vc->pitchEg.gain *= fmin(1.0, fmax(0.0, 1.0 + ((sound->pitchEgKeyLevel / 99.0) * ((double)vc->note - 60.0) / 12.0)));
    }

    for (int l = 0; on && (l < PROPH_MOD_LFOS); l++) {
        proph_mod_lfo_start(&vc->modLfo[l], &sound->modLfo[l], (vc->noiseSeed * 2654435761u) + (uint32_t)l + 1u);
    }
}

static int32_t mod_source(const tProphVoice * vc, const tProphSound * sound, int source);
static double level_fraction(double v);

// notes §26: an LFO's Amplitude Mod, in the instrument's 16-bit words
static double lfo_amplitude(const tProphVoice * vc, const tProphSound * sound, const tProphModLfoSound * l) {
    if (l->ampSource == 0) {
        return 1.0;
    }
    int32_t i = proph_mod_word(l->ampIntensity);
    int16_t a = (int16_t)(((mod_source(vc, sound, l->ampSource) * i * 2) >> 16) + 0x7FFF - ((i > 0) ? i : 0));

    return a / 32768.0;
}

// LFO 1-4 of a voice, sounding or not (notes §50)
static void lfos_advance(tProphVoice * vc, const tProphSound * sound, double ms) {
    for (int l = 0; l < PROPH_MOD_LFOS; l++) {
        const tProphModLfoSound * f = &sound->modLfo[l];   // modulators notes §3a: Frequency modulation
        int32_t                   m = proph_mod_lfo_key_track(f->keyTrack, (double)vc->note)
                                      + ((mod_source(vc, sound, 17) * proph_mod_word(f->freqCc1) * 2) >> 16)
                                      + ((f->freqSource ? mod_source(vc, sound, f->freqSource) : 0) * proph_mod_word(f->freqIntensity) * 2 >> 16);

        proph_mod_lfo_advance(&vc->modLfo[l], f, ms, (m > 0x7FFF) ? 0x7FFF : ((m < -0x7FFF) ? -0x7FFF : m));
        vc->modLfo[l].value *= lfo_amplitude(vc, sound, &sound->modLfo[l]);
    }
}

// notes §22
static void modulators_advance(tProphVoice * vc, const tProphSound * sound, double ms) {
    for (int e = 0; e < PROPH_MOD_EGS; e++) {
        proph_mod_eg_advance(&vc->eg[e], &sound->eg[e], ms);
    }

    if (!vc->gate && !sound->oneShot && (vc->ampEg.stage >= eProphModEgAttack) && (vc->ampEg.stage <= eProphModEgSustain)) {
        proph_mod_eg_gate(&vc->ampEg, &sound->ampEg, false, vc->velocity, (double)vc->note);   // a voice let go without a note-off (a lowered limit)
    }
    proph_mod_eg_advance(&vc->ampEg, &sound->ampEg, ms);
    proph_mod_eg_advance(&vc->pitchEg, &sound->pitchEg, ms);
    lfos_advance(vc, sound, ms);

    for (int o = 0; o < 2; o++) {
        const tProphPitchMod * m   = &sound->pitchMod[o];
        double                 lfo = vc->modLfo[(m->lfo > 3) ? 3 : m->lfo].value;
        double                 at  = fmin(99.0, fmax(-99.0, m->lfoIntensity + (m->lfoCc1 * sound->wheel) + (m->lfoAt * sound->aftertouch)));

        vc->pitchSemis[o] = (proph_pitch_intensity(at) * lfo) + (proph_pitch_intensity(m->intensity) * (mod_source(vc, sound, (int)m->source) / 32767.0));
    }

    const tProphPitchMod * f  = &sound->formMod;  // notes §25

    vc->formShift  = (f->lfoIntensity * vc->modLfo[(f->lfo > 3) ? 3 : f->lfo].value) + (f->intensity * (mod_source(vc, sound, (int)f->source) / 32767.0));

    const tProphPitchMod * f2 = &sound->formMod2;   // notes §33

    vc->formShift2 = (f2->lfoIntensity * vc->modLfo[(f2->lfo > 3) ? 3 : f2->lfo].value) + (f2->intensity * (mod_source(vc, sound, (int)f2->source) / 32767.0));
}

// notes §35: Resonance + fraction(Intensity) x 99 x the source, held to 0..99
static double resonance_moved(const tProphVoice * vc, const tProphSound * sound, const tProphFilterMod * m, double res) {
    if ((m->resSource == 0) || (m->resIntensity == 0.0)) {
        return fmin(99.0, fmax(0.0, res));
    }
    double i = copysign(level_fraction(fabs(m->resIntensity)), m->resIntensity);

    return fmin(99.0, fmax(0.0, res + (i * 99.0 * (mod_source(vc, sound, (int)m->resSource) / 32767.0))));
}

// notes §23: Cutoff steps of key tracking - i/50 a key up to 50, then on to 1.5 at 99
static double key_track(double intensity, double keys) {
    double a = fabs(intensity);
    double f = (a <= 50.0) ? (a / 50.0) : (1.0 + ((a - 50.0) / 98.0));

    return ((intensity < 0.0) ? -f : f) * keys;
}

static double glide_heard(const tProphVoice * vc, const tProphSound * sound);
static double bend_semitones(const tProphSound * sound);

// notes §23: what key tracking follows - the key, on its way from the last one while the portamento runs
static double tracked_key(const tProphVoice * vc, const tProphSound * sound) {
    return (double)vc->note + glide_heard(vc, sound);
}

// notes §23: a filter's cutoff modulation in Cutoff steps
static double filter_steps(const tProphVoice * vc, const tProphSound * sound, const tProphFilterMod * m) {
    double eg   = mod_source(vc, sound, (int)m->eg + 1) / 32767.0;
    double lfo  = mod_source(vc, sound, (int)m->lfo + 7) / 32767.0;
    double src  = mod_source(vc, sound, (int)m->source) / 32767.0;
    double semi = FILTER_MOD_STEP * ((m->egIntensity * eg) + (m->lfoIntensity * lfo) + (m->intensity * src));

    double key  = tracked_key(vc, sound) + bend_semitones(sound) + (sound->aftertouch * sound->atBend);

    if (key > m->highKey) {
        semi += key_track(m->higherIntensity, key - m->highKey);
    } else if (key < m->lowKey) {
        semi += key_track(m->lowerIntensity, (double)m->lowKey - key);
    }
    return semi;
}

// notes §24: a 0..99 setting as the instrument's fraction - a straight line, but 50 is exactly a half
static double level_fraction(double v) {
    double l = fmin(99.0, fmax(0.0, v));

    return (fabs(l - 50.0) < 1e-9) ? 0.5 : (l / 99.0);
}

// notes §29: a wave shaper's words, its two modulations included
static tShaperWords shaper_words(const tProphVoice * vc, const tProphSound * sound, const tProphShaperSound * s) {
    double floor = (s->table == 1) ? SHAPE_FLOOR_RESO : SHAPE_FLOOR_CLIP;
    double gain  = level_fraction(s->inputGain) + (copysign(level_fraction(fabs(s->gainIntensity)), s->gainIntensity) * (mod_source(vc, sound, s->gainSource) / 32767.0));
    double shape = level_fraction(s->shape) + (copysign(level_fraction(fabs(s->shapeIntensity)), s->shapeIntensity) * (mod_source(vc, sound, s->shapeSource) / 32767.0));

    return (tShaperWords){
        .offset   = copysign(level_fraction(fabs(s->offset)), s->offset) / 4.0,
        .gain     = fmin(1.0, fmax(0.0, gain)),
        .feedback = fraction_word(s->feedback),
        .cross    = fraction_word(s->crossLoop),
        .shape    = SHAPE_DRIVE * (floor + (fmin(1.0, fmax(0.0, shape)) * (32767.0 - floor))) / 32768.0,
        .thru     = fraction_word(s->thruGain) / 2.0,
        .out      = fraction_word(s->outputGain) / 4.0,
        .reso     = (s->table == 1),
    };
}

// notes §29: OSC 1 and OSC 2 through their shapers; `into` is what each sends the mixer
static void shaper_step(tProphVoice * vc, const tShaperWords w[2], const double wave[2], double into[2]) {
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

// notes §24: Amp 1 or Amp 2's gain, before its glide
static double amp_target(const tProphVoice * vc, const tProphSound * sound, const tProphAmp * a) {
    double eg  = (a->egIntensity > 0.0) ? ((mod_source(vc, sound, (int)a->eg + 1) / 32767.0) * level_fraction(a->egIntensity)) : 0.0;
    double src = mod_source(vc, sound, (int)a->source) / 32767.0;
    double c   = level_fraction(fabs(a->intensity));
    double g   = level_fraction(a->amplitude) * eg * ((a->intensity >= 0.0) ? (1.0 - (c * (1.0 - src))) : (1.0 - (c * src)));

    double key = tracked_key(vc, sound);

    if (key > a->highKey) {
        g *= 1.0 + (copysign(level_fraction(fabs(a->higherIntensity)), a->higherIntensity) * (key - a->highKey) / AMP_KEYS);
    } else if (key < a->lowKey) {
        g *= 1.0 + (copysign(level_fraction(fabs(a->lowerIntensity)), a->lowerIntensity) * ((double)a->lowKey - key) / AMP_KEYS);
    }
    g = fmin(1.0, fmax(0.0, g));
    return g * g;
}

static double osc_increment(const tProphOscSound * o, double note, double bend, double wheel, double moved, double rate) {
    double semitones = note - 60.0 + (12.0 * o->octaves) + o->semitones + (o->cents / 100.0) + (bend * o->bendRange) + (wheel * o->wheelPitch) + moved;

    // phase runs -1..1: half the rate at most, or one step passes a whole cycle and the wave is read outside its table
    return fmin(2.0 * MIDDLE_C_HZ * pow(2.0, semitones / 12.0) / rate, 1.0);
}

#define USER_SCALE_1    (9)

static const double kScale[9][12] = {   // notes §39: semitones from equal temperament, Scale Key C
    {0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000},
    {0.156, -0.137,  0.199,  0.308,  0.019,  0.136, -0.157,  0.179, -0.117,  0.000,  0.339,  0.039},
    {0.156,  0.488,  0.199,  0.308,  0.019,  0.136,  0.468,  0.179,  0.297,  0.000,  0.339,  0.039},
    {0.000,  0.000,  0.000,  0.000, -0.520,  0.000,  0.000,  0.000,  0.000,  0.000,  0.000, -0.520},
    {0.000,  0.137,  0.039, -0.058,  0.078, -0.020,  0.117,  0.019,  0.156,  0.059, -0.039,  0.097},
    {0.000, -0.098, -0.078, -0.058, -0.098, -0.020, -0.117, -0.039, -0.078, -0.117, -0.039, -0.078},
    {0.000, -0.090, -0.067, -0.058, -0.130, -0.020, -0.090, -0.028, -0.078, -0.098, -0.039, -0.118},
    {0.000,  0.000,  0.629,  0.000,  0.000, -0.137,  0.000,  0.387,  0.000,  0.750,  0.000,  0.000},
    {0.000,  0.000, -0.328,  0.000,  0.000,  0.367,  0.000, -0.168,  0.000,  0.348,  0.000,  0.000},
};

// notes §39: the Scale Type's offset for a key, its table turned to the Scale Key
static double scale_offset(const tProphSound * sound, double key) {
    uint32_t type = sound->scaleType;
    int      k    = (int)lround(key) - (int)sound->scaleKey;

    k = ((k % 12) + 12) % 12;

    if (type == USER_SCALE_1) {
        return (double)sound->userScale[k];
    }
    return (type < COUNT(kScale)) ? kScale[type][k] : 0.0;
}

// notes §36: the bender held to its Step
static double bend_step(double semitones, uint32_t step) {
    static const double kStep[16] = {0.0, 0.125, 0.25, 0.5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    double              q         = kStep[step & 15];

    return (q > 0.0) ? (copysign(floor((fabs(semitones) / q) + 0.5), semitones) * q) : semitones;
}

// notes §36: the bender in semitones, +X above the centre and -X below, in its Step
static double bend_semitones(const tProphSound * sound) {
    double b = sound->bend;
    double s = (b >= 0.0) ? (b * sound->bendUp) : (-b * sound->bendDown);

    return bend_step(s, (b >= 0.0) ? sound->bendStepUp : sound->bendStepDown);
}

// notes §38: the key as OSC o's Pitch Slope plays it
static double sloped_key(const tProphSound * sound, int o, double key) {
    double lo = sound->slopeLowKey[o], hi = sound->slopeHighKey[o];

    if (key < lo) {
        return lo + ((key - lo) * sound->slopeLower[o] / 50.0);
    }
    return (key > hi) ? (hi + ((key - hi) * sound->slopeHigher[o] / 50.0)) : key;
}

// notes §36-§39: OSC 1's or OSC 2's step a sample, the phase running -1..1
static double prophecy_increment(const tProphSound * sound, int o, double key, double glide, double moved, double rate) {
    const tProphOscSound * os        = &sound->osc[o];
    double                 semitones = sloped_key(sound, o, key + scale_offset(sound, key)) + glide - 60.0 + (12.0 * os->octaves) + os->semitones + (os->cents / 100.0)
                                       + bend_semitones(sound) + (sound->aftertouch * sound->atBend) + (sound->wheel * os->wheelPitch) + moved + sound->masterTune;
    double                 hz        = (MIDDLE_C_HZ * pow(2.0, semitones / 12.0)) + sound->freqOffset[o];

    return 2.0 * fmin(PITCH_TOP_HZ, fmax(PITCH_BOTTOM_HZ, hz)) / rate;
}

// reedOsc notes §3b: the whole key OSC 1 is set to sound, without a glide or any modulation
static double transposed_key(const tProphSound * sound, double key) {
    const tProphOscSound * os = &sound->osc[0];

    return floor(sloped_key(sound, 0, key) + (12.0 * os->octaves) + os->semitones + (os->cents / 100.0) + 0.5);
}

// voices notes §12: seconds from one pitch to the next, whatever the interval
static double glide_seconds(double time) {
    return GLIDE_AT_64 * pow(2.0, (time - 64.0) / GLIDE_DOUBLING);
}

// notes §40: the portamento's Time, moved by velocity, in seconds whatever the interval
static double porta_seconds(const tProphSound * sound, double velocity) {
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

static double glide_heard(const tProphVoice * vc, const tProphSound * sound) {
    return ((sound->glideStyle == 1) && !sound->portaOn) ? round(vc->glide) : vc->glide;
}

// reedOsc notes §5, brassOsc notes §7: the note's step without the bender, the LFO, the Pitch EG or any modulation
static double unmodulated_increment(const tProphVoice * vc, const tProphSound * sound, double rate) {
    return prophecy_increment(sound, 0, (double)vc->note, glide_heard(vc, sound), vc->randomSemis - bend_semitones(sound), rate);
}

static void set_pitch(tProphVoice * vc, const tProphSound * sound, double rate) {
    double note = (double)vc->note + glide_heard(vc, sound) + vc->randomSemis;

    for (int o = 0; o < PROPH_OSCS; o++) {
        vc->increment[o] = (o < 2) ? prophecy_increment(sound, o, (double)vc->note, glide_heard(vc, sound), vc->lfoSemis[o] + vc->pitchSemis[o] + vc->randomSemis, rate)
                                   : osc_increment(&sound->osc[o], note, sound->bend, sound->wheel, vc->lfoSemis[o] + sound->masterTune, rate);
    }
}

static void lfo_restart(tProphVoice * vc, const tProphSound * sound) {
    vc->lfoAge = 0.0;

    for (int l = 0; l < PROPH_LFOS; l++) {
        vc->lfoHeld[l] = synthlib_next_random(&vc->noiseSeed);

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

static double lfo_fade(const tProphLfoSound * lfo, double age) {
    if (lfo->fadeOut) {
        return (lfo->delay > 0.0) ? exp(-fmax(age - LFO_FADE_HOLD, 0.0) * LFO_FADE_FALL / lfo->delay) : 0.0;
    }
    return (lfo->delay > 0.0) ? fmin(1.0, age / lfo->delay) : 1.0;
}

// voices notes §15: every LFO moved on by one sub-block, and what it does to this voice
static void lfo_advance(tProphVoices * v, tProphVoice * vc, const tProphSound * sound, double seconds, double * cutoff, double width[PROPH_OSCS]) {
    *cutoff = 0.0;

    for (int o = 0; o < PROPH_OSCS; o++) {
        vc->lfoSemis[o] = 0.0;
        width[o]        = sound->osc[o].width;
    }

    for (int l = 0; l < PROPH_LFOS; l++) {
        const tProphLfoSound * lfo   = &sound->lfo[l];
        double                 phase = lfo->keyed ? vc->lfoPhase[l] : v->lfoFree[l];
        double                 next  = phase + (lfo->hz * seconds);
        double                 fade  = lfo_fade(lfo, vc->lfoAge);

        if (next >= 1.0) {
            next          -= floor(next);
            vc->lfoHeld[l] = synthlib_next_random(&vc->noiseSeed);
        }
        vc->lfoPhase[l] = next;
        double                 value = (lfo_wave(lfo->shape, next, vc->lfoHeld[l]) + lfo->offset) * fade; // notes §15: the offset fades in too

        vc->lfoValue[l] = value;

        *cutoff        += value * sound->lfoCutoff[l];

        for (int o = 0; o < PROPH_OSCS; o++) {
            vc->lfoSemis[o] += value * sound->osc[o].lfoPitch[l];
            width[o]        += value * sound->osc[o].lfoWidth[l];
        }
    }

    vc->lfoAge += seconds;
}

// voices notes §12
static void start_glide(tProphVoices * v, const tProphSound * sound, tProphVoice * pick, uint8_t note, bool over, double velocity) {
    static const double kFixed[8] = {-2.0, 2.0, -5.0, 5.0, -7.0, 7.0, -12.0, 12.0};
    bool                held      = over;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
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

static void advance_glide(tProphVoice * vc, const tProphSound * sound, double seconds) {
    double size = fabs(vc->glide);
    double move = vc->glideRate * seconds;

    if ((sound->glideCurve == 1) && !sound->portaOn) {
        move = (size + GLIDE_LANDING) * seconds / (GLIDE_CURVE * glide_seconds(sound->glideTime));
    }
    vc->glide = (move >= size) ? 0.0 : ((vc->glide > 0.0) ? (vc->glide - move) : (vc->glide + move));
}

static void held_remove(tProphVoices * v, uint8_t note) {
    for (uint32_t i = 0; i < v->heldCount; i++) {
        if (v->heldNote[i] == note) {
            memmove(&v->heldNote[i], &v->heldNote[i + 1], (v->heldCount - i - 1) * sizeof(v->heldNote[0]));
            v->heldCount--;
            return;
        }
    }
}

// notes §41: each change of note steps the register; Random Pitch scales its top byte to 1/256 semitone
static void random_pitch(tProphVoices * v, const tProphSound * sound, tProphVoice * vc) {
    v->pitchRandom  = proph_mod_random(v->pitchRandom ? v->pitchRandom : 0xACE1u);
    vc->randomSemis = (double)((int16_t)(((int32_t)(int16_t)v->pitchRandom * proph_mod_word(sound->randomPitch) * 2) >> 16) >> 8) / 256.0;
}

// notes §42: whether a note played over a held one restarts the envelopes
static bool retriggers(const tProphSound * sound, float velocity) {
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
static uint8_t mono_target(const tProphVoices * v, const tProphSound * sound) {
    uint8_t pick = v->heldNote[v->heldCount - 1];

    for (uint32_t i = 0; (i < v->heldCount) && (sound->keyPriority != 0); i++) {
        if ((sound->keyPriority == 1) ? (v->heldNote[i] > pick) : (v->heldNote[i] < pick)) {
            pick = v->heldNote[i];
        }
    }

    return pick;
}

// notes §45: silent by the program's own amp, the test that ends a voice; the old amp EG says nothing about it
static bool voice_silent(const tProphVoice * vc) {
    return !vc->active || (((vc->ampEg.stage == eProphModEgDone) || (vc->ampEg.stage == eProphModEgIdle)) && (vc->ampGain[0] <= 0.0) && (vc->ampGain[1] <= 0.0));
}

// notes §11: the noise generator as it stands after `steps` samples
static uint32_t noise_at(uint32_t steps) {
    uint32_t x = 1u, mul = 5u, add = 1u;

    for ( ; steps != 0u; steps >>= 1) {
        if (steps & 1u) {
            x = (x * mul) + add;
        }
        add *= mul + 1u;
        mul *= mul;
    }

    return x;
}

// notes §52
enum {
    MODEL_COMB  = 1 << 0,  // and 1 << 1, one to an oscillator
    MODEL_PLUCK = 1 << 2
};

static uint8_t models_of(const tProphSound * sound) {
    return (uint8_t)((sound->combOn[0] ? MODEL_COMB : 0) | (sound->combOn[1] ? (MODEL_COMB << 1) : 0) | (sound->pluckOn ? MODEL_PLUCK : 0));
}

// notes §8, §48: what a voice starting from silence starts afresh; a sounding voice's run on
static void models_from_silence(const tProphVoices * v, const tProphSound * sound, tProphVoice * vc) {
    uint32_t at = v->noiseRun + ((uint32_t)(vc - v->voice) * 0x9E3779B1u);   // notes §11: unison voices apart

    vc->lcg                   = noise_at(at);

    if (!sound->oscsFree || sound->oscReset) {   // notes §49: Osc Reset whatever Osc Trigger says
        memset(vc->phase, 0, sizeof(vc->phase));
        proph_std_osc_reset(&vc->std);
        proph_std_osc_reset(&vc->std2);
        memset(vc->cleanHist, 0, sizeof(vc->cleanHist)); // notes §17: a restarted wave starts its filter clean
        pz_sub_osc_reset(&vc->sub);                      // notes §8: the Sub, MOD and VPM run free with the Standard oscillators
        proph_mod_osc_reset(&vc->mod);
        proph_vpm_osc_reset(&vc->vpm[0]);
        proph_vpm_osc_reset(&vc->vpm[1]);
        vc->vpmOther = 0.0;
    }
    vc->lastFiltered          = 0.0;
    vc->mixReached            = false;   // notes §53

    if (vc->modelsRan & MODEL_PLUCK) {   // pluckOsc notes §3: a sounding string is struck again, not cleared
        proph_pluck_osc_reset(&vc->pluck);
        vc->modelsRan &= (uint8_t) ~MODEL_PLUCK;
    }
    vc->reed.model.noise.seed = vc->lcg;
    vc->pluck.noise.seed      = vc->lcg;
}

// notes §49: Osc Reset - a sounding voice's oscillator phases back to where a voice from silence starts them; levels,
// glides and the low-pass's history run on, and the declicks take out the jump
static void oscs_restart(tProphVoice * vc) {
    memset(vc->phase, 0, sizeof(vc->phase));
    proph_std_osc_restart(&vc->std);
    proph_std_osc_restart(&vc->std2);
    proph_mod_osc_restart(&vc->mod);
    pz_sub_osc_reset(&vc->sub);
    proph_vpm_osc_restart(&vc->vpm[0]);
    proph_vpm_osc_restart(&vc->vpm[1]);
    vc->vpmOther   = 0.0;
    vc->oscRestart = true;
}

// notes §48: the physical models' strike, once the note's pitch is set
#define BRASS_REST_KEY    (69)
#define PRIME_BUDGET      (9600u)   // combOsc notes §7: two whole primes at once
#define PRIME_SHARE       (4u)      // and what each sample played gives back

// brassOsc notes §6: the Pressure EG as a program load leaves it, under no velocity
static double brass_rest_eg(const tProphSound * sound) {
    int                      n  = sound->brass.pressureEg;
    const tProphModEgSound * eg = ((n >= 1) && (n <= PROPH_MOD_EGS)) ? &sound->eg[n - 1] : ((n == 5) ? &sound->pitchEg : NULL);

    if (eg == NULL) {
        return 0.0;
    }
    double                   at = ((eg->start == 0.0) && (eg->attack == 0)) ? eg->attackLevel : eg->start;

    return at * ((eg->velocityLevel > 0.0) ? (1.0 - fmin(1.0, eg->velocityLevel / 99.0)) : 1.0);
}

// brassOsc notes §6: the shared rest, kept up to date with the program until its first note
static void brass_rest_advance(tProphVoices * v, const tProphSound * sound, uint32_t frames) {
    if (!sound->brassOn) {
        return;
    }

    if (v->freshProgram || !v->brassRest.ready) {
        proph_brass_rest_set(&v->brassRest, &sound->brass, prophecy_increment(sound, 0, (double)BRASS_REST_KEY, 0.0, -bend_semitones(sound), v->rate), brass_rest_eg(sound));
    }
    proph_brass_rest_run(&v->brassRest, frames);
}

// reedOsc notes §11: the same for the Reed
static void reed_rest_advance(tProphVoices * v, const tProphSound * sound, uint32_t frames) {
    if (!sound->reedOn) {
        return;
    }

    if (v->freshProgram || !v->reedRest.ready || (v->reedRest.fixedPoint != v->fixedPoint)) {
        proph_reed_rest_set(&v->reedRest, &sound->reed, prophecy_increment(sound, 0, (double)BRASS_REST_KEY, 0.0, -bend_semitones(sound), v->rate), v->fixedPoint);
    }
    proph_reed_rest_run(&v->reedRest, frames);
}

static void models_strike(tProphVoices * v, const tProphSound * sound, tProphVoice * vc, bool fromSilence) {
    vc->reedTicks  = 0.0;   // reedOsc notes §9: the first words land as the note starts
    vc->pluckTicks = 0.0;   // pluckOsc notes §11
    proph_pluck_osc_strike(&vc->pluck);

    for (int c = 0; c < 2; c++) {
        if (fromSilence) {   // combOsc notes §7: a voice from silence, a comb that has run since the last note
            if (vc->modelsRan & (MODEL_COMB << c)) {   // notes §52
                proph_comb_osc_reset(&vc->comb[c]);
                vc->modelsRan &= (uint8_t) ~(MODEL_COMB << c);
            }
            vc->comb[c].lcg = 1;   // as a clear leaves it, for the prime

            if (sound->combOn[c]) {
                proph_comb_osc_prime(&vc->comb[c], &sound->comb[c], vc->increment[c], v->fixedPoint, &v->primeLeft);
                vc->modelsRan |= (uint8_t)(MODEL_COMB << c);
            }
            vc->comb[c].lcg = (int32_t)vc->lcg;
        } else if (sound->oscReset && sound->combOn[c]) {   // notes §49
            proph_comb_osc_restart(&vc->comb[c], &sound->comb[c], vc->increment[c]);
        }
    }

    if (sound->reedOn && !vc->reed.primed) {   // reedOsc notes §11: the bore keeps what the last note left
        uint32_t seed = vc->reed.model.noise.seed;

        reed_rest_advance(v, sound, UINT32_MAX);
        proph_reed_osc_prime(&vc->reed, &v->reedRest);
        vc->reed.model.noise.seed = seed;
    }

    if (sound->brassOn) {   // brassOsc notes §6: the bore keeps what the last note left
        if (!vc->brass.primed) {
            brass_rest_advance(v, sound, UINT32_MAX);   // what the time since the load has not covered
            proph_brass_osc_prime(&vc->brass, &v->brassRest);
        }
        proph_brass_osc_start(&vc->brass, &sound->brass, unmodulated_increment(vc, sound, v->rate));
    }
}

// notes §50: the first note since a program arrived
static void free_lfos_restart(tProphVoices * v, const tProphSound * sound) {
    if (!v->freshProgram) {
        return;
    }
    v->freshProgram = false;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        for (int l = 0; l < PROPH_MOD_LFOS; l++) {
            if (!sound->modLfo[l].keySync) {
                v->voice[i].modLfo[l].phase    = 0;
                v->voice[i].modLfo[l].previous = 0x8000u;
                v->voice[i].modLfo[l].ticks    = 0.0;
            }
        }
    }
}

// notes §48: the envelopes and LFOs of a note that (re)starts
static void voice_gate_on(tProphVoices * v, const tProphSound * sound, tProphVoice * vc, bool fromSilence) {
    free_lfos_restart(v, sound);
    vc->started    = ++v->clock;
    vc->struckNote = vc->note;
    vc->noiseSeed  = vc->noiseSeed ? vc->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
    lfo_restart(vc, sound);
    modulators_gate(vc, sound, true);
    modulators_advance(vc, sound, 0.0);
    pz_eg_gate(&vc->amp, &v->ampShape, true);

    for (int e = 0; e < PROPH_MOD_ENVS; e++) {
        pz_env_gate(&vc->env[e], true);
    }

    if (fromSilence) {
        proph_filter_reset(&vc->filter);    // a voice starting from silence starts with a quiet filter
        proph_filter_reset(&vc->filter2);
        memset(vc->ampGain, 0, sizeof(vc->ampGain));
    }
}

// voices notes §13: the one voice moves to a note; the envelopes restart when it was silent or `retrigger` says
static void mono_play(tProphVoices * v, const tProphSound * sound, uint8_t note, float velocity, bool retrigger) {
    tProphVoice * vc      = &v->voice[0];
    bool          over    = vc->active && vc->gate;
    bool          restart = !over || retrigger;
    bool          silent  = voice_silent(vc);   // notes §45

    v->monoVelocity = velocity;
    random_pitch(v, sound, vc);

    vc->active      = true;
    vc->gate        = true;
    start_glide(v, sound, vc, note, over, velocity);   // notes §12a: from the note it was on, so before taking the new one
    vc->note        = note;

    if (restart) {
        vc->velocity = velocity;

        if (silent) {
            models_from_silence(v, sound, vc);
        } else if (sound->oscReset) {   // notes §49
            oscs_restart(vc);
        }
    }
    set_pitch(vc, sound, v->rate);

    if (restart) {   // notes §48: struck and gated as a poly note is
        models_strike(v, sound, vc, silent);
        voice_gate_on(v, sound, vc, silent);
    }
}

// A key let go: the envelopes release, except a one-shot's (pzEnvelope notes §9)
static void let_go(const tProphSound * sound, tProphVoice * voice) {
    voice->gate = false;

    if (!sound->oneShot) {
        pz_eg_gate(&voice->amp, NULL, false);
        modulators_gate(voice, sound, false);

        for (int e = 0; e < PROPH_MOD_ENVS; e++) {
            pz_env_gate(&voice->env[e], false);
        }
    }
}

void proph_voices_note_on(tProphVoices * v, const tProphSound * sound, uint8_t note, float velocity) {
    tProphVoice * pick   = NULL;
    bool          silent = true;

    v->pedalled[note & 0x7F] = false;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        silent = silent && !v->voice[i].active;
    }

    for (int l = 0; (l < PROPH_LFOS) && silent; l++) {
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
    bool fromSilence = voice_silent(pick);   // notes §45: before this note wakes it

    pick->active   = true;
    pick->gate     = true;
    start_glide(v, sound, pick, note, false, velocity);
    pick->note     = note;       // notes §12a: after the glide has read the note it was on
    pick->velocity = velocity;

    if (fromSilence) {
        models_from_silence(v, sound, pick);
    } else if (sound->oscReset) {   // notes §49
        oscs_restart(pick);
    }
    random_pitch(v, sound, pick);
    set_pitch(pick, sound, v->rate);
    models_strike(v, sound, pick, fromSilence);
    voice_gate_on(v, sound, pick, fromSilence);
}

static void release_note(tProphVoices * v, const tProphSound * sound, uint8_t note);

// A key let go with the pedal down waits for the pedal
void proph_voices_note_off(tProphVoices * v, const tProphSound * sound, uint8_t note) {
    if (sound->pedal) {
        v->pedalled[note & 0x7F] = true;
        return;
    }
    release_note(v, sound, note);
}

static void release_note(tProphVoices * v, const tProphSound * sound, uint8_t note) {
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

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (v->voice[i].active && (v->voice[i].note == note)) {
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §22: every sounding note into its release, whatever holds it
void proph_voices_release_all(tProphVoices * v, const tProphSound * sound) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (v->voice[i].active && v->voice[i].gate) {   // one already let go keeps the release it is in
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §46: what a set holds besides its voices - held keys, smoothing, the DC blocker - carried to another set
void proph_voices_carry(tProphVoices * to, const tProphVoices * from) {
    const size_t at = offsetof(tProphVoices, cutoff);

    memcpy((char *)to + at, (const char *)from + at, sizeof(*to) - at);
    to->dcIn  = 0.0;      // its voices are silent: the old ones' offset stays with them
    to->dcOut = 0.0;
}

// notes §50: a program arriving restarts every LFO that Key Sync does not, at its first note; brassOsc notes §6
void proph_voices_program_arrived(tProphVoices * v) {
    v->freshProgram    = true;
    v->brassRest.ready = false;
    v->reedRest.ready  = false;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        v->voice[i].brass.primed = false;
        v->voice[i].reed.primed  = false;
    }
}

// combOsc notes §7, brassOsc notes §6: a little priming a block, so that a chord does not have to do it all at once
static void prime_ahead(tProphVoices * v, const tProphSound * sound, uint32_t frames) {
    uint32_t left = v->primeLeft + (PRIME_SHARE * frames);

    v->primeLeft = (left < PRIME_BUDGET) ? left : PRIME_BUDGET;
    brass_rest_advance(v, sound, PRIME_SHARE * frames);
    reed_rest_advance(v, sound, PRIME_SHARE * frames);
}

// notes §50: nothing sounding, but the LFOs run on
void proph_voices_idle(tProphVoices * v, const tProphSound * sound, double ms) {
    uint32_t frames = (uint32_t)(ms * v->rate / 1000.0);

    v->noiseRun += frames;   // notes §11
    prime_ahead(v, sound, frames);

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (!v->voice[i].active) {
            lfos_advance(&v->voice[i], sound, ms);
        }
    }
}

void proph_voices_all_off(tProphVoices * v) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        v->voice[i].active = false;
        v->voice[i].gate   = false;
        v->voice[i].amp    = (tPzEg){
            0
        };
        proph_filter_reset(&v->voice[i].filter);
        proph_filter_reset(&v->voice[i].filter2);
        memset(&v->voice[i].ampEg, 0, sizeof(v->voice[i].ampEg));
        memset(v->voice[i].ampGain, 0, sizeof(v->voice[i].ampGain));
        memset(v->voice[i].env, 0, sizeof(v->voice[i].env));
    }
}

// notes §11: the instrument's noise, -1..1
static double next_white(tProphVoice * vc) {
    vc->lcg = (vc->lcg * 5u) + 1u;
    return (double)(int32_t)vc->lcg / 2147483648.0;
}

// notes §32: the noise filter's one-pole coefficient, the note moving it about key 63
static double noise_corner(const tProphSound * sound, int note) {
    double track = (sound->noiseLpfTrack == 0.0) ? 1.0 : sound->noiseLpfTrack;
    double c     = level_fraction(sound->noiseLpf) + (copysign(level_fraction(fabs(track)), track) * (note - NOISE_TRACK_KEY) * NOISE_TRACK_STEP);

    return fmin(1.0, fmax(0.0, c));
}

// notes §32: the noise filter's coefficient, for the oscillators that take the noise in
static int32_t noise_word(const tProphSound * sound, int note) {
    return (int32_t)fmin(2147483647.0, noise_corner(sound, note) * 2147483648.0);
}

static double next_noise(tProphVoice * vc, double corner) {
    vc->noiseLow += corner * (next_white(vc) - vc->noiseLow);
    return vc->noiseLow;
}

// notes §31: a mixer level with its modulation, 0..99
static double mix_value(const tProphVoice * vc, const tProphSound * sound, const tProphMixLevel * m) {
    double f = level_fraction(m->level) + (copysign(level_fraction(fabs(m->intensity)), m->intensity) * (mod_source(vc, sound, m->source) / 32767.0));

    return 99.0 * fmin(1.0, fmax(0.0, f));
}

// combOsc notes §9: one of the Prophecy's mod sources as a 15-bit signed value, from what the voices have
static int32_t mod_source(const tProphVoice * vc, const tProphSound * sound, int source) {
    double x = 0.0;

    if ((source >= 1) && (source <= PROPH_MOD_EGS)) {
        x = vc->eg[source - 1].value;                                         // EG1-4
    } else if (source == 6) {
        x = vc->ampEg.value;                                                  // A.EG
    } else if (source == 5) {
        x = vc->pitchEg.value;                                                // notes §34: P.EG
    } else if ((source >= 7) && (source < 7 + PROPH_MOD_LFOS)) {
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
    } else if ((source >= 16) && (source < 16 + PROPH_SOURCE_CCS)) {
        return (int32_t)lround(sound->cc[source - 16] * 127.0) * 258; // notes §28: CC#0-95, 0 at rest
    }
    return (int32_t)lround(fmin(1.0, fmax(-1.0, x)) * 32767.0);
}

// pluckOsc notes §11: a source as the instrument's EGs will stand at the end of the next ms; the others as they are
static int32_t source_ahead(const tProphVoice * vc, const tProphSound * sound, int source, double ms) {
    tProphModEg eg;

    if ((source >= 1) && (source <= PROPH_MOD_EGS)) {
        eg = vc->eg[source - 1];
        proph_mod_eg_advance(&eg, &sound->eg[source - 1], ms);
    } else if (source == 5) {
        eg = vc->pitchEg;
        proph_mod_eg_advance(&eg, &sound->pitchEg, ms);
    } else if (source == 6) {
        eg = vc->ampEg;
        proph_mod_eg_advance(&eg, &sound->ampEg, ms);
    } else {
        return mod_source(vc, sound, source);
    }
    return (int32_t)lround(fmin(1.0, fmax(-1.0, eg.value)) * 32767.0);
}

// notes §43: Smooth Bending, semitones - Up adds the source, Down takes it away, Both makes a one-sided source two-sided
static double smooth_bend(const tProphVoice * vc, const tProphSound * sound) {
    int    s = (int)sound->smoothSource;
    double x = (s > 0) ? (mod_source(vc, sound, s) / 32767.0) : 0.0;

    if (sound->smoothDirection == 1) {
        x = -x;
    } else if ((sound->smoothDirection == 2) && ((s == 13) || (s == 15) || (s >= 16))) {
        x = (2.0 * x) - 1.0;
    }
    return sound->smoothIntensity * x;
}

// modOsc notes §4: what OSC 2's sync follows, -1..1: a Standard's phase, any other model's sample
static double sync_master(const tProphVoice * vc, const tProphSound * sound, double sample, bool fixed) {
    if (sound->vpmOn[0] || sound->combOn[0]) {
        return sample;
    }
    return fixed ? (vc->std.phase / 2147483648.0) : vc->std.fphase;
}

// notes §53: true while a level has somewhere to go; one that is nearly there arrives, and all do at once from silence
static bool mix_levels_glide(tProphVoice * vc, const double to[2][kProphMixInputs]) {
    bool glides = false;

    for (int o = 0; o < 2; o++) {
        for (int k = 0; k < kProphMixInputs; k++) {
            if (!vc->mixReached || (fabs(to[o][k] - vc->mixLevel[o][k]) < MIX_ARRIVED)) {
                vc->mixLevel[o][k] = to[o][k];
            } else {
                glides = true;
            }
        }
    }

    vc->mixReached = true;
    return glides;
}

static void render_sub_block(tProphVoices * v, const tProphSound * sound, double cutoff, double res, const tPzEgShape * amp, const tPzEnvShape * mods,
                             float * out, uint32_t frames, double gain) {
    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        tProphVoice * vc = &v->voice[i];

        if (!vc->active) {
            lfos_advance(vc, sound, 1000.0 * frames / v->rate);   // notes §50: a silent voice's LFOs run on
            continue;
        }
        vc->modelsRan |= models_of(sound);   // notes §52

        double        lfoCut;
        double        width[PROPH_OSCS];

        lfo_advance(v, vc, sound, (double)frames / v->rate, &lfoCut, width);
        modulators_advance(vc, sound, 1000.0 * frames / v->rate);

        if (vc->glide != 0.0) {
            advance_glide(vc, sound, (double)frames / v->rate);
        }
        set_pitch(vc, sound, v->rate);
        double        stretch[PROPH_OSCS];

        // voices notes §9
        double        moved = (sound->wheel * sound->wheelCutoff * ENV_TO_CUTOFF) + lfoCut;

        for (int e = 0; e < PROPH_MOD_ENVS; e++) {
            moved += vc->env[e].level * sound->env[e].amount * ENV_TO_CUTOFF * synthlib_velocity_level(vc->velocity, sound->env[e].velocity);
        }

        vc->filterTicks -= frames * 48000.0 / v->rate;

        if ((vc->filterTicks <= 0.0) || !vc->filter.primed || !vc->filter2.primed) {                                                                                                                                               // notes §23
            vc->filterTicks += FILTER_TICK;
            proph_filter_set(&vc->filter, &vc->filterSet, sound->filterType, cutoff + moved, filter_steps(vc, sound, &sound->filter1Mod),
                             resonance_moved(vc, sound, &sound->filter1Mod, res + (sound->wheel * sound->wheelResonance)), sound->filterTrim); // filter notes §2
            proph_filter_set(&vc->filter2, &vc->filter2Set, sound->filter2Type, sound->filter2Cutoff, filter_steps(vc, sound, &sound->filter2Mod),
                             resonance_moved(vc, sound, &sound->filter2Mod, sound->filter2Resonance), sound->filter2Trim);

            for (int k = 0; k < 2; k++) {   // notes §24
                vc->ampTarget[k] = amp_target(vc, sound, &sound->amp[k]);
                vc->ampStep[k]   = (vc->ampTarget[k] - vc->ampGain[k]) / AMP_GLIDE;
            }
        }
        // notes §19: each mixer level moved by the wheel, Env 2, Env 3 and the LFOs
        const double       source[PROPH_LEVEL_ROUTES] = {sound->wheel, vc->env[0].level * synthlib_velocity_level(vc->velocity, sound->env[0].velocity), vc->env[1].level * synthlib_velocity_level(vc->velocity, sound->env[1].velocity), LFO_TO_LEVEL * vc->lfoValue[0], LFO_TO_LEVEL * vc->lfoValue[1]};
        const double       base[PROPH_LEVEL_SLOTS]    = {sound->osc1Mix / 99.0, sound->osc[1].level, sound->osc[2].level, sound->ring13, sound->ring23, sound->noiseLevel};
        double             slot[PROPH_LEVEL_SLOTS];

        for (int s = 0; s < PROPH_LEVEL_SLOTS; s++) {
            slot[s] = base[s];

            for (int r = 0; r < PROPH_LEVEL_ROUTES; r++) {
                slot[s] += source[r] * sound->levelRoute[s][r];
            }

            slot[s] = fmin(1.0, fmax(0.0, slot[s]));
        }

        double             oscLevel[PROPH_OSCS];

        for (int o = 0; o < PROPH_OSCS; o++) {
            stretch[o]  = pz_osc_stretch(vc->increment[o], sound->osc[o].soften);
            oscLevel[o] = slot[o];
        }

        const tProphMixLevel(*mx)[2] = sound->mix;    // notes §31

        double             mixTo[2][kProphMixInputs]; // notes §53; [0] Output1, [1] Output2 (notes §24, Filter 2's input)

        for (int out2 = 0; out2 < 2; out2++) {
            mixTo[out2][eProphMixOsc1]     = mixer_level(mix_value(vc, sound, &mx[eProphMixOsc1][out2]));
            mixTo[out2][eProphMixOsc2]     = mixer_level(mix_value(vc, sound, &mx[eProphMixOsc2][out2]));
            mixTo[out2][eProphMixSub]      = sub_level(mix_value(vc, sound, &mx[eProphMixSub][out2]));
            mixTo[out2][eProphMixNoise]    = mixer_level(mix_value(vc, sound, &mx[eProphMixNoise][out2]));
            mixTo[out2][eProphMixFeedback] = feedback_level(mix_value(vc, sound, &mx[eProphMixFeedback][out2]));
        }

        const bool         mixGlides   = mix_levels_glide(vc, mixTo);
        const double *     level       = vc->mixLevel[0];
        const double *     level2      = vc->mixLevel[1];
        const bool         subRuns     = (mixTo[0][eProphMixSub] > 0.0) || (mixTo[1][eProphMixSub] > 0.0) || (level[eProphMixSub] > 0.0) || (level2[eProphMixSub] > 0.0);    // notes §21

        tShaperWords       shapers[2]  = {shaper_words(vc, sound, &sound->shaper[0]), shaper_words(vc, sound, &sound->shaper[1])};
        double             corner      = noise_corner(sound, vc->note);

        tPzSubOscWords     subWords    = pz_sub_osc_words(&sound->sub, vc->increment[(sound->sub.source == 1) ? 1 : 0]);

        tProphStdOscSound  std         = sound->std;

        std.waveForm     = round(std.waveForm + vc->formShift);                         // notes §25
        tProphStdOscWords  stdWords    = proph_std_osc_words(&std, vc->increment[0]);   // stdOsc notes §2
        tProphStdOscWords  stdQuarter  = stdWords;                                      // stdOsc notes §5: the same words at four times the rate

        stdQuarter.inc  /= CLEAN_FACTOR;

        tProphStdOscSound  std2        = sound->std2;                                   // notes §33: OSC 2, the same block

        std2.waveForm    = round(std2.waveForm + vc->formShift2);
        tProphStdOscWords  std2Words   = proph_std_osc_words(&std2, vc->increment[1]);
        tProphStdOscWords  std2Quarter = std2Words;

        std2Quarter.inc /= CLEAN_FACTOR;

        tProphCombOscWords combWords[2];

        for (int c = 0; c < 2; c++) {
            combWords[c] = proph_comb_osc_words(&sound->comb[c], vc->increment[c], mod_source(vc, sound, sound->comb[c].feedbackEg + 1),
                                                mod_source(vc, sound, sound->comb[c].feedbackSource));
        }

        vc->reedTicks   -= sound->reedOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->reedOn && (vc->reedTicks <= 0.0)) {   // reedOsc notes §9, §5: the taps follow the note without its modulation
            vc->reedTicks += FILTER_TICK;
            const tProphReedOscSound * rs   = &sound->reed;
            tProphReedOscMods          rm   = {
                mod_source(vc,        sound, rs->pressureEg),     mod_source(vc, sound, rs->pressureEgModSource), mod_source(vc,  sound,  rs->pressureLfo),
                mod_source(vc,        sound, rs->pressureSource), mod_source(vc, sound, rs->reedSource),          smooth_bend(vc, sound),
                transposed_key(sound, (double)vc->note)
            };
            double                     base = unmodulated_increment(vc, sound, v->rate);   // reedOsc notes §5

            vc->reedWords  = proph_reed_osc_words(&vc->reed, rs, base, vc->increment[0], &rm, noise_word(sound, vc->note));
        }
        vc->pluckTicks  -= sound->pluckOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->pluckOn && (vc->pluckTicks <= 0.0)) {   // pluckOsc notes §2, §11: held a tick, the EGs read where the tick ends
            const tProphPluckOscSound * ps    = &sound->pluck;
            double                      ahead = (FILTER_TICK - (frames * 48000.0 / v->rate)) / 48.0;

            vc->pluckTicks += FILTER_TICK;
            vc->pluckWords  = proph_pluck_osc_words(ps, vc->increment[0], vc->gate ? vc->struckNote : vc->note, vc->velocity, vc->gate, source_ahead(vc, sound, ps->positionSource, ahead),
                                                    source_ahead(vc, sound, ps->lossSource, ahead), noise_word(sound, vc->note));
        }
        tProphBrassOscWords brassWords;

        if (sound->brassOn) {   // brassOsc notes §2
            const tProphBrassOscSound * bs = &sound->brass;
            tProphBrassOscMods          bm = {
                mod_source(vc, sound, bs->pressureEg),     mod_source(vc, sound, bs->pressureEgModSource), mod_source(vc,  sound, bs->pressureLfo),
                mod_source(vc, sound, bs->pressureSource), mod_source(vc, sound, bs->lipSource),           smooth_bend(vc, sound)
            };

            brassWords = proph_brass_osc_words(&vc->brass, bs, vc->increment[0], unmodulated_increment(vc, sound, v->rate), &bm, noise_word(sound, vc->note), vc->gate);
        } else {
            vc->brass.primed = false;
        }

        if (!sound->reedOn) {
            vc->reed.primed = false;
        }
        tProphVpmOscWords   vpmWords[2];

        for (int c = 0; c < 2; c++) {   // vpmOsc notes §4: the modulators by source number
            const tProphVpmOscSound * vs   = &sound->vpm[c];
            tProphVpmOscMods          m    = {
                mod_source(vc, sound, vs->carrierEg),   mod_source(vc, sound, vs->carrierSource), mod_source(vc, sound, vs->shapeLfo),
                mod_source(vc, sound, vs->shapeSource), mod_source(vc, sound, vs->pitchSource),   mod_source(vc, sound, vs->modulatorEg),
                mod_source(vc, sound, vs->modulatorSource)
            };
            double                    note = 60.0 + (12.0 * log2(vc->increment[c] * v->rate / (2.0 * MIDDLE_C_HZ)));

            vpmWords[c] = proph_vpm_osc_words(vs, vc->increment[c], note, &m);
        }

        double              modNote    = 60.0 + (12.0 * log2(vc->increment[1] * v->rate / (2.0 * MIDDLE_C_HZ)));
        tProphModOscWords   modWords   = proph_mod_osc_words(&sound->mod, vc->increment[1], modNote, mod_source(vc, sound, sound->mod.depthEg),
                                                             mod_source(vc, sound, sound->mod.depthSource));

        double              ring13     = slot[3];
        double              ring23     = slot[4];
        double              noiseLevel = slot[5];

        // notes §18: FM depth from each slot's level, squared; a slot set to FM is not heard as ring or noise
        double              fmD13      = sound->fm13 ? (FM_DEPTH * pow(ring13 * 128.0, 2.0)) : 0.0;
        double              fmD23      = sound->fm23 ? (FM_DEPTH * pow(ring23 * 128.0, 2.0)) : 0.0;
        double              fmDN       = sound->fmNoise ? (FM_DEPTH * pow(noiseLevel * 128.0, 2.0)) : 0.0;
        bool                fm         = (fmD13 != 0.0) || (fmD23 != 0.0) || (fmDN != 0.0);

        fmD13         *= (sound->osc[0].shape == ePzOscSquare) ? 1.0 : FM_SAW;
        fmD23         *= (sound->osc[1].shape == ePzOscSquare) ? 1.0 : FM_SAW;

        bool                mark       = vc->oscRestart;   // notes §49: the first sample after Osc Reset

        vc->oscRestart = false;

        for (uint32_t f = 0; f < frames; f++) {
            double mix      = 0.0;
            double mix2     = 0.0; // notes §24: the mixer's Output2
            double noiseNow = next_noise(vc, corner);

            if (mixGlides) {   // notes §53
                for (int k = 0; k < kProphMixInputs; k++) {
                    vc->mixLevel[0][k] += (mixTo[0][k] - vc->mixLevel[0][k]) / MIX_GLIDE;
                    vc->mixLevel[1][k] += (mixTo[1][k] - vc->mixLevel[1][k]) / MIX_GLIDE;
                }
            }

            for (int e = 0; e < PROPH_MOD_ENVS; e++) {
                (void)pz_env_next(&vc->env[e], &mods[e]);
            }

            double wave[PROPH_OSCS];

            proph_std_osc_glide(&vc->std, &stdWords);

            if (sound->std2On) {
                proph_std_osc_glide(&vc->std2, &std2Words);
            }

            for (int o = 0; o < PROPH_OSCS; o++) {
                const tProphOscSound * os   = &sound->osc[o];

                double                 wid  = fmin(2.0, fmax(0.0, width[o]));

                bool                   fm3  = fm && (o == 2); // notes §18: Osc 3 is the one modulated

                bool                   jump = mark;           // notes §49: a phase this sample restarted, at the engine's rate
                bool                   fast = false;          // declicked at four times the rate instead

                if ((o == 1) && sound->modOn) {   // modOsc notes §4: OSC 2 only, at the host's rate
                    tProphModOscInputs in = {wave[0], sync_master(vc, sound, wave[0], v->fixedPoint), vc->lastFiltered, noiseNow};

                    wave[o] = v->fixedPoint ? proph_mod_osc_fixed(&vc->mod, &modWords, &in) : proph_mod_osc_float(&vc->mod, &modWords, &in);
                } else if ((o < 2) && sound->vpmOn[o]) {   // vpmOsc notes §6: at the host's rate; OSC 1 hears OSC 2 a sample late
                    double other = (o == 0) ? vc->vpmOther : wave[0];

                    wave[o] = v->fixedPoint ? proph_vpm_osc_fixed(&vc->vpm[o], &vpmWords[o], other) : proph_vpm_osc_float(&vc->vpm[o], &vpmWords[o], other);
                } else if ((o == 1) && (sound->brassOn || sound->pluckOn || sound->reedOn)) { // notes §44: one oscillator, OSC 2 silent
                    wave[o] = 0.0;
                    jump    = false;
                } else if ((o == 0) && sound->brassOn) {                                      // brassOsc notes §1: the same in both modes
                    wave[o] = proph_brass_osc_fixed(&vc->brass, &brassWords);
                    jump    = false;
                } else if ((o == 0) && sound->pluckOn) {                                      // pluckOsc notes §1: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? proph_pluck_osc_fixed(&vc->pluck, &vc->pluckWords) : proph_pluck_osc_float(&vc->pluck, &vc->pluckWords);
                    jump    = false;
                } else if ((o == 0) && sound->reedOn) {                                       // reedOsc notes §1: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? proph_reed_osc_fixed(&vc->reed, &vc->reedWords) : proph_reed_osc_float(&vc->reed, &vc->reedWords);
                    jump    = false;
                } else if ((o < 2) && sound->combOn[o]) {                                     // combOsc notes §8: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? proph_comb_osc_fixed(&vc->comb[o], &combWords[o]) : proph_comb_osc_float(&vc->comb[o], &combWords[o]);
                    jump    = false;                                                          // notes §49: its input's step rings through the lines
                } else if (v->clean) {                                                        // notes §17: the same law at four times the rate, then the low-pass back down
                    double * h = vc->cleanHist[o];

                    for (int k = 0; k < CLEAN_FACTOR; k++) {
                        uint32_t at = (vc->cleanAt + k) % PROPH_CLEAN_TAPS;
                        double   s;

                        if (o == 0) {                           // OSC 1, the Standard oscillator
                            s = v->fixedPoint ? proph_std_osc_fixed(&vc->std, &stdQuarter) : proph_std_osc_float(&vc->std, &stdQuarter);
                        } else if ((o == 1) && sound->std2On) { // notes §33
                            s = v->fixedPoint ? proph_std_osc_fixed(&vc->std2, &std2Quarter) : proph_std_osc_float(&vc->std2, &std2Quarter);
                        } else {
                            s             = pz_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
                            double sub = vc->increment[o];

                            if (fm3) {   // Osc 1's and Osc 2's own sub-steps, not their filtered output
                                sub = fmin(fmax(sub * (1.0 + (fmD13 * vc->cleanHist[0][at]) + (fmD23 * vc->cleanHist[1][at]) + (fmDN * noiseNow)), -1.0), 1.0);
                            }
                            vc->phase[o] += sub / CLEAN_FACTOR;
                            vc->phase[o] -= (vc->phase[o] >= 1.0) ? 2.0 : 0.0;
                            vc->phase[o] += (vc->phase[o] < -1.0) ? 2.0 : 0.0;   // a step through zero runs backwards
                        }

                        if (mark && (k == 0)) {   // notes §49: declicked before the low-pass, at its rate
                            synthlib_declick_mark(&vc->declickFast[o]);
                        }
                        h[at] = synthlib_declick_run(&vc->declickFast[o], s);
                    }

                    jump    = false;
                    fast    = true;

                    double   y    = 0.0;
                    uint32_t at   = (vc->cleanAt + CLEAN_FACTOR) % PROPH_CLEAN_TAPS; // the oldest sample

                    uint32_t wrap = PROPH_CLEAN_TAPS - at;                           // notes §17a: the ring in two straight runs, summed in the same order

                    for (uint32_t n = 0; n < wrap; n++) {
                        y += gCleanFir[n] * h[at + n];
                    }

                    for (uint32_t n = wrap; n < PROPH_CLEAN_TAPS; n++) {
                        y += gCleanFir[n] * h[n - wrap];
                    }

                    wave[o] = y;
                } else if (o == 0) {
                    wave[o] = v->fixedPoint ? proph_std_osc_fixed(&vc->std, &stdWords) : proph_std_osc_float(&vc->std, &stdWords);
                } else if ((o == 1) && sound->std2On) {   // notes §33
                    wave[o] = v->fixedPoint ? proph_std_osc_fixed(&vc->std2, &std2Words) : proph_std_osc_float(&vc->std2, &std2Words);
                } else {
                    wave[o]       = pz_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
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

                if (jump) {   // notes §49
                    synthlib_declick_mark(&vc->declick[o]);
                }
                wave[o] = synthlib_declick_run(&vc->declick[o], wave[o]);

                if (!fast) {   // so its last sample is never stale
                    (void)synthlib_declick_run(&vc->declickFast[o], wave[o]);
                }

                if (o >= 2) {
                    mix += wave[o] * oscLevel[o];
                }
            }

            double into[2];

            shaper_step(vc, shapers, wave, into);
            mix             += (into[0] * level[eProphMixOsc1]) + (into[1] * level[eProphMixOsc2]);
            mix2            += (into[0] * level2[eProphMixOsc1]) + (into[1] * level2[eProphMixOsc2]);

            vc->vpmOther     = wave[1];

            if (subRuns) {
                double subNow = v->fixedPoint ? pz_sub_osc_fixed(&vc->sub, &subWords) : pz_sub_osc_float(&vc->sub, &subWords);

                if (mark) {   // notes §49
                    synthlib_declick_mark(&vc->subDeclick);
                }
                subNow = synthlib_declick_run(&vc->subDeclick, subNow);

                mix   += level[eProphMixSub] * subNow;
                mix2  += level2[eProphMixSub] * subNow;
            }
            double around = 0.0;   // notes §20: Filter OSCs Bypass

            if (sound->oscsAround) {
                around = mix;
                mix    = 0.0;
            }
            vc->cleanAt      = (vc->cleanAt + CLEAN_FACTOR) % PROPH_CLEAN_TAPS;
            mix             += RING_GAIN * wave[2] * ((sound->fm13 ? 0.0 : (wave[0] * ring13)) + (sound->fm23 ? 0.0 : (wave[1] * ring23)));
            mix             += noiseNow * level[eProphMixNoise];       // notes §32
            mix2            += noiseNow * level2[eProphMixNoise];
            mix             += level[eProphMixFeedback] * vc->lastOut; // notes §30
            mix2            += level2[eProphMixFeedback] * vc->lastOut;

            double out1   = clamp_word(mix * FILTER_IN);    // notes §30: each mixer output is stored saturated
            double out2   = clamp_word(mix2 * FILTER_IN);
            double f1     = (FILTER_OUT * proph_filter_process(&vc->filter, &vc->filterSet, out1, v->fixedPoint)) + (around * BYPASS_GAIN);
            double f2     = FILTER_OUT * proph_filter_process(&vc->filter2, &vc->filter2Set, ((sound->routing == 2) ? out2 : f1 / FILTER_OUT), v->fixedPoint);
            double a1, a2;   // notes §24: SERI1 F1 -> F2 to Amp 1, Output2 to Amp 2; SERI2 Amp 2 hears F1; PARA side by side

            for (int k = 0; k < 2; k++) {
                vc->ampGain[k] += vc->ampStep[k];

                if (((vc->ampStep[k] >= 0.0) && (vc->ampGain[k] >= vc->ampTarget[k])) || ((vc->ampStep[k] < 0.0) && (vc->ampGain[k] <= vc->ampTarget[k]))) {
                    vc->ampGain[k] = vc->ampTarget[k];
                    vc->ampStep[k] = 0.0;
                }
            }

            a1               = (sound->routing == 2) ? f1 : f2;
            a2               = (sound->routing == 0) ? (out2 * FILTER_OUT) : ((sound->routing == 1) ? f1 : f2);

            double y      = (a1 * vc->ampGain[0]) + (a2 * vc->ampGain[1]);

            pz_eg_next(&vc->amp, amp);   // the old amp EG still marks a voice starting from silence
            vc->lastFiltered = fmin(1.0, fmax(-1.0, y));
            vc->lastOut      = clamp_word(y / FILTER_OUT);

            out[f]          += (float)(y * gain);
            mark             = false;
        }

        if (((vc->ampEg.stage == eProphModEgDone) || (vc->ampEg.stage == eProphModEgIdle)) && (vc->ampGain[0] <= 0.0) && (vc->ampGain[1] <= 0.0)) {   // notes §24
            vc->active = false;
            vc->gate   = false;
        }
    }
}

void proph_voices_render(tProphVoices * v, const tProphSound * sound, float * out, uint32_t frames, double gain) {
    if (v->pedal && !sound->pedal) {
        for (uint32_t n = 0; n < 128; n++) {
            if (v->pedalled[n]) {
                v->pedalled[n] = false;
                release_note(v, sound, (uint8_t)n);
            }
        }
    }
    v->pedal     = sound->pedal;
    v->noiseRun += frames;   // notes §11
    prime_ahead(v, sound, frames);

    synthlib_smooth_toward(&v->cutoff, sound->cutoff, v->rate);
    synthlib_smooth_toward(&v->resonance, sound->resonance, v->rate);
    pz_eg_shape(sound->ampStart, sound->ampAttack, sound->ampAttackLevel, sound->ampDecay, sound->ampBreak, sound->ampSlope, sound->ampSustain,
                sound->ampRelease, v->rate, &v->ampShape);      // envelope notes §10
    tPzEnvShape mods[PROPH_MOD_ENVS];

    for (int e = 0; e < PROPH_MOD_ENVS; e++) {
        const tProphModEnv * m = &sound->env[e];

        pz_env_shape(m->attack, m->decay, m->sustain, m->release, sound->oneShot ? -1.0 : m->sustainTime, m->sustainRate, false, v->rate, &mods[e]);
    }

    // notes §4: the coefficients every sub-block, the same for every voice until keyfollow and envelopes come
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t n      = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double   cutoff = synthlib_smooth_advance(&v->cutoff, n);
        double   res    = synthlib_smooth_advance(&v->resonance, n);

        render_sub_block(v, sound, cutoff, res, &v->ampShape, mods, out + done, n, gain);

        for (int l = 0; l < PROPH_LFOS; l++) {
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

double proph_voices_mod_lfo(const tProphVoices * v, uint32_t l) {
    const tProphVoice * latest = NULL;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (v->voice[i].active && ((latest == NULL) || (v->voice[i].started > latest->started))) {
            latest = &v->voice[i];
        }
    }

    return ((latest != NULL) && (l < PROPH_MOD_LFOS)) ? latest->modLfo[l].value : 0.0;
}

double proph_voices_mod_source(const tProphVoices * v, const tProphSound * sound, int source) {
    const tProphVoice *      latest = NULL;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (v->voice[i].active && ((latest == NULL) || (v->voice[i].started > latest->started))) {
            latest = &v->voice[i];
        }
    }

    static const tProphVoice kNone;   // Pitch Bender on (14 and up) are the controllers, with or without a voice

    if (latest == NULL) {
        return (source >= 14) ? (mod_source(&kNone, sound, source) / 32767.0) : 0.0;
    }
    return mod_source(latest, sound, source) / 32767.0;
}

