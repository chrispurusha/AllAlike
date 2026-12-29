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

#include "z1SubOsc.h"
#include "z1Voices.h"

#define MIDDLE_C_HZ         (261.663)
#define COUNT(a)    (sizeof(a) / sizeof((a)[0]))
#define PITCH_TOP_HZ        (12547.5)       // notes §38: key 127; past it the instrument's pitch drops an octave
#define PITCH_BOTTOM_HZ     (1.0)           // notes §72: none found on the Z1 down to 2.9 Hz
#define MODEL_BOTTOM_HZ     (8.1775)        // notes §72: the Pluck's and the Brass's longest period; below it the pitch folds up an octave
#define COMB_BOTTOM_HZ      (11.71875)      // notes §72: the Comb's longest period, 4096 words at 48 kHz; below it the pitch holds
#define RING_GAIN           (2.0)
#define NOISE_LAG           (2.0 / 48000.0) // notes §11: how late a unison pair's second voice plays their noise
#define NOISE_FILL          (1024)          // notes §51: samples the noise filter takes in before a note from silence
#define NOISE_THRU          (0.25)          // notes §51: the noise around its filter against through it
#define GLIDE_AT_64         (0.183)         // voices notes §12
#define GLIDE_DOUBLING      (11.2)
#define GLIDE_CURVE         (0.41)
#define GLIDE_LANDING       (2.5)
#define ENV_TO_CUTOFF       (2.2146)
#define FILTER_IN           (0.25)                                   // filter notes §9: a mixer level's word at 99
#define FILTER_OUT          (0.845)                                  // filter notes §9: the stages after the filter, calibrated to the instrument's level
#define SHAPE_FLOOR_CLIP    (2048.0)                                 // notes §29: the Wave Shape word at 0, of 32768
#define SHAPE_FLOOR_RESO    (600.0)                                  // notes §29: and the Reso table's, 0 to 99 a shade short of full
#define SHAPE_TOP_RESO      (30644.0)
#define SHAPE_DRIVE         (16.0)                                   // notes §29: the shaper's output shift
#define LFO_FADE_HOLD       (0.0125)
#define LFO_FADE_FALL       (5.7)
#define KEY_TRACK_STEEP     (0.1017)                  // notes §23: a key's steps per unit of intensity above 50
#define FILTER_MOD_STEP     (1.0)                     // notes §23: Cutoff steps a unit of intensity x source
#define AMP_KEYS            (10.7)                    // notes §24: keys over which full key tracking takes an Amp to nothing
#define AMP_FOOT            (1.1335)                  // notes §24: a negative tracking's (1 - u / foot)^bend
#define AMP_BEND            (1.0604)
#define MIX_ARRIVED         (1e-6)
#define MIX_GLIDE           (128.0)                   // notes §76: a mixer level covers 1/128 of what is left each sample
#define AMP_GLIDE           (128.0)                   // notes §24: samples to reach a new Amp gain
#define FILTER_TICK         (195.0)                   // notes §23: samples between the instrument's cutoff updates
#define SUB_BLOCK           (32u)                     // notes §4

// filter notes §9: a 0..99 mixer level in quarters of full scale (1 at 99)
static double mixer_level(double v) {
    double  l = fmin(99.0, fmax(0.0, v));
    int64_t x = (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);
    int64_t q = (x * x) >> 15;   // notes §62: the level word squared

    return (double)((q >> 2) * 0x10002) / 2147483648.0 / FILTER_IN;
}

// notes §21: the sub oscillator's level is an eighth of full scale at 99, not a quarter
static double sub_level(double v) {
    double  l = fmin(99.0, fmax(0.0, v));
    int64_t x = (fabs(l - 50.0) < 1e-9) ? 16384 : (int64_t)floor(l * 32767.0 / 99.0);
    int64_t q = (x * x) >> 15;   // notes §62

    return (double)((q >> 3) * 0x10002) / 2147483648.0 / FILTER_IN;
}

static double level_fraction(double v);

// notes §30: the Feedback level's word is the level squared, at 99 four times an oscillator's
static double feedback_level(double v) {
    double  l = level_fraction(v);
    int64_t x = (int64_t)floor(l * l * 32767.0);

    return (double)(x * 0x10002) / 2147483648.0 / FILTER_IN;
}

// notes §29: a 0..99 level as a full 31-bit fraction, v/99
static double fraction_word(double v) {
    return floor(fmin(99.0, fmax(0.0, v)) * 2147483647.0 / 99.0) / 2147483648.0;
}

static double clamp_word(double x) {
    return fmin(1.0, fmax(-1.0, x));
}

#define SHAPER_OUT_GAIN     (2.163)    // notes §45: +6.7 dB, the Z1's shaped output against the Prophecy's
#define SHAPER_FULL         (1.07)     // notes §45: the shaper's full scale, against an oscillator's here
#define REED_WORD           (0.5)      // notes §60: the Z1's reed word against ours, which the Reed's shaper sees
#define REED_FLOOR_CLIP     (2048.0)   // and its CLIP table's word at 0, of 32768
#define BRASS_STRENGTH      (8.6)      // notes §60: the Brass's Strength, its gain at 99 less one
#define REED_LOW_CUT        (168.6)    // notes §60: Hz, the Reed's first-order high-pass
#define BRASS_LOW_CUT       (180.0)    // the Brass's
#define PICKUP_DELAY        (0.144e-3) // notes §60: the Pluck's pickup, a difference across this many seconds,
#define PICKUP_GAIN         (1.82)     // at this gain
#define PICKUP_COMB_SPAN    (384.0)    // notes §60: its Position, a comb this many samples at 48 kHz longer at 99,
#define PICKUP_COMB_GAIN    (0.95)     // its echo at this gain
#define PICKUP_HISTORY      (2048)
#define BOOST_FEEDBACK      (0.49)     // notes §60: the Low Boost's feedback at 99,
#define BOOST_CORNER        (8200.0)   // through a one-pole at this corner
#define VPM_OUT_GAIN        (0.708)    // notes §45: -3 dB, the Z1's VPM against the Prophecy's
#define RESON_HEADROOM      (16.0)     // notes §56: the Resonance oscillator passes the shapers' word this far down
#define HANDED_CROSS        (2.0)      // notes §74
#define HANDED_VPM          (1.49)
#define HANDED_ORGAN        (0.5)
#define HANDED_EPIANO       (0.335)
#define HANDED_COMB         (0.30)
#define HANDED_RESON        (0.22)
#define COMB_HEADROOM       (256.0)    // notes §56: and the Comb

typedef struct {
    double offset, gain, feedback, cross, shape, thru, out;
    bool   reso;
} tShaperWords;

static void sub_start_draw(tZ1Voices * v) {   // notes §67
    v->subSeed  = (v->subSeed * 1664525u) + 1013904223u;
    v->subStart = (int32_t)v->subSeed;
}

// notes §75: v comes zeroed, so that what no program has used is never touched
void z1_voices_init(tZ1Voices * v) {
    v->limit    = 24;
    v->rate     = Z1_ENGINE_HZ;
    v->lastNote = -1;
    edge_curve_build(v->edge);
    sub_start_draw(v);   // notes §67: an instance plays before any program arrives

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {   // notes §70
        tZ1Voice * vc = &v->voice[i];

        for (int o = 0; o < Z1_OSCS; o++) {
            synthlib_declick_init(&vc->declick[o], v->rate, SYNTHLIB_DECLICK_SECONDS);
            synthlib_declick_init(&vc->declickFast[o], v->rate * 4.0, SYNTHLIB_DECLICK_SECONDS);   // CLEAN_FACTOR
        }

        synthlib_declick_init(&vc->subDeclick, v->rate, SYNTHLIB_DECLICK_SECONDS);
        z1_reed_osc_init(&vc->reed);
        z1_pluck_osc_init(&vc->pluck);
    }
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
        pz_eg_gate(&v->voice[i].amp, &v->ampShape, false);
    }
}

// notes §22: EG 1-4 and LFO 1-4 started with a note, and let go with it
static int32_t mod_source(const tZ1Voice * vc, const tZ1Sound * sound, int source);

// modulators notes §9
static void eg_modulate(const tZ1Voice * vc, const tZ1Sound * sound, tZ1ModEg * eg, const tZ1ModEgSound * es) {
    z1_mod_eg_modulate(eg, es, mod_source(vc, sound, es->levelMod.source) / 32767.0, mod_source(vc, sound, es->timeMod.source) / 32767.0,
                       mod_source(vc, sound, es->nodeSource) / 32767.0);
}

static void egs_modulate(tZ1Voice * vc, const tZ1Sound * sound) {
    for (int e = 0; e < Z1_MOD_EGS; e++) {
        eg_modulate(vc, sound, &vc->eg[e], &sound->eg[e]);
    }

    eg_modulate(vc, sound, &vc->ampEg, &sound->ampEg);
}

static void modulators_gate(tZ1Voice * vc, const tZ1Sound * sound, bool on) {
    egs_modulate(vc, sound);

    for (int e = 0; e < Z1_MOD_EGS; e++) {
        z1_mod_eg_gate(&vc->eg[e], &sound->eg[e], on, vc->velocity, (double)vc->note);
    }

    eg_modulate(vc, sound, &vc->ampEg, &sound->ampEg);   // by EGs at their new beginnings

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

static void reset_more_filters(tZ1Voice * vc) {
    z1_filter_reset(&vc->bandFilter[0]);
    z1_filter_reset(&vc->bandFilter[1]);
    vc->noiseCold = true;
}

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

// a route's intensity times its source, -99..99
static double route_value(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1Route * r) {
    return ((r->source == 0) || (r->intensity == 0.0)) ? 0.0 : (r->intensity * (mod_source(vc, sound, r->source) / 32767.0));
}

// notes §52: a route's own pitch curve times its source, in semitones
static double route_semitones(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1Route * r) {
    return ((r->source == 0) || (r->intensity == 0.0)) ? 0.0 : (z1_pitch_intensity(r->intensity) * (mod_source(vc, sound, r->source) / 32767.0));
}

// notes §58: LFO 1-4; `idle` a voice not sounding, whose LFOs run on unless each note restarts them
static void lfos_advance(tZ1Voice * vc, const tZ1Sound * sound, double ms, bool idle) {
    for (int l = 0; l < Z1_MOD_LFOS; l++) {
        const tZ1ModLfoSound * f = &sound->modLfo[l];   // modulators notes §3a: Frequency modulation

        if (idle && (f->keySync == 2)) {
            continue;
        }
        int32_t                m = z1_mod_lfo_key_track(f->keyTrack, (double)vc->note)
                                   + ((mod_source(vc, sound, 17) * z1_mod_word(f->freqCc1) * 2) >> 16)
                                   + ((f->freqSource ? mod_source(vc, sound, f->freqSource) : 0) * z1_mod_word(f->freqIntensity) * 2 >> 16)
                                   + ((f->freqMod2.source ? mod_source(vc, sound, f->freqMod2.source) : 0) * z1_mod_word(f->freqMod2.intensity) * 2 >> 16);

        z1_mod_lfo_advance(&vc->modLfo[l], f, ms, (m > 0x7FFF) ? 0x7FFF : ((m < -0x7FFF) ? -0x7FFF : m));
        vc->modLfo[l].value *= lfo_amplitude(vc, sound, &sound->modLfo[l]);
    }
}

// notes §22
static void modulators_advance(tZ1Voice * vc, const tZ1Sound * sound, double ms) {
    egs_modulate(vc, sound);

    for (int e = 0; e < Z1_MOD_EGS; e++) {
        z1_mod_eg_advance(&vc->eg[e], &sound->eg[e], ms);
    }

    if (!vc->gate && !sound->oneShot && (vc->ampEg.stage >= eZ1ModEgAttack) && (vc->ampEg.stage <= eZ1ModEgSustain)) {
        z1_mod_eg_gate(&vc->ampEg, &sound->ampEg, false, vc->velocity, (double)vc->note);   // a voice let go without a note-off (a lowered limit)
    }
    z1_mod_eg_advance(&vc->ampEg, &sound->ampEg, ms);
    z1_mod_eg_advance(&vc->pitchEg, &sound->pitchEg, ms);

    lfos_advance(vc, sound, ms, false);

    vc->commonSemis = z1_pitch_intensity(sound->commonPitch.intensity) * (mod_source(vc, sound, sound->commonPitch.source) / 32767.0);

    const double        sub1 = z1_pitch_intensity(sound->subPitch.mod1.intensity) + route_semitones(vc, sound, &sound->subPitch.control); // notes §57, §52

    vc->subSemis    = (sub1 * (mod_source(vc, sound, sound->subPitch.mod1.source) / 32767.0))
                      + (z1_pitch_intensity(sound->subPitch.mod2.intensity) * (mod_source(vc, sound, sound->subPitch.mod2.source) / 32767.0)) + vc->commonSemis;

    for (int o = 0; o < 2; o++) {
        const tZ1PitchMod * m   = &sound->pitchMod[o];
        double              lfo = vc->modLfo[(m->lfo > 3) ? 3 : m->lfo].value;
        double              at  = fmin(99.0, fmax(-99.0, m->lfoIntensity + (m->lfoCc1 * sound->wheel) + (m->lfoAt * sound->aftertouch)));
        double              d1  = z1_pitch_intensity(m->intensity) + route_semitones(vc, sound, &m->control);   // notes §52

        vc->pitchSemis[o] = (z1_pitch_intensity(at) * lfo) + (d1 * (mod_source(vc, sound, (int)m->source) / 32767.0))
                            + (z1_pitch_intensity(m->mod2.intensity) * (mod_source(vc, sound, m->mod2.source) / 32767.0)) + vc->commonSemis;
    }

    const tZ1PitchMod * f    = &sound->formMod; // notes §25

    vc->formShift   = (f->lfoIntensity * vc->modLfo[(f->lfo > 3) ? 3 : f->lfo].value) + (f->intensity * (mod_source(vc, sound, (int)f->source) / 32767.0));

    const tZ1PitchMod * f2   = &sound->formMod2; // notes §33

    vc->formShift2  = (f2->lfoIntensity * vc->modLfo[(f2->lfo > 3) ? 3 : f2->lfo].value) + (f2->intensity * (mod_source(vc, sound, (int)f2->source) / 32767.0));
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
    double src2 = mod_source(vc, sound, m->mod2.source) / 32767.0;   // notes §49

    return FILTER_MOD_STEP * ((m->egIntensity * eg) + (m->lfoIntensity * lfo) + (m->intensity * src) + (m->mod2.intensity * src2));
}

static double glide_heard(const tZ1Voice * vc, const tZ1Sound * sound);
static double bend_semitones(const tZ1Sound * sound);

// notes §23a: key tracking moves the cutoff in semitones, not through the table; §23b: it follows the glide and the bends
static double filter_keys(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1FilterMod * m) {
    double key = (double)vc->note + glide_heard(vc, sound) + bend_semitones(sound) + (sound->aftertouch * sound->atBend);

    if (key > m->highKey) {
        return key_track(m->higherIntensity, key - m->highKey);
    }
    return (key < m->lowKey) ? key_track(m->lowerIntensity, (double)m->lowKey - key) : 0.0;
}

// notes §50: the second band's own intensities on the first band's sources
static tZ1FilterMod band_mod(const tZ1FilterMod * m, const tZ1FilterBand * b) {
    tZ1FilterMod r = *m;

    r.egIntensity     = b->egIntensity;
    r.lfoIntensity    = 0.0;
    r.intensity       = b->intensity;
    r.mod2.intensity  = b->intensity2;
    r.lowKey          = b->lowKey;
    r.highKey         = b->highKey;
    r.lowerIntensity  = b->lowerIntensity;
    r.higherIntensity = b->higherIntensity;
    r.resIntensity    = b->resIntensity;
    return r;
}

// notes §24: a 0..99 setting as the instrument's fraction - a straight line, but 50 is exactly a half
static double level_fraction(double v) {
    double l = fmin(99.0, fmax(0.0, v));

    return (fabs(l - 50.0) < 1e-9) ? 0.5 : (l / 99.0);
}

// notes §29: a wave shaper's words, its two modulations included
static tShaperWords shaper_words(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1ShaperSound * s) {
    double floor = (s->table == 1) ? SHAPE_FLOOR_RESO : SHAPE_FLOOR_CLIP;
    double top   = (s->table == 1) ? SHAPE_TOP_RESO : 32767.0;
    double gain  = level_fraction(s->inputGain) + (copysign(level_fraction(fabs(s->gainIntensity)), s->gainIntensity) * (mod_source(vc, sound, s->gainSource) / 32767.0));
    double shape = level_fraction(s->shape) + (copysign(level_fraction(fabs(s->shapeIntensity)), s->shapeIntensity) * (mod_source(vc, sound, s->shapeSource) / 32767.0));
    double out = s->outputGain, thru = s->thruGain;

    if (s->balanceSource != 0) {   // notes §45: Balance and its modulation add in the dial's units, held to 0..99
        out  = fmin(99.0, fmax(0.0, out + (s->balanceIntensity * (mod_source(vc, sound, s->balanceSource) / 32767.0))));
        thru = 99.0 - out;
    }
    return (tShaperWords){
        .offset   = copysign(level_fraction(fabs(s->offset)), s->offset), // notes §45: full scale at +-99
        .gain     = fmin(1.0, fmax(0.0, gain)),
        .feedback = 0.0,                                                  // notes §45: the Z1's shaper has no Feedback or Cross Loop
        .cross    = 0.0,
        .shape    = SHAPE_DRIVE * (floor + (fmin(1.0, fmax(0.0, shape)) * (top - floor))) / 32768.0,
        .thru     = fraction_word(thru) / 2.0,
        .out      = SHAPER_OUT_GAIN * fraction_word(out) / 4.0,   // notes §45
        .reso     = (s->table == 1),
    };
}

// notes §29: OSC 1 and OSC 2 through their shapers; `into` is what each sends the mixer
static void shaper_step(tZ1Voice * vc, const tShaperWords w[2], const double wave[2], double into[2]) {
    double last[2] = {vc->shaped[0], vc->shaped[1]};

    for (int o = 0; o < 2; o++) {
        double x = w[o].shape * SHAPER_FULL * clamp_word(w[o].offset + (((w[o].gain * wave[o]) + (w[o].feedback * last[o]) + (w[o].cross * last[1 - o])) / SHAPER_FULL));

        if (w[o].reso) {   // wraps, then the parabolic sine
            x -= 2.0 * floor((x + 1.0) / 2.0);
            x  = 4.0 * x * (1.0 - fabs(x));
        }
        vc->shaped[o] = clamp_word(x);
        into[o]       = clamp_word((w[o].thru * wave[o]) + (w[o].out * last[o]));
    }
}

// notes §60: the Reed's, Brass's and Pluck's stages after the model, as coefficients at the host's rate
typedef struct {
    bool         lowOn, hpOn, peqOn, shapeOn, clipOn, pickOn, shelfOn, boostOn;
    double       lowA;                 // the Reed's fixed high-pass, RC / (RC + T)
    double       pickDelay, combDelay; // the Pluck's pickup and its Position's comb, in samples
    double       s0, s1, sa;           // its Low EQ, a first-order shelf
    double       boost, boostA;        // its Low Boost, fed back through a one-pole
    double       clip;                 // the Brass's Strength, a gain into a hard clip
    double       hpF, hpD;             // the Reed's state-variable high-pass
    double       b0, b1, b2, a1, a2;   // the peaking band
    tShaperWords shape;                // the Reed's wave shaper
} tStageWords;

static tStageWords stage_words(const tZ1Voice * vc, const tZ1Sound * sound, double rate) {
    const tZ1ModelStage * m = &sound->stage;
    tStageWords           w = {0};

    if (sound->pluckOn) {   // notes §60: all three are linear, so their order does not matter
        w.pickOn    = m->pickup;
        w.pickDelay = PICKUP_DELAY * rate;

        double at = fmin(1.0, fmax(0.0, (m->pickPos / 99.0) + (copysign(level_fraction(fabs(m->pickIntensity)), m->pickIntensity) * (mod_source(vc, sound, m->pickSource) / 32767.0))));

        w.combDelay = fmin(PICKUP_HISTORY - 16.0 - w.pickDelay, (1.0 + (PICKUP_COMB_SPAN * at)) * rate / 48000.0);

        if (m->lowGain != 0.0) {
            double g  = pow(10.0, m->lowGain / 20.0);
            double t  = tan(M_PI * fmin(50.0 * pow(2.0, fmin(49.0, fmax(0.0, m->lowFreq)) / 12.0), 0.45 * rate) / rate);
            double a0 = t + 1.0;

            w.shelfOn = true;
            w.s0      = ((t * g) + 1.0) / a0;
            w.s1      = ((t * g) - 1.0) / a0;
            w.sa      = (t - 1.0) / a0;
        }

        if (m->boost > 0.0) {
            w.boostOn = true;
            w.boost   = BOOST_FEEDBACK * level_fraction(m->boost);
            w.boostA  = 1.0 - exp(-2.0 * M_PI * BOOST_CORNER / rate);
        }
        return w;
    }

    if (!sound->reedOn && !sound->brassOn) {
        return w;
    }

    if (sound->reedOn || sound->brassOn) {   // notes §60: every Reed and Brass passes a first-order high-pass, whatever its settings
        w.lowOn = true;
        w.lowA  = 1.0 / (1.0 + (2.0 * M_PI * (sound->reedOn ? REED_LOW_CUT : BRASS_LOW_CUT) / rate));
    }

    if (sound->reedOn && (m->hpfFc > 0.0)) {   // notes §60: the coefficient is the setting cubed, at 48 kHz
        double f48 = pow(fmin(99.0, m->hpfFc) / 99.0, 3.0);
        double hz  = 48000.0 / M_PI * asin(fmin(1.0, f48 / 2.0));

        w.hpOn = true;
        w.hpF  = 2.0 * sin(M_PI * fmin(hz, 0.2 * rate) / rate);
        w.hpD  = 1.0 - (0.91 * pow(fmin(99.0, fmax(0.0, m->hpfRes)) / 99.0, 3.0));
    }

    if (m->peqGain != 0.0) {   // notes §60: the effects' frequency table, Q 1 and a fifth more a step, the bandwidth from w itself
        double f0 = fmin(50.0 * pow(2.0, fmin(49.0, fmax(0.0, m->peqFreq)) / 6.0), 0.45 * rate);
        double q  = 1.0 + (0.2 * fmin(29.0, fmax(0.0, m->peqQ)));
        double a  = pow(10.0, m->peqGain / 40.0);
        double om = 2.0 * M_PI * f0 / rate;
        double al = om / (2.0 * q);
        double a0 = 1.0 + (al / a);

        w.peqOn = true;
        w.b0    = (1.0 + (al * a)) / a0;
        w.b1    = (-2.0 * cos(om)) / a0;
        w.b2    = (1.0 - (al * a)) / a0;
        w.a1    = w.b1;
        w.a2    = (1.0 - (al / a)) / a0;
    }

    if (sound->brassOn && (m->strength > 0.0)) {   // notes §60: a gain on the setting's straight line, then the rail
        w.clipOn = true;
        w.clip   = 1.0 + (BRASS_STRENGTH * level_fraction(m->strength));
    }

    if (sound->reedOn && ((m->shape > 0.0) || ((m->shapeIntensity != 0.0) && (m->shapeSource != 0)))) {   // notes §60: Shape 0 passes the reed untouched
        double f     = level_fraction(m->shape) + (copysign(level_fraction(fabs(m->shapeIntensity)), m->shapeIntensity) * (mod_source(vc, sound, m->shapeSource) / 32767.0));

        f              = fmin(1.0, fmax(0.0, f));
        w.shapeOn      = true;
        w.shape.offset = copysign(level_fraction(fabs(m->offset)), m->offset);
        double floor = (m->table == 1) ? SHAPE_FLOOR_RESO : REED_FLOOR_CLIP;
        double top   = (m->table == 1) ? SHAPE_TOP_RESO : 32767.0;

        w.shape.shape  = SHAPE_DRIVE * (floor + (f * f * (top - floor))) / 32768.0;    // notes §60: the setting squared
        w.shape.reso   = (m->table == 1);
    }
    return w;
}

static double pick_read(const tZ1Voice * vc, double ago) {
    double at = (double)vc->pickAt - ago;
    int    i  = (int)floor(at);
    double fr = at - i;

    return ((1.0 - fr) * vc->pickHist[i & (PICKUP_HISTORY - 1)]) + (fr * vc->pickHist[(i + 1) & (PICKUP_HISTORY - 1)]);
}

static double stage_step(tZ1Voice * vc, const tStageWords * w, double x) {
    if (w->shapeOn) {   // notes §60: OSC 1's shaper on its own law, its output in place of the reed
        double y = w->shape.shape * clamp_word(w->shape.offset + (REED_WORD * x));

        if (w->shape.reso) {
            y -= 2.0 * floor((y + 1.0) / 2.0);
            y  = 4.0 * y * (1.0 - fabs(y));
        }
        x = clamp_word(y) / REED_WORD;
    }

    if (w->pickOn) {   // notes §60: a difference across a fixed delay, then the Position's comb, read between samples
        vc->pickHist[vc->pickAt] = (float)x;

        double y = (x - pick_read(vc, w->pickDelay)) + (PICKUP_COMB_GAIN * (pick_read(vc, w->combDelay) - pick_read(vc, w->combDelay + w->pickDelay)));

        vc->pickAt               = (vc->pickAt + 1) & (PICKUP_HISTORY - 1);
        x                        = PICKUP_GAIN * y / (1.0 + PICKUP_COMB_GAIN);
    }

    if (w->shelfOn) {
        double y = (w->s0 * x) + (w->s1 * vc->shelfX) - (w->sa * vc->shelfY);

        vc->shelfX = x;
        vc->shelfY = y;
        x          = y;
    }

    if (w->boostOn) {
        x           += w->boost * vc->boostLp;
        vc->boostLp += w->boostA * (x - vc->boostLp);
    }

    if (w->clipOn) {
        x = clamp_word(w->clip * REED_WORD * x) / REED_WORD;
    }

    if (w->lowOn) {
        double y = w->lowA * (vc->reedLowY + x - vc->reedLowX);

        vc->reedLowX = x;
        vc->reedLowY = y;
        x            = y;
    }

    if (w->hpOn) {   // Chamberlin
        double high = x - vc->stageLow - (w->hpD * vc->stageBand);

        vc->stageBand += w->hpF * high;
        vc->stageLow  += w->hpF * vc->stageBand;
        x              = high;
    }

    if (w->peqOn) {
        double y = (w->b0 * x) + (w->b1 * vc->peqX[0]) + (w->b2 * vc->peqX[1]) - (w->a1 * vc->peqY[0]) - (w->a2 * vc->peqY[1]);

        vc->peqX[1] = vc->peqX[0];
        vc->peqX[0] = x;
        vc->peqY[1] = vc->peqY[0];
        vc->peqY[0] = y;
        x           = y;
    }
    return x;
}

// notes §24: an Amp's key tracking over a number of keys past High or Low Key, as a factor of its gain
static double amp_key_track(double intensity, double keys) {
    double u = copysign(level_fraction(fabs(intensity)), intensity) * keys / AMP_KEYS;

    return (u >= 0.0) ? (1.0 + u) : pow(fmax(0.0, 1.0 + (u / AMP_FOOT)), AMP_BEND);
}

// notes §24: Amp 1 or Amp 2's gain, before its glide
static double amp_target(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1Amp * a) {
    double eg  = (a->egIntensity > 0.0) ? ((mod_source(vc, sound, (int)a->eg + 1) / 32767.0) * level_fraction(a->egIntensity)) : 0.0;
    double src = mod_source(vc, sound, (int)a->source) / 32767.0;
    double c   = level_fraction(fabs(a->intensity));
    double g   = level_fraction(a->amplitude) * eg * ((a->source == 0) ? 1.0 : ((a->intensity >= 0.0) ? (1.0 - (c * (1.0 - src))) : (1.0 - (c * src))));   // notes §24: Off leaves the gain alone

    if (vc->note > a->highKey) {
        g *= amp_key_track(a->higherIntensity, (double)vc->note - a->highKey);
    } else if (vc->note < a->lowKey) {
        g *= amp_key_track(a->lowerIntensity, (double)a->lowKey - vc->note);
    }
    g = fmin(1.0, fmax(0.0, g));
    return g * g;
}

static double osc_increment(const tZ1OscSound * o, double note, double bend, double wheel, double moved, double rate) {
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
static double scale_offset(const tZ1Sound * sound, double key) {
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
static double bend_semitones(const tZ1Sound * sound) {
    double b = sound->bend;
    double s = (b >= 0.0) ? (b * sound->bendUp) : (-b * sound->bendDown);

    return bend_step(s, (b >= 0.0) ? sound->bendStepUp : sound->bendStepDown);
}

// notes §38: a pitch past the top drops an octave, as the instrument's pitch word does
static double pitch_in_range(double hz) {
    hz = fmax(PITCH_BOTTOM_HZ, hz);

    while (hz > PITCH_TOP_HZ) {
        hz *= 0.5;
    }
    return hz;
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
    double              semitones = sloped_key(sound, o, key + scale_offset(sound, key) + (12.0 * os->octaves) + os->semitones) + glide - 60.0 + (os->cents / 100.0)   // notes §36a
                                    + bend_semitones(sound) + (sound->aftertouch * sound->atBend) + (sound->wheel * os->wheelPitch) + moved + sound->masterTune;
    double              hz        = (MIDDLE_C_HZ * pow(2.0, semitones / 12.0)) + sound->freqOffset[o];

    return 2.0 * pitch_in_range(hz) / rate;
}

// notes §72: the octaves the Pluck's or the Brass's pitch is folded up by, as a factor
static double model_fold(double increment, double rate) {
    double fold = 1.0;

    while ((increment > 0.0) && (increment * fold < 2.0 * MODEL_BOTTOM_HZ / rate)) {
        fold *= 2.0;
    }
    return fold;
}

// notes §57: the Sub's step a sample - its own tuning, key slope and modulation, and the common pitch controls
static double sub_increment(const tZ1Voice * vc, const tZ1Sound * sound, double glide, double rate) {
    double key = (double)vc->note + scale_offset(sound, (double)vc->note) + (12.0 * sound->subPitch.octaves) + sound->subPitch.semitones, at = (double)sound->subPitch.key;   // notes §36a
    double sloped    = (key < at) ? (at + ((key - at) * sound->subPitch.lower / 50.0)) : (at + ((key - at) * sound->subPitch.higher / 50.0));
    double semitones = sloped + glide - 60.0 + (sound->subPitch.cents / 100.0)
                       + bend_semitones(sound) + (sound->aftertouch * sound->atBend) + vc->subSemis + vc->randomSemis + vc->unisonSemis + sound->masterTune;
    double hz        = (MIDDLE_C_HZ * pow(2.0, semitones / 12.0)) + sound->subPitch.freqOffset;

    return 2.0 * pitch_in_range(hz) / rate;
}

// voices notes §12: seconds from one pitch to the next, whatever the interval
static double glide_seconds(double time) {
    return GLIDE_AT_64 * pow(2.0, (time - 64.0) / GLIDE_DOUBLING);
}

// notes §40b: the Time moved by its Time Mod, toward 0 or toward 99
static double porta_time(const tZ1Sound * sound, tZ1Voice * pick, double velocity) {
    double time = sound->portaTime;

    if (sound->portaMod.source != 0) {
        double was = pick->velocity;
        double a;

        pick->velocity = velocity;   // the note's own, before the voice takes it
        a              = fmax(-1.0, fmin(1.0, (sound->portaMod.intensity / 99.0) * (mod_source(pick, sound, sound->portaMod.source) / 32767.0)));
        pick->velocity = was;
        time          += a * ((a >= 0.0) ? (99.0 - time) : time);
    }
    return time;
}

// notes §40, §40b: the portamento's Time, moved by velocity, in seconds whatever the interval
static double porta_seconds(const tZ1Sound * sound, double time, double velocity) {
    static const double kMs[][2] = {{0, 0}, {10, 110}, {20, 330}, {35, 620}, {45, 810}, {60, 1470}, {75, 2840}, {89, 4300}, {99, 4950}};
    double              c        = sound->portaVelocity / 99.0;
    double              w        = (c >= 0.0) ? (1.0 - (velocity * velocity)) : (velocity * velocity);
    double              p        = time - (fabs(c) * 49.5 * w);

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
    double note = (double)vc->note + glide_heard(vc, sound) + vc->randomSemis + vc->unisonSemis;

    for (int o = 0; o < Z1_OSCS; o++) {
        vc->increment[o] = (o < 2) ? prophecy_increment(sound, o, (double)vc->note, glide_heard(vc, sound), vc->lfoSemis[o] + vc->pitchSemis[o] + vc->randomSemis + vc->unisonSemis, rate)
                                   : osc_increment(&sound->osc[o], note, sound->bend, sound->wheel, vc->lfoSemis[o] + sound->masterTune, rate);
    }

    vc->subIncrement = sub_increment(vc, sound, glide_heard(vc, sound), rate);
}

static void lfo_restart(tZ1Voice * vc, const tZ1Sound * sound) {
    vc->lfoAge = 0.0;

    for (int l = 0; l < Z1_LFOS; l++) {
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
            vc->lfoHeld[l] = synthlib_next_random(&vc->noiseSeed);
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
        double seconds = porta_seconds(sound, porta_time(sound, pick, velocity), velocity);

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

// notes §42a: the Retrigger Controller at or past its Threshold, with the new note's velocity
static bool retrigger_controller(tZ1Voices * v, const tZ1Sound * sound, float velocity) {
    if (sound->retrigSource == 0) {
        return false;
    }
    double was = v->voice[0].velocity;
    double c;

    v->voice[0].velocity = velocity;
    c                    = mod_source(&v->voice[0], sound, (int)sound->retrigSource) * 127.0 / 32767.0;
    v->voice[0].velocity = was;
    return c >= sound->retrigThreshold - 1e-9;
}

// notes §42, §42a: whether a note played over a held one restarts the envelopes
static bool retriggers(tZ1Voices * v, const tZ1Sound * sound, float velocity) {
    int  vel  = (int)lroundf(velocity * 127.0f);
    bool flip = retrigger_controller(v, sound, velocity);

    if (sound->legato) {
        return false;
    }

    if (sound->triggerMode == 1) {
        return flip;
    }

    if (sound->triggerMode == 2) {
        return sound->thresholdBelow ? (vel <= (int)sound->thresholdVelocity) : (vel >= (int)sound->thresholdVelocity);
    }
    return !flip;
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
// notes §59: voice k of n, detuned upward from the note: the top voice by Detune, each below it by half as much, the first on the note
static double unison_semis(const tZ1Sound * sound, uint32_t k, uint32_t n) {
    return ((n < 2) || (k == 0)) ? 0.0 : (sound->unisonDetune / 100.0) * pow(2.0, -(double)(n - 1 - k));
}

// notes §59: the voices a new note takes - the program's count, or under Dynamic the voice limit shared among the keys down
static uint32_t unison_count(const tZ1Voices * v, const tZ1Sound * sound, uint8_t note) {
    uint32_t n = (sound->unison > 1) ? sound->unison : 1;

    if ((n > 1) && sound->unisonDynamic && !sound->mono) {   // notes §59b: the free voices, at least one
        uint32_t free = 0;

        for (uint32_t i = 0; i < v->limit; i++) {
            free += (!v->voice[i].active || !v->voice[i].gate || (v->voice[i].note == note)) ? 1 : 0;
        }

        n = (free < n) ? ((free > 0) ? free : 1) : n;
    }
    return n;
}

// notes §59b: a voice let go first, oldest first; else the oldest key's most detuned voice, keeping each key's last
// voice while another key has more than one
static tZ1Voice * steal_voice(tZ1Voices * v) {
    uint32_t   count[128] = {0};
    uint64_t   since[128] = {0};
    bool       more       = false;
    tZ1Voice * pick       = NULL;
    uint64_t   best[4]    = {0};

    for (uint32_t i = 0; i < v->limit; i++) {
        const tZ1Voice * vc = &v->voice[i];

        if (vc->active && vc->gate) {
            uint8_t k = vc->note & 0x7F;

            since[k] = (count[k] == 0) ? vc->started : ((vc->started < since[k]) ? vc->started : since[k]);
            count[k]++;
            more     = more || (count[k] > 1);
        }
    }

    for (uint32_t i = 0; i < v->limit; i++) {
        tZ1Voice * vc     = &v->voice[i];
        bool       held   = vc->active && vc->gate;
        uint64_t   key[4] = {
            held ? 1u : 0u,                              (held && more && (count[vc->note & 0x7F] == 1)) ? 1u : 0u,
            held ? since[vc->note & 0x7F] : vc->started, (uint64_t)(Z1_MAX_VOICES - vc->unisonK)
        };
        bool       less   = (pick == NULL);

        for (int j = 0; (j < 4) && !less; j++) {
            if (key[j] != best[j]) {
                less = key[j] < best[j];
                break;
            }
        }

        if (less) {
            pick = vc;
            memcpy(best, key, sizeof(best));
        }
    }

    return pick;
}

// notes §59: a unison voice past the first starts its Standard and sub oscillators at a random phase, as the Z1's do
static void unison_phase(tZ1Voices * v, tZ1Voice * vc, uint32_t k) {
    if (k == 0) {
        return;
    }
    tZ1StdOsc * s[2] = {&vc->std, &vc->std2};

    for (int o = 0; o < 2; o++) {
        v->unisonSeed = (v->unisonSeed * 1664525u) + 1013904223u;
        s[o]->phase   = (int32_t)v->unisonSeed;
        s[o]->fphase  = (double)s[o]->phase / 2147483648.0;
        vc->phase[o]  = (s[o]->fphase + 1.0) * 0.5;
    }

    v->unisonSeed  = (v->unisonSeed * 1664525u) + 1013904223u;
    vc->sub.phase  = (int32_t)v->unisonSeed;
    vc->sub.fphase = (double)vc->sub.phase / 2147483648.0;
}

// notes §11: a note's second, fourth and sixth unison voices play the noise of the one before, a little late
static void share_noise(const tZ1Voices * v, tZ1Voice * vc, const tZ1Voice * before, uint32_t k) {
    if ((k & 1u) && (before != NULL)) {
        vc->whiteSeed = before->whiteSeed;
        vc->whiteAt   = before->whiteAt;
        vc->whiteLag  = (uint32_t)lround(fmin(Z1_WHITE_KEPT - 1, NOISE_LAG * v->rate));
        memcpy(vc->white, before->white, sizeof(vc->white));
        return;
    }
    vc->whiteLag  = 0;
    vc->whiteSeed = vc->whiteSeed ? vc->whiteSeed : (uint32_t)(((v->clock + 1) * 2654435761u) | 1u);
}

static void models_from_silence(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc, uint32_t k);
static void oscs_restart(tZ1Voices * v, tZ1Voice * vc, uint32_t k);
static void oscs_run_on(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc);
static void models_strike(const tZ1Sound * sound, tZ1Voice * vc, bool fromSilence, double rate);
static void voice_gate_on(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc, bool fromSilence);

static void mono_voice(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc, uint8_t note, float velocity, bool retrigger, uint32_t k, uint32_t n) {
    bool over    = vc->active && vc->gate;
    bool restart = !over || retrigger;
    bool silent  = voice_silent(vc);         // notes §46

    v->monoVelocity = velocity;

    if (k == 0) {
        random_pitch(v, sound, vc);
    } else {
        vc->randomSemis = v->voice[0].randomSemis;   // notes §59: the unison voices share the note's Random Pitch
    }
    vc->active      = true;
    vc->gate        = true;
    share_noise(v, vc, (k > 0) ? (vc - 1) : NULL, k);
    start_glide(v, sound, vc, note, over, velocity);   // notes §12a: from the note it was on, so before taking the new one
    vc->note        = note;

    if (restart) {
        vc->velocity = velocity;

        if (silent) {
            models_from_silence(v, sound, vc, k);
        } else if (sound->oscReset) {   // notes §70
            oscs_restart(v, vc, k);
        }
    }
    vc->unisonSemis = unison_semis(sound, k, n);
    set_pitch(vc, sound, v->rate);

    if (restart && silent) {
        oscs_run_on(v, sound, vc);   // notes §71
    }

    if (restart) {   // notes §68: struck and gated as a poly note is
        models_strike(sound, vc, silent, v->rate);
        voice_gate_on(v, sound, vc, silent);
    }
}

// notes §42, §59: the one key on the first voice, or on every unison voice
static void mono_play(tZ1Voices * v, const tZ1Sound * sound, uint8_t note, float velocity, bool retrigger) {
    uint32_t n = unison_count(v, sound, note);

    for (uint32_t k = 0; k < n; k++) {
        mono_voice(v, sound, &v->voice[k], note, velocity, retrigger, k, n);
    }
}

// A key let go: the envelopes release, except a one-shot's (pzEnvelope notes §9)
static void let_go(const tZ1Sound * sound, tZ1Voice * voice) {
    voice->gate = false;

    if (!sound->oneShot) {
        pz_eg_gate(&voice->amp, NULL, false);
        modulators_gate(voice, sound, false);

        for (int e = 0; e < Z1_MOD_ENVS; e++) {
            pz_env_gate(&voice->env[e], false);
        }
    }
}

static int32_t run_word(int32_t phase, double step, double samples) {
    double moved = fmod(step * samples, 4294967296.0);

    return (int32_t)((uint32_t)phase + (uint32_t)(uint64_t)moved);
}

// notes §71: the Standard oscillators and the Sub ran on through the silence, at the note's pitch
static void oscs_run_on(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc) {
    double      samples = v->now - (vc->ranSince ? vc->ranTo : v->arrivedAt);
    tZ1StdOsc * s[2]    = {&vc->std, &vc->std2};

    if (sound->oscReset || (samples <= 0.0)) {
        return;
    }

    for (int o = 0; o < 2; o++) {
        s[o]->phase  = run_word(s[o]->phase, lround(fmin(fmax(vc->increment[o] * 2147483648.0, 1.0), 2147483647.0)), samples);
        s[o]->fphase = s[o]->phase / 2147483648.0;
        vc->phase[o] = (s[o]->fphase + 1.0) * 0.5;
    }

    vc->sub.phase  = run_word(vc->sub.phase, pz_sub_osc_words(&sound->sub, vc->subIncrement).inc, samples);
    vc->sub.fphase = vc->sub.phase / 2147483648.0;
}

// notes §75
enum {
    MODEL_COMB  = 1 << 0,  // and 1 << 1, one to an oscillator
    MODEL_REED  = 1 << 2,
    MODEL_PLUCK = 1 << 3,
    MODEL_BOWED = 1 << 4
};

static uint8_t models_of(const tZ1Sound * sound) {
    return (uint8_t)((sound->combOn[0] ? MODEL_COMB : 0) | (sound->combOn[1] ? (MODEL_COMB << 1) : 0) | (sound->reedOn ? MODEL_REED : 0)
                     | (sound->pluckOn ? MODEL_PLUCK : 0) | (sound->bowedOn ? MODEL_BOWED : 0));
}

// notes §8, §68: what a voice starting from silence starts afresh; a sounding voice's run on
static void models_from_silence(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc, uint32_t k) {
    memset(vc->cleanHist, 0, sizeof(vc->cleanHist));   // notes §17: a moved wave starts its filter clean

    if (sound->oscReset || !vc->ranSince) {   // notes §71: from the arrival's phases; §70: Osc Reset, every time
        pz_sub_osc_reset(&vc->sub);           // before unison_phase, which may move it
        vc->sub.phase  = v->subStart;         // notes §67
        vc->sub.fphase = v->subStart / 2147483648.0;
        memset(vc->phase, 0, sizeof(vc->phase));
        z1_std_osc_reset(&vc->std);
        z1_std_osc_reset(&vc->std2);
        unison_phase(v, vc, k);
    }
    z1_mod_osc_reset(&vc->mod[0]);
    z1_reson_osc_reset(&vc->reson[0]);
    z1_reson_osc_reset(&vc->reson[1]);
    z1_organ_osc_start(&vc->organ[0], &v->organSeed);
    z1_organ_osc_start(&vc->organ[1], &v->organSeed);
    z1_epiano_osc_reset(&vc->epiano[0]);
    z1_epiano_osc_reset(&vc->epiano[1]);
    z1_mod_osc_reset(&vc->mod[1]);
    vc->lastFiltered = 0.0;
    vc->lastF1       = 0.0;
    vc->lastF2       = 0.0;
    vc->mixReached   = false;   // notes §76

    for (int o = 0; o < 2; o++) {   // vpmOsc notes §9
        v->vpmSeed = (v->vpmSeed * 1664525u) + 1013904223u;
        z1_vpm_osc_start(&vc->vpm[o], v->vpmSeed);
    }

    vc->vpmOther     = 0.0;
    vc->crossOther   = 0.0;

    // notes §75: only what has run since it was last cleared
    if (vc->modelsRan & MODEL_REED) {
        z1_reed_osc_reset(&vc->reed);
    }

    if (vc->modelsRan & MODEL_PLUCK) {   // pluckOsc notes §3: a sounding string is struck again, not cleared
        z1_pluck_osc_reset(&vc->pluck);
    }

    if (vc->modelsRan & MODEL_BOWED) {   // z1BowedOsc notes §2: likewise bowed on
        z1_bowed_osc_reset(&vc->bowed);
    }

    for (int c = 0; c < 2; c++) {   // combOsc notes §7: a voice from silence starts with empty lines
        if (vc->modelsRan & (MODEL_COMB << c)) {
            z1_comb_osc_reset(&vc->comb[c]);
        }
    }

    vc->modelsRan = 0;
}

// notes §70: whether Osc Reset moves oscillator o's phase - the branches of render_sub_block's, in their order
static bool phase_restarts(const tZ1Sound * sound, int o) {
    bool one = sound->brassOn || sound->pluckOn || sound->reedOn || sound->bowedOn;

    if ((o < 2) && (sound->modOn[o] || sound->organOn[o])) {
        return true;
    }

    if ((o < 2) && ((sound->epianoOn[o] && !((o == 1) && one)) || sound->resonOn[o])) {
        return false;
    }

    if ((o < 2) && sound->vpmOn[o]) {
        return true;
    }

    if ((o < 2) && one) {   // OSC 2 silent, OSC 1 a physical model
        return false;
    }
    return !((o < 2) && sound->combOn[o]);
}

// notes §70: Osc Reset - a sounding voice's oscillator phases back to where a voice from silence starts them, the
// measured random starts included; levels, glides and the low-pass's history run on, and the declicks take out the jump
static void oscs_restart(tZ1Voices * v, tZ1Voice * vc, uint32_t k) {
    memset(vc->phase, 0, sizeof(vc->phase));
    z1_std_osc_restart(&vc->std);
    z1_std_osc_restart(&vc->std2);
    vc->sub.phase  = v->subStart;   // notes §67
    vc->sub.fphase = v->subStart / 2147483648.0;
    unison_phase(v, vc, k);
    z1_mod_osc_restart(&vc->mod[0]);
    z1_mod_osc_restart(&vc->mod[1]);
    z1_organ_osc_restart(&vc->organ[0], &v->organSeed);
    z1_organ_osc_restart(&vc->organ[1], &v->organSeed);

    for (int o = 0; o < 2; o++) {   // vpmOsc notes §9
        v->vpmSeed = (v->vpmSeed * 1664525u) + 1013904223u;
        z1_vpm_osc_restart(&vc->vpm[o], v->vpmSeed);
    }

    vc->vpmOther   = 0.0;
    vc->crossOther = 0.0;
    vc->oscRestart = true;
}

// notes §68: the physical models' strike, once the note's pitch is set
static void models_strike(const tZ1Sound * sound, tZ1Voice * vc, bool fromSilence, double rate) {
    vc->reedTicks  = 0.0;   // reedOsc notes §9: the first words land as the note starts
    vc->pluckTicks = 0.0;   // pluckOsc notes §11
    z1_pluck_osc_strike(&vc->pluck);

    for (int c = 0; c < 2; c++) {
        z1_comb_osc_trigger(&vc->comb[c]);   // combOsc notes §13

        if (sound->organOn[c] && (sound->organ[c].multi || fromSilence)) {   // z1OrganOsc notes §3
            z1_organ_osc_strike(&vc->organ[c]);
        }

        if (sound->epianoOn[c]) {   // z1EPianoOsc notes §2
            z1_epiano_osc_strike(&vc->epiano[c]);
        }
    }

    if (sound->brassOn) {   // brassOsc notes §6: the bore keeps what the last note left
        if (!vc->brass.primed) {
            z1_brass_osc_reset(&vc->brass);
        }
        z1_brass_osc_start(&vc->brass, &sound->brass, model_fold(vc->increment[0], rate) * vc->increment[0] * pow(2.0, -bend_semitones(sound) / 12.0));
    }
}

// notes §68: the envelopes and LFOs of a note that (re)starts
static void voice_gate_on(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * vc, bool fromSilence) {
    vc->started   = ++v->clock;
    vc->noiseSeed = vc->noiseSeed ? vc->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
    lfo_restart(vc, sound);
    modulators_gate(vc, sound, true);
    modulators_advance(vc, sound, 0.0);
    pz_eg_gate(&vc->amp, &v->ampShape, true);

    for (int e = 0; e < Z1_MOD_ENVS; e++) {
        pz_env_gate(&vc->env[e], true);
    }

    if (fromSilence) {
        z1_filter_reset(&vc->filter);    // a voice starting from silence starts with a quiet filter
        z1_filter_reset(&vc->filter2);
        reset_more_filters(vc);
        memset(vc->ampGain, 0, sizeof(vc->ampGain));
        vc->ampOpen = true;
    }
}

// notes §65, §59: one voice of a poly note, the k-th of its n unison voices; first and before are its first and the one before
static void poly_voice(tZ1Voices * v, const tZ1Sound * sound, tZ1Voice * pick, const tZ1Voice * first, const tZ1Voice * before, uint8_t note, float velocity, uint32_t k, uint32_t n) {
    bool fromSilence = voice_silent(pick);   // notes §46: before this note wakes it

    pick->active      = true;
    pick->gate        = true;
    share_noise(v, pick, before, k);
    start_glide(v, sound, pick, note, false, velocity);
    pick->note        = note;    // notes §12a: after the glide has read the note it was on
    pick->velocity    = velocity;

    if (fromSilence) {
        models_from_silence(v, sound, pick, k);
    } else if (sound->oscReset) {   // notes §70
        oscs_restart(v, pick, k);
    }

    if (k == 0) {
        random_pitch(v, sound, pick);
    } else {
        pick->randomSemis = first->randomSemis;   // notes §59
    }
    pick->unisonSemis = unison_semis(sound, k, n);
    pick->unisonK     = k;
    set_pitch(pick, sound, v->rate);

    if (fromSilence) {
        oscs_run_on(v, sound, pick);   // notes §71
    }
    models_strike(sound, pick, fromSilence, v->rate);
    voice_gate_on(v, sound, pick, fromSilence);
}

void z1_voices_note_on(tZ1Voices * v, const tZ1Sound * sound, uint8_t note, float velocity) {
    bool silent = true;

    v->pedalled[note & 0x7F] = false;

    bool held   = false;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        silent = silent && !v->voice[i].active;
        held   = held || v->voice[i].gate;
    }

    for (uint32_t i = 0; (i < Z1_MAX_VOICES) && !held; i++) {   // notes §58: by Timbre, the first key restarts every voice's LFO
        for (int l = 0; l < Z1_MOD_LFOS; l++) {
            if (sound->modLfo[l].keySync == 1) {
                z1_mod_lfo_sync(&v->voice[i].modLfo[l]);
            }
        }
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
            mono_play(v, sound, target, velocity, (v->heldCount == 1) || retriggers(v, sound, velocity));
        }
        return;
    }
    v->heldCount = 0;

    // notes §65, §59: Piano restarts the key's own voices, Stack lets them go and takes others; else free voices; else the oldest
    uint32_t   n   = unison_count(v, sound, note);
    uint32_t   own = 0;
    tZ1Voice * keep[Z1_MAX_VOICES];
    tZ1Voice * first = NULL, * before = NULL;

    n            = (n < v->limit) ? n : v->limit;

    for (uint32_t i = 0; i < v->limit; i++) {
        if (v->voice[i].active && (v->voice[i].note == note)) {
            if (sound->piano && (own < n)) {
                keep[own++] = &v->voice[i];
            } else if (v->voice[i].gate) {
                let_go(sound, &v->voice[i]);
            }
        }
    }

    for (uint32_t k = 0; k < n; k++) {
        tZ1Voice * pick = (k < own) ? keep[k] : NULL;

        for (uint32_t i = 0; (i < v->limit) && (pick == NULL); i++) {
            if (!v->voice[i].active) {
                pick = &v->voice[i];
            }
        }

        if (pick == NULL) {
            pick = steal_voice(v);   // notes §59b
        }
        poly_voice(v, sound, pick, first, before, note, velocity, k, n);
        first  = (first == NULL) ? pick : first;
        before = pick;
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
                mono_play(v, sound, target, v->monoVelocity, !sound->legato && (sound->triggerMode == 0) && !retrigger_controller(v, sound, v->monoVelocity));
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

// notes §64: every sounding note into its release, whatever holds it
void z1_voices_release_all(tZ1Voices * v, const tZ1Sound * sound) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (v->voice[i].active && v->voice[i].gate) {   // one already let go keeps the release it is in
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §47: what a set holds besides its voices - held keys, smoothing - carried to another set
void z1_voices_carry(tZ1Voices * to, const tZ1Voices * from) {
    const size_t at = offsetof(tZ1Voices, cutoff);

    memcpy((char *)to + at, (const char *)from + at, sizeof(*to) - at);
}

// notes §58: a program arriving starts every voice's free LFOs again from phase 0, never a MIDI-synced one; §67: and sets where the Sub starts
void z1_voices_program_arrived(tZ1Voices * v, const tZ1Sound * sound) {
    sub_start_draw(v);
    v->arrivedAt = v->now;   // notes §71

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        v->voice[i].ranSince = false;
    }

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        for (int l = 0; l < Z1_MOD_LFOS; l++) {
            if (sound->modLfo[l].syncHz > 0.0) {
                continue;
            }
            z1_mod_lfo_sync(&v->voice[i].modLfo[l]);
        }
    }
}

// notes §58: nothing sounding, but the LFOs run on
void z1_voices_idle(tZ1Voices * v, const tZ1Sound * sound, double ms) {
    v->now += ms * v->rate / 1000.0;   // notes §71

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (!v->voice[i].active) {
            lfos_advance(&v->voice[i], sound, ms, true);
        }
    }
}

void z1_voices_all_off(tZ1Voices * v) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        v->voice[i].active = false;
        v->voice[i].gate   = false;
        v->voice[i].amp    = (tPzEg){
            0
        };
        z1_filter_reset(&v->voice[i].filter);
        z1_filter_reset(&v->voice[i].filter2);
        reset_more_filters(&v->voice[i]);
        memset(&v->voice[i].ampEg, 0, sizeof(v->voice[i].ampEg));
        memset(v->voice[i].ampGain, 0, sizeof(v->voice[i].ampGain));
        memset(v->voice[i].env, 0, sizeof(v->voice[i].env));
    }
}

// voices notes §11: white noise in -1..1
static double next_white(tZ1Voice * vc) {
    vc->whiteAt            = (vc->whiteAt + 1) % Z1_WHITE_KEPT;
    vc->white[vc->whiteAt] = (float)synthlib_next_random(&vc->whiteSeed);
    return vc->white[(vc->whiteAt + Z1_WHITE_KEPT - vc->whiteLag) % Z1_WHITE_KEPT];
}

// notes §32: how much of the noise's range the oscillators that take it in hear, as a one-pole coefficient
static int32_t noise_word(const tZ1Voice * vc) {
    return (vc->noiseSet.type == 1) ? (int32_t)fmin(2147483647.0, 2.0 * vc->noiseSet.target) : 0x7FFFFFFF;
}

// notes §51: the noise generator through its own filter
static void noise_filter_set(tZ1Voice * vc, const tZ1Sound * sound) {
    const tZ1NoiseFilter * n     = &sound->noiseFilter;
    double                 steps = route_value(vc, sound, &n->mod[0]) + route_value(vc, sound, &n->mod[1]);

    z1_filter_set_noise(&vc->noiseFilter, &vc->noiseSet, n->type, sound->noiseLpf, steps, n->resonance, n->trim);
}

// notes §51: the generator runs on between notes, so a note finds its filter full; the note's own noise is not used up
static void noise_filter_fill(tZ1Voice * vc, bool fixedPoint) {
    uint32_t seed = vc->whiteSeed;

    for (int i = 0; vc->noiseCold && (i < NOISE_FILL) && (vc->noiseSet.type != 0); i++) {
        (void)z1_filter_process(&vc->noiseFilter, &vc->noiseSet, synthlib_next_random(&seed), fixedPoint);
    }

    vc->noiseCold = false;
}

static double next_noise(tZ1Voice * vc, bool fixedPoint) {
    double y = z1_filter_process(&vc->noiseFilter, &vc->noiseSet, next_white(vc), fixedPoint);

    return (vc->noiseSet.type == 0) ? (NOISE_THRU * y) : y;
}

static void filter_set(tZ1Filter * f, tZ1FilterSet * s, uint32_t type, double cutoff, double steps, double keys, double resonance, double trim) {   // notes §50
    if (type == Z1_FILTER_2BPF) {
        z1_filter_set_band(f, s, cutoff, steps, keys, resonance, trim);
    } else {
        z1_filter_set(f, s, type, cutoff, steps, keys, resonance, trim);
    }
}

// notes §31: a mixer level with its modulation, 0..99
static double mix_value(const tZ1Voice * vc, const tZ1Sound * sound, const tZ1MixLevel * m) {
    double f = level_fraction(m->level) + (copysign(level_fraction(fabs(m->intensity)), m->intensity) * (mod_source(vc, sound, m->source) / 32767.0));

    return 99.0 * fmin(1.0, fmax(0.0, f));
}

// combOsc notes §9: one of the Prophecy's mod sources as a 15-bit signed value, from what the voices have
// notes §55: the Z1's own sources
// notes §59a: a pad axis as -1..1, CC 64 its centre
static double pad_axis(double cc) {
    return fmin(1.0, fmax(-1.0, (round(cc * 127.0) - 64.0) / 63.0));   // notes §59a: a whole CC, so 64 is the rest
}

static double more_source(const tZ1Voice * vc, const tZ1Sound * sound, int source) {
    double key = ((double)vc->note - 60.0) / 60.0;
    double wheel = sound->cc[1], touch = sound->aftertouch;

    switch (source) {
        case Z1_SOURCE_NOTE_LIN:          return key;

        case Z1_SOURCE_NOTE_EXP:          return (2.0 * ((double)vc->note / 127.0) * ((double)vc->note / 127.0)) - 1.0; // notes §66: the key squared, -1 at key 0 and +1 at 127

        case Z1_SOURCE_SPLIT_HIGH:        return fmax(0.0, key);                                                        // notes §55: Note Linear above C4, 0 below

        case Z1_SOURCE_SPLIT_LOW:         return fmax(0.0, -key);                                                       // and rising below it

        case Z1_SOURCE_VELOCITY_SOFT:     return vc->velocity;                                                          // notes §63: velocity, its square and its cube

        case Z1_SOURCE_VELOCITY_MEDIUM:   return vc->velocity * vc->velocity;

        case Z1_SOURCE_VELOCITY_HARD:     return vc->velocity * vc->velocity * vc->velocity;

        case Z1_SOURCE_TOUCH_WHEEL:       return fmin(1.0, touch + wheel);

        case Z1_SOURCE_TOUCH_HALF_WHEEL:  return fmin(1.0, touch + (0.5 * wheel));

        case Z1_SOURCE_X:                 return pad_axis(sound->cc[16]);   // notes §59a: the X-Y pad, CC#16 and 17, 64 its centre

        case Z1_SOURCE_X_UP:              return fmax(0.0, pad_axis(sound->cc[16]));

        case Z1_SOURCE_X_DOWN:            return fmax(0.0, -pad_axis(sound->cc[16]));

        case Z1_SOURCE_Y:                 return pad_axis(sound->cc[17]);

        case Z1_SOURCE_Y_UP:              return fmax(0.0, pad_axis(sound->cc[17]));

        case Z1_SOURCE_Y_DOWN:            return fmax(0.0, -pad_axis(sound->cc[17]));

        case Z1_SOURCE_KNOB1:
        case Z1_SOURCE_KNOB1 + 1:
        case Z1_SOURCE_KNOB1 + 2:
        case Z1_SOURCE_KNOB1 + 3:
        case Z1_SOURCE_KNOB1 + 4:         return sound->cc[19 + (source - Z1_SOURCE_KNOB1)];   // CC#19-23

        case Z1_SOURCE_MOD_SW1:           return sound->cc[80];

        case Z1_SOURCE_MOD_SW2:           return sound->cc[81];

        case Z1_SOURCE_FOOT_SW:           return sound->cc[82];

        default:                          return 0.0;
    }
}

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

    if (source >= Z1_SOURCE_NOTE_LIN) {
        x = more_source(vc, sound, source);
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

// modOsc notes §4: an oscillator's phase, -1..1, whichever model it is
static double osc_headroom(const tZ1Sound * sound, int c) {   // notes §56: how far down an oscillator's word reaches the shapers
    return sound->resonOn[c] ? RESON_HEADROOM : ((sound->bowedOn && (c == 0)) ? Z1_BOWED_HEADROOM : ((sound->pluckOn && (c == 0)) ? Z1_PLUCK_HEADROOM : (sound->combOn[c] ? COMB_HEADROOM : ((sound->modOn[c] && (sound->mod[c].type == 0)) ? Z1_MOD_RING_HEADROOM : 1.0))));
}

// notes §74: how strongly each oscillator type reaches the other's input, against how loud it sounds
static double osc_handed(const tZ1Sound * sound, int c) {
    if (sound->modOn[c]) {
        return (sound->mod[c].type == 1) ? HANDED_CROSS : 1.0;
    }
    return sound->combOn[c] ? HANDED_COMB : (sound->vpmOn[c] ? HANDED_VPM : (sound->resonOn[c] ? HANDED_RESON : (sound->organOn[c] ? HANDED_ORGAN : (sound->epianoOn[c] ? HANDED_EPIANO : 1.0))));
}

static bool is_cross(const tZ1Sound * sound, int c) {
    return sound->modOn[c] && (sound->mod[c].type == 1);
}

// notes §56: the other oscillator as an input, at its own level - a Ring, Comb or Resonance restored from its headroom
static double other_osc(const tZ1Voice * vc, const tZ1Sound * sound, int o, const double * wave) {
    double osc1 = (is_cross(sound, 0) && is_cross(sound, 1)) ? vc->crossOther : wave[0];   // notes §74: two Cross oscillators each hear the other a sample late

    return ((o == 0) ? vc->vpmOther : osc1) * osc_headroom(sound, 1 - o) * osc_handed(sound, 1 - o);
}

// vpmOsc notes §10: the modulator's input - the other oscillator, the Sub, or a filter's last sample
static double vpm_input(const tZ1Voice * vc, const tZ1Sound * sound, int o, const double * wave, double sub) {
    switch ((int)lround(sound->vpm[o].modulatorWave)) {
        case 5:  return sub;

        case 6:  return vc->lastF1;

        case 7:  return vc->lastF2;

        default: return other_osc(vc, sound, o, wave);
    }
}

static double osc_phase(const tZ1Voice * vc, const tZ1Sound * sound, int o, bool fixed) {
    if (sound->vpmOn[o]) {
        return fixed ? (vc->vpm[o].carrierPhase / 2147483648.0) : vc->vpm[o].fcarrierPhase;
    }

    if (sound->combOn[o]) {
        return fixed ? (vc->comb[o].phase / 2147483648.0) : vc->comb[o].fphase;
    }

    if (sound->modOn[o]) {   // notes §61: a Sync, Cross or Ring oscillator's own phase, never the Standard one it does not run
        const tZ1ModOsc * m    = &vc->mod[o];
        int               type = sound->mod[o].type;

        if (fixed) {
            return ((type == 2) ? m->syncPhase : ((type == 1) ? m->crossPhase : m->ringPhase)) / 2147483648.0;
        }
        return (type == 2) ? m->fsyncPhase : ((type == 1) ? m->fcrossPhase : m->fringPhase);
    }
    const tZ1StdOsc * s = (o == 0) ? &vc->std : &vc->std2;

    return fixed ? (s->phase / 2147483648.0) : s->fphase;
}

// notes §50: Filter 1 (k 0) or Filter 2, a 2 Band Pass its two bands together
static double filter_both(tZ1Voice * vc, const tZ1Sound * sound, int k, double x, bool fixedPoint) {
    double y     = z1_filter_process(k ? &vc->filter2 : &vc->filter, k ? &vc->filter2Set : &vc->filterSet, x, fixedPoint);

    if ((k ? sound->filter2Type : sound->filterType) != Z1_FILTER_2BPF) {
        return y;
    }
    double level = ((k == 1) && (sound->filterType != Z1_FILTER_2BPF)) ? (Z1_BAND_LEVEL / 2.0) : Z1_BAND_LEVEL;

    return level * (y + z1_filter_process(&vc->bandFilter[k], &vc->bandSet[k], x, fixedPoint));
}

// notes §76: true while a level has somewhere to go; one that is nearly there arrives, and all do at once from silence
static bool mix_levels_glide(tZ1Voice * vc, const double to[2][kZ1MixInputs]) {
    bool glides = false;

    for (int o = 0; o < 2; o++) {
        for (int k = 0; k < kZ1MixInputs; k++) {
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

static void render_sub_block(tZ1Voices * v, const tZ1Sound * sound, double cutoff, double res, const tPzEgShape * amp, const tPzEnvShape * mods,
                             float * out, uint32_t frames, double gain) {
    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        tZ1Voice * vc = &v->voice[i];

        if (!vc->active) {
            lfos_advance(vc, sound, 1000.0 * frames / v->rate, true);   // notes §58
            continue;
        }
        vc->modelsRan |= models_of(sound);   // notes §75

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
            moved += vc->env[e].level * sound->env[e].amount * ENV_TO_CUTOFF * synthlib_velocity_level(vc->velocity, sound->env[e].velocity);
        }

        vc->filterTicks -= frames * 48000.0 / v->rate;

        if ((vc->filterTicks <= 0.0) || !vc->filter.primed || !vc->filter2.primed) {                                                                                                                                               // notes §23
            vc->filterTicks += FILTER_TICK;
            filter_set(&vc->filter, &vc->filterSet, sound->filterType, cutoff + moved, filter_steps(vc, sound, &sound->filter1Mod), filter_keys(vc, sound, &sound->filter1Mod),
                       resonance_moved(vc, sound, &sound->filter1Mod, res + (sound->wheel * sound->wheelResonance)), sound->filterTrim);       // filter notes §2
            filter_set(&vc->filter2, &vc->filter2Set, sound->filter2Type, sound->filter2Cutoff, filter_steps(vc, sound, &sound->filter2Mod), filter_keys(vc, sound, &sound->filter2Mod),
                       resonance_moved(vc, sound, &sound->filter2Mod, sound->filter2Resonance), sound->filter2Trim);

            for (int k = 0; k < 2; k++) {   // notes §50
                const tZ1FilterBand * b = &sound->band2[k];

                if ((k ? sound->filter2Type : sound->filterType) == Z1_FILTER_2BPF) {
                    tZ1FilterMod bm = band_mod(k ? &sound->filter2Mod : &sound->filter1Mod, b);

                    z1_filter_set_band(&vc->bandFilter[k], &vc->bandSet[k], b->cutoff, filter_steps(vc, sound, &bm), filter_keys(vc, sound, &bm), resonance_moved(vc, sound, &bm, b->resonance), b->trim);
                }
            }

            noise_filter_set(vc, sound);   // notes §51
            noise_filter_fill(vc, v->fixedPoint);

            for (int k = 0; k < 2; k++) {   // notes §24
                vc->ampTarget[k] = amp_target(vc, sound, &sound->amp[k]);
                vc->ampGain[k]   = vc->ampOpen ? vc->ampTarget[k] : vc->ampGain[k];
                vc->ampStep[k]   = (vc->ampTarget[k] - vc->ampGain[k]) / AMP_GLIDE;
            }

            vc->ampOpen = false;
        }
        // notes §19: each mixer level moved by the wheel, Env 2, Env 3 and the LFOs
        const double    source[Z1_LEVEL_ROUTES] = {sound->wheel, vc->env[0].level * synthlib_velocity_level(vc->velocity, sound->env[0].velocity), vc->env[1].level * synthlib_velocity_level(vc->velocity, sound->env[1].velocity), LFO_TO_LEVEL * vc->lfoValue[0], LFO_TO_LEVEL * vc->lfoValue[1]};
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
            stretch[o]  = pz_osc_stretch(vc->increment[o], sound->osc[o].soften);
            oscLevel[o] = slot[o];
        }

        const tZ1MixLevel(*mx)[2] = sound->mix;   // notes §31

        double          on[4]       = {0.0};      // notes §53

        for (int k = 0; k < 4; k++) {
            on[k] = sound->mixOn[k] ? 1.0 : 0.0;
        }

        double          mixTo[2][kZ1MixInputs];   // notes §76; [0] Output1, [1] Output2 (notes §24, Filter 2's input)

        for (int out2 = 0; out2 < 2; out2++) {
            mixTo[out2][eZ1MixOsc1]     = on[0] * mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc1][out2]));
            mixTo[out2][eZ1MixOsc2]     = on[1] * mixer_level(mix_value(vc, sound, &mx[eZ1MixOsc2][out2]));
            mixTo[out2][eZ1MixSub]      = on[2] * sub_level(mix_value(vc, sound, &mx[eZ1MixSub][out2]));
            mixTo[out2][eZ1MixNoise]    = on[3] * mixer_level(mix_value(vc, sound, &mx[eZ1MixNoise][out2]));
            mixTo[out2][eZ1MixFeedback] = feedback_level(mix_value(vc, sound, &mx[eZ1MixFeedback][out2]));
        }

        const bool      mixGlides   = mix_levels_glide(vc, mixTo);
        const double *  level       = vc->mixLevel[0];
        const double *  level2      = vc->mixLevel[1];

        tShaperWords    shapers[2]  = {shaper_words(vc, sound, &sound->shaper[0]), shaper_words(vc, sound, &sound->shaper[1])};
        tStageWords     stage       = stage_words(vc, sound, v->rate);

        tPzSubOscWords  subWords    = pz_sub_osc_words(&sound->sub, vc->subIncrement);             // notes §57
        tZ1SubOscWords  subEdges    = z1_sub_osc_words(&subWords, v->rate);
        bool            subRuns     = (mixTo[0][eZ1MixSub] > 0.0) || (mixTo[1][eZ1MixSub] > 0.0) || (level[eZ1MixSub] > 0.0) || (level2[eZ1MixSub] > 0.0) || (sound->modOn[0] && (sound->mod[0].input == 3)) || (sound->modOn[1] && (sound->mod[1].input == 3))
                                      || (sound->resonOn[0] && (sound->reson[0].input == 1)) || (sound->resonOn[1] && (sound->reson[1].input == 1))
                                      || (sound->combOn[0] && (sound->comb[0].input == 1)) || (sound->combOn[1] && (sound->comb[1].input == 1));

        tZ1StdOscSound  std         = sound->std;

        std.waveForm     = round(std.waveForm + vc->formShift);                   // notes §25
        tZ1StdOscWords  stdWords    = z1_std_osc_words(&std, vc->increment[0]);   // stdOsc notes §2
        tZ1StdOscWords  stdQuarter  = stdWords;                                   // stdOsc notes §5: the same words at four times the rate

        stdQuarter.inc  /= CLEAN_FACTOR;

        tZ1StdOscSound  std2        = sound->std2;                                   // notes §33: OSC 2, the same block

        std2.waveForm    = round(std2.waveForm + vc->formShift2);
        tZ1StdOscWords  std2Words   = z1_std_osc_words(&std2, vc->increment[1]);
        tZ1StdOscWords  std2Quarter = std2Words;

        std2Quarter.inc /= CLEAN_FACTOR;

        tZ1CombOscWords combWords[2];

        for (int c = 0; c < 2; c++) {   // combOsc notes §9
            const tZ1CombOscSound * cs = &sound->comb[c];

            if (sound->combOn[c]) {
                tZ1CombOscMods cm = {
                    mod_source(vc, sound, cs->levelSource), {mod_source(vc, sound, cs->feedbackSource[0]), mod_source(vc, sound, cs->feedbackSource[1])},
                    mod_source(vc, sound, cs->highDampSource)
                };

                combWords[c] = z1_comb_osc_words(cs, fmax(vc->increment[c], 2.0 * COMB_BOTTOM_HZ / v->rate), v->rate, &cm);   // notes §72
            }
        }

        vc->reedTicks   -= sound->reedOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->reedOn && (vc->reedTicks <= 0.0)) {   // reedOsc notes §9, §5: the taps follow the note without its modulation
            vc->reedTicks += FILTER_TICK;
            const tZ1ReedOscSound * rs   = &sound->reed;
            tZ1ReedOscMods          rm   = {
                mod_source(vc, sound, rs->pressureEg),     mod_source(vc, sound, rs->pressureEgModSource), mod_source(vc,  sound,  rs->pressureLfo),
                mod_source(vc, sound, rs->pressureSource), mod_source(vc, sound, rs->reedSource),          smooth_bend(vc, sound),
                mod_source(vc, sound, rs->pressureSource2)
            };
            double                  base = prophecy_increment(sound, 0, (double)vc->note, glide_heard(vc, sound),
                                                              vc->randomSemis + vc->unisonSemis - bend_semitones(sound), v->rate);      // reedOsc notes §5

            vc->reedWords  = z1_reed_osc_words(&vc->reed, rs, base, vc->increment[0], &rm, noise_word(vc));
        }
        vc->pluckTicks  -= sound->pluckOn ? (frames * 48000.0 / v->rate) : 0.0;

        if (sound->pluckOn && (vc->pluckTicks <= 0.0)) {   // pluckOsc notes §2, §11: held a tick, the EGs read where the tick ends
            const tZ1PluckOscSound * ps    = &sound->pluck;
            double                   ahead = (FILTER_TICK - (frames * 48000.0 / v->rate)) / 48.0;

            vc->pluckTicks += FILTER_TICK;
            vc->pluckWords  = z1_pluck_osc_words(ps, model_fold(vc->increment[0], v->rate) * vc->increment[0], vc->note, vc->velocity, vc->gate, source_ahead(vc, sound, ps->positionSource, ahead),
                                                 source_ahead(vc, sound, ps->lossSource, ahead), source_ahead(vc, sound, ps->inharmonicitySource, ahead),
                                                 source_ahead(vc, sound, ps->harmonicsSource, ahead), noise_word(vc));
        }
        tZ1BrassOscWords  brassWords;

        if (sound->brassOn) {   // brassOsc notes §2
            const tZ1BrassOscSound * bs   = &sound->brass;
            tZ1BrassOscMods          bm   = {
                mod_source(vc, sound, bs->pressureEg),     mod_source(vc, sound, bs->pressureEgModSource), mod_source(vc,  sound,  bs->pressureLfo),
                mod_source(vc, sound, bs->pressureSource), mod_source(vc, sound, bs->lipSource),           smooth_bend(vc, sound),
                mod_source(vc, sound, bs->pressureSource2)
            };

            double                   fold = model_fold(vc->increment[0], v->rate);   // notes §72

            brassWords = z1_brass_osc_words(&vc->brass, bs, fold * vc->increment[0], fold * vc->increment[0] * pow(2.0, -bend_semitones(sound) / 12.0), &bm, noise_word(vc));
        } else {
            vc->brass.primed = false;
        }
        tZ1VpmOscWords    vpmWords[2];

        for (int c = 0; c < 2; c++) {   // vpmOsc notes §4: the modulators by source number
            const tZ1VpmOscSound * vs   = &sound->vpm[c];
            tZ1VpmOscMods          m    = {
                mod_source(vc, sound, vs->carrierEg),       mod_source(vc, sound, vs->carrierSource), mod_source(vc, sound, vs->shapeLfo),
                mod_source(vc, sound, vs->shapeSource),     mod_source(vc, sound, vs->pitchSource),   mod_source(vc, sound, vs->modulatorEg),
                mod_source(vc, sound, vs->modulatorSource),
                mod_source(vc, sound, vs->carrierSource2),  mod_source(vc, sound, vs->shapeSource2),  mod_source(vc, sound, vs->pitchSource2),
                mod_source(vc, sound, vs->modulatorSource2)
            };
            double                 note = 60.0 + (12.0 * log2(vc->increment[c] * v->rate / (2.0 * MIDDLE_C_HZ)));

            vpmWords[c] = z1_vpm_osc_words(vs, vc->increment[c], note, &m);
        }

        tZ1ModOscWords    modWords[2];
        tZ1ResonOscWords  resonWords[2];
        tZ1OrganOscWords  organWords[2];

        for (int c = 0; c < 2; c++) {   // z1OrganOsc notes §1
            const tZ1OrganOscSound * os = &sound->organ[c];

            if (sound->organOn[c]) {
                int32_t lm[Z1_ORGAN_BARS];

                for (int b = 0; b < Z1_ORGAN_BARS; b++) {
                    lm[b] = mod_source(vc, sound, os->bar[b].levelSource);
                }

                organWords[c] = z1_organ_osc_words(os, vc->increment[c], v->rate, lm, mod_source(vc, sound, os->percussionSource));
            }
        }

        tZ1EPianoOscWords epianoWords[2];

        for (int c = 0; c < 2; c++) {   // z1EPianoOsc notes §1
            if (sound->epianoOn[c]) {
                const tZ1EPianoOscSound * es = &sound->epiano[c];

                epianoWords[c] = z1_epiano_osc_words(es, vc->increment[c], v->rate, vc->velocity, vc->gate, mod_source(vc, sound, es->pickupSource));
            }
        }

        tZ1BowedOscWords  bowedWords;

        if (sound->bowedOn) {   // z1BowedOsc notes §2
            const tZ1BowedOscSound * bs = &sound->bowed;
            tZ1BowedOscMods          bm = {
                mod_source(vc, sound, bs->speedEg),       {mod_source(vc, sound, bs->speedSource[0]), mod_source(vc, sound, bs->speedSource[1])},
                mod_source(vc, sound, bs->pressureEg),    mod_source(vc, sound, bs->pressureSource), mod_source(vc, sound, bs->positionSource),
                mod_source(vc, sound, bs->dampingSource), mod_source(vc, sound, bs->dispersionSource), mod_source(vc, sound, bs->reflectionSource)
            };

            bowedWords = z1_bowed_osc_words(&vc->bowed, bs, vc->increment[0], v->rate, vc->note, &bm, frames);
        }

        for (int c = 0; c < 2; c++) {   // z1ResonOsc notes §2
            const tZ1ResonOscSound * rs = &sound->reson[c];

            if (sound->resonOn[c]) {
                int32_t in[2] = {mod_source(vc, sound, rs->inputSource[0]), mod_source(vc, sound, rs->inputSource[1])};
                int32_t hm[Z1_RESON_BANDS];

                for (int b = 0; b < Z1_RESON_BANDS; b++) {
                    hm[b] = mod_source(vc, sound, rs->band[b].harmonicsSource);
                }

                resonWords[c] = z1_reson_osc_words(rs, vc->increment[c], v->rate, in, hm, mod_source(vc, sound, rs->resonanceSource));
            }
        }

        for (int c = 0; c < 2; c++) {
            double master  = (sound->mod[c].input == 0) ? vc->increment[1 - c] : ((sound->mod[c].input == 3) ? vc->subIncrement : vc->increment[c]);   // modOsc notes §12
            double perNote = v->rate / (2.0 * MIDDLE_C_HZ);

            modWords[c] = z1_mod_osc_words(&sound->mod[c], vc->increment[c], 60.0 + (12.0 * log2(vc->increment[c] * perNote)), 60.0 + (12.0 * log2(fmax(master, 1e-9) * perNote)), mod_source(vc, sound, sound->mod[c].depthEg),
                                           mod_source(vc, sound, sound->mod[c].depthSource));
        }

        double ring13     = slot[3];
        double ring23     = slot[4];
        double noiseLevel = slot[5];

        // notes §18: FM depth from each slot's level, squared; a slot set to FM is not heard as ring or noise
        double fmD13      = sound->fm13 ? (FM_DEPTH * pow(ring13 * 128.0, 2.0)) : 0.0;
        double fmD23      = sound->fm23 ? (FM_DEPTH * pow(ring23 * 128.0, 2.0)) : 0.0;
        double fmDN       = sound->fmNoise ? (FM_DEPTH * pow(noiseLevel * 128.0, 2.0)) : 0.0;
        bool   fm         = (fmD13 != 0.0) || (fmD23 != 0.0) || (fmDN != 0.0);

        fmD13         *= (sound->osc[0].shape == ePzOscSquare) ? 1.0 : FM_SAW;
        fmD23         *= (sound->osc[1].shape == ePzOscSquare) ? 1.0 : FM_SAW;

        bool   mark       = vc->oscRestart;   // notes §70: the first sample after Osc Reset

        vc->oscRestart = false;

        for (uint32_t f = 0; f < frames; f++) {
            double mix      = 0.0;
            double mix2     = 0.0; // notes §24: the mixer's Output2
            double noiseNow = next_noise(vc, v->fixedPoint);

            if (mixGlides) {   // notes §76
                for (int k = 0; k < kZ1MixInputs; k++) {
                    vc->mixLevel[0][k] += (mixTo[0][k] - vc->mixLevel[0][k]) / MIX_GLIDE;
                    vc->mixLevel[1][k] += (mixTo[1][k] - vc->mixLevel[1][k]) / MIX_GLIDE;
                }
            }

            for (int e = 0; e < Z1_MOD_ENVS; e++) {
                (void)pz_env_next(&vc->env[e], &mods[e]);
            }

            double wave[Z1_OSCS];
            double subNow   = 0.0;

            if (subRuns) {   // modOsc notes §6: only while heard or feeding a MOD
                subNow = z1_sub_osc(&vc->sub, &subWords, &subEdges, v->edge, v->fixedPoint);
            }

            if (mark) {   // notes §70
                synthlib_declick_mark(&vc->subDeclick);
            }
            subNow = synthlib_declick_run(&vc->subDeclick, subNow);
            double subPhase = v->fixedPoint ? (vc->sub.phase / 2147483648.0) : vc->sub.fphase;

            z1_std_osc_glide(&vc->std, &stdWords);

            if (sound->std2On) {
                z1_std_osc_glide(&vc->std2, &std2Words);
            }

            for (int o = 0; o < Z1_OSCS; o++) {
                const tZ1OscSound * os   = &sound->osc[o];

                double              wid  = fmin(2.0, fmax(0.0, width[o]));

                bool                fm3  = fm && (o == 2);                   // notes §18: Osc 3 is the one modulated

                bool                jump = mark && phase_restarts(sound, o); // notes §70

                bool                fast = false;                            // declicked at four times the rate instead

                if ((o < 2) && sound->modOn[o]) {   // modOsc notes §4: at the host's rate; OSC 1 hears OSC 2 a sample late
                    tZ1ModOscInputs in = {other_osc(vc, sound, o, wave), osc_phase(vc, sound, 1 - o, v->fixedPoint), vc->lastFiltered, noiseNow, subNow, subPhase};

                    wave[o] = v->fixedPoint ? z1_mod_osc_fixed(&vc->mod[o], &modWords[o], &in) : z1_mod_osc_float(&vc->mod[o], &modWords[o], &in);
                } else if ((o < 2) && sound->organOn[o]) {                                                                                          // z1OrganOsc notes §1
                    wave[o] = z1_organ_osc_next(&vc->organ[o], &organWords[o]);
                } else if ((o < 2) && sound->epianoOn[o] && !((o == 1) && (sound->brassOn || sound->pluckOn || sound->reedOn || sound->bowedOn))) { // z1EPianoOsc notes §1; notes §44
                    wave[o] = z1_epiano_osc_next(&vc->epiano[o], &epianoWords[o]);
                } else if ((o < 2) && sound->resonOn[o]) {                                                                                          // z1ResonOsc notes §1
                    tZ1ResonOscInputs in = {subNow, noiseNow, vc->lastFiltered, other_osc(vc, sound, o, wave)};                                     // z1ResonOsc notes §2: OSC 1 hears OSC 2 a sample late

                    wave[o] = z1_reson_osc_next(&vc->reson[o], &resonWords[o], &in) / RESON_HEADROOM;
                } else if ((o < 2) && sound->vpmOn[o]) {   // vpmOsc notes §6: at the host's rate; OSC 1 hears OSC 2 a sample late
                    double other = vpm_input(vc, sound, o, wave, subNow);

                    wave[o] = VPM_OUT_GAIN * (v->fixedPoint ? z1_vpm_osc_fixed(&vc->vpm[o], &vpmWords[o], other) : z1_vpm_osc_float(&vc->vpm[o], &vpmWords[o], other)); // notes §45
                } else if ((o == 1) && (sound->brassOn || sound->pluckOn || sound->reedOn || sound->bowedOn)) {                                                         // notes §44: one oscillator, OSC 2 silent
                    wave[o] = 0.0;
                } else if ((o == 0) && sound->brassOn) {                                                                                                                // brassOsc notes §1: the same in both modes
                    wave[o] = stage_step(vc, &stage, z1_brass_osc_fixed(&vc->brass, &brassWords));
                } else if ((o == 0) && sound->pluckOn) {                                                                                                                // pluckOsc notes §1: at the host's rate in both modes
                    vc->pluck.generator         = noiseNow;                                                                                                             // pluckOsc notes §5a
                    vc->pluck.generatorFiltered = (vc->noiseSet.type >= 1);
                    wave[o]                     = stage_step(vc, &stage, v->fixedPoint ? z1_pluck_osc_fixed(&vc->pluck, &vc->pluckWords) : z1_pluck_osc_float(&vc->pluck, &vc->pluckWords)) / Z1_PLUCK_HEADROOM;
                } else if ((o == 0) && sound->bowedOn) {                                                                                                                // z1BowedOsc notes §1: at the host's rate in both modes
                    wave[o] = stage_step(vc, &stage, v->fixedPoint ? z1_bowed_osc_fixed(&vc->bowed, &bowedWords) : z1_bowed_osc_float(&vc->bowed, &bowedWords)) / Z1_BOWED_HEADROOM;
                } else if ((o == 0) && sound->reedOn) {                                                                                                                 // reedOsc notes §1: at the host's rate in both modes
                    wave[o] = stage_step(vc, &stage, -(v->fixedPoint ? z1_reed_osc_fixed(&vc->reed, &vc->reedWords) : z1_reed_osc_float(&vc->reed, &vc->reedWords)));   // notes §60: the Z1's reed is the other way up
                } else if ((o < 2) && sound->combOn[o]) {                                                                                                               // combOsc notes §8, §11: at the host's rate; OSC 1 hears OSC 2 a sample late
                    tZ1CombOscInputs in = {other_osc(vc, sound, o, wave), subNow, vc->lastFiltered, noiseNow};

                    wave[o] = (v->fixedPoint ? z1_comb_osc_fixed(&vc->comb[o], &combWords[o], &in) : z1_comb_osc_float(&vc->comb[o], &combWords[o], &in)) / COMB_HEADROOM;
                } else if (v->clean) {                                                                                                                                  // notes §17: the same law at four times the rate, then the low-pass back down
                    double * h = vc->cleanHist[o];

                    fast = true;

                    if (jump) {   // notes §70: declicked before the low-pass, at its rate
                        synthlib_declick_mark(&vc->declickFast[o]);
                    }

                    for (int k = 0; k < CLEAN_FACTOR; k++) {
                        if (o == 0) {   // OSC 1, the Standard oscillator
                            h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = synthlib_declick_run(&vc->declickFast[o], v->fixedPoint ? z1_std_osc_fixed(&vc->std, &stdQuarter) : z1_std_osc_float(&vc->std, &stdQuarter));
                            continue;
                        }

                        if ((o == 1) && sound->std2On) {   // notes §33
                            h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = synthlib_declick_run(&vc->declickFast[o], v->fixedPoint ? z1_std_osc_fixed(&vc->std2, &std2Quarter) : z1_std_osc_float(&vc->std2, &std2Quarter));
                            continue;
                        }
                        h[(vc->cleanAt + k) % Z1_CLEAN_TAPS] = synthlib_declick_run(&vc->declickFast[o], pz_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid));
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

                if (jump && !fast) {   // notes §70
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

            for (int c = 0; c < 2; c++) {
                into[c] *= osc_headroom(sound, c);   // notes §56
            }

            mix             += (into[0] * level[eZ1MixOsc1]) + (into[1] * level[eZ1MixOsc2]);
            mix2            += (into[0] * level2[eZ1MixOsc1]) + (into[1] * level2[eZ1MixOsc2]);

            vc->vpmOther     = wave[1];
            vc->crossOther   = wave[0];

            mix             += level[eZ1MixSub] * subNow;
            mix2            += level2[eZ1MixSub] * subNow;
            double around = 0.0;   // notes §20: Filter OSCs Bypass

            if (sound->oscsAround) {
                around = mix;
                mix    = 0.0;
            }
            vc->cleanAt      = (vc->cleanAt + CLEAN_FACTOR) % Z1_CLEAN_TAPS;
            mix             += RING_GAIN * wave[2] * ((sound->fm13 ? 0.0 : (wave[0] * ring13)) + (sound->fm23 ? 0.0 : (wave[1] * ring23)));
            mix             += noiseNow * level[eZ1MixNoise];       // notes §32
            mix2            += noiseNow * level2[eZ1MixNoise];
            mix             += level[eZ1MixFeedback] * vc->lastOut; // notes §30
            mix2            += level2[eZ1MixFeedback] * vc->lastOut;

            double f1     = (FILTER_OUT * filter_both(vc, sound, 0, mix * FILTER_IN, v->fixedPoint)) + (around * BYPASS_GAIN);
            double f2     = FILTER_OUT * filter_both(vc, sound, 1, ((sound->routing == 2) ? mix2 * FILTER_IN : f1 / FILTER_OUT), v->fixedPoint);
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

            pz_eg_next(&vc->amp, amp);                                                                                      // the old amp EG still marks a voice starting from silence
            vc->lastFiltered = fmin(1.0, fmax(-1.0, y));
            vc->lastF1       = fmin(1.0, fmax(-1.0, f1 / FILTER_OUT));                                                      // vpmOsc notes §10
            vc->lastF2       = fmin(1.0, fmax(-1.0, f2 / FILTER_OUT));
            vc->lastOut      = clamp_word(a1 * vc->ampGain[0] / FILTER_OUT) + clamp_word(a2 * vc->ampGain[1] / FILTER_OUT); // notes §30: each Amp's word, summed wide

            out[f]          += (float)(y * gain);
            mark             = false;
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

    synthlib_smooth_toward(&v->cutoff, sound->cutoff, v->rate);
    synthlib_smooth_toward(&v->resonance, sound->resonance, v->rate);
    pz_eg_shape(sound->ampStart, sound->ampAttack, sound->ampAttackLevel, sound->ampDecay, sound->ampBreak, sound->ampSlope, sound->ampSustain,
                sound->ampRelease, v->rate, &v->ampShape);      // envelope notes §10
    tPzEnvShape mods[Z1_MOD_ENVS];

    for (int e = 0; e < Z1_MOD_ENVS; e++) {
        const tZ1ModEnv * m = &sound->env[e];

        pz_env_shape(m->attack, m->decay, m->sustain, m->release, sound->oneShot ? -1.0 : m->sustainTime, m->sustainRate, false, v->rate, &mods[e]);
    }

    bool        ran[Z1_MAX_VOICES]; // notes §71

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        ran[i] = v->voice[i].active;
    }

    // notes §4: the coefficients every sub-block, the same for every voice until keyfollow and envelopes come
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t n      = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double   cutoff = synthlib_smooth_advance(&v->cutoff, n);
        double   res    = synthlib_smooth_advance(&v->resonance, n);

        render_sub_block(v, sound, cutoff, res, &v->ampShape, mods, out + done, n, gain);

        for (int l = 0; l < Z1_LFOS; l++) {
            v->lfoFree[l] += sound->lfo[l].hz * ((double)n / v->rate);
            v->lfoFree[l] -= floor(v->lfoFree[l]);
        }
    }

    v->now += frames;

    for (uint32_t i = 0; i < Z1_MAX_VOICES; i++) {
        if (ran[i]) {
            v->voice[i].ranTo    = v->now;
            v->voice[i].ranSince = true;
        }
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

