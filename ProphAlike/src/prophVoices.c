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
#include <string.h>

#include "prophVoices.h"

#define SMOOTH_S                 (2048.0 / 46875.0) // notes §5
#define MIDDLE_C_HZ              (261.663)
#define VELOCITY_FLOOR           (0.0157)
#define VELOCITY_RANGE           (0.98)
#define RING_GAIN                (2.0)
#define NOISE_DIFFERENCE         (0.85)
#define NOISE_FLOOR              (0.04)
#define NOISE_CORNER_HZ          (20.0)
#define NOISE_DIFFERENCE_FROM    (120.0)
#define GLIDE_AT_64              (0.183) // voices notes §12
#define GLIDE_DOUBLING           (11.2)
#define GLIDE_CURVE              (0.41)
#define GLIDE_LANDING            (2.5)
#define ENV_TO_CUTOFF            (2.2146)
#define FILTER_IN                (0.25)                              // filter notes §9: a mixer level's word at 99
#define FILTER_OUT               (0.845)                             // filter notes §9: the stages after the filter, calibrated to the instrument's level
#define DSP_INPUT_HALF           ((double)0x3FFFFFFF / 2147483648.0) // filter notes §9: OSC 1 as the filter's program takes it in
#define LFO_FADE_HOLD            (0.0125)
#define LFO_FADE_FALL            (5.7)
#define FILTER_MOD_STEP          (0.972) // notes §23: Cutoff steps a unit of intensity x source
#define AMP_KEYS                 (64.0)  // notes §24: keys over which full key tracking takes an Amp to nothing
#define AMP_GLIDE                (128.0) // notes §24: samples the DSP takes to reach a new Amp gain
#define FILTER_TICK              (195.0) // notes §23: samples between the instrument's cutoff updates
#define SUB_BLOCK                (32u)   // notes §4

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

void proph_voices_init(tProphVoices * v) {
    memset(v, 0, sizeof(*v));
    v->limit    = 24;
    v->rate     = PROPH_ENGINE_HZ;
    v->lastNote = -1;
    proph_edge_build(v->edge);
}

#define CLEAN_FACTOR      (4)      // notes §17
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
        proph_eg_gate(&v->voice[i].amp, &v->ampShape, false);
    }
}

// notes §22: EG 1-4 and LFO 1-4 started with a note, and let go with it
static void modulators_gate(tProphVoice * vc, const tProphSound * sound, bool on) {
    for (int e = 0; e < PROPH_MOD_EGS; e++) {
        proph_mod_eg_gate(&vc->eg[e], &sound->eg[e], on, vc->velocity);
    }

    proph_mod_eg_gate(&vc->ampEg, &sound->ampEg, on, vc->velocity);   // notes §24

    for (int l = 0; on && (l < PROPH_MOD_LFOS); l++) {
        proph_mod_lfo_start(&vc->modLfo[l], &sound->modLfo[l], (vc->noiseSeed * 2654435761u) + (uint32_t)l + 1u);
    }
}

static int32_t mod_source(const tProphVoice * vc, const tProphSound * sound, int source);

// notes §22
static void modulators_advance(tProphVoice * vc, const tProphSound * sound, double ms) {
    for (int e = 0; e < PROPH_MOD_EGS; e++) {
        proph_mod_eg_advance(&vc->eg[e], &sound->eg[e], ms);
    }

    if (!vc->gate && !sound->oneShot && (vc->ampEg.stage >= eProphModEgAttack) && (vc->ampEg.stage <= eProphModEgSustain)) {
        proph_mod_eg_gate(&vc->ampEg, &sound->ampEg, false, vc->velocity);   // a voice let go without a note-off (a lowered limit)
    }
    proph_mod_eg_advance(&vc->ampEg, &sound->ampEg, ms);

    for (int l = 0; l < PROPH_MOD_LFOS; l++) {
        proph_mod_lfo_advance(&vc->modLfo[l], &sound->modLfo[l], ms);
    }

    for (int o = 0; o < 2; o++) {
        const tProphPitchMod * m   = &sound->pitchMod[o];
        double                 lfo = vc->modLfo[(m->lfo > 3) ? 3 : m->lfo].value;
        double                 at  = fmin(99.0, fmax(-99.0, m->lfoIntensity + (m->lfoCc1 * sound->wheel)));

        vc->pitchSemis[o] = (proph_pitch_intensity(at) * lfo) + (proph_pitch_intensity(m->intensity) * (mod_source(vc, sound, (int)m->source) / 32767.0));
    }

    const tProphPitchMod * f = &sound->formMod;   // notes §25

    vc->formShift = (f->lfoIntensity * vc->modLfo[(f->lfo > 3) ? 3 : f->lfo].value) + (f->intensity * (mod_source(vc, sound, (int)f->source) / 32767.0));
}

// notes §23: Cutoff steps of key tracking - i/50 a key up to 50, then 1 + (i - 50)/100
static double key_track(double intensity, double keys) {
    double a = fabs(intensity);
    double f = (a <= 50.0) ? (a / 50.0) : (1.0 + ((a - 50.0) / 100.0));

    return ((intensity < 0.0) ? -f : f) * keys;
}

// notes §23: a filter's cutoff modulation in Cutoff steps
static double filter_steps(const tProphVoice * vc, const tProphSound * sound, const tProphFilterMod * m) {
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

// notes §24: Amp 1 or Amp 2's gain, before the DSP's glide
static double amp_target(const tProphVoice * vc, const tProphSound * sound, const tProphAmp * a) {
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

static double osc_increment(const tProphOscSound * o, double note, double bend, double wheel, double moved, double rate) {
    double semitones = note - 60.0 + (12.0 * o->octaves) + o->semitones + (o->cents / 100.0) + (bend * o->bendRange) + (wheel * o->wheelPitch) + moved;

    return 2.0 * MIDDLE_C_HZ * pow(2.0, semitones / 12.0) / rate;  // phase runs -1..1
}

// voices notes §12: seconds from one pitch to the next, whatever the interval
static double glide_seconds(double time) {
    return GLIDE_AT_64 * pow(2.0, (time - 64.0) / GLIDE_DOUBLING);
}

static double glide_heard(const tProphVoice * vc, const tProphSound * sound) {
    return (sound->glideStyle == 1) ? round(vc->glide) : vc->glide;
}

static void set_pitch(tProphVoice * vc, const tProphSound * sound, double rate) {
    double note = (double)vc->note + glide_heard(vc, sound);

    for (int o = 0; o < PROPH_OSCS; o++) {
        vc->increment[o] = osc_increment(&sound->osc[o], note, sound->bend, sound->wheel, vc->lfoSemis[o] + ((o < 2) ? vc->pitchSemis[o] : 0.0), rate);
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

static void lfo_restart(tProphVoice * vc, const tProphSound * sound) {
    vc->lfoAge = 0.0;

    for (int l = 0; l < PROPH_LFOS; l++) {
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
            vc->lfoHeld[l] = next_random(&vc->noiseSeed);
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
static void start_glide(tProphVoices * v, const tProphSound * sound, tProphVoice * pick, uint8_t note, bool over) {
    static const double kFixed[8] = {-2.0, 2.0, -5.0, 5.0, -7.0, 7.0, -12.0, 12.0};
    bool                held      = over;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        held = held || (v->voice[i].gate && (&v->voice[i] != pick));
    }

    // voices notes §12a: from the pitch this voice had reached, mid-glide or not; a voice never played, from the last note
    double              from      = (pick->note > 0) ? ((double)pick->note + pick->glide) : (double)v->lastNote;

    pick->glide     = 0.0;

    if (sound->glideTime > 0.0) {
        if (sound->glideType >= 2) {
            pick->glide = kFixed[(sound->glideType - 2) & 7];
        } else if ((v->lastNote >= 0) && ((sound->glideType == 0) || held)) {
            pick->glide = from - (double)note;
        }
    }
    pick->glideRate = fabs(pick->glide) / glide_seconds(sound->glideTime);
    v->lastNote     = note;
}

static void advance_glide(tProphVoice * vc, const tProphSound * sound, double seconds) {
    double size = fabs(vc->glide);
    double move = vc->glideRate * seconds;

    if (sound->glideCurve == 1) {
        move = (size + GLIDE_LANDING) * seconds / (GLIDE_CURVE * glide_seconds(sound->glideTime));
    }
    vc->glide = (move >= size) ? 0.0 : ((vc->glide > 0.0) ? (vc->glide - move) : (vc->glide + move));
}

static void held_remove(tProphVoices * v, uint8_t note) {
    for (uint32_t i = 0; i < v->heldCount; i++) {
        if (v->heldNote[i] == note) {
            memmove(&v->heldNote[i], &v->heldNote[i + 1], (v->heldCount - i - 1) * sizeof(v->heldNote[0]));
            memmove(&v->heldVelocity[i], &v->heldVelocity[i + 1], (v->heldCount - i - 1) * sizeof(v->heldVelocity[0]));
            v->heldCount--;
            return;
        }
    }
}

// voices notes §13: the one voice moves to a note; the envelopes restart unless it is legato over a held note
static void mono_play(tProphVoices * v, const tProphSound * sound, uint8_t note, float velocity) {
    tProphVoice * vc      = &v->voice[0];
    bool          over    = vc->active && vc->gate;
    bool          restart = !over || !sound->legato;

    vc->active = true;
    vc->gate   = true;
    vc->note   = note;
    start_glide(v, sound, vc, note, over);

    if (restart) {
        vc->velocity  = velocity;

        if (!sound->oscsFree) {
            memset(vc->phase, 0, sizeof(vc->phase));
            proph_std_osc_reset(&vc->std);
            memset(vc->cleanHist, 0, sizeof(vc->cleanHist));   // notes §17: a restarted wave starts its filter clean
        }
        vc->started   = ++v->clock;
        vc->noiseSeed = vc->noiseSeed ? vc->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
        lfo_restart(vc, sound);
        modulators_gate(vc, sound, true);
        proph_eg_gate(&vc->amp, &v->ampShape, true);

        for (int e = 0; e < PROPH_MOD_ENVS; e++) {
            proph_env_gate(&vc->env[e], true);
        }

        if (vc->amp.level <= 0.0) {
            proph_filter_reset(&vc->filter);
            proph_filter_reset(&vc->filter2);
        }
    }
    set_pitch(vc, sound, v->rate);
}

// A key let go: the envelopes release, except a one-shot's (prophEnvelope notes §9)
static void let_go(const tProphSound * sound, tProphVoice * voice) {
    voice->gate = false;

    if (!sound->oneShot) {
        proph_eg_gate(&voice->amp, NULL, false);
        modulators_gate(voice, sound, false);

        for (int e = 0; e < PROPH_MOD_ENVS; e++) {
            proph_env_gate(&voice->env[e], false);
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

    if (sound->mono) {
        held_remove(v, note);
        v->heldNote[v->heldCount]     = note;
        v->heldVelocity[v->heldCount] = velocity;
        v->heldCount++;
        mono_play(v, sound, note, velocity);
        return;
    }
    v->heldCount             = 0;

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
    pick->active       = true;
    pick->gate         = true;
    pick->note         = note;
    pick->velocity     = velocity;

    // voices notes §8
    if (!sound->oscsFree) {
        memset(pick->phase, 0, sizeof(pick->phase));
        proph_std_osc_reset(&pick->std);
        memset(pick->cleanHist, 0, sizeof(pick->cleanHist));   // notes §17: a restarted wave starts its filter clean
    }
    proph_mod_osc_reset(&pick->mod);
    proph_sub_osc_reset(&pick->sub);
    pick->lastFiltered = 0.0;
    proph_vpm_osc_reset(&pick->vpm[0]);
    proph_vpm_osc_reset(&pick->vpm[1]);
    pick->vpmOther     = 0.0;
    proph_comb_osc_reset(&pick->comb[0]);
    proph_comb_osc_reset(&pick->comb[1]);   // combOsc notes §7: a voice from silence starts with empty lines
    proph_reed_osc_reset(&pick->reed);
    start_glide(v, sound, pick, note, false);
    set_pitch(pick, sound, v->rate);

    pick->started      = ++v->clock;
    pick->noiseSeed    = pick->noiseSeed ? pick->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
    lfo_restart(pick, sound);
    modulators_gate(pick, sound, true);
    modulators_advance(pick, sound, 0.0);
    proph_eg_gate(&pick->amp, &v->ampShape, true);

    for (int e = 0; e < PROPH_MOD_ENVS; e++) {
        proph_env_gate(&pick->env[e], true);
    }

    if (pick->amp.level <= 0.0) {
        proph_filter_reset(&pick->filter);    // a voice starting from silence starts with a quiet filter
        proph_filter_reset(&pick->filter2);
        memset(pick->ampGain, 0, sizeof(pick->ampGain));
    }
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
    if (sound->mono) {
        held_remove(v, note);

        if (v->heldCount > 0) {
            uint32_t last = v->heldCount - 1;

            if (v->voice[0].note == note) {
                mono_play(v, sound, v->heldNote[last], v->heldVelocity[last]);
            }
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
        if (v->voice[i].active) {
            let_go(sound, &v->voice[i]);
        }
    }
}

void proph_voices_all_off(tProphVoices * v) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        v->voice[i].active = false;
        v->voice[i].gate   = false;
        v->voice[i].amp    = (tProphEg){
            0
        };
        proph_filter_reset(&v->voice[i].filter);
        proph_filter_reset(&v->voice[i].filter2);
        memset(&v->voice[i].ampEg, 0, sizeof(v->voice[i].ampEg));
        memset(v->voice[i].ampGain, 0, sizeof(v->voice[i].ampGain));
        memset(v->voice[i].env, 0, sizeof(v->voice[i].env));
    }
}

static void smooth_toward(tProphSmooth * s, double target, double rate) {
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

static double smooth_advance(tProphSmooth * s, uint32_t frames) {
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
static double next_white(tProphVoice * vc) {
    uint32_t x = vc->noiseSeed;

    x            ^= x << 13;
    x            ^= x >> 17;
    x            ^= x << 5;
    vc->noiseSeed = x;
    return ((double)x / 2147483648.0) - 1.0;
}

// voices notes §11: the low-passed noise's level, measured at these Softens and joined
static double noise_gain(double soften) {
    static const double kSoften[] = {0.0, 32.0, 64.0, 96.0, 112.0, 120.0};
    static const double kGain[]   = {1.2, 1.075, 0.95, 0.75, 0.54, 0.54};

    for (int k = 1; k < 6; k++) {
        if (soften <= kSoften[k]) {
            return kGain[k - 1] + ((kGain[k] - kGain[k - 1]) * (soften - kSoften[k - 1]) / (kSoften[k] - kSoften[k - 1]));
        }
    }

    return kGain[5];
}

// voices notes §11
static double next_noise(tProphVoice * vc, double soften, double corner) {
    double white = next_white(vc);

    if (soften >= NOISE_DIFFERENCE_FROM) {
        double out = white - vc->noiseLast;

        vc->noiseLast = white;
        return (out * NOISE_DIFFERENCE) + (white * NOISE_FLOOR);
    }
    vc->noiseLow += corner * (white - vc->noiseLow);
    return vc->noiseLow * noise_gain(soften);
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
static int32_t mod_source(const tProphVoice * vc, const tProphSound * sound, int source) {
    double x = 0.0;

    if ((source >= 1) && (source <= PROPH_MOD_EGS)) {
        x = vc->eg[source - 1].value;                               // EG1-4
    } else if (source == 6) {
        x = vc->ampEg.value;                                        // A.EG
    } else if ((source >= 7) && (source < 7 + PROPH_MOD_LFOS)) {
        x = vc->modLfo[source - 7].value;                           // LFO1-4
    } else if (source == 12) {
        int32_t n = ((int32_t)vc->note - 63) * 516;                 // Note No.: 63 is the centre

        return (n < -32767) ? -32767 : ((n > 32767) ? 32767 : n);
    } else if (source == 13) {
        return (int32_t)lround(vc->velocity * 127.0) * 258;         // Velocity, as the note began
    } else if (source == 14) {
        x = sound->bend;
    } else if (source == 17) {
        return (int32_t)lround(sound->wheel * 127.0) * 258;         // CC#1, the wheel
    }
    return (int32_t)lround(fmin(1.0, fmax(-1.0, x)) * 32767.0);
}

// modOsc notes §4: OSC 1's phase, -1..1, whichever model it is
static double osc1_phase(const tProphVoice * vc, const tProphSound * sound, bool fixed) {
    if (sound->vpmOn[0]) {
        return fixed ? (vc->vpm[0].carrierPhase / 2147483648.0) : vc->vpm[0].fcarrierPhase;
    }

    if (sound->combOn[0]) {
        return fixed ? (vc->comb[0].phase / 2147483648.0) : vc->comb[0].fphase;
    }
    return fixed ? (vc->std.phase / 2147483648.0) : vc->std.fphase;
}

static void render_sub_block(tProphVoices * v, const tProphSound * sound, double cutoff, double res, const tProphEgShape * amp, const tProphEnvShape * mods,
                             float * out, uint32_t frames, double gain) {
    double corner = fmin(1.0, 2.0 * M_PI * NOISE_CORNER_HZ * pow(2.0, sound->noiseSoften / 15.0) / v->rate);

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        tProphVoice *      vc                         = &v->voice[i];

        if (!vc->active) {
            continue;
        }
        double             lfoCut;
        double             width[PROPH_OSCS];

        lfo_advance(v, vc, sound, (double)frames / v->rate, &lfoCut, width);
        modulators_advance(vc, sound, 1000.0 * frames / v->rate);

        if (vc->glide != 0.0) {
            advance_glide(vc, sound, (double)frames / v->rate);
        }
        set_pitch(vc, sound, v->rate);
        double             stretch[PROPH_OSCS];

        // voices notes §9
        double             moved                      = (((double)vc->note - 60.0) * sound->tracking) + (sound->wheel * sound->wheelCutoff * ENV_TO_CUTOFF) + lfoCut;

        for (int e = 0; e < PROPH_MOD_ENVS; e++) {
            moved += vc->env[e].level * sound->env[e].amount * ENV_TO_CUTOFF * velocity_level(vc->velocity, sound->env[e].velocity);
        }

        vc->filterTicks -= frames * 48000.0 / v->rate;

        if ((vc->filterTicks <= 0.0) || !vc->filter.primed || !vc->filter2.primed) {                                                                                                                                               // notes §23
            vc->filterTicks += FILTER_TICK;
            proph_filter_set(&vc->filter, &vc->filterSet, sound->filterType, cutoff + moved, filter_steps(vc, sound, &sound->filter1Mod), fmin(99.0, fmax(0.0, res + (sound->wheel * sound->wheelResonance))), sound->filterTrim); // filter notes §2
            proph_filter_set(&vc->filter2, &vc->filter2Set, sound->filter2Type, sound->filter2Cutoff, filter_steps(vc, sound, &sound->filter2Mod), sound->filter2Resonance, sound->filter2Trim);

            for (int k = 0; k < 2; k++) {   // notes §24
                vc->ampTarget[k] = amp_target(vc, sound, &sound->amp[k]);
                vc->ampStep[k]   = (vc->ampTarget[k] - vc->ampGain[k]) / AMP_GLIDE;
            }
        }
        // notes §19: each mixer level moved by the wheel, Env 2, Env 3 and the LFOs
        const double       source[PROPH_LEVEL_ROUTES] = {sound->wheel, vc->env[0].level * velocity_level(vc->velocity, sound->env[0].velocity), vc->env[1].level * velocity_level(vc->velocity, sound->env[1].velocity), LFO_TO_LEVEL * vc->lfoValue[0], LFO_TO_LEVEL * vc->lfoValue[1]};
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
            stretch[o]  = proph_osc_stretch(vc->increment[o], sound->osc[o].soften);
            oscLevel[o] = slot[o];
        }

        oscLevel[0]     = mixer_level(oscLevel[0] * 99.0) * DSP_INPUT_HALF;
        oscLevel[1]     = mixer_level(sound->osc2Out1 + (oscLevel[1] * 99.0)) * DSP_INPUT_HALF;   // notes §21

        tProphSubOscWords  subWords     = proph_sub_osc_words(&sound->sub, vc->increment[(sound->sub.source == 1) ? 1 : 0]);
        double             subLevel     = sub_level(sound->subOut1);
        double             subLevel2    = sub_level(sound->subOut2); // notes §24: Output2, Filter 2's input
        double             oscLevel2[2] = {mixer_level(sound->osc1Out2) * DSP_INPUT_HALF, mixer_level(sound->osc2Out2) * DSP_INPUT_HALF};

        tProphStdOscSound  std          = sound->std;

        std.waveForm    = round(std.waveForm + vc->formShift);                         // notes §25
        tProphStdOscWords  stdWords     = proph_std_osc_words(&std, vc->increment[0]); // stdOsc notes §2
        tProphStdOscWords  stdQuarter   = stdWords;                                    // stdOsc notes §5: the same words at four times the rate

        stdQuarter.inc /= CLEAN_FACTOR;

        tProphCombOscWords combWords[2];

        for (int c = 0; c < 2; c++) {
            combWords[c] = proph_comb_osc_words(&sound->comb[c], vc->increment[c], mod_source(vc, sound, sound->comb[c].feedbackEg + 1),
                                                mod_source(vc, sound, sound->comb[c].feedbackSource));
        }

        tProphReedOscWords reedWords;

        if (sound->reedOn) {   // reedOsc notes §5: the taps follow the note without its modulation
            const tProphReedOscSound * rs   = &sound->reed;
            tProphReedOscMods          rm   = {
                mod_source(vc, sound, rs->pressureEg + 1), mod_source(vc, sound, rs->pressureEgModSource), mod_source(vc, sound, rs->pressureLfo),
                mod_source(vc, sound, rs->pressureSource), mod_source(vc, sound, rs->reedSource)
            };
            double                     base = osc_increment(&sound->osc[0], (double)vc->note + glide_heard(vc, sound), sound->bend, sound->wheel, 0.0, v->rate);

            reedWords = proph_reed_osc_words(&vc->reed, rs, base, vc->increment[0], &rm);
        }
        tProphVpmOscWords  vpmWords[2];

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

        double             modNote    = 60.0 + (12.0 * log2(vc->increment[1] * v->rate / (2.0 * MIDDLE_C_HZ)));
        tProphModOscWords  modWords   = proph_mod_osc_words(&sound->mod, vc->increment[1], modNote, mod_source(vc, sound, sound->mod.depthEg),
                                                            mod_source(vc, sound, sound->mod.depthSource));

        double             ring13     = slot[3];
        double             ring23     = slot[4];
        double             noiseLevel = slot[5];

        // notes §18: FM depth from each slot's level, squared; a slot set to FM is not heard as ring or noise
        double             fmD13      = sound->fm13 ? (FM_DEPTH * pow(ring13 * 128.0, 2.0)) : 0.0;
        double             fmD23      = sound->fm23 ? (FM_DEPTH * pow(ring23 * 128.0, 2.0)) : 0.0;
        double             fmDN       = sound->fmNoise ? (FM_DEPTH * pow(noiseLevel * 128.0, 2.0)) : 0.0;
        bool               fm         = (fmD13 != 0.0) || (fmD23 != 0.0) || (fmDN != 0.0);

        fmD13 *= (sound->osc[0].shape == eTiOscSquare) ? 1.0 : FM_SAW;
        fmD23 *= (sound->osc[1].shape == eTiOscSquare) ? 1.0 : FM_SAW;

        for (uint32_t f = 0; f < frames; f++) {
            double mix      = 0.0;
            double mix2     = 0.0; // notes §24: the mixer's Output2
            double noiseNow = next_noise(vc, sound->noiseSoften, corner);

            for (int e = 0; e < PROPH_MOD_ENVS; e++) {
                (void)proph_env_next(&vc->env[e], &mods[e]);
            }

            double wave[PROPH_OSCS];

            proph_std_osc_glide(&vc->std, &stdWords);

            for (int o = 0; o < PROPH_OSCS; o++) {
                const tProphOscSound * os  = &sound->osc[o];

                double                 wid = fmin(2.0, fmax(0.0, width[o]));

                bool                   fm3 = fm && (o == 2); // notes §18: Osc 3 is the one modulated

                if ((o == 1) && sound->modOn) {   // modOsc notes §4: OSC 2 only, at the host's rate
                    tProphModOscInputs in = {wave[0], osc1_phase(vc, sound, v->fixedPoint), vc->lastFiltered, noiseNow};

                    wave[o] = v->fixedPoint ? proph_mod_osc_fixed(&vc->mod, &modWords, &in) : proph_mod_osc_float(&vc->mod, &modWords, &in);
                } else if ((o < 2) && sound->vpmOn[o]) {   // vpmOsc notes §6: at the host's rate; OSC 1 hears OSC 2 a sample late
                    double other = (o == 0) ? vc->vpmOther : wave[0];

                    wave[o] = v->fixedPoint ? proph_vpm_osc_fixed(&vc->vpm[o], &vpmWords[o], other) : proph_vpm_osc_float(&vc->vpm[o], &vpmWords[o], other);
                } else if ((o == 0) && sound->reedOn) {   // reedOsc notes §1: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? proph_reed_osc_fixed(&vc->reed, &reedWords) : proph_reed_osc_float(&vc->reed, &reedWords);
                } else if ((o < 2) && sound->combOn[o]) { // combOsc notes §8: at the host's rate in both modes
                    wave[o] = v->fixedPoint ? proph_comb_osc_fixed(&vc->comb[o], &combWords[o]) : proph_comb_osc_float(&vc->comb[o], &combWords[o]);
                } else if (v->clean) {                    // notes §17: the same law at four times the rate, then the low-pass back down
                    double * h    = vc->cleanHist[o];

                    for (int k = 0; k < CLEAN_FACTOR; k++) {
                        if (o == 0) {   // OSC 1, the Standard oscillator
                            h[(vc->cleanAt + k) % PROPH_CLEAN_TAPS] = v->fixedPoint ? proph_std_osc_fixed(&vc->std, &stdQuarter) : proph_std_osc_float(&vc->std, &stdQuarter);
                            continue;
                        }
                        h[(vc->cleanAt + k) % PROPH_CLEAN_TAPS] = proph_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
                        double sub = vc->increment[o];

                        if (fm3) {   // Osc 1's and Osc 2's own sub-steps, not their filtered output
                            uint32_t at = (vc->cleanAt + k) % PROPH_CLEAN_TAPS;

                            sub = fmin(fmax(sub * (1.0 + (fmD13 * vc->cleanHist[0][at]) + (fmD23 * vc->cleanHist[1][at]) + (fmDN * noiseNow)), -1.0), 1.0);
                        }
                        vc->phase[o]                           += sub / CLEAN_FACTOR;
                        vc->phase[o]                           -= (vc->phase[o] >= 1.0) ? 2.0 : 0.0;
                        vc->phase[o]                           += (vc->phase[o] < -1.0) ? 2.0 : 0.0; // a step through zero runs backwards
                    }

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
                } else {
                    wave[o]       = proph_osc_sample(v->edge, os->shape, vc->phase[o], stretch[o], wid);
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
                mix += wave[o] * oscLevel[o];

                if (o < 2) {
                    mix2 += wave[o] * oscLevel2[o];
                }
            }

            vc->vpmOther     = wave[1];

            if ((subLevel > 0.0) || (subLevel2 > 0.0)) {   // notes §21
                double subNow = v->fixedPoint ? proph_sub_osc_fixed(&vc->sub, &subWords) : proph_sub_osc_float(&vc->sub, &subWords);

                mix  += subLevel * subNow;
                mix2 += subLevel2 * subNow;
            }
            double around = 0.0;   // notes §20: Filter OSCs Bypass

            if (sound->oscsAround) {
                around = mix;
                mix    = 0.0;
            }
            vc->cleanAt      = (vc->cleanAt + CLEAN_FACTOR) % PROPH_CLEAN_TAPS;
            mix             += RING_GAIN * wave[2] * ((sound->fm13 ? 0.0 : (wave[0] * ring13)) + (sound->fm23 ? 0.0 : (wave[1] * ring23)));
            mix             += sound->fmNoise ? 0.0 : (noiseNow * noiseLevel);

            double f1     = (FILTER_OUT * proph_filter_process(&vc->filter, &vc->filterSet, mix * FILTER_IN, v->fixedPoint)) + (around * BYPASS_GAIN);
            double f2     = FILTER_OUT * proph_filter_process(&vc->filter2, &vc->filter2Set, ((sound->routing == 2) ? mix2 * FILTER_IN : f1 / FILTER_OUT), v->fixedPoint);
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

            proph_eg_next(&vc->amp, amp);   // the old amp EG still marks a voice starting from silence
            vc->lastFiltered = fmin(1.0, fmax(-1.0, y));

            out[f]          += (float)(y * gain);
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
    v->pedal = sound->pedal;

    smooth_toward(&v->cutoff, sound->cutoff, v->rate);
    smooth_toward(&v->resonance, sound->resonance, v->rate);
    proph_eg_shape(sound->ampStart, sound->ampAttack, sound->ampAttackLevel, sound->ampDecay, sound->ampBreak, sound->ampSlope, sound->ampSustain,
                   sound->ampRelease, v->rate, &v->ampShape);   // envelope notes §10
    tProphEnvShape mods[PROPH_MOD_ENVS];

    for (int e = 0; e < PROPH_MOD_ENVS; e++) {
        const tProphModEnv * m = &sound->env[e];

        proph_env_shape(m->attack, m->decay, m->sustain, m->release, sound->oneShot ? -1.0 : m->sustainTime, m->sustainRate, false, v->rate, &mods[e]);
    }

    // notes §4: the coefficients every sub-block, the same for every voice until keyfollow and envelopes come
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t n      = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double   cutoff = smooth_advance(&v->cutoff, n);
        double   res    = smooth_advance(&v->resonance, n);

        render_sub_block(v, sound, cutoff, res, &v->ampShape, mods, out + done, n, gain);

        for (int l = 0; l < PROPH_LFOS; l++) {
            v->lfoFree[l] += sound->lfo[l].hz * ((double)n / v->rate);
            v->lfoFree[l] -= floor(v->lfoFree[l]);
        }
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
    const tProphVoice * latest = NULL;

    for (uint32_t i = 0; i < PROPH_MAX_VOICES; i++) {
        if (v->voice[i].active && ((latest == NULL) || (v->voice[i].started > latest->started))) {
            latest = &v->voice[i];
        }
    }

    return (latest != NULL) ? (mod_source(latest, sound, source) / 32767.0) : 0.0;
}
