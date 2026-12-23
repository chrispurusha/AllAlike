/*
 * Sn2Alike - the voices.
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
// Notes: Docs/code-notes/sn2Voices.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sn2Voices.h"

#define SMOOTH_S         (2048.0 / 46875.0)         // notes §5
#define MIDDLE_C_HZ      (261.663)
#define RING_GAIN        (2.0)
#define ENV_TO_CUTOFF    (98304.0 / 43691.0)
#define DRIVE_IN         (0.5)         // voices notes §8
#define FILTER_IN        (0.5)
#define SUB_BLOCK        (32u)         // notes §4
#define FINE_BLOCK       (4u)          // notes §35: as often as the instrument, where an LFO is fast
#define FAST_LFO         (0.01)        // of a cycle, or of its fade, in a sub-block
#define LFO_LATE         (6.0 / SN2_ENGINE_HZ)
#define LFO_WAKES        (1.0 / SN2_ENGINE_HZ)

static double next_random(uint32_t * seed);

void sn2_voices_init(tSn2Voices * v) {
    memset(v, 0, sizeof(*v));
    v->limit    = 24;
    v->rate     = SN2_ENGINE_HZ;
    v->lastNote = -1;
    v->level    = -1.0;
    sn2_edge_build(v->edge);
    sn2_voices_set_clean(v, false);

    uint32_t seed = 1;

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {   // notes §8: where free oscillators first stand
        for (int o = 0; o < SN2_OSCS; o++) {
            seed                 = (seed * 1664525u) + 1013904223u;
            v->voice[i].phase[o] = ((double)seed / 2147483648.0) - 1.0;
        }
    }

    v->lfoSeed  = seed;

    for (int l = 0; l < SN2_LFOS; l++) {
        v->lfoFreeHeld[l] = next_random(&v->lfoSeed);
    }
}

#define FIXED_GAIN     (2.580 * 63.0 / SN2_VOLUME_UNITY) // sn2Twin notes §9: a voice's bus word to the output level, its volume in it
#define FIXED_QUIET    (4096)                            // samples silent after its release before a fixed voice is free
#define FIXED_OVER     (64)                              // the same, its amplifier envelope at nought

// sn2Twin notes §9: Maths FIXED - every voice gets its twin; the memory is allocated once, on first use
void sn2_voices_set_fixed(tSn2Voices * v, bool fixed) {
    if (fixed && (v->fixed == NULL)) {
        static bool built;

        if (!built) {
            sn2_twin_template(v->edge);
            built = true;
        }
        v->fixed = calloc(SN2_MAX_VOICES, sizeof(tSn2TwinVoice));

        for (uint32_t i = 0; (v->fixed != NULL) && (i < SN2_MAX_VOICES); i++) {
            sn2_twin_voice_clear(&v->fixed[i]);
            sn2_twin_osc_seed(&v->fixed[i], v->voice[i].phase);   // sn2Twin notes §11
            v->voice[i].fixed = &v->fixed[i];
        }
    }
}

void sn2_voices_free(tSn2Voices * v) {
    free(v->fixed);
    v->fixed = NULL;

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        v->voice[i].fixed = NULL;
    }
}

#define CLEAN_FACTOR      (4)                  // notes §17
#define BYPASS_GAIN       (0.249)              // notes §20: 0.771 of the open filter's level
#define FREE_LFO_START    (0.5)                // notes §15: a free LFO restarts half a cycle in when a note finds no voice sounding
#define SN2_LFO_SHAPES    (4)
#define VOICE_LEVEL       (1.0162)             // notes §10: an envelope at its top is 127/128, the gain was set without it
#define ROUTE_STEPS       (131072.0 / 66048.0) // notes §23: dial steps a full source moves Resonance or Soften for each of its amount
#define LEVEL_GLIDE       (0.25)               // notes §28: the part of the way a sub-block
#define LFO_TO_LEVEL      (0.5)                // notes §19: an LFO moves a level half as far as the wheel
#define FM_DEPTH          (1.0 / 256.0)        // notes §18: the change in Osc 3's phase step, a fraction of it, per level squared per unit of modulator
#define FM_MOST           (0.5)                // notes §18: the step moves by no more than this

static double gCleanFir[SN2_CLEAN_TAPS];   // a windowed sinc, built once - the same for every instance

// notes §29: at four times the rate while Anti-alias is on, where the oscillators are
static void declick_init(tSn2Voices * v) {
    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        for (int o = 0; o < SN2_OSCS; o++) {
            synthlib_declick_init(&v->voice[i].click[o], v->rate * (v->clean ? CLEAN_FACTOR : 1), SYNTHLIB_DECLICK_SECONDS);
        }

        synthlib_declick_init(&v->voice[i].clickFixed, v->rate, SYNTHLIB_DECLICK_SECONDS);
    }
}

void sn2_voices_set_clean(tSn2Voices * v, bool clean) {
    if (gCleanFir[SN2_CLEAN_TAPS / 2] == 0.0) {
        double sum = 0.0;

        for (int n = 0; n < SN2_CLEAN_TAPS; n++) {
            double x = n - ((SN2_CLEAN_TAPS - 1) / 2.0);
            double c = 0.45 / CLEAN_FACTOR;     // cycles a sample at four times the rate: 0.45 of the engine's
            double w = 0.42 - (0.5 * cos(2.0 * M_PI * n / (SN2_CLEAN_TAPS - 1))) + (0.08 * cos(4.0 * M_PI * n / (SN2_CLEAN_TAPS - 1)));

            gCleanFir[n] = w * ((x == 0.0) ? (2.0 * c) : (sin(2.0 * M_PI * c * x) / (M_PI * x)));
            sum         += gCleanFir[n];
        }

        for (int n = 0; n < SN2_CLEAN_TAPS; n++) {
            gCleanFir[n] /= sum;
        }
    }
    v->clean = clean;
    declick_init(v);
}

void sn2_voices_set_limit(tSn2Voices * v, uint32_t limit) {
    limit    = (limit < 1u) ? 1u : ((limit > SN2_MAX_VOICES) ? SN2_MAX_VOICES : limit);
    v->limit = limit;

    // notes §2: voices above a lowered limit are released, not cut
    for (uint32_t i = limit; i < SN2_MAX_VOICES; i++) {
        v->voice[i].gate = false;
        sn2_env_release(&v->voice[i].amp);
    }
}

// notes §30: key is semitones from middle C, tune what moves every oscillator alike
static double osc_increment(const tSn2OscSound * o, double key, double tune, double bend, double wheel, double moved, double rate) {
    double semitones = (key * o->tracking) + tune + (12.0 * o->octaves) + o->semitones + (o->cents / 100.0) + (bend * o->bendRange) + (wheel * o->wheelPitch) + moved;

    // phase runs -1..1: half the rate at most, or one step passes a whole cycle and the wave is read outside its table
    return fmin(2.0 * MIDDLE_C_HZ * pow(2.0, semitones / 12.0) / rate, 1.0);
}

// voices notes §12: seconds over an interval
double sn2_glide_seconds(double time, bool curved, double interval) {
    double step, share;

    sn2_twin_glide(time, curved, interval, &step, &share);

    double ticks = (share > 0.0) ? (log(1.0 + (interval * share / step)) / -log(1.0 - share)) : (interval / step);

    return ticks * SN2_ENV_TICK / SN2_ENGINE_HZ;
}

static void set_pitch(tSn2Voice * vc, const tSn2Sound * sound, double rate) {
    double key  = (double)vc->note - 60.0 + vc->glideHeard;
    double tune = sound->masterTune;

    if (sound->unison > 0) {   // notes §24
        tune += sn2_unison_cents(sound->unison, vc->which, sound->unisonDetune) / 100.0;
    }

    for (int o = 0; o < SN2_OSCS; o++) {
        vc->increment[o] = osc_increment(&sound->osc[o], key, tune, sound->bend, sound->wheel, vc->lfoSemis[o], rate);
    }
}

static double velocity_level(double velocity, double amount);

// voices notes §15
static double next_random(uint32_t * seed) {
    uint32_t x = *seed;

    x    ^= x << 13;
    x    ^= x >> 17;
    x    ^= x << 5;
    *seed = x;
    return ((double)x / 2147483648.0) - 1.0;
}

static void lfo_restart(const tSn2Voices * v, tSn2Voice * vc, const tSn2Sound * sound) {
    memset(vc->lfoAge, 0, sizeof(vc->lfoAge));
    memset(vc->lfoValue, 0, sizeof(vc->lfoValue));

    for (int l = 0; l < SN2_LFOS; l++) {
        if (sound->lfo[l].keyed) {
            vc->lfoPhase[l] = 0.0;
            vc->lfoHeld[l]  = next_random(&vc->noiseSeed);
        } else {
            vc->lfoPhase[l] = v->lfoFree[l];   // notes §28: where it runs on by itself
            vc->lfoHeld[l]  = v->lfoFreeHeld[l];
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

// notes §32: a voice still sounding puts its LFO's counter to nought, which is not where a new note starts the wave
static double lfo_again_phase(int shape) {
    static const double kPhase[SN2_LFO_SHAPES] = {1.0 - 1e-9, 0.5, 0.75, 0.5};   // square, saw, triangle, S+H

    return kPhase[((shape >= 0) && (shape < SN2_LFO_SHAPES)) ? shape : (SN2_LFO_SHAPES - 1)];
}

static double lfo_fade(const tSn2LfoSound * lfo, double age) {
    double steps = age * SN2_ENGINE_HZ / SN2_ENV_TICK;

    return lfo->fadeOut ? pow(fmax(0.0, 1.0 + lfo->fade), steps) : fmin(1.0, steps * lfo->fade);
}

// voices notes §15: every LFO moved on by one sub-block, and what it does to this voice
static void lfo_advance(tSn2Voices * v, tSn2Voice * vc, const tSn2Sound * sound, double seconds, double * cutoff, double width[SN2_OSCS]) {
    *cutoff = 0.0;

    for (int o = 0; o < SN2_OSCS; o++) {
        vc->lfoSemis[o] = 0.0;
        vc->syncMod[o]  = 0.0;
        width[o]        = sound->osc[o].width;
    }

    for (int l = 0; l < SN2_LFOS; l++) {
        const tSn2LfoSound * lfo   = &sound->lfo[l];
        double               hz    = lfo->hz;
        bool                 own   = lfo->keyed || (lfo->speedEnv != 0.0);

        if (lfo->speedEnv != 0.0) {   // notes §28
            double speed = lfo->speed + (lfo->speedEnv * vc->env[1].level * velocity_level(vc->velocity, sound->env[1].velocity));

            speed = fmax(0.0, speed);
            hz    = speed * speed * lfo->range;
        }
        double               phase = own ? vc->lfoPhase[l] : v->lfoFree[l];
        double               next  = phase + (hz * seconds);
        double               at    = (seconds / 2.0) - LFO_LATE;   // notes §35: where in the sub-block it is read
        double               heard = phase + (hz * at);
        double               fade  = ((vc->lfoAge[l] + at) < LFO_WAKES) ? 0.0 : lfo_fade(lfo, vc->lfoAge[l] + at);
        double               held  = vc->lfoHeld[l];

        vc->lfoAge[l]  += seconds;

        if (next >= 1.0) {
            next          -= floor(next);
            vc->lfoHeld[l] = next_random(&vc->noiseSeed);

            if (vc->started == v->clock) {   // notes §34: the next note goes on from the voice started last
                v->lfoFreeHeld[l] = vc->lfoHeld[l];
            }
        }
        vc->lfoPhase[l] = next;
        double               value = (lfo_wave(lfo->shape, heard - floor(heard), (heard >= 1.0) ? vc->lfoHeld[l] : held) + lfo->offset) * fade;   // notes §15: the offset fades in too

        if (lfo->soften > 0.0) {   // notes §15: smoothed, the faster the LFO the less
            double steps = seconds * SN2_ENGINE_HZ / SN2_ENV_TICK;
            double part  = fmin(1.0, 256.0 * lfo->soften * hz * 2.0 * SN2_ENV_TICK / SN2_ENGINE_HZ);

            value = vc->lfoValue[l] + ((value - vc->lfoValue[l]) * (1.0 - pow(1.0 - part, steps)));
        }
        vc->lfoValue[l] = value;

        *cutoff        += value * sound->lfoCutoff[l];

        for (int o = 0; o < SN2_OSCS; o++) {
            vc->lfoSemis[o] += value * sound->osc[o].lfoPitch[l];
            vc->syncMod[o]  += LFO_TO_LEVEL * value * sound->osc[o].syncLfo[l];   // sn2Osc notes §5: an LFO counts half, as on the levels
            width[o]        += value * sound->osc[o].lfoWidth[l];
        }
    }
}

// voices notes §12, §33: a note always glides - with no Glide Time, or on Auto from a key let go, over in under a millisecond
static void start_glide(const tSn2Voices * v, const tSn2Sound * sound, tSn2Voice * pick, uint8_t note, bool held) {
    static const double kFixed[8] = {-2.0, 2.0, -5.0, 5.0, -7.0, 7.0, -12.0, 12.0};

    // voices notes §12a: from the pitch this voice had reached, mid-glide or not; a voice never played, from the last note
    double              from      = (pick->note > 0) ? ((double)pick->note + pick->glide) : (double)v->lastNote;

    pick->glide      = 0.0;
    pick->glideShort = (sound->glideType == 1) && sound->mono && !held;   // notes §12b: Auto only means something in mono

    if (sound->glideType >= 2) {
        pick->glide = kFixed[(sound->glideType - 2) & 7];
    } else if (v->lastNote >= 0) {
        pick->glide = from - (double)note;
    }
    pick->glideHeard = pick->glide;
    sn2_twin_glide(pick->glideShort ? 0.0 : sound->glideTime, sound->glideCurve == 1, pick->glide, &pick->glideStep, &pick->glideShare);
}

// notes §24: the voices a key takes, and each one's number, from the last down
static uint32_t unison_voices(const tSn2Voices * v, const tSn2Sound * sound) {
    uint32_t n = (sound->unison > 0) ? (uint32_t)sound->unison : 1;

    return (n < v->limit) ? n : v->limit;
}

static int unison_which(const tSn2Sound * sound, uint32_t at) {
    return (sound->unison > 0) ? (sound->unison - 1 - (int)at) : 0;
}

static double glide_after(const tSn2Voice * vc, double ticks) {
    double size = fabs(vc->glide);
    double left = size - (vc->glideStep * ticks);

    if (vc->glideShare > 0.0) {
        double even = vc->glideStep / vc->glideShare;

        left = ((size + even) * pow(1.0 - vc->glideShare, ticks)) - even;
    }
    return (left <= 0.0) ? 0.0 : copysign(left, vc->glide);
}

// notes §33: moved tick by tick, and heard as the one pitch that takes the oscillators as far
static void advance_glide(tSn2Voice * vc, const tSn2Sound * sound, double ticks) {
    int    steps = (int)ceil(ticks);
    double far   = 0.0;

    if (vc->glide == 0.0) {
        vc->glideHeard = 0.0;
        return;
    }

    for (int t = 0; t < steps; t++) {
        far      += pow(2.0, ((sound->glideStyle == 1) ? round(vc->glide) : vc->glide) / 12.0);
        vc->glide = glide_after(vc, ticks / steps);
    }

    vc->glideHeard = 12.0 * log2(far / steps);
}

// A number per note, no two neighbours alike
static uint32_t scattered(uint32_t x) {
    x = (x ^ (x >> 16)) * 0x45D9F3Bu;
    x = (x ^ (x >> 16)) * 0x45D9F3Bu;

    return x ^ (x >> 16);
}

// sn2Twin notes §9: the voice's twin begins the note, where Maths is FIXED
static void start_fixed(tSn2Voices * v, const tSn2Sound * sound, tSn2Voice * pick, uint8_t note, float velocity) {
    if (!sound->fixedPoint || (pick->fixed == NULL)) {
        return;
    }
    uint32_t    words[SN2_TWIN_WORDS];

    uint32_t    carried[SN2_LFOS][SN2_TWIN_LFO_WORDS];
    uint32_t    oscs[SN2_TWIN_OSC_WORDS];
    bool        runOn              = sound->oscsFree && !sound->oscReset; // notes §29
    tSn2Voice * from               = pick;                                // sn2Twin notes §10: a free LFO runs on from the voice started last

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        tSn2Voice * o = &v->voice[i];

        if ((o != pick) && (o->fixed != NULL) && ((from == pick) || (o->started > from->started))) {
            from = o;
        }
    }

    for (int l = 0; l < SN2_LFOS; l++) {
        sn2_twin_lfo_save(from->fixed, l, carried[l]);
    }

    memcpy(words, sound->fixedWords, sizeof(words));

    if (pick->glideShort) {   // notes §33
        words[SN2_TWIN_GLIDE] = 0;
    }
    sn2_twin_note_words(words, note, velocity, pick->glide, pick->which);
    const bool  freeLfos[SN2_LFOS] = {!sound->lfo[0].keyed, !sound->lfo[1].keyed};

    sn2_twin_osc_save(pick->fixed, oscs);
    sn2_twin_voice_clear(pick->fixed);
    sn2_twin_voice_seed(pick->fixed, scattered((uint32_t)v->clock));
    sn2_twin_voice_start(pick->fixed, words, runOn, freeLfos);

    if (runOn) {
        sn2_twin_osc_restore(pick->fixed, oscs);   // sn2Twin notes §11
    }

    for (int l = 0; l < SN2_LFOS; l++) {
        if (!sound->lfo[l].keyed) {
            sn2_twin_lfo_restore(pick->fixed, l, carried[l]);
            sn2_twin_lfo_place(pick->fixed, l, sound->lfo[l].shape, v->lfoFree[l], v->lfoFreeHeld[l]);
        }
    }

    pick->quiet = 0;
}

// notes §8: every oscillator begins where Start Phase says
static void start_phases(const tSn2Sound * sound, tSn2Voice * vc) {
    for (int o = 0; o < SN2_OSCS; o++) {
        vc->phase[o] = (sound->startPhase < 0.5) ? (2.0 * sound->startPhase) : ((2.0 * sound->startPhase) - 2.0);
    }
}

// notes §29: Osc Reset - the oscillators start again under a voice still sounding, each jump declicked
static void reset_phases(const tSn2Sound * sound, tSn2Voice * vc) {
    start_phases(sound, vc);

    for (int o = 0; o < SN2_OSCS; o++) {
        vc->window[o] = 1.0;
        synthlib_declick_mark(&vc->click[o]);
    }

    synthlib_declick_mark(&vc->clickFixed);

    if (sound->fixedPoint && (vc->fixed != NULL)) {
        sn2_twin_osc_seed(vc->fixed, vc->phase);
        sn2_twin_osc_open(vc->fixed);
    }
}

// notes §13: the instrument's envelopes run at the velocity's height, so a new velocity is only heard as they move
static void keep_height(tSn2Env * env, double was, double now, double amount) {
    double height = velocity_level(now, amount);

    if (height > 0.0) {
        env->level *= velocity_level(was, amount) / height;
        env->from  *= velocity_level(was, amount) / height;
    }
}

// notes §13: a sounding voice takes a note - nothing is cut, and only what is asked for begins again
static void play_again(tSn2Voices * v, const tSn2Sound * sound, tSn2Voice * vc, uint8_t note, float velocity, unsigned envs, bool held) {
    bool           delay[SN2_LFOS];
    tSn2TwinAgain again = {.envs = envs, .glideSet = (sound->glideType >= 2)};

    keep_height(&vc->amp, vc->velocity, velocity, sound->ampVelocity);

    for (int e = 0; e < SN2_MOD_ENVS; e++) {
        keep_height(&vc->env[e], vc->velocity, velocity, sound->env[e].velocity);
    }

    vc->gate     = true;
    vc->note     = note;
    vc->velocity = velocity;
    vc->started  = ++v->clock;
    vc->quiet    = 0;

    for (int l = 0; l < SN2_LFOS; l++) {
        delay[l]         = !held || !sound->lfo[l].single;

        if (sound->lfo[l].keyed) {
            vc->lfoPhase[l] = lfo_again_phase(sound->lfo[l].shape);
        }

        if (delay[l]) {
            vc->lfoAge[l] = 0.0;
        }
        again.lfo[l]     = sound->lfo[l].keyed;
        again.delay[l]   = delay[l];
        again.fadeOut[l] = sound->lfo[l].fadeOut;
    }

    if ((envs & 1) != 0) {
        sn2_env_start(&vc->amp, sound->envRepeats[0]);
    }

    for (int e = 0; e < SN2_MOD_ENVS; e++) {
        if ((envs & (2u << e)) != 0) {
            sn2_env_start(&vc->env[e], sound->envRepeats[1 + e]);
        }
    }

    if (sound->fixedPoint && (vc->fixed != NULL)) {   // sn2Twin notes §12
        uint32_t words[SN2_TWIN_WORDS];

        memcpy(words, sound->fixedWords, sizeof(words));

        if (vc->glideShort) {   // notes §33
            words[SN2_TWIN_GLIDE] = 0;
        }
        sn2_twin_note_words(words, note, velocity, vc->glide, vc->which);
        sn2_twin_voice_again(vc->fixed, words, &again);
    }

    if (sound->oscReset && ((envs & 1u) != 0u)) {   // notes §29: not a legato note
        reset_phases(sound, vc);
    }
    set_pitch(vc, sound, v->rate);
}

static void held_remove(tSn2Voices * v, uint8_t note) {
    for (uint32_t i = 0; i < v->heldCount; i++) {
        if (v->heldNote[i] == note) {
            memmove(&v->heldNote[i], &v->heldNote[i + 1], (v->heldCount - i - 1) * sizeof(v->heldNote[0]));
            memmove(&v->heldVelocity[i], &v->heldVelocity[i + 1], (v->heldCount - i - 1) * sizeof(v->heldVelocity[0]));
            v->heldCount--;
            return;
        }
    }
}

// A key let go: the envelopes release, except a one-shot's (sn2Envelope notes §3)
static void let_go(const tSn2Sound * sound, tSn2Voice * voice) {
    voice->gate = false;

    if ((voice->fixed != NULL) && voice->fixed->sounding && !sound->oneShot) {
        sn2_twin_voice_release(voice->fixed);
    }

    if (!sound->oneShot) {
        sn2_env_release(&voice->amp);

        for (int e = 0; e < SN2_MOD_ENVS; e++) {
            sn2_env_release(&voice->env[e]);
        }
    }
}

// notes §21, §24: the key's own voice where Piano restarts it, else a free voice, else the oldest let go, else the oldest;
// never one this key has just taken
static tSn2Voice * choose_voice(tSn2Voices * v, const tSn2Sound * sound, uint8_t note, uint64_t since) {
    tSn2Voice * best = NULL;
    int         rank = 0;

    for (uint32_t i = 0; i < v->limit; i++) {
        tSn2Voice * vc = &v->voice[i];
        int         r  = vc->active ? (vc->gate ? 1 : 2) : 3;

        if (vc->started > since) {
            continue;
        }

        if ((sound->piano || sound->sameVoice) && vc->active && (vc->note == note)) {
            r = 4;
        }

        if ((best == NULL) || (r > rank) || ((r == rank) && (r < 3) && (vc->started < best->started))) {
            best = vc;
            rank = r;
        }
    }

    return (best != NULL) ? best : &v->voice[0];
}

static void poly_voice(tSn2Voices * v, const tSn2Sound * sound, tSn2Voice * pick, uint8_t note, float velocity) {
    bool sounding = pick->active;

    pick->active     = true;
    pick->gate       = true;
    start_glide(v, sound, pick, note, false);
    pick->note       = note;
    pick->velocity   = velocity;

    for (int o = 0; o < SN2_OSCS; o++) {
        pick->window[o] = 1.0;   // sn2Osc notes §7
    }

    // voices notes §8
    if (sound->oscReset && sounding) {   // notes §29: taken from another note
        reset_phases(sound, pick);
    } else if (sound->oscReset || !sound->oscsFree) {
        start_phases(sound, pick);
        memset(pick->cleanHist, 0, sizeof(pick->cleanHist));   // notes §17: a restarted wave starts its filter clean
    }
    set_pitch(pick, sound, v->rate);

    pick->started    = ++v->clock;

    start_fixed(v, sound, pick, note, velocity);
    pick->noiseSeed  = pick->noiseSeed ? pick->noiseSeed : (uint32_t)((v->clock * 2654435761u) | 1u);
    pick->noiseCount = pick->noiseCount ? pick->noiseCount : (uint32_t)((0x41u + (v->clock * 2654435761u)) & 0xFFFFFFu);
    lfo_restart(v, pick, sound);

    if (!sounding) {   // notes §31: the last note's Env 2 and Env 3 may have been left part way
        pick->amp = (tSn2Env){
            0
        };
        memset(pick->env, 0, sizeof(pick->env));
    }
    sn2_env_start(&pick->amp, sound->envRepeats[0]);

    for (int e = 0; e < SN2_MOD_ENVS; e++) {
        sn2_env_start(&pick->env[e], sound->envRepeats[1 + e]);
    }

    if (pick->amp.level <= 0.0) {
        sn2_filter_reset(&pick->filter);    // a voice starting from silence starts with a quiet filter
    }
}

// voices notes §13, §24: every unison voice moves with the key
static void mono_play(tSn2Voices * v, const tSn2Sound * sound, uint8_t note, float velocity) {
    uint32_t n = unison_voices(v, sound);

    for (uint32_t at = 0; at < n; at++) {
        tSn2Voice * vc   = &v->voice[at];
        bool        held = vc->active && vc->gate;

        vc->which = unison_which(sound, at);

        if (vc->active) {   // notes §13: still sounding, held or let go
            start_glide(v, sound, vc, note, held);
            play_again(v, sound, vc, note, velocity, held ? sound->triggers : 7u, held);
        } else {
            poly_voice(v, sound, vc, note, velocity);
        }
    }

    v->lastNote = note;
}

void sn2_voices_note_on(tSn2Voices * v, const tSn2Sound * sound, uint8_t note, float velocity) {
    uint32_t n     = unison_voices(v, sound);
    uint64_t since = v->clock;

    v->pedalled[note & 0x7F] = false;

    if (sound->mono) {
        held_remove(v, note);
        v->heldNote[v->heldCount]     = note;
        v->heldVelocity[v->heldCount] = velocity;
        v->heldCount++;
        mono_play(v, sound, note, velocity);
        return;
    }
    v->heldCount             = 0;

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        if (!sound->piano && !sound->sameVoice && v->voice[i].gate && (v->voice[i].note == note)) {   // notes §21: Stack lets the key's last voices go
            let_go(sound, &v->voice[i]);
        }
    }

    for (uint32_t at = 0; at < n; at++) {
        tSn2Voice * pick = choose_voice(v, sound, note, since);

        pick->which = unison_which(sound, at);

        if ((sound->piano || sound->sameVoice) && pick->active && (pick->note == note)) {   // notes §21
            start_glide(v, sound, pick, note, false);
            play_again(v, sound, pick, note, velocity, sound->piano ? 7u : sound->triggers, !sound->piano);
        } else {
            poly_voice(v, sound, pick, note, velocity);
        }
    }

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {   // what this key had beyond the voices it takes now
        if (v->voice[i].gate && (v->voice[i].note == note) && (v->voice[i].started <= since)) {
            let_go(sound, &v->voice[i]);
        }
    }

    v->lastNote = note;
}

static void release_note(tSn2Voices * v, const tSn2Sound * sound, uint8_t note);

// A key let go with the pedal down waits for the pedal
void sn2_voices_note_off(tSn2Voices * v, const tSn2Sound * sound, uint8_t note) {
    if (sound->pedal) {
        v->pedalled[note & 0x7F] = true;
        return;
    }
    release_note(v, sound, note);
}

static void release_note(tSn2Voices * v, const tSn2Sound * sound, uint8_t note) {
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

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        if (v->voice[i].active && (v->voice[i].note == note)) {
            let_go(sound, &v->voice[i]);
        }
    }
}

// notes §25: the whole engine into another, the fixed twins into the copy's own memory
void sn2_voices_copy(tSn2Voices * to, const tSn2Voices * from) {
    tSn2TwinVoice * mine = to->fixed;

    memcpy(to, from, sizeof(*to));
    to->fixed = mine;

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        to->voice[i].fixed = ((from->voice[i].fixed != NULL) && (mine != NULL)) ? &mine[i] : NULL;
    }

    if ((mine != NULL) && (from->fixed != NULL)) {
        memcpy(mine, from->fixed, SN2_MAX_VOICES * sizeof(tSn2TwinVoice));
    }
}

// notes §25: every sounding note into its release, whatever holds it
void sn2_voices_release_all(tSn2Voices * v, const tSn2Sound * sound) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        if (v->voice[i].active) {
            let_go(sound, &v->voice[i]);
        }
    }
}

void sn2_voices_all_off(tSn2Voices * v) {
    v->heldCount = 0;
    memset(v->pedalled, 0, sizeof(v->pedalled));

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        v->voice[i].active = false;
        v->voice[i].gate   = false;
        v->voice[i].amp    = (tSn2Env){
            0
        };
        sn2_filter_reset(&v->voice[i].filter);
        memset(v->voice[i].env, 0, sizeof(v->voice[i].env));
    }
}

static void smooth_toward(tSn2Smooth * s, double target, double rate) {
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

static double smooth_advance(tSn2Smooth * s, uint32_t frames) {
    if (s->left > (double)frames) {
        s->current += s->step * frames;
        s->left    -= frames;
    } else {
        s->current = s->target;
        s->left    = 0.0;
    }
    return s->current;
}

// voices notes §11: the pole's corner, from Soften
static double noise_corner(double soften) {
    double octave = floor(soften / 16.0);

    return fmin(1.0, pow(2.0, octave) * (1.0 + (soften / 16.0) - octave) / 256.0);
}

// voices notes §11: one pole of low pass, less its corner's part of what it held
static double next_noise(tSn2Voice * vc, double corner) {
    double was  = vc->noiseLow;

    vc->noise     = ((2 * vc->noiseCount * vc->noise) + vc->noiseCount + 1) & 0xFFFFFFu;   // the instrument's own, not quite white
    vc->noiseCount++;
    double step = (((vc->noise >= 0x800000u) ? ((double)vc->noise - 16777216.0) : (double)vc->noise) / 8388608.0) - was;

    vc->noiseLow += corner * fmin(1.0, fmax(-1.0, step));   // a word holds no more
    vc->noise     = (vc->noise * 0xAAAAAAu) & 0xFFFFFFu;
    return vc->noiseLow - (corner * was);
}

// voices notes §10
static double velocity_level(double velocity, double amount) {
    return sn2_twin_velocity(velocity, amount);   // notes §10
}

// sn2Osc notes §5: one sample of an oscillator, free or synced
static double osc_sample(const double * edge, tSn2OscShape shape, double phase, double ratio, double stretch, double width) {
    return (ratio > 0.0) ? sn2_osc_sample_synced(edge, shape, phase, ratio, stretch, width) : sn2_osc_sample(edge, shape, phase, stretch, width);
}

// notes §26: the same answer as sn2_osc_stretch(), worked out again only when what it is worked out from has moved
static double stretch_of(tSn2StretchMemo * m, tSn2OscShape shape, double increment, double soften) {
    if (!m->valid || (m->shape != (int)shape) || (m->increment != increment) || (m->soften != soften)) {
        *m = (tSn2StretchMemo){
            true, (int)shape, increment, soften, sn2_osc_stretch(shape, increment, soften)
        };
    }
    return m->value;
}

// sn2Osc notes §5, §6: the slave's ratio and its edge, with Skew from where the oscillator is in its cycle
static double sync_now(tSn2StretchMemo * m, const tSn2OscSound * os, double soften, double sync, double phase, double increment, double * stretch) {
    sync     = fmax(0.0, sync - (24.0 * os->skew * phase));
    *stretch = stretch_of(m, os->shape, increment * pow(2.0, fmin(sync, 1536.0) / 24.0), soften);   // past the cap too, by 64 octaves at most
    return sn2_sync_ratio(sync, increment);
}

// The three envelopes' steps, for a key (envelope notes §5)
static void env_shapes(const tSn2Sound * sound, int note, tSn2EnvShape * amp, tSn2EnvShape mods[SN2_MOD_ENVS]) {
    const tSn2EnvDials dials = {0.0, sound->ampAttack, sound->ampDecay, sound->ampSustain, sound->ampRelease, sound->ampSustainTime, sound->ampSustainRate, sound->envTrack[0]};

    sn2_env_shape(&dials, true, sound->oneShot, note, amp);

    for (int e = 0; e < SN2_MOD_ENVS; e++) {
        const tSn2ModEnv * m = &sound->env[e];
        const tSn2EnvDials d = {m->delay, m->attack, m->decay, m->sustain, m->release, m->sustainTime, m->sustainRate, sound->envTrack[1 + e]};

        sn2_env_shape(&d, false, sound->oneShot, note, &mods[e]);
    }
}

static void render_sub_block(tSn2Voices * v, const tSn2Sound * sound, double cutoff, double res, const tSn2EnvShape * amp, const tSn2EnvShape * mods,
                             float * out, uint32_t from, uint32_t frames, double gain) {
    const float * in1     = (v->input[0] != NULL) ? (v->input[0] + from) : NULL;
    const float * in2     = (v->input[1] != NULL) ? (v->input[1] + from) : NULL;
    double        drive   = sn2_filter_drive_word(sound->overdrive);
    double        bend    = sn2_filter_drive_bend(sound->overdrive);
    bool          tracked = (sound->envTrack[0] != 64) || (sound->envTrack[1] != 64) || (sound->envTrack[2] != 64);

    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        tSn2Voice * vc = &v->voice[i];

        if (!vc->active) {
            continue;
        }
        advance_glide(vc, sound, (double)frames / SN2_ENV_TICK);   // notes §12c: whichever maths plays the voice

        if (sound->fixedPoint && (vc->fixed != NULL) && vc->fixed->sounding) {   // sn2Twin notes §9: the voice in the instrument's own words
            double bend[SN2_OSCS];

            for (int o = 0; o < SN2_OSCS; o++) {
                bend[o] = sound->bend * sound->osc[o].bendRange;
            }

            sn2_twin_voice_live(vc->fixed, sound->fixedWords, sound->wheel, sound->pressure, bend, (sound->tempo > 0.0) ? sound->tempo : 120.0);

            for (uint32_t f = 0; f < frames; f++) {
                sn2_twin_voice_input(vc->fixed, (in1 != NULL) ? in1[f] : 0.0f, (in2 != NULL) ? in2[f] : 0.0f);
                double y = synthlib_declick_run(&vc->clickFixed, sn2_twin_voice_sample(vc->fixed) * FIXED_GAIN); // notes §29

                out[f]   += (float)y;                                                                             // sn2Twin notes §9: the program's volume is already in the voice's words
                vc->quiet = (vc->gate || (fabs(y) > 1e-6)) ? 0 : (vc->quiet + 1);
            }

            if (vc->quiet >= ((!vc->gate && sn2_twin_voice_over(vc->fixed)) ? FIXED_OVER : FIXED_QUIET)) {
                vc->active          = false;
                vc->fixed->sounding = false;
            }
            continue;
        }
        tSn2EnvShape         ownAmp, ownMods[SN2_MOD_ENVS];
        const tSn2EnvShape * ampShape                 = amp;
        const tSn2EnvShape * modShape                 = mods;

        if (tracked) {   // envelope notes §5
            env_shapes(sound, vc->note, &ownAmp, ownMods);
            ampShape = &ownAmp;
            modShape = ownMods;
        }
        double               lfoCut;
        double               width[SN2_OSCS];

        lfo_advance(v, vc, sound, (double)frames / v->rate, &lfoCut, width);

        for (int o = 0; o < SN2_OSCS; o++) {   // notes §22: Env 2 and Env 3 to pitch, as the LFOs
            for (int e = 0; e < SN2_MOD_ENVS; e++) {
                vc->lfoSemis[o] += vc->env[e].level * velocity_level(vc->velocity, sound->env[e].velocity) * sound->osc[o].envPitch[e];
            }
        }

        set_pitch(vc, sound, v->rate);
        double               stretch[SN2_OSCS];
        const double         source[SN2_LEVEL_ROUTES] = {sound->wheel, vc->env[0].level * velocity_level(vc->velocity, sound->env[0].velocity), vc->env[1].level * velocity_level(vc->velocity, sound->env[1].velocity), LFO_TO_LEVEL * vc->lfoValue[0], LFO_TO_LEVEL * vc->lfoValue[1]}; // what the routes follow

        double               noiseSoften              = sound->noiseSoften;

        for (int r = 0; r < SN2_LEVEL_ROUTES; r++) {   // notes §23
            noiseSoften += 2.0 * source[r] * sound->noiseRoute[r];
        }

        double               corner                   = noise_corner(fmin(127.99, fmax(0.0, noiseSoften)));

        for (int o = 0; o < SN2_OSCS; o++) {   // notes §23: the wheel, Env 2 and Env 3 to pulse width, twice as far as the LFOs
            for (int r = 0; r < 3; r++) {
                width[o] += source[r] * sound->osc[o].widthRoute[r];
            }
        }

        double               level                    = velocity_level(vc->velocity, sound->ampVelocity) * ((sound->unison > 0) ? ((16.0 - sound->unison) / 16.0) : 1.0);   // notes §24
        tSn2FilterCoeffs     coeffs;

        // voices notes §9
        double               moved                    = (((double)vc->note - 60.0) * sound->tracking) + (((sound->wheel * sound->wheelCutoff) + (sound->pressure * sound->pressureCutoff)) * ENV_TO_CUTOFF) + lfoCut;

        for (int e = 0; e < SN2_MOD_ENVS; e++) {
            moved += source[1 + e] * sound->env[e].amount * ENV_TO_CUTOFF;
        }

        double               resonance                = (sound->wheel * sound->wheelResonance) + (sound->pressure * sound->pressureResonance); // notes §23

        for (int r = 0; r < 4; r++) {
            resonance += source[1 + r] * sound->resRoute[r];
        }

        const bool           spread                   = sn2_filter_has_width(sound->filterType); // notes §36: there the routes move the width instead

        sn2_filter_coeffs(sound->filterType, sound->filterSlope, cutoff + moved, fmin(127.0, fmax(0.0, res + (spread ? 0.0 : (resonance * ROUTE_STEPS)))), sound->normalise, fmin(127.0, fmax(0.0, sound->filterWidth + (spread ? (resonance * ROUTE_STEPS) : 0.0))), &coeffs);

        // notes §19: each mixer level moved by the wheel, Env 2, Env 3 and the LFOs
        const double         base[SN2_LEVEL_SLOTS]    = {sound->osc[0].level, sound->osc[1].level, sound->osc[2].level, sound->ring13, sound->ring23, sound->noiseLevel};
        double               slot[SN2_LEVEL_SLOTS];

        for (int s = 0; s < SN2_LEVEL_SLOTS; s++) {
            slot[s] = base[s];

            for (int r = 0; r < SN2_LEVEL_ROUTES; r++) {
                slot[s] += source[r] * sound->levelRoute[s][r];
            }

            slot[s] = fmin(1.0, fmax(0.0, slot[s]));
        }

        double               oscLevel[SN2_OSCS];
        double               ratio[SN2_OSCS];  // sn2Osc notes §5: the sync slave's, 0 free
        double               syncAt[SN2_OSCS]; // its Sync, before Skew
        double               soften[SN2_OSCS];

        for (int o = 0; o < SN2_OSCS; o++) {
            const tSn2OscSound * os = &sound->osc[o];
            bool                 on = (os->sync > 0.0) || (os->syncLfo[0] != 0.0) || (os->syncLfo[1] != 0.0) || (os->syncEnv2 != 0.0) || (os->syncEnv3 != 0.0)
                                      || (os->syncWheel != 0.0) || (os->skew != 0.0) || (os->keySync != 0.0);

            syncAt[o]   = os->sync + vc->syncMod[o] + (source[1] * os->syncEnv2) + (source[2] * os->syncEnv3) + (sound->wheel * os->syncWheel) - (os->keySync * ((double)vc->note + vc->glideHeard - 60.0));   // sn2Osc notes §5, §8
            soften[o]   = os->soften;

            for (int r = 0; r < SN2_LEVEL_ROUTES; r++) {   // notes §23
                soften[o] += source[r] * os->softenRoute[r] * ROUTE_STEPS;
            }

            soften[o]   = fmin(127.0, fmax(0.0, soften[o]));
            stretch[o]  = stretch_of(&vc->stretchMemo[o][0], os->shape, vc->increment[o], soften[o]);
            ratio[o]    = on ? sync_now(&vc->stretchMemo[o][1], os, soften[o], syncAt[o], vc->phase[o], vc->increment[o], &stretch[o]) : 0.0;
            oscLevel[o] = slot[o];
        }

        double               ring13     = slot[3];
        double               ring23     = slot[4];
        double               noiseLevel = slot[5];

        // notes §18: FM depth from each slot's level, squared; a slot set to FM is not heard as ring or noise
        double               fmD13      = sound->fm13 ? (FM_DEPTH * pow(ring13 * 128.0, 2.0)) : 0.0;
        double               fmD23      = sound->fm23 ? (FM_DEPTH * pow(ring23 * 128.0, 2.0)) : 0.0;
        double               fmDN       = sound->fmNoise ? (FM_DEPTH * pow(noiseLevel * 128.0, 2.0)) : 0.0;
        bool                 fm         = (fmD13 != 0.0) || (fmD23 != 0.0) || (fmDN != 0.0);

        for (uint32_t f = 0; f < frames; f++) {
            double mix      = 0.0;
            double noiseFm  = vc->noiseLow;   // notes §18: before this sample's
            double noiseNow = next_noise(vc, corner);

            for (int e = 0; e < SN2_MOD_ENVS; e++) {
                (void)sn2_env_next(&vc->env[e], &modShape[e]);
            }

            double wave[SN2_OSCS];

            for (int o = 0; o < SN2_OSCS; o++) {
                const tSn2OscSound * os  = &sound->osc[o];

                double               wid = fmin(2.0, fmax(0.0, width[o]));

                bool                 fm3 = fm && (o == 2);   // notes §18: Osc 3 is the one modulated

                if (os->shape >= eTiOscIn1) {   // sn2Osc notes §3: the input is the oscillator, whatever its pitch and window
                    const float * in = (os->shape == eTiOscIn1) ? in1 : in2;

                    wave[o] = (in != NULL) ? in[f] : 0.0;

                    for (int k = 0; v->clean && (k < CLEAN_FACTOR); k++) {
                        vc->cleanHist[o][(vc->cleanAt + k) % SN2_CLEAN_TAPS] = wave[o];
                    }

                    mix    += wave[o] * oscLevel[o];
                    continue;
                }

                if ((os->skew != 0.0) && ((f & 3) == 0)) {   // sn2Osc notes §6: as often as the instrument's slow words
                    ratio[o] = sync_now(&vc->stretchMemo[o][1], os, soften[o], syncAt[o], vc->phase[o], vc->increment[o], &stretch[o]);
                }

                if (v->clean) {   // notes §17: the same law at four times the rate, then the low-pass back down
                    double * h    = vc->cleanHist[o];

                    for (int k = 0; k < CLEAN_FACTOR; k++) {
                        h[(vc->cleanAt + k) % SN2_CLEAN_TAPS] = synthlib_declick_run(&vc->click[o], osc_sample(v->edge, os->shape, vc->phase[o], ratio[o], stretch[o], wid) * vc->window[o]);   // notes §29
                        double sub = vc->increment[o];

                        if (fm3) {   // Osc 1's and Osc 2's own sub-steps, not their filtered output
                            uint32_t at = (vc->cleanAt + k) % SN2_CLEAN_TAPS;

                            sub += fmin(fmax(sub * ((fmD13 * vc->cleanHist[0][at]) + (fmD23 * vc->cleanHist[1][at]) + (fmDN * noiseFm)), -FM_MOST), FM_MOST);
                        }
                        vc->phase[o]                         += sub / CLEAN_FACTOR;
                        vc->window[o]                        -= vc->window[o] * os->windowFall / CLEAN_FACTOR;

                        if ((vc->phase[o] >= 1.0) || (vc->phase[o] < -1.0)) {   // a step through zero runs backwards
                            vc->phase[o] += (vc->phase[o] >= 1.0) ? -2.0 : 2.0;
                            vc->window[o] = 1.0;
                        }
                    }

                    double   y    = 0.0;
                    uint32_t at   = (vc->cleanAt + CLEAN_FACTOR) % SN2_CLEAN_TAPS; // the oldest sample

                    uint32_t wrap = SN2_CLEAN_TAPS - at;                           // notes §17a: the ring in two straight runs, summed in the same order

                    for (uint32_t n = 0; n < wrap; n++) {
                        y += gCleanFir[n] * h[at + n];
                    }

                    for (uint32_t n = wrap; n < SN2_CLEAN_TAPS; n++) {
                        y += gCleanFir[n] * h[n - wrap];
                    }

                    wave[o] = y;
                } else {
                    wave[o]        = synthlib_declick_run(&vc->click[o], osc_sample(v->edge, os->shape, vc->phase[o], ratio[o], stretch[o], wid) * vc->window[o]);   // notes §29
                    vc->window[o] -= vc->window[o] * os->windowFall;
                    double inc = vc->increment[o];

                    if (fm3) {   // through zero, within a cycle a sample
                        inc += fmin(fmax(inc * ((fmD13 * wave[0]) + (fmD23 * wave[1]) + (fmDN * noiseFm)), -FM_MOST), FM_MOST);
                    }
                    vc->phase[o]  += inc;

                    if ((vc->phase[o] >= 1.0) || (vc->phase[o] < -1.0)) {
                        vc->phase[o] += (vc->phase[o] >= 1.0) ? -2.0 : 2.0;
                        vc->window[o] = 1.0;
                    }
                }
                mix += wave[o] * oscLevel[o];
            }

            double around = 0.0;   // notes §20: Filter OSCs Bypass
            double noise  = sound->fmNoise ? 0.0 : (noiseNow * noiseLevel);

            vc->cleanAt = (vc->cleanAt + CLEAN_FACTOR) % SN2_CLEAN_TAPS;
            mix        += RING_GAIN * wave[2] * ((sound->fm13 ? 0.0 : (wave[0] * ring13)) + (sound->fm23 ? 0.0 : (wave[1] * ring23)));

            if (sound->oscsAround) {
                around = mix;
                mix    = 2.0 * noise;
            } else {
                mix += noise;
            }
            double y      = sn2_filter_process(&vc->filter, &coeffs, sn2_filter_drive(mix * DRIVE_IN, drive, bend) * FILTER_IN * coeffs.gain) + (around * BYPASS_GAIN);

            out[f]     += (float)(y * sn2_env_next(&vc->amp, ampShape) * level * gain * VOICE_LEVEL);
        }

        if (sn2_env_idle(&vc->amp)) {
            vc->active = false;
            vc->gate   = false;
        }
    }
}

void sn2_voices_set_input(tSn2Voices * v, const float * in1, const float * in2) {
    v->input[0] = in1;
    v->input[1] = in2;
}

bool sn2_sound_uses_input(const tSn2Sound * sound) {
    for (int o = 0; o < SN2_OSCS; o++) {
        if (sound->osc[o].shape >= eTiOscIn1) {
            return true;
        }
    }

    return false;
}

static bool last_voice_sounds(const tSn2Voices * v) {
    for (uint32_t i = 0; i < SN2_MAX_VOICES; i++) {
        if (v->voice[i].active && (v->voice[i].started == v->clock)) {
            return true;
        }
    }

    return false;
}

static void advance_free_lfos(tSn2Voices * v, const tSn2Sound * sound, uint32_t frames) {
    for (int l = 0; l < SN2_LFOS; l++) {
        v->lfoFree[l] += sound->lfo[l].hz * ((double)frames / v->rate);

        if (v->lfoFree[l] >= 1.0) {
            v->lfoFree[l] -= floor(v->lfoFree[l]);

            if (sound->fixedPoint || !last_voice_sounds(v)) {   // notes §34
                v->lfoFreeHeld[l] = next_random(&v->lfoSeed);
            }
        }
    }
}

// notes §35: how often the float voices' modulation is worked out
static uint32_t lfo_step(const tSn2Sound * sound) {
    for (int l = 0; (l < SN2_LFOS) && !sound->fixedPoint; l++) {
        const tSn2LfoSound * lfo   = &sound->lfo[l];
        double               speed = lfo->speed + fmax(lfo->speedEnv, 0.0);
        double               most  = fmax(lfo->hz, (lfo->speedEnv != 0.0) ? (speed * speed * lfo->range) : 0.0);

        if (((most * SUB_BLOCK) > (FAST_LFO * SN2_ENGINE_HZ)) || (lfo->fadeOut && ((-lfo->fade * SUB_BLOCK / SN2_ENV_TICK) > FAST_LFO))) {
            return FINE_BLOCK;
        }
    }

    return SUB_BLOCK;
}

void sn2_voices_render(tSn2Voices * v, const tSn2Sound * sound, float * out, uint32_t frames, double gain) {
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
    tSn2EnvShape   amp, mods[SN2_MOD_ENVS];

    env_shapes(sound, 60, &amp, mods);

    const uint32_t step = lfo_step(sound);

    // notes §4: the coefficients every sub-block, the same for every voice until keyfollow and envelopes come
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t n      = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double   cutoff = smooth_advance(&v->cutoff, n);
        double   res    = smooth_advance(&v->resonance, n);

        for (uint32_t part = 0; part < n; part += step) {
            uint32_t m = ((n - part) < step) ? (n - part) : step;

            render_sub_block(v, sound, cutoff, res, &amp, mods, out + done + part, done + part, m, gain);
            advance_free_lfos(v, sound, m);
        }

        if ((sound->voicesLevel != 1.0) || ((v->level != 1.0) && (v->level >= 0.0))) {   // notes §28
            double from = (v->level < 0.0) ? sound->voicesLevel : v->level;
            double to   = from + (LEVEL_GLIDE * (sound->voicesLevel - from));

            to       = (fabs(to - sound->voicesLevel) < 1e-5) ? sound->voicesLevel : to;

            for (uint32_t f = 0; f < n; f++) {
                out[done + f] *= (float)(from + ((to - from) * (f + 1) / n));
            }

            v->level = to;
        } else {
            v->level = 1.0;
        }
    }
}
