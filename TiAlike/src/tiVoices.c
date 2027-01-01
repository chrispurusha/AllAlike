/*
 * TiAlike - the voices.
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
// Notes: Docs/code-notes/tiVoices.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "synthlibFixed.h"
#include "tiVoices.h"
#include "tiTone.h"

#define SLAVE_FLAT            (0.48)                            // cents, notes §7k
#define SLAVE_GAIN            (16.0 / 15.0)                     // notes §7k
#define WIDTH_BEND            (18.0 * 130.8128)                 // semitones x Hz, notes §7l
#define PITCH_HOLD_LOWEST     (30.65)                           // Hz, notes §7j
#define SECOND_NOTE           (1.3348398541700344)              // five semitones, tiOsc notes §9c
#define IDLE_BLOCK            (256u)                            // notes §48
#define FREE_LFO_LAG          (-0.0028)                         // notes §20: seconds
#define FREE_LFO3_PHASE       (0.134)                           // notes §20
#define MONO2_GLIDE_LEVEL     (0.4727)                          // notes §10
#define PAIR_PHASE_FIRST      (0.71875)                         // notes §13
#define PAIR_PHASE_STEP       (0.375)
#define PAIR_PHASE_SLIP       (0.0625)
#define FILTER_ENV_LEAD       (0.00015)                         // notes §26: seconds
#define START_BLOCK           (64.0 / 44100.0)                  // notes §13c
#define LFO3_FADE_START       (-0.125)                          // notes §37a: the fade-in waits an eighth of its length
#define LFO3_FADE_SCALE       (46875.0 / (16.0 * SYNTHLIB_Q23)) // notes §37a: a fall-curve word, per update of 16 at 46875 Hz

#define FX_QUIET              (1e-6f)                           // notes §41
#define FX_SLEEP_FRAMES       (TI_DELAY_LINE + TI_REVERB_PRE + TI_REVERB_LINE)
#define MPE_BEND_SEMITONES    (48.0)                            // notes §40: MPE's default per-note bend range
#define SUB_BLOCK             (32u)                             // notes §4
#define DC_BLOCK_POLE         (0.998058)                        // notes §7: on the summed voices, at 44.1 kHz
#define EMPHASIS_FULL_TOP     (128.7676)                        // notes §7h: the pitch, in notes, where the emphasis has gone
#define EMPHASIS_FADE         (32.0)                            // notes §7h: semitones over which it goes
#define OUTPUT_GAIN           (-0.4155)                         // notes §7: a sine at Patch Volume 127 and Filter 1 alone
#define RING_GAIN             (3.0)                             // notes §7
#define RING_OTHER_PATH       (0.44157)                         // notes §7d: -7.1 dB, the ring with either oscillator off Classic
#define FM_WAVE               (16.0)                            // notes §14f: a cycle of phase modulation as a share of Osc 2's frequency
#define PM_PER_STEP           (0.010966)                        // notes §14a: cycles of phase per FM Amount step, for a Classic sine modulator
#define NOISE_LEVEL           (0.719)                           // notes §7
#define SUB_SQUARE            (2.0 / 3.0)                       // notes §7
#define SUB_TRIANGLE          (2.62)                            // notes §7
#define SPLIT_GAIN            (0.75)                            // notes §6, §13a: the edge of a stack, on each side
#define OSC3_GAIN             (0.01332)                         // notes §7: of a sine, per step: Volume is a straight line
#define PAN_HARD              (0.585)                           // notes §7
#define KEY_CENTRE            (60.0)                            // notes §7
#define TUNE_CENTS            (-1.12)                           // notes §7
#define TUNE_SLOPE            (1.55)
#define OSC3_FLAT             (0.42)                            // notes §7b: cents Osc 3's own waves sit below a Classic oscillator
#define CLASSIC_SHARP         (0.27)                            // notes §7: cents a Classic oscillator sits above any other
#define UNISON_AT_C3          (1.0 / sqrt(DETUNE_SLOPE))        // notes §13b: the unison table is the detune at C3
#define DETUNE_SLOPE          (1.393)
#define FIRST_LAST_NOTE       (84)                              // notes §10
#define CUTOFF_TOP            (127.0)                           // notes §11: a cutoff pushed past the top stays there
#define CUTOFF_DIAL_TOP       (128.0)                           // notes §11: and the dial with its matrix stops here before the rest
#define DRIFT_DEPTH           (0.273)                           // notes §7a
#define DRIFT_RAMP_SECONDS    (128.0 * 0.0058057)
#define DRIFT_LAST_DIAL       (92.0)
#define OSC3_DETUNE_BEND      (20.0)                    // notes §7b: past this many cents each further one counts for less
#define OSC3_DETUNE_EASE      (0.04)
#define OSC3_DETUNE_FULL      (51.3)                    // notes §7b: the depth the curve scales, fitted to reference renders
#define WORD_TOP              (1.0 - (1.0 / 8388608.0)) // a 24-bit word's full scale
#define MOD_DEPTH             (128.0)                   // notes §9: full amount, in dial units
#define KEY_DIAL_PER_SEMI     (1.08)                    // notes §11
#define PITCH_MOD_DEPTH       (128.0)                   // notes §9: full amount, in semitones
#define PITCH_MOD_LIMIT       (48.0)                    // notes §24
#define GLIDE_STEP            (64.0 / 44100.0)          // notes §10: seconds between the glide's steps
#define INPUT_UNIT            (-0.4685 / TI_FIXED_UNIT) // notes §44a: a word of the input among the oscillators
#define INPUT_STATIC          (1.7071)                  // notes §44b
#define ATOM_GAIN             (1.815f)                  // notes §45
#define VOCODER_IN            (0.139)                   // notes §46: the carrier's gain, before Osc Volume's drive
#define VOCODER_NOISE         (1.0)                     // notes §46: the noise and the input as carriers
#define VOCODER_INPUT         (3.4)
#define VOCODER_OUT           (3.63)                    // notes §46
#define SPLIT_FOOT            (0.75)                    // notes §44b: the stack's edge, already in SPLIT_GAIN
#define INPUT_NOTE            (36)                      // notes §44b: the note Static's pair stands on
#define FM_INPUT              (2.0)                     // notes §44c
#define PUNCH_SECONDS         (0.03)
#define PUNCH_TAU             (0.0004)
#define PUNCH_LEVEL           (3.817)
#define PUNCH_OCTAVE          (9.6)

// Matrix destinations (the instrument's numbering)
enum {
    kDstVolume        = 1,
    kDstPan           = 3,
    kDstTranspose     = 4,
    kDstPortamento    = 5,
    kDstShape1        = 6,
    kDstWidth1        = 7,
    kDstWave1         = 8,
    kDstPitch1        = 9,
    kDstShape2        = 11,
    kDstWidth2        = 12,
    kDstWave2         = 13,
    kDstPitch2        = 14,
    kDstDetune        = 15,
    kDstFm            = 16,
    kDstEnvPitch      = 17,
    kDstEnvFm         = 18,
    kDstOscBalance    = 20,
    kDstSub           = 21,
    kDstOscVolume     = 22,
    kDstNoise         = 23,
    kDstCutoff1       = 24,
    kDstCutoff2       = 25,
    kDstRes1          = 26,
    kDstRes2          = 27,
    kDstEnvAmt1       = 28,
    kDstEnvAmt2       = 29,
    kDstFilterBalance = 32,
    kDstFAttack       = 33,
    kDstFRelease      = 37,
    kDstAAttack       = 38,
    kDstARelease      = 42,
    kDstLfo1Rate      = 43,
    kDstLfo1Contour   = 44,
    kDstLfo1Pitch1    = 45,
    kDstLfo1Pitch2    = 46,
    kDstLfo1Width     = 47,
    kDstLfo1Res       = 48,
    kDstLfo1Gain      = 49,
    kDstLfo2Rate      = 50,
    kDstLfo2Contour   = 51,
    kDstLfo2Shape     = 52,
    kDstLfo2Fm        = 53,
    kDstLfo2Cut1      = 54,
    kDstLfo2Cut2      = 55,
    kDstLfo2Pan       = 56,
    kDstLfo3Rate      = 57,
    kDstLfo3Amount    = 58,
    kDstNoiseColor    = 91,
    kDstDelayColor    = 92,
    kDstDelaySend     = 67,
    kDstDelayTime     = 68,
    kDstRing          = 90,
    kDstPunch         = 89,
    kDstOsc3Volume    = 97,
    kDstOsc3Pitch     = 98,
    kDstOsc3Detune    = 99,
    kDstLfo1Assign    = 100,
    kDstIndex1        = 73,
    kDstIndex2        = 74,
    kDstLfo2Assign    = 101,
    kDstInterp1       = 2,      // notes §22a: the destinations below re-read their dial, moved by the matrix
    kDstInterp2       = 19,
    kDstUnisonDetune  = 59,
    kDstUnisonSpread  = 60,
    kDstArpLength     = 114,
    kDstArpSwing      = 115,
    kDstArpPattern    = 116,
    kDstFShift1       = 123,
    kDstFShift2       = 124,
    kDstFSpread1      = 125,
    kDstFSpread2      = 126,
    kDstCount         = 128
};

// Sources (the instrument's numbering) past the live controls
enum {
    kSrcAmpEnv = 19,
    kSrcFilterEnv,
    kSrcLfo1,
    kSrcLfo2,
    kSrcLfo3,
    kSrcVelOn,
    kSrcVelOff,
    kSrcKey,
    kSrcRandom,
    kSrcArp,
    kSrcLfo1Uni,
    kSrcLfo2Uni,
    kSrcLfo3Uni,
    kSrc1Percent,
    kSrc10Percent,
    kSrcEnv3 = 38,
    kSrcEnv4
};

// notes §9: where each matrix slot lives: source, then up to three destination and amount pairs (page, index)
typedef struct {
    uint8_t page, index;
} tTiAt;
static const struct {
    tTiAt source, slot[3][2];
} kSlots[6] = {
    {{1,  64}, {{{1,  65}, {1,  66}}, {{2,  90}, {2,  91}}, {{2,  92}, {2,  93}}}},
    {{1,  67}, {{{1,  68}, {1,  69}}, {{1,  70}, {1,  71}}, {{2,  94}, {2,  95}}}},
    {{1,  72}, {{{1,  73}, {1,  74}}, {{1,  75}, {1,  76}}, {{1,  77}, {1,  78}}}},
    {{1, 103}, {{{1, 104}, {1, 105}}, {{2,  96}, {2,  97}}, {{2,  98}, {2,  99}}}},
    {{1, 106}, {{{1, 107}, {1, 108}}, {{2, 100}, {2, 101}}, {{2, 102}, {2, 103}}}},
    {{1, 109}, {{{1, 110}, {1, 111}}, {{2, 104}, {2, 105}}, {{2, 106}, {2, 107}}}},
};

static uint8_t page_byte(const tTiSound * s, tTiAt at) {
    return (at.page == 0) ? s->a[at.index] : ((at.page == 1) ? s->b[at.index] : s->c[at.index]);
}

#ifdef TI_STATE_DUMP
#include <stdio.h>
#include <stdlib.h>

// tirender only (tools/do-tirender): TI_STATE=file writes per-block control words for offline comparison (tirender notes)
static void state_dump(const tTiVoices * v, const tTiVoice * vc, const char * what, double a, double b) {
    static FILE * f     = NULL;
    static int    tried = 0;

    if (!tried) {
        tried = 1;
        f     = getenv("TI_STATE") ? fopen(getenv("TI_STATE"), "w") : NULL;
    }

    if (f != NULL) {
        fprintf(f, "%.6f %d %s %.6f %.6f\n", v->seconds, (int)(vc - v->voice), what, a, b);
    }
}

// TI_RAW=file: the first voice's signal into the filters, one float a sample
static void raw_dump(const tTiVoices * v, const tTiVoice * vc, double x) {
    static FILE * f     = NULL;
    static int    tried = 0;

    if (!tried) {
        tried = 1;
        f     = getenv("TI_RAW") ? fopen(getenv("TI_RAW"), "wb") : NULL;
    }

    if ((f != NULL) && (vc == &v->voice[0])) {
        float y = (float)x;

        fwrite(&y, sizeof(y), 1, f);
    }
}

// TI_TAPS=file: voice 0 at each stage, nine floats a sample (tirender notes: the stage taps)
static double gTapF1, gTapSat;

static void tap_dump(const tTiVoices * v, const tTiVoice * vc, const double * row, int n) {
    static FILE * f     = NULL;
    static int    tried = 0;

    if (!tried) {
        tried = 1;
        f     = getenv("TI_TAPS") ? fopen(getenv("TI_TAPS"), "wb") : NULL;
    }

    if ((f != NULL) && (vc == &v->voice[0])) {
        for (int i = 0; i < n; i++) {
            float y = (float)row[i];

            fwrite(&y, sizeof(y), 1, f);
        }
    }
}

// TI_TAPS_MIX=file: the summed voices before the effects and after them, left and right, four floats a sample
void ti_voices_tap_mix(const float * l0, const float * r0, const float * l1, const float * r1, uint32_t frames) {
    static FILE * f     = NULL;
    static int    tried = 0;

    if (!tried) {
        tried = 1;
        f     = getenv("TI_TAPS_MIX") ? fopen(getenv("TI_TAPS_MIX"), "wb") : NULL;
    }

    for (uint32_t i = 0; (f != NULL) && (i < frames); i++) {
        float row[4] = {l0[i], r0[i], l1[i], r1[i]};

        fwrite(row, sizeof(float), 4, f);
    }
}

// the cutoff control as the filter's index word: 1 + 30 x control points, in 256ths, from 256
static double state_cutoff_index(double cutoff, double rate) {
    double ctrl = fmin(fmax((cutoff / 128.0) + (log2(46875.0 / rate) / 10.0), 0.0), 1.0);

    return fmin(256.0 + (ctrl * 7680.0), 7935.0);
}
#endif

static double bipolar(uint8_t byte) {
    return ((double)byte - 64.0) / 64.0;
}

// notes §22a: a matrix amount, 127 counted as 128 so the top of the dial is full
static double amount_byte(uint8_t byte) {
    return ((byte == 127) ? 64.0 : ((double)byte - 64.0)) / 64.0;
}

static double clamp(double x, double lo, double hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

double ti_voices_engine_rate(double hostRate) {
    static const double kRates[6] = {32000.0, 44100.0, 48000.0, 64000.0, 88200.0, 96000.0};
    bool                fortyFour = (fmod(hostRate, 11025.0) == 0.0);   // the 44.1 kHz family
    double              best = 48000.0, gap = INFINITY;

    for (int i = 0; i < 6; i++) {
        if (kRates[i] == hostRate) {
            return hostRate;
        }
        bool   same = (fmod(kRates[i], 11025.0) == 0.0) == fortyFour;
        double d    = fabs(log(kRates[i] / hostRate)) + (same ? 0.0 : 10.0);   // the same family first, then the nearest

        if (d < gap) {
            gap  = d;
            best = kRates[i];
        }
    }

    return best;
}

void ti_voices_init(tTiVoices * v, double rate) {
    memset(v, 0, sizeof(*v));
    v->limit        = 16;
    v->tempo        = 120.0;           // notes §12: until the host gives one
    v->lastNote     = FIRST_LAST_NOTE; // notes §10: a voice that has never played glides from here
    v->fixedPoint   = false;
    v->antiAlias    = true;
    v->freePhase[2] = FREE_LFO3_PHASE; // notes §20
    ti_arp_reset(&v->arp);
    ti_osc_init();
    ti_voices_set_rate(v, rate);

    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        v->voice[i].noise     = (i * 2654435761u) + 1u;
        v->voice[i].driftSeed = (i * 2246822519u) + 7u;
        v->voice[i].drift     = fmod(((double)i * 0.618034) + 0.3, 2.0) - 1.0;
        v->voice[i].driftStep = ((i & 1u) ? 2.0 : -2.0) * 0.5 / DRIFT_RAMP_SECONDS;

        for (uint32_t l = 0; l < 3; l++) {   // notes §12d: each voice draws its own S&H values
            v->voice[i].lfo[l].noise = (i * 2654435761u) + (l * 40503u) + 99991u;
        }
    }

    for (int l = 0; l < 3; l++) {
        ti_lfo_trigger(&v->monoLfo[l], 0.0, 12345u + l);
    }
}

void ti_voices_set_rate(tTiVoices * v, double rate) {
    v->rate = rate;
    ti_osc_tone(eTiToneClassic, rate, &v->tone[eTiToneClassic]);
    ti_osc_tone(eTiToneHyper, rate, &v->tone[eTiToneHyper]);
    ti_filter_tables(&v->filterTables, rate);
    ti_effects_init(&v->effects, rate);

    for (uint32_t i = 0; i < (TI_MAX_VOICES + TI_INPUT_VOICES); i++) {   // notes §47
        for (int c = 0; c < 4; c++) {
            synthlib_declick_init(&v->voice[i].click[c], rate, SYNTHLIB_DECLICK_SECONDS);
        }
    }
}

void ti_voices_set_fixed(tTiVoices * v, bool fixed) {
    v->fixedPoint = fixed;
}

void ti_voices_set_effects(tTiVoices * v, bool delay, bool reverb) {
    v->effects.delayAllowed  = delay;
    v->effects.reverbAllowed = reverb;
}

// notes §5: the host's position at the start of this block; starting the transport lands held controls
void ti_voices_set_transport(tTiVoices * v, bool playing, double quarterNotes) {
    if (playing && !v->hostPlaying) {
        v->releaseHeld = true;
    }
    v->hostPlaying = playing;
    v->hostBeats   = quarterNotes;
}

// notes §5: a whole new Single takes its values at once, and a change held from the old one is dropped
void ti_voices_new_sound(tTiVoices * v, const tTiSound * s) {
    v->sound  = *s;
    v->heard  = true;
    v->loaded = v->seconds;   // notes §20: the free LFOs start again

    for (int l = 0; l < 3; l++) {
        ti_lfo_trigger(&v->monoLfo[l], 0.0, 12345u + (uint32_t)l);   // as at the start
        v->monoSync[l] = true;
    }
}

void ti_voices_set_tempo(tTiVoices * v, double bpm) {
    if (bpm > 1.0) {               // notes §12: otherwise the last the host gave
        v->tempo       = bpm;
        v->effects.bpm = bpm;
    }
}

static void gate_voice(tTiVoice * vc, bool on) {
    ti_env_gate(&vc->amp, on);
    ti_env_gate(&vc->filterEnv, on);
    ti_env_gate(&vc->env3, on);
    ti_env_gate(&vc->env4, on);
}

void ti_voices_set_limit(tTiVoices * v, uint32_t limit) {
    limit    = (limit < 1u) ? 1u : ((limit > TI_MAX_VOICES) ? TI_MAX_VOICES : limit);
    v->limit = limit;

    // notes §2: voices above a lowered limit are released, not cut
    for (uint32_t i = limit; i < TI_MAX_VOICES; i++) {
        v->voice[i].gate = false;
        gate_voice(&v->voice[i], false);
    }
}

static bool arp_on(const tTiVoices * v);

// notes §40: every sounding voice on the key - a unison stack has several
void ti_voices_key_pressure(tTiVoices * v, uint8_t note, double value) {
    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        if (v->voice[i].active && v->voice[i].gate && (v->voice[i].note == note)) {
            v->voice[i].keyPressure = value;
        }
    }
}

// notes §40: in MPE a member channel's pressure and bend are its own notes'; otherwise any channel's are the channel's
void ti_voices_channel_control(tTiVoices * v, uint8_t channel, tTiControlId id, double value) {
    if ((v->pressureMode != eTiPressureMpe) || (channel == 0) || (channel >= TI_MIDI_CHANNELS)) {
        ti_voices_control(v, id, value);
    } else if (id == eTiCtlPressure) {
        v->mpePressure[channel] = value;
    } else if (id == eTiCtlBend) {
        v->mpeBend[channel] = value;
    }
}

void ti_voices_control(tTiVoices * v, tTiControlId id, double value) {
    bool lifted = (id == eTiCtlHold) && (v->control[id] >= 0.5) && (value < 0.5) && !arp_on(v);   // notes §33: with the arpeggiator the pedal is its Hold

    v->control[id] = value;

    if (id == eTiCtlHold) {
        v->arp.pedal = (value >= 0.5);   // tiArp notes §1: at once, for the keys let go before the next block
    }

    if (lifted) {
        atomic_store(&v->pedalLifted, true);
    }
}

// notes §10a: the pedal up releases every voice whose key is no longer down - on the audio thread, before anything else it does
static void pedal_release(tTiVoices * v) {
    if (!atomic_exchange(&v->pedalLifted, false)) {
        return;
    }

    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        tTiVoice * vc   = &v->voice[i];
        bool       down = false;

        for (uint32_t k = 0; k < v->heldCount; k++) {
            down = down || (v->held[k] == vc->note);
        }

        if (vc->gate && !down) {
            vc->gate = false;
            gate_voice(vc, false);
        }
    }
}

// notes §34: Same Note Piano - a voice still on the key, not yet taken by this note (started before `since`)
static tTiVoice * same_note_voice(tTiVoices * v, uint8_t note, uint64_t since) {
    for (uint32_t i = 0; i < v->limit; i++) {
        if (v->voice[i].active && (v->voice[i].note == note) && (v->voice[i].started <= since)) {
            return &v->voice[i];
        }
    }

    return NULL;
}

static tTiVoice * pick_voice(tTiVoices * v) {
    tTiVoice * pick = NULL;

    // a free voice, else the oldest: with Same Note Stack a key struck again takes a new voice like any other note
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
    return pick;
}

// notes §9: a note's voice from silence or stolen

static void lfo_shape(const tTiVoices * v, const tTiSound * s, int l, int note, const double * mod, tTiLfoShape * out);
static double free_phase(const tTiVoices * v, const tTiSound * s, int l, double rateHz);
static double wrap1(double p);
static bool lfo_clocked(const tTiSound * s, int l);

// notes §12a: Env Mode takes precedence over Mono, so such an LFO runs per voice and restarts with each note
static bool lfo_is_mono(const tTiSound * s, int l) {
    if (l == 0) {
        return (s->a[70] != 0) && (s->a[69] == 0);
    }

    if (l == 1) {
        return (s->a[82] != 0) && (s->a[81] == 0);
    }
    return s->b[9] != 0;
}

// notes §7, §47: where the oscillators start - fixed, the stack's voices apart, or at random against each other
static void place_phases(tTiVoice * vc, double init, double random, bool fixed, double apart, bool slave) {
    // notes §7: Init Phase places Osc 2 against Osc 1; at 0 the oscillators run free of each other
    vc->phase[0]     = fixed ? apart : ((random * 0.5) + 0.5);
    vc->phase[1]     = fixed ? wrap1((init / 128.0) + apart) : wrap1((random * 0.381966) + 0.7);
    vc->phase[2]     = fixed ? wrap1((slave ? (-init / 128.0) : 0.0) + apart) : wrap1((random * 0.236068) + 0.2); // random runs -1..1: fmod would leave it negative
    vc->widthLateSet = false;
    vc->pulseHeldSet = false;
    vc->incHeldSet   = false;                                                                                    // notes §7j: a cycle begun by the note takes its pitch at once
    vc->subPhase     = 0.0;
    vc->twin[0][0]   = vc->twin[0][1] = vc->phase[0];
    vc->twin[1][0]   = vc->twin[1][1] = vc->phase[1];
    vc->syncPlace    = true; // notes §7g
    vc->grain[0][0]  = 0.5 * vc->phase[0];
    vc->grain[1][0]  = 0.5 * vc->phase[1];
    vc->grain[0][1]  = vc->grain[0][2] = vc->grain[1][1] = vc->grain[1][2] = 0.0;

    for (int k = 0; k < TI_HYPER_SAWS; k++) {   // tiOsc notes §4: the saws run free, whatever Init Phase says
        vc->hyper[0][k]    = fmod(0.618034 * (k + 1) * (random + 2.0), 1.0);
        vc->hyper[1][k]    = fmod(0.414214 * (k + 1) * (random + 2.0), 1.0);
        vc->hyperOdd[0][k] = vc->hyperOdd[1][k] = false;
    }
}

// notes §13c: five voices start in a block of the instrument's; the next four wait a block, any after them two
static uint32_t start_wait(tTiVoices * v) {
    if (v->seconds > v->startAt) {
        v->startAt    = v->seconds;
        v->startCount = 0u;
    }
    uint32_t blocks = (v->startCount < 5u) ? 0u : ((v->startCount < 9u) ? 1u : 2u);

    v->startCount++;
    return (uint32_t)lround(blocks * START_BLOCK * v->rate);
}

static void start_voice(tTiVoices * v, tTiVoice * vc, uint8_t note, float velocity, double detune, double pan, double place, double lfoPhase, bool retrigger) {
    vc->indexSet          = false; // notes §31: a new note takes its Index at once
    vc->points[0].started = vc->points[1].started = vc->points[2].started = false;
    vc->points[1].second  = false; // tiOsc notes §9c: Osc 2's own clock starts with the note
    vc->syncCarry         = 0.0;
    vc->outSet            = false;
    vc->fmHeldSet         = false;
    vc->glideFresh        = true;
    vc->syncJust          = false;
    const tTiSound * s      = &v->sound;
    bool             silent = !vc->active || (vc->amp.level <= 0.0);

    bool             mono   = (s->a[94] >= 1) && (s->a[94] <= 4);

    // notes §10: a gliding note comes from the last key (poly) or from where the voice is (mono); another starts on its own
    if (!v->glideNow) {
        vc->pitch = (double)note;
    } else if (silent || !mono) {
        vc->pitch = (double)v->lastNote;
    }

    if (silent) {
        vc->filtGainSet = false;   // notes §12c: a voice from silence takes its first block's gain at once
    }
    vc->wait              = silent ? start_wait(v) : 0u;
    vc->lfoStarted        = false;
    vc->glideFrom         = vc->pitch;
    vc->active            = true;
    vc->gate              = true;
    vc->note              = note;
    vc->channel           = v->noteChannel;
    vc->keyPressure       = 0.0;
    vc->velocity          = velocity;
    vc->releaseVelocity   = 1.0f;
    vc->detune            = detune;
    vc->place             = fabs(place);
    vc->stack             = place;
    vc->pan               = pan;
    vc->started           = ++v->clock;
    vc->noise             = (vc->noise * 1664525u) + 1013904223u;
    vc->random            = ((double)(int32_t)vc->noise) / 2147483648.0;
#ifdef TI_STATE_DUMP
    if (getenv("TI_STILL")) {   // every random draw comes out the same, to compare one run with another
        vc->random    = getenv("TI_STILL_VALUE") ? atof(getenv("TI_STILL_VALUE")) : 0.0;
        vc->drift     = 0.0;
        vc->driftStep = 0.0;
    }
#endif

    if (retrigger || silent) {
        gate_voice(vc, true);
        vc->punchLeft = PUNCH_SECONDS * v->rate;

        if (s->a[54] == 0) {             // notes §26: Attack 0 is there on the first sample
            vc->filterEnv.level = 1.0;
        }

        for (int l = 0; l < 3; l++) {
            uint8_t trig = (l == 0) ? s->a[73] : ((l == 1) ? s->a[85] : 0);
            bool    mono = lfo_is_mono(s, l);

            if (l == 2) {
                vc->lfo3Fade = LFO3_FADE_START;   // notes §37a: every note, Mono or not
            }
#ifdef TI_STATE_DUMP
            if (getenv("TI_STILL") && mono && (l == 2) && !lfo_clocked(s, l)) {
                ti_lfo_trigger(&v->monoLfo[l], 0.0, 0u);
                v->monoSync[l] = false;
            }
#endif

            if (mono && (trig > 0)) {   // notes §12b: a key-triggered Mono LFO restarts with each note, clocked or not
                ti_lfo_trigger(&v->monoLfo[l], (trig - 1.0) / 128.0, 12345u + (uint32_t)l);
                v->monoLfo[l].lead = 1.0;
                v->monoSync[l]     = false;
            }

            if (!mono) {
                bool        envMode         = (l == 0) ? (s->a[69] != 0) : ((l == 1) ? (s->a[81] != 0) : false);
                bool        loops           = envMode && lfo_clocked(s, l) && (trig == 0); // tiLfo notes §2
                double      none[kDstCount] = {0.0};
                tTiLfoShape shape;

                lfo_shape(v, s, l, vc->note, none, &shape);
                vc->lfo[l].loops = loops;
                vc->lfoClock[l]  = free_phase(v, s, l, envMode ? (2.0 * shape.rateHz) : shape.rateHz);

                // notes §13: Unison LFO Phase moves a free LFO only
                if (loops) {
                    ti_lfo_trigger(&vc->lfo[l], free_phase(v, s, l, 2.0 * shape.rateHz), 0u);
                    vc->lfo[l].lead = 0.0;
                } else if ((trig > 0) || envMode) {
                    ti_lfo_trigger(&vc->lfo[l], (trig > 0) ? ((trig - 1.0) / 128.0) : 0.0, 0u); // notes §12: in 128ths of a cycle
                    vc->lfo[l].lead = 1.0;                                                      // tiLfo notes §5: one update
                } else if (v->pairOwn && !lfo_clocked(s, l)) {                                  // notes §13: a free LFO's later pairs, and any note over another, start from their own phase
                    ti_lfo_trigger(&vc->lfo[l], wrap1(v->pairPhase + lfoPhase), 0u);
                    vc->lfo[l].lead = 0.0;
#ifdef TI_STATE_DUMP
                    if (getenv("TI_STILL") && (l == 2)) {   // as free_phase()
                        ti_lfo_trigger(&vc->lfo[l], wrap1(lfoPhase), 0u);
                    }
#endif
                } else {
                    vc->lfo[l].spent = false;
                    vc->lfo[l].seen  = 0.0;
                    vc->lfo[l].run   = 0.0;

                    if (silent) {
                        ti_lfo_trigger(&vc->lfo[l], wrap1(vc->lfoClock[l] + lfoPhase), 0u);
                    }
                }
            }
        }
    }
    double init  = s->b[35];

    bool   reset = v->oscReset && (silent || (retrigger && !v->legatoNow));

    if (reset) {   // notes §47: the HyperSaw's saws in one place too, a unison stack's voices apart
        place_phases(vc, init, 0.0, true, (init > 0.0) ? 0.0 : wrap1(0.381966 * place), s->b[41] == 1);

        for (int c = 0; (c < 4) && !silent; c++) {
            synthlib_declick_mark(&vc->click[c]);
        }
    }

    // notes §7: a fixed phase restarts on every new note, sounding or not - but not on a legato one
    if (silent || (retrigger && !v->legatoNow && (init > 0.0) && !reset)) {
        vc->emphasisLast[0] = 0.0;
        vc->emphasisLast[1] = 0.0;
        memset(vc->tonePast, 0, sizeof(vc->tonePast));

        if (!reset) {
#ifdef TI_STATE_DUMP
            place_phases(vc, init, vc->random, (init > 0.0) || getenv("TI_STILL"), 0.0, s->b[41] == 1);
#else
            place_phases(vc, init, vc->random, init > 0.0, 0.0, s->b[41] == 1);
#endif
        }

        if (v->sound.a[49] == 7) {
            vc->satState[1] = 0.0;       // notes §17a: the Rectifier's DC blocker, settled on silence
        }
        ti_filter_reset(&vc->filter);    // a voice starting from silence starts with a quiet filter
        ti_filter_reset(&vc->filter2);
        ti_filter_reset(&vc->filterB);
    }
}

static const uint8_t * unison_bytes(const tTiSound * s) {
    return &s->d[120];
}

// notes §13: where each voice of a stack stands
static const double kStack[6][6] = {
    { 0.0,        0.0,        0.0,       0.0,       0.0, 0.0},
    {-1.0,        1.0,        0.0,       0.0,       0.0, 0.0},
    {-1.0,        0.0,        1.0,       0.0,       0.0, 0.0},
    {-1.0,       -0.5,        0.5,       1.0,       0.0, 0.0},
    {-1.0,       -0.5,        0.0,       0.5,       1.0, 0.0},
    {-1.0, -2.0 / 3.0, -1.0 / 3.0, 1.0 / 3.0, 2.0 / 3.0, 1.0},
};

// notes §13: nine points, 16 dial steps apart
double ti_unison_cents(double dial) {
    static const double kCents[9] = {0.0, 0.46875, 1.875, 3.75, 5.625, 7.5, 12.1875, 18.75, 30.0};
    double              at        = clamp(dial, 0.0, 127.0) / 16.0;
    int                 i         = (int)at;

    return kCents[i] + ((kCents[i + 1] - kCents[i]) * (at - i));
}

static uint32_t unison_count(const tTiSound * s) {
    uint8_t u = unison_bytes(s)[0];

    return (u >= 5) ? 6u : (u + 1u);   // notes §13
}

// notes §44: page D's Input Mode, Input Select and Atomizer; page B's follower and FM modes
typedef enum {
    eInputOff = 0,
    eInputDynamic,
    eInputStatic
} tInputMode;

static tInputMode input_mode(const tTiSound * s) {
    return (s->d[126] > 0) ? eInputOff : (tInputMode)((s->d[124] > 2) ? 0 : s->d[124]);   // notes §45: the Atomizer takes the input to itself
}

// notes §46
static tTiVocoderMode vocoder_mode(const tTiSound * s) {
    return ((s->d[126] > 0) || (s->b[39] >= eTiVocoderModes)) ? eTiVocoderOff : (tTiVocoderMode)s->b[39];
}

bool ti_sound_uses_input(const tTiSound * s) {
    return (vocoder_mode(s) != eTiVocoderOff) || (s->d[126] > 0) || (input_mode(s) != eInputOff) || ((s->b[38] >= 1) && (s->b[38] <= 3)) || ((s->b[34] >= 4) && (s->b[34] <= 6));
}

void ti_voices_set_input(tTiVoices * v, const float * left, const float * right) {
    v->input[0] = left;
    v->input[1] = (right != NULL) ? right : left;
}

// notes §44a: which side a voice hears for Left, L+R and Right - both together give each half of a stack its own
static int input_side(int choice, const tTiVoice * vc) {
    return ((choice == 2) || ((choice == 1) && (vc->stack > 0.0))) ? 1 : 0;
}

// notes §10: Portamento at 0 glides too where something moves it
static bool glides(const tTiSound * s) {
    bool moved = (s->b[79] == kDstPortamento) || (s->b[81] == kDstPortamento);

    for (int p = 0; p < 6; p++) {
        for (int d = 0; d < 3; d++) {
            moved = moved || ((page_byte(s, kSlots[p].source) != 0) && (page_byte(s, kSlots[p].slot[d][0]) == kDstPortamento));
        }
    }

    return (s->a[5] > 0) || moved;
}

// notes §13: the running sequence of sixteen starts, a sixteenth of a cycle short half way round
static double pair_phase(uint32_t count) {
    uint32_t k = (count + 15u) % 16u;

    return wrap1(PAIR_PHASE_FIRST + (PAIR_PHASE_STEP * k) - ((k >= 8u) ? PAIR_PHASE_SLIP : 0.0));
}

static bool any_sounding(const tTiVoices * v) {
    for (uint32_t i = 0; i < v->limit; i++) {
        if (v->voice[i].active) {
            return true;
        }
    }

    return false;
}

static void trigger_note(tTiVoices * v, uint8_t note, float velocity, bool retrigger) {
    const tTiSound * s      = &v->sound;
    uint32_t         n      = (input_mode(s) != eInputOff) ? 1u : unison_count(s);   // notes §44a
    bool             mono   = (s->a[94] >= 1) && (s->a[94] <= 4);
    const uint8_t *  bytes  = unison_bytes(s);
    double           spread = bytes[2] / 127.0;
    double           cents  = ti_unison_cents(bytes[1]);
    double           phases = ((double)bytes[3] - 64.0) / 128.0;   // notes §13: of a cycle, every second voice
    uint64_t         since  = v->clock;
    bool             alone  = mono || !any_sounding(v);            // notes §13: only then do the first pair's LFOs run on

    for (uint32_t u = 0; u < n; u++) {
        uint32_t   at     = u + (n & 1u);                                                      // notes §13: pairs counted from the centre out; an odd stack's first voice is the centre
        uint32_t   pair   = at >> 1;
        uint32_t   k      = (at & 1u) ? ((n >> 1) - pair - 1u + (n & 1u)) : ((n >> 1) + pair); // each pair's sharp voice first
        double     place  = kStack[n - 1u][k];                                                 // notes §13: -1..1 across the stack
        tTiVoice * vc     = NULL;

        if (mono) {
            vc = &v->voice[u % v->limit];
        } else if (v->piano) {
            vc = same_note_voice(v, note, since);
        }

        if (vc == NULL) {
            vc = pick_voice(v);
        }
        bool       centre = ((n & 1u) != 0u) && (at == 1u);                                   // notes §13: an odd stack's centre is no pair's second voice
        bool       second = ((at & 1u) != 0u) && !centre;

        if (!second) {   // notes §13: the pair's own start, a running one with Init Phase at 0
            v->pairPhase = (s->b[35] > 0) ? (0.5 + (s->b[35] / 256.0)) : pair_phase(v->pairCount);
            v->pairCount = (s->b[35] > 0) ? v->pairCount : ((v->pairCount + 1u) % 16u);
        }
        v->pairOwn = (pair > 0) || !alone;
        start_voice(v, vc, note, velocity, place * cents / 100.0, place * spread, place, second ? phases : 0.0, retrigger);
    }

    // notes §34: Piano lets go any voice left on the key from before
    for (uint32_t i = 0; (i < v->limit) && !mono && v->piano; i++) {
        tTiVoice * vc = &v->voice[i];

        if (vc->active && vc->gate && (vc->note == note) && (vc->started <= since)) {
            vc->gate = false;
            gate_voice(vc, false);
        }
    }
}

// notes §39: a key leaves the list of keys down, every place it stands in it
static void forget_held(tTiVoices * v, uint8_t note) {
    uint32_t kept = 0u;

    for (uint32_t i = 0; i < v->heldCount; i++) {
        if (v->held[i] != note) {
            v->held[kept++] = v->held[i];
        }
    }

    v->heldCount = kept;
}

// notes §10: Mono 1 and Mono 2 start the envelopes again for every key, Mono 3 and Mono 4 play on
static bool mono_restarts(const tTiVoices * v) {
    return (v->sound.a[94] == 1) || (v->sound.a[94] == 2);
}

// notes §10: Mono 2 jumps to the new key once its amplifier has fallen well below full
static bool mono2_glides(const tTiVoices * v) {
    const tTiVoice * vc = &v->voice[0];

    return (v->sound.a[94] != 2) || !vc->active || (vc->amp.stage == eTiEnvAttack) || (vc->amp.level >= MONO2_GLIDE_LEVEL);
}

static void release_gated(tTiVoices * v, float velocity) {
    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        if (v->voice[i].active && v->voice[i].gate) {
            v->voice[i].gate            = false;
            v->voice[i].releaseVelocity = velocity;
            gate_voice(&v->voice[i], false);
        }
    }
}

static void play_note_on(tTiVoices * v, uint8_t note, float velocity) {
    bool mono       = (v->sound.a[94] >= 1) && (v->sound.a[94] <= 4);

    forget_held(v, note);   // notes §39: a key pressed again without a release is down once
    bool legato     = mono && (v->heldCount > 0u);

    if (v->heldCount < 128u) {
        v->held[v->heldCount++] = note;
    }
    // notes §10: Mono 2 and Mono 4 glide only from a key still held; the other modes from the last key whenever there is one
    bool legatoOnly = (v->sound.a[94] == 2) || (v->sound.a[94] == 4);

    if ((v->sound.a[94] == 5) && (v->heldCount == 1u)) {   // notes §10: Hold lets the last chord go once every key was up
        release_gated(v, 0.5f);
    }
    v->glideNow  = glides(&v->sound) && (v->lastNote >= 0) && (!legatoOnly || legato) && mono2_glides(v);
    v->legatoNow = legato;
    trigger_note(v, note, velocity, !legato || mono_restarts(v));
    v->lastNote  = note;
}

static void play_note_off(tTiVoices * v, uint8_t note, float velocity) {
    bool mono = (v->sound.a[94] >= 1) && (v->sound.a[94] <= 4);

    forget_held(v, note);

    // notes §10: a mono voice falls back to the last key still down
    if (mono && (v->heldCount > 0u)) {
        if ((int)v->held[v->heldCount - 1u] == v->lastNote) {   // the key let go was not the one sounding
            return;
        }
        v->glideNow  = glides(&v->sound) && mono2_glides(v);   // notes §10: back to a key still held, so legato in every mono mode
        v->legatoNow = true;
        trigger_note(v, v->held[v->heldCount - 1u], (float)v->voice[0].velocity, mono_restarts(v));
        v->lastNote  = v->held[v->heldCount - 1u];
        return;
    }

    if ((v->sound.a[94] == 5) || (vocoder_mode(&v->sound) == eTiVocoderOscHold) || ((v->control[eTiCtlHold] >= 0.5) && !arp_on(v))) {   // notes §10: Hold, and the pedal (notes §33: not the arpeggiator's notes)
        return;
    }

    for (uint32_t i = 0; i < TI_MAX_VOICES; i++) {
        if (v->voice[i].active && v->voice[i].gate && (mono || (v->voice[i].note == note))) {
            v->voice[i].gate            = false;
            v->voice[i].releaseVelocity = velocity;
            gate_voice(&v->voice[i], false);
        }
    }
}

// notes §33: the arpeggiator runs in modes 1-6; Arp>Matrix (7) plays the keys as they are
static bool arp_on(const tTiVoices * v) {
    int mode = ti_arp_mode(v->sound.a, v->sound.b);

    return (mode >= 1) && (mode <= 6);
}

void ti_voices_note_on(tTiVoices * v, uint8_t note, float velocity) {
    pedal_release(v);
    ti_atomizer_key(&v->atomizer, note, true);

    if (arp_on(v)) {
        ti_arp_key(&v->arp, v->sound.b, note, velocity, true);
    } else {
        play_note_on(v, note, velocity);
    }
}

// notes §39: a release reaches both lists, whichever took the key - the sound may have changed while it was down
void ti_voices_note_off(tTiVoices * v, uint8_t note, float velocity) {
    pedal_release(v);
    ti_atomizer_key(&v->atomizer, note, false);
    ti_arp_key(&v->arp, v->sound.b, note, velocity, false);

    if (arp_on(v)) {
        forget_held(v, note);
    } else {
        play_note_off(v, note, velocity);
    }
}

void ti_voices_all_off(tTiVoices * v) {
    ti_arp_reset(&v->arp);
    ti_atomizer_reset(&v->atomizer);

    v->heldCount = 0u;
    ti_voices_silence(v);
}

// notes §5b: every sounding note let go, pedals and Hold included, and the arpeggiator stopped
void ti_voices_release_all(tTiVoices * v) {
    pedal_release(v);
    ti_arp_reset(&v->arp);
    ti_atomizer_reset(&v->atomizer);

    v->heldCount           = 0u;
    v->control[eTiCtlHold] = 0.0;

    release_gated(v, 0.5f);
}

// notes §5a: every voice stopped where it stands - a new sound starts no note of its own and continues none of the
// last one's. The keys still down are remembered, so their releases still land.
void ti_voices_silence(tTiVoices * v) {
    pedal_release(v);

    for (uint32_t i = 0; i < (TI_MAX_VOICES + TI_INPUT_VOICES); i++) {
        tTiVoice * vc = &v->voice[i];

        vc->active    = false;
        vc->gate      = false;
        vc->amp       = (tTiEnv){
            0
        };
        vc->filterEnv = vc->env3 = vc->env4 = vc->amp;
        ti_filter_reset(&vc->filter);
        ti_filter_reset(&vc->filter2);
        ti_filter_reset(&vc->filterB);
    }
}

// notes §5: Smooth Mode's Quantise values 4..20 hold a change to the next division, in whole notes
static const double  kQuantiseWhole[17] = {
    1.0 / 64.0, 1.0 / 32.0, 1.0 / 16.0, 1.0 / 8.0, 1.0 / 4.0, 1.0 / 2.0, 3.0 / 64.0, 3.0 / 32.0, 3.0 / 16.0, 3.0 / 8.0,
    1.0 / 24.0, 1.0 / 12.0,  1.0 / 6.0, 1.0 / 3.0, 2.0 / 3.0, 3.0 / 4.0, 1.0
};

// notes §5: the page A bytes Quantise holds - the continuous controls; switches, modes, shapes, wave selects and the
// amp envelope's Attack, Decay and Release land at once
static const uint8_t kQuantiseHeld[]    = {
    1,   2,  3,  4,  5,  6,  7,  8,   9,  10,  11,  12,  13,  14,  15,  16,  17,  18,  20,  21,  22, 23, 25, 26, 27, 29, 30, 31, 33, 34, 36,
    37, 39, 40, 41, 42, 43, 44, 45,  46,  47,  48,  50,  56,  57,  58,  61,  62,  67,  71,  72,  73, 74, 75, 76, 77, 78, 79, 83,
    84, 85, 86, 87, 88, 89, 90, 91, 104, 105, 106, 107, 108, 109, 111, 113, 114, 115, 116, 117, 119,
};

static bool quantise_mode(const tTiSound * s) {
    return (s->b[25] >= 4) && (s->b[25] <= 20);
}

// notes §5: the sound the voices play - a held byte keeps its old value until the division (release_held)
static void hear(tTiVoices * v, const tTiSound * s) {
    tTiSound now = *s;

    if (v->heard && quantise_mode(s)) {
        for (size_t i = 0; i < sizeof(kQuantiseHeld); i++) {
            now.a[kQuantiseHeld[i]] = v->sound.a[kQuantiseHeld[i]];
        }
    }
    v->sound = now;
    v->heard = true;
}

void ti_voices_hear(tTiVoices * v, const tTiSound * s) {
    hear(v, s);
}

static void smooth_toward(tSynthLibSmooth * s, double target, double rate, bool instant) {
    if (!s->started || instant) {
        s->started = true;
        s->current = s->target = target;
        s->left    = 0.0;
    } else if (target != s->target) {
        s->target = target;
        s->left   = SYNTHLIB_SMOOTH_S * rate;
        s->step   = (target - s->current) / s->left;
    }
}

// notes §7g: Sync restarts a Classic Osc 2 only; a HyperSaw reads FM Amount as its own sync (§21), and the other models run free
static bool osc2_synced(const tTiSound * s) {
    return (s->a[28] != 0) && (s->c[35] == 0);
}

// notes §29: k for each stream, in semitones from the note: Formant from 64; the Formant models (6, 7) hold it at a
// fixed pitch, middle C at 64; the Complex ones (5, 7) spread the streams by Sync, 3/8 of a semitone a step
static void grain_ratios(int model, double formant, double sync, double noteSemitones, double k[2]) {
    double semis = formant - 64.0 + ((model >= 6) ? (60.0 - noteSemitones) : 0.0);
    double apart = (model & 1) ? (0.375 * sync) : 0.0;

    k[0] = pow(2.0, (semis + apart) / 12.0);
    k[1] = pow(2.0, (semis - apart) / 12.0);
}

// notes §29: the half-rate phase, and each stream's drift away from it by Detune
static void advance_grain(double g[3], double inc, const double k[2], double down, double up, bool pair) {
    if (!pair) {
        return;
    }
    g[0] = wrap1(g[0] + (0.5 * inc));
    g[1] = wrap1(g[1] + (inc * k[0] * (up - 1.0)));
    g[2] = wrap1(g[2] + (inc * k[1] * (down - 1.0)));
}

// notes §6: the two filters' coefficients and how their outputs mix, for one sub-block
typedef struct {
    tTiFilterCoeffs f1, f2;
    tTiRouting      routing;
    double          mix;       // serial: Filter 1's share in or around Filter 2; parallel: Filter 1's level
    tTiFilterCoeffs f1b;       // notes §6: Filter 1's second section in Serial 6
    uint8_t         curve;     // notes §17: Saturation Curve
    double          drive;     // 0..1
    double          transpose; // semitones, for the key-followed curves
    double          satGain;   // notes §17b: the part of the drive Filter 1 has applied already
} tTiFilterSet;

#define RING_DC    (0.0006)

// notes §7h: 1 where an oscillator's pitch leaves the emphasis whole, down to 0 where it has gone
static double emphasis_reach(double semis) {
    return clamp((EMPHASIS_FULL_TOP - semis) / EMPHASIS_FADE, 0.0, 1.0);
}

// notes §7d: each oscillator model's working level against what it puts out (the ring and phase modulation use it)
static double osc_working_share(uint8_t mode) {
    return (mode == 0) ? 1.0 : 2.0;
}

#ifndef SAT_UNIT
#define SAT_UNIT            TI_FIXED_UNIT
#define SAT_BIT_STEP        (2.0)            // notes §17: the Bit Reducer rounds at twice the table's step
#define SERIAL_F2_GAIN      (0.707)          // notes §36
#define SAT_RECTIFIER_DC    (14.7)
#endif

// notes §17: nine points across the drive, in between a straight line
static double drive_table(const double * t, double drive) {
    double p = fmin(fmax(drive, 0.0), 1.0) * 8.0;
    int    i = (int)p;

    i = (i > 7) ? 7 : i;
    return t[i] + ((p - i) * (t[i + 1] - t[i]));
}

#define SAT_SHAPER    (206.0)

// notes §17: 18 dB across the drive
static double sat_input(double drive) {
    return 0.125 * pow(10.0, 0.9 * drive);
}

static const double kSatMakeUp[5][9] = {
    {   1.0, 0.8516, 0.6953, 0.5781, 0.4844, 0.4062, 0.3438, 0.2969, 0.2656},
    {   1.0, 0.8516, 0.6953, 0.5781, 0.4844, 0.4141, 0.3516, 0.3125, 0.2812},
    {   1.0, 0.8672, 0.7422, 0.6562, 0.5859, 0.5312, 0.4844, 0.4609, 0.4453},
    {   1.0, 0.9219, 0.8516, 0.7969,   0.75, 0.7031, 0.6641, 0.6406,  0.625},
    {0.0234, 0.0234,   0.02, 0.0171, 0.0151, 0.0137, 0.0142, 0.0146, 0.0151}
};

// notes §17: each side of zero is an arctangent of its own, peak and steepness per curve
static double shape(int curve, double u) {
    static const double kPeak[4][2]  = {{0.3125, 0.625}, {0.13125, 1.05}, {0.09375, 0.375}, {0.08125, 0.1625}};
    static const double kSteep[4][2] = {{43.52, 21.76}, {102.4, 12.8}, {204.8, 51.2}, {409.6, 204.8}};
    int                 side         = (u < 0.0) ? 1 : 0;

    return (2.0 / M_PI) * kPeak[curve][side] * atan(kSteep[curve][side] * u);
}

// notes §17: drive into a curve, make-up gain out of it
double ti_saturate_curve(double x, uint8_t curve, double drive, double unit) {
    if (curve <= 4) {
        double u = fmin(fmax(x * unit * sat_input(drive), -0.99999), 0.99999);

        return drive_table(kSatMakeUp[curve - 1], drive) * shape(curve - 1, u) / unit;
    }
    double g = sat_input(drive);
    double u = fmin(fmax(x * unit * g * g * 1024.0, -1.0), 1.0);

    return 4.0 * drive_table(kSatMakeUp[4], drive) * u / unit;
}

#define HOLD_LONGEST      (131.0)            // notes §25
#define SAT_KEY_FOLLOW    (0.536133 / 128.0) // notes §17: a key-followed filter curve's control, per semitone

static double saturate(double x, uint8_t curve, double drive, double * state, double rate, double pitch) {
    if ((curve >= 1) && (curve <= 5)) {   // Digital, 5: a hard limit far below full scale
        return ti_saturate_curve(x, curve, drive, SAT_UNIT);
    }

    if (curve == 6) {                       // Shaper: a sine of the driven signal
        return 0.358 * (1.0 - (0.25 * drive)) * sin(x * SAT_UNIT * sat_input(drive) * SAT_SHAPER);
    }

    if (curve == 7) {                                                                                               // Rectifier: from the signal to its folded form
        double u = fmin(fmax(x * SAT_UNIT, -1.0), 1.0);
        double y = ((0.975 * (1.0 - (drive * drive)) * u) - (drive * (1.0 + (0.96 * drive)) * fabs(u))) / SAT_UNIT; // notes §17a: no offset of its own

        state[1] += (1.0 - exp(-2.0 * M_PI * SAT_RECTIFIER_DC / rate)) * (y - state[1]);
        return y - state[1];
    }

    switch (curve) {
        case 8:              // Bit Reducer: notes §17, the step over nine points of drive
        {
            static const double kBits[9] = {16.0, 32.0, 64.0, 128.0, 192.0, 256.0, 384.0, 512.0, 1024.0};
            double              at       = 8.0 * fmin(fmax(drive, 0.0), 1.0);
            int                 i        = (at >= 8.0) ? 7 : (int)at;
            double              inverse  = (1.0 / kBits[i]) + ((at - i) * ((1.0 / kBits[i + 1]) - (1.0 / kBits[i])));   // interpolated as 1/step
            double              step     = SAT_BIT_STEP / (16384.0 * inverse * SAT_UNIT);

            return floor((x / step) + 0.5) * step;
        }
        case 9:              // Rate Reducer, and with key follow
        case 10:
        {
            double held = 2.795 * exp2(0.08663 * 64.0 * drive);   // notes §25: from Osc Volume 64

            if ((curve == 9) && (drive < 0.125)) {   // the first eight steps come in gently, and none at 64 and below
                double below = 8.0 - (64.0 * drive);

                held = (drive <= 0.0) ? 0.0 : (1.0 / (0.2214 + (0.0082 * below) + (0.0041 * below * below)));
            } else if (curve == 10) {
                held = fmin(held * exp2((KEY_CENTRE - pitch) / 12.0), HOLD_LONGEST);
            }
            double hold = held * (rate / 48000.0);

            state[1] += 1.0;

            if (state[1] >= hold) {
                state[1] -= hold;
                state[0]  = x;
            }
            return state[0];
        }

        case 11:             // notes §17: Low Pass and High Pass, and each with key follow
        case 12:
        case 13:
        case 14:
        {
            bool   low     = (curve <= 12);
            double control = (low ? (1.0 - drive) : drive) + (((curve & 1) == 0) ? (SAT_KEY_FOLLOW * (pitch - KEY_CENTRE)) : 0.0);

            if (state[3] != control + 1.0) {   // worked out again only when it moves
                state[3] = control + 1.0;
                state[4] = ti_tone_b0(fmax(control, 0.0), rate);
            }
            double q       = state[4];
            double c       = 1.0 - (2.0 * q);
            double y       = (low ? (q * (x + state[1])) : ((1.0 - q) * (x - state[1]))) + (c * state[0]);

            state[1] = x;
            state[0] = y;
            return y;
        }

        default:
            return x;
    }
}

#define MIX_F1_ONLY     (0.99951171875)     // notes §6: at Balance 0 in series Filter 2 is left out
#define MIX_DRY_GAIN    (0.70703125)

// notes §6: the centre-detented 9-point curves Balance and the linked Cutoff 2 run through
static const double kBalanceCurve[9] = {-1.0, -0.6875, -0.375, -0.125, 0.0, 0.125, 0.375, 0.6875, 1.0};
static const double kOffsetCurve[9]  = {-1.0, -0.5, -0.25, -0.0625, 0.0, 0.0625, 0.25, 0.5, 1.0};

static double curve9(const double * curve, double value) {
    double v = fmin(fmax(value, 0.0), 127.0) / 128.0;

    if (v >= (126.0 / 128.0)) {
        v = (2.0 * v) - (126.0 / 128.0);    // the top two steps stretched to reach the curve's end
    }
    double p = fmin(8.0 * v, 7.9999);
    int    i = (int)p;

    return curve[i] + ((p - i) * (curve[i + 1] - curve[i]));
}

double ti_voices_cutoff2(double cutoff, double cutoff2, bool link) {
    return fmax(link ? (cutoff + (128.0 * curve9(kOffsetCurve, cutoff2))) : cutoff2, 0.0);
}

static void scale_numerator(tTiFilterCoeffs * c, double g) {
    c->gain *= g;   // tiFilter notes §7
    c->b0   *= g;
    c->b1   *= g;
    c->b2   *= g;
}

// notes §6: Serial 6's band pass gain, by resonance row (of 64)
static const double kSerial6BpGain[9] = {5.0, 6.0, 8.0, 12.0, 16.0, 24.0, 32.0, 48.0, 64.0};

static double serial6_bp_gain(double resonance) {
    double row = 8.0 * fmin(fmax(resonance, 0.0), 127.999) / 128.0;
    int    r   = (row >= 8.0) ? 7 : (int)row;

    return kSerial6BpGain[r] + ((row - r) * (kSerial6BpGain[r + 1] - kSerial6BpGain[r]));
}

static tTiFilterMode filter_mode(uint8_t byte, uint8_t last) {
    return (tTiFilterMode)((byte > last) ? last : byte);
}

static void filter_set(const tTiVoices * v, const tTiSound * s, double c1, double res, double c2, double res2, double balance, double drive,
                       tTiFilterSet * set) {
    tTiRouting    routing = (tTiRouting)(s->a[53] & 3);
    tTiFilterMode mode1   = filter_mode(s->a[51], eTiFilterAnalog4);

    if ((routing == eTiRoutingSerial6) && (mode1 >= eTiFilterAnalog1)) {
        routing = eTiRoutingSerial4;   // notes §6: after an analog Filter 1, Serial 6 is Serial 4
    }
    tTiFilterMode mode2   = filter_mode(s->a[52], eTiFilterBandStop);
    double        bal     = curve9(kBalanceCurve, balance);
    bool          serial  = (routing == eTiRoutingSerial4) || (routing == eTiRoutingSerial6);
    bool          ladder  = mode1 >= eTiFilterAnalog1;

    // notes §6: after an analog Filter 1, Filter 2's resonance stops at 100
    if (ladder && serial) {
        res2 = fmin(res2, 100.0);
    }
    double        reduced = res2;
    bool          six     = (routing == eTiRoutingSerial6) && (mode1 < eTiFilterAnalog1);
    double        res1    = six ? (0.625 * fmax(res, 0.0)) : res;   // notes §6: Serial 6's two sections, at 5/8 resonance

    if (serial && ladder) {
        reduced *= fmin(60.0 * fabs(c2 - c1) / 256.0, 1.0); // notes §6: gone altogether where the two meet
    } else if (serial) {
        // notes §6: two cutoffs close together take Filter 2's resonance down
        double window = (routing == eTiRoutingSerial6) ? 256.0 : 128.0;
        double apart  = 60.0 * fabs(c2 - c1);

        if (apart < window) {
            reduced *= 1.0 + ((3.0 * (apart - window) / 1024.0) * (res1 / 128.0));
        }
    }
    ti_filter_coeffs(&v->filterTables, mode1, c1, res1, drive, &set->f1);
    ti_filter_coeffs(&v->filterTables, mode1, c1, (routing == eTiRoutingSerial6) ? res1 : res, drive, &set->f1b);

    // notes §6: in Serial 6 the poles take 5/8 of the resonance but the gain the whole of it, on the first section only
    if (six && (mode1 == eTiFilterBandPass)) {
        double unit = 1.0 / ti_filter_row_gain(mode1, res1);

        scale_numerator(&set->f1, unit * serial6_bp_gain(res) / 16.0);
        scale_numerator(&set->f1b, unit * 4.0);
    } else if (six) {
        scale_numerator(&set->f1, ti_filter_row_gain(mode1, res) / ti_filter_row_gain(mode1, res1));
        scale_numerator(&set->f1b, 1.0 / ti_filter_row_gain(mode1, res1));
    }
    set->curve     = s->a[49];
    set->transpose = (double)s->a[93] - 64.0;
    set->drive     = drive;
    ti_filter_coeffs(&v->filterTables, mode2, c2, reduced, 0.0, &set->f2);

    // notes §6: the reduced resonance shapes the peak, but the output gain stays the unreduced one's (not in band pass)
    if ((reduced != res2) && (mode2 != eTiFilterBandPass)) {
        scale_numerator(&set->f2, ti_filter_row_gain(mode2, res2) / ti_filter_row_gain(mode2, reduced));
    }

    // notes §6: after an analog Filter 1, Filter 2 keeps its level as resonance rises
    if (ladder) {
        scale_numerator(&set->f2, 1.0 / ti_filter_row_gain(mode2, (mode2 == eTiFilterBandPass) ? reduced : res2));
    }
    set->routing   = routing;

    // notes §6: Filter 1's share (mix) and Filter 2's gain, each a straight line in bal on either side of the centre
    if (serial) {
        set->mix = -bal;
        scale_numerator(&set->f2, (bal < 0.0) ? (SERIAL_F2_GAIN * (1.0 + bal)) : SERIAL_F2_GAIN);   // notes §36
    } else if (routing == eTiRoutingParallel4) {
        set->mix = 2.0 * ((bal < 0.0) ? (0.17675 - (0.07324 * bal)) : (0.17675 * (1.0 - bal)));
        scale_numerator(&set->f2, (bal < 0.0) ? (0.35352 * (1.0 + bal)) : (0.35352 + (0.14648 * bal)));
    } else {
        set->mix = (bal < 0.0) ? (0.70703 - (0.29297 * bal)) : (0.70703 * (1.0 - bal));
        scale_numerator(&set->f2, (bal < 0.0) ? (0.70703 * (1.0 + bal)) : (0.70703 + (0.29297 * bal)));
    }
    // notes §17b: curves 1 to 7 are driven from Filter 1's own gain word
    set->satGain   = 1.0;

    if (!ladder && (set->curve >= 1) && (set->curve <= 7)) {
        set->satGain = (set->curve == 7) ? 0.25 : sat_input(drive);
        scale_numerator(&set->f1, set->satGain);
    }
    ti_filter_set_words(&set->f1);   // notes §36: the digital filters run in words in both arithmetics
    ti_filter_set_words(&set->f1b);
    ti_filter_set_words(&set->f2);
}

// notes §13: a place's offset o moves the pan p to p + o + |o| p; notes §7: two lines, meeting at the centre
static void pan_gains(double pan, double offset, double level, double gains[2]) {
    double p = clamp(pan + offset + (fabs(offset) * clamp(pan, -1.0, 1.0)), -1.0, 1.0);

    gains[0] = level * ((p <= 0.0) ? (1.0 - (PAN_HARD * p)) : (1.0 - p));
    gains[1] = level * ((p >= 0.0) ? (1.0 + (PAN_HARD * p)) : (1.0 + p));
}

// notes §6
static double filters_process(tTiVoice * vc, const tTiFilterSet * set, double raw, double raw2, double * right, double rate) {
    double m  = set->mix;

    if ((m == 0.0) && (set->routing == eTiRoutingParallel4)) {   // notes §6: Filter 1 has no share
        *right = 0.0;
        return ti_filter_process(&vc->filter2, &set->f2, raw);
    }
    double y1 = ti_filter_process(&vc->filter, &set->f1, raw);

    if (set->routing == eTiRoutingSerial6) {
        y1 = ti_filter_process(&vc->filterB, &set->f1b, y1);
    }
#ifdef TI_STATE_DUMP
    gTapF1  = y1;
#endif

    // notes §17: the analog modes have their own drive, and no saturation stage
    if (set->f1.poles == 0u) {
        y1 = -saturate(-y1 / set->satGain, set->curve, set->drive, vc->satState, rate, vc->pitch + set->transpose);   // notes §17: the voice runs upside down until the output
    }
#ifdef TI_STATE_DUMP
    gTapSat = y1;
#endif

    // notes §6: Split sends each oscillator its own way, Filter 1 left and Filter 2 right
    if (set->routing == eTiRoutingSplit) {
        *right = SPLIT_GAIN * ti_filter_process(&vc->filter2, &set->f2, raw2);
        return SPLIT_GAIN * m * y1;
    }
    *right  = 0.0;

    if ((set->routing == eTiRoutingSerial4) || (set->routing == eTiRoutingSerial6)) {
        if (m >= MIX_F1_ONLY) {
            return MIX_DRY_GAIN * m * y1;
        }

        if (m > 0.0) {
            return ti_filter_process(&vc->filter2, &set->f2, y1) + (MIX_DRY_GAIN * m * y1);
        }
        return ti_filter_process(&vc->filter2, &set->f2, ((1.0 + m) * y1) - (m * raw));
    }
    return ti_filter_process(&vc->filter2, &set->f2, raw) + (m * y1);
}

// notes §7: Patch Volume, in dB at each eighth step of the dial below 48, then a straight line
double ti_patch_volume(double dial) {
    static const double kDb[7] = {-90.0, -51.2, -41.5, -34.3, -29.5, -24.6, -19.9};

    dial = clamp(dial, 0.0, 127.0);

    if (dial >= 48.0) {
        return pow(10.0, -(127.0 - dial) * 0.2513 / 20.0);
    }

    if (dial < 8.0) {
        return pow(10.0, kDb[1] / 20.0) * dial / 8.0;   // notes §7: below 8 a straight line in level down to nothing
    }
    int                 i      = (int)(dial / 8.0);

    return pow(10.0, (kDb[i] + (((dial / 8.0) - i) * (kDb[(i < 6) ? (i + 1) : 6] - kDb[i]))) / 20.0);
}

// notes §7
double ti_mix_level(double dial) {
    return (dial <= 0.0) ? 0.0 : ti_env_mix_level(dial);
}

double ti_osc_volume(double dial) {
    return (dial <= 0.0) ? 0.0 : ti_env_sustain_level(2.0 * clamp(dial, 0.0, 64.0));
}

// notes §7: two straight lines, meeting at the centre
static double balance_1(double b) {
    b = clamp(b, 0.0, 127.0);
    return (b <= 64.0) ? (1.0 - (0.2057 * b / 64.0)) : ((b >= 127.0) ? 0.0 : (0.7943 * (128.0 - b) / 64.0));
}

static double balance_2(double b) {
    b = clamp(b, 0.0, 127.0);
    return (b <= 64.0) ? (0.798 * b / 64.0) : (0.798 + (0.2043 * (b - 64.0) / 63.0));
}

// notes §7: Osc 2 Detune in cents at note 60, the centre of the drift below
double ti_osc2_detune_cents(double dial) {
    static const double kAt[23] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 84, 88, 92, 96, 100, 104, 108, 112, 116, 120, 124, 127};
    static const double kCt[23] = {0.0, 0.388, 0.77, 1.969, 3.138, 4.748, 6.311, 7.898, 9.484, 11.059, 12.634, 14.626, 16.583, 18.563, 20.62, 23.38, 26.12, 28.89, 31.63, 36.29, 40.96, 45.6, 49.08};

    dial = clamp(dial, 0.0, 127.0);

    for (int i = 1; i < 23; i++) {
        if (dial <= kAt[i]) {
            return kCt[i - 1] + ((kCt[i] - kCt[i - 1]) * (dial - kAt[i - 1]) / (kAt[i] - kAt[i - 1]));
        }
    }

    return kCt[22];
}

static double lfo_pitch_amount(double amount);

// notes §12b: LFO 3's pitch depth, cents at the top of its swing - the pitch curve's upper half at half the amount, a quarter as deep
static double lfo3_pitch_cents(double amount) {
    return 100.0 * lfo_pitch_amount(((amount >= 127.0) ? 128.0 : fmax(amount, 0.0)) / 128.0) / 4.0;   // 127 counts as 128
}

// notes §7b: an oscillator's Semitone - a just ratio for each interval within the octave, in 1/65536ths of a semitone
static double semitone_interval(double byte) {
    static const int32_t kJust[12] = {0, 68784, 133634, 206859, 253175, 326399, 381755, 460033, 533257, 579573, 634930, 713208};
    int                  steps     = (int)lround(byte) - 64;
    int                  octave    = (steps >= 0) ? (steps / 12) : -((11 - steps) / 12);

    return (12.0 * octave) + (kJust[steps - (12 * octave)] / 65536.0);
}

// notes §7b: a fractional dial position read through the same table, straight between its steps
static double semitone_interval_between(double byte) {
    double below = floor(byte);

    return semitone_interval(below) + ((byte - below) * (semitone_interval(below + 1.0) - semitone_interval(below)));
}

// notes §7b: Osc 3's Detune, in cents at note 60 - it lowers the pitch
double ti_osc3_detune_cents(double dial) {
    static const double kShare[9] = {0.0, 1.0 / 64, 1.0 / 16, 1.0 / 8, 3.0 / 16, 1.0 / 4, 13.0 / 32, 5.0 / 8, 1.0};   // Osc 2 Detune's
    double              x         = clamp(dial, 0.0, 127.0) / 16.0;
    int                 i         = (int)fmin(floor(x), 7.0);

    return OSC3_DETUNE_FULL * (kShare[i] + ((x - i) * (kShare[i + 1] - kShare[i])));
}

// notes §7a: the voice's triangle; at each limit it turns back at a new random speed
static void drift_advance(tTiVoice * vc, double seconds) {
    vc->drift += vc->driftStep * seconds;

    if (fabs(vc->drift) >= 1.0) {
        vc->drift     = (vc->drift > 0.0) ? 1.0 : -1.0;
        vc->driftSeed = (vc->driftSeed * 1664525u) + 1013904223u;
        double speed = 0.5 + (0.25 * ((double)(int32_t)vc->driftSeed / 2147483648.0));
        vc->driftStep = -vc->drift * 2.0 * speed / DRIFT_RAMP_SECONDS;
    }
}

// notes §7a: Osc 2 Detune, drifting by a quarter either way up to 92
static double detune2_cents(const tTiVoice * vc, double dial) {
    double cents = ti_osc2_detune_cents(dial);

    return (dial <= DRIFT_LAST_DIAL) ? (cents * (1.0 + (DRIFT_DEPTH * vc->drift))) : cents;
}

// notes §14: FM's depth, of Osc 2's frequency, from an amount 0..1
static double fm_depth(double amount) {
    static const double kAt[5] = {0, 32, 64, 96, 128};
    static const double kTo[5] = {0, 1.0, 4.0, 8.0, 16.0};
    double              d      = fmin(fabs(amount) * 127.0, 128.0);

    d = (d >= 127.0) ? 128.0 : d;   // notes §14: 127 is the curve's top

    for (int i = 1; i < 5; i++) {
        if (d <= kAt[i]) {
            double v = kTo[i - 1] + ((kTo[i] - kTo[i - 1]) * (d - kAt[i - 1]) / (kAt[i] - kAt[i - 1]));

            return (amount < 0.0) ? -v : v;
        }
    }

    return (amount < 0.0) ? -kTo[4] : kTo[4];
}

// notes §11: Env Amount, in dial units of cutoff at a full envelope
double ti_env_amount(double dial) {
    static const double kAt[4] = {0, 32, 64, 128};
    static const double kTo[4] = {0, 16, 48, 128};

    dial = clamp(dial, 0.0, 128.0);
    dial = (dial >= 127.0) ? 128.0 : dial;   // notes §11: 127 is the curve's top

    for (int i = 1; i < 4; i++) {
        if (dial <= kAt[i]) {
            return kTo[i - 1] + ((kTo[i] - kTo[i - 1]) * (dial - kAt[i - 1]) / (kAt[i] - kAt[i - 1]));
        }
    }

    return kTo[3];
}

// notes §22: a wave pushed past the last of the 64 is the first
static int moved_wave(uint8_t byte, double amount) {
    int wave = (int)fmax(byte + (MOD_DEPTH * WORD_TOP * amount), 0.0);

    return (wave > 63) ? 0 : wave;
}

// notes §11: velocity scales the envelope's offset, from full at the loudest (or softest) downward
static double velocity_scale(uint8_t byte, double velocity) {
    double a   = (byte >= 127) ? 1.0 : curve9(kBalanceCurve, byte);
    double key = 127.0 * velocity;

    return (127.0 / 128.0) * (1.0 - (fabs(a) * ((a >= 0.0) ? (127.0 - key) : key) / 126.0));
}

// notes §24
static double pitch_offset(uint8_t semi, double amount) {
    return semitone_interval_between(clamp(clamp((double)semi, 16.0, 112.0) + (PITCH_MOD_DEPTH * amount), 64.0 - PITCH_MOD_LIMIT, 64.0 + PITCH_MOD_LIMIT));   // notes §7b: modulation joins the dial, ahead of the table
}

static double key_pitch(double pitch, uint8_t keyfollow) {
    return KEY_CENTRE + ((pitch - KEY_CENTRE) * ((double)keyfollow - 64.0) / 32.0);
}

static double osc3_ease(double cents) {
    return cents - (OSC3_DETUNE_EASE * fmax(cents - OSC3_DETUNE_BEND, 0.0));
}

// notes §7: free-running oscillators sit a shade flat of a fixed starting phase's
static double semitones_to_increment(const tTiVoices * v, double semitones, double note, double flat) {   // flat: cents below a Classic oscillator
    double cents = (v->sound.b[35] > 0) ? 0.31 : (TUNE_CENTS * pow(TUNE_SLOPE, -(note - KEY_CENTRE) / 24.0));

    cents -= flat;
    return 440.0 * pow(2.0, (semitones + v->masterTune - 69.0 + (cents / 100.0)) / 12.0) / v->rate;
}

// notes §40: the channel's pressure, or the voice's own where the mode gives it one - whichever is the more
static double voice_pressure(const tTiVoices * v, const tTiVoice * vc) {
    double own = 0.0;

    if (v->pressureOff) {
        return 0.0;
    }

    if (v->pressureMode == eTiPressurePoly) {
        own = vc->keyPressure;
    } else if ((v->pressureMode == eTiPressureMpe) && (vc->channel > 0) && (vc->channel < TI_MIDI_CHANNELS)) {
        own = v->mpePressure[vc->channel];
    }
    return fmax(v->control[eTiCtlPressure], own);
}

// notes §40: an MPE note's own bend, in semitones, on top of the channel's
static double voice_bend(const tTiVoices * v, const tTiVoice * vc) {
    if ((v->pressureMode != eTiPressureMpe) || (vc->channel == 0) || (vc->channel >= TI_MIDI_CHANNELS)) {
        return 0.0;
    }
    return MPE_BEND_SEMITONES * v->mpeBend[vc->channel];
}

static double source_value(const tTiVoices * v, const tTiVoice * vc, const double * lfo, uint8_t source) {
    if (source == 0) {
        return 0.0;
    }

    if (source == (eTiCtlPressure + 1)) {
        return voice_pressure(v, vc);
    }

    if (source <= eTiCtlCount) {
        return v->control[source - 1];
    }

    switch (source) {
        case kSrcAmpEnv:     return vc->amp.level;

        case kSrcFilterEnv:  return vc->filterEnv.level;

        case kSrcLfo1:       return 0.5 * lfo[0];   // notes §9

        case kSrcLfo2:       return 0.5 * lfo[1];

        case kSrcLfo3:       return 0.5 * lfo[2];

        case kSrcVelOn:      return vc->velocity;

        case kSrcVelOff:     return vc->releaseVelocity;

        case kSrcArp:        return -0.5;              // notes §9: with the arpeggiator off

        case kSrcKey:        return ((double)vc->note - 60.0) / 63.0;

        case kSrcRandom:     return 0.5 * vc->random;   // notes §9: the bipolar sources' span

        case kSrcLfo1Uni:    return 0.5 + (0.5 * lfo[0]);

        case kSrcLfo2Uni:    return 0.5 + (0.5 * lfo[1]);

        case kSrcLfo3Uni:    return 0.5 + (0.5 * lfo[2]);

        case kSrc1Percent:   return 0.012;

        case kSrc10Percent:  return 0.1024;

        case kSrcEnv3:       return vc->env3.level;

        case kSrcEnv4:       return vc->env4.level;

        default:             return 0.0;
    }
}

static uint8_t modded(uint8_t byte, double amount);
static double dial_moved(uint8_t byte, double amount);

// notes §20a: an LFO following the clock
static bool lfo_clocked(const tTiSound * s, int l) {
    uint8_t clock = (l == 0) ? s->b[18] : ((l == 1) ? s->b[19] : s->b[21]);

    return (clock > 0) && (clock < 22);
}

// notes §20, §20a: a free LFO's phase now, counted from the sound's load
static double free_phase(const tTiVoices * v, const tTiSound * s, int l, double rateHz) {
#ifdef TI_STATE_DUMP
    if (getenv("TI_STILL") && (l == 2) && !lfo_clocked(s, l)) {   // LFO 3 from the top of its cycle, to compare one run with another
        return 0.0;
    }
#endif
    return lfo_clocked(s, l) ? wrap1(rateHz * (v->seconds - v->loaded + v->clockLag))
                             : wrap1(v->freePhase[l] + (rateHz * (v->seconds - v->loaded - FREE_LFO_LAG)));
}

// notes §13: as the clock's cycle begins again, a clocked LFO without Keytrigger falls into step with it
static void lfo_follow_clock(const tTiVoices * v, const tTiSound * s, int l, const tTiLfoShape * shape, tTiLfo * lfo, double * seen) {
    uint8_t trig  = (l == 0) ? s->a[73] : ((l == 1) ? s->a[85] : 0);

    if (!lfo_clocked(s, l) || (trig != 0)) {
        return;
    }
    double  rate  = shape->envMode ? (2.0 * shape->rateHz) : shape->rateHz;
    double  clock = free_phase(v, s, l, rate);

#ifdef TI_STATE_DUMP
    clock = wrap1(clock + ((getenv("TI_CLOCK_JOIN") ? atof(getenv("TI_CLOCK_JOIN")) : 0.0) * rate));   // a reference whose clock runs that much ahead
#endif

    if (clock < *seen) {
        lfo->phase = clock;
    }
    *seen = clock;
}

static void lfo_shape(const tTiVoices * v, const tTiSound * s, int l, int note, const double * mod, tTiLfoShape * out) {
    static const double kDivide[22] = {
        0,        1.0 / 64, 1.0 / 32, 1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 3.0 / 64, 3.0 / 32, 3.0 / 16, 3.0 / 8,
        1.0 / 24, 1.0 / 12,  1.0 / 6,  1.0 / 3, 2.0 / 3, 3.0 / 4,     1.0,      2.0,      4.0,      8.0, 16.0
    };
    uint8_t             rate        = (l == 0) ? s->a[67] : ((l == 1) ? s->a[79] : s->b[7]);
    uint8_t             shape       = (l == 0) ? s->a[68] : ((l == 1) ? s->a[80] : s->b[8]);
    uint8_t             cont        = (l == 0) ? modded(s->a[71], mod[kDstLfo1Contour]) : ((l == 1) ? modded(s->a[83], mod[kDstLfo2Contour]) : 64);
    uint8_t             env         = (l == 0) ? s->a[69] : ((l == 1) ? s->a[81] : 0);
    uint8_t             clock       = (l == 0) ? s->b[18] : ((l == 1) ? s->b[19] : s->b[21]);
    int                 dstR        = (l == 0) ? kDstLfo1Rate : ((l == 1) ? kDstLfo2Rate : kDstLfo3Rate);

    out->rateHz  = (env != 0) ? ti_lfo_env_rate_hz(clamp(rate + (MOD_DEPTH * mod[dstR]), 0.0, 127.0)) // tiLfo notes §2
                                : ti_lfo_rate_hz(clamp(rate + (MOD_DEPTH * mod[dstR]), 0.0, 127.0));

    if ((note >= 0) && !lfo_clocked(s, l) && (env == 0)) {   // tiLfo notes §6: per voice only
        out->rateHz *= ti_lfo_key_scale(note + ((double)s->a[93] - 64.0), (l == 0) ? s->a[72] : ((l == 1) ? s->a[84] : s->b[10]));
    }

    if ((clock > 0) && (clock < 22)) {
        out->rateHz = (v->tempo / 60.0) / (4.0 * kDivide[clock]);     // notes §12: the host's tempo
        out->rateHz = (env != 0) ? (0.5 * out->rateHz) : out->rateHz; // tiLfo notes §2: Env Mode does not hurry a clocked LFO
    }
    out->shape   = (shape > 67) ? 67 : shape;
    out->contour = bipolar(cont);
    out->envMode = (env != 0);
}

// notes §37a: LFO 3's fade-in per second - the fall curve at the Fade dial, a quarter of the envelope's rate
static double lfo3_fade_rate(const tTiSound * s) {
    return (double)ti_env_fall_curve(llround(s->b[13] * 65536.0)) * LFO3_FADE_SCALE;
}

// notes §22: which destination moves each slot's amount
static const uint8_t kSlotAmount[6][3] = {{82, 93, 94}, {83, 84, 80}, {85, 86, 87}, {120, 76, 77}, {121, 30, 31}, {122, 75, 10}};

static bool slot_amount_dst(uint8_t dst) {
    for (int p = 0; p < 6; p++) {
        for (int d = 0; d < 3; d++) {
            if (kSlotAmount[p][d] == dst) {
                return true;
            }
        }
    }

    return false;
}

// notes §22: an amount's dial as the matrix moves it, then read as an amount
static double moved_amount(uint8_t byte, double amount) {
    double dial = dial_moved(byte, amount);

    return (dial >= 127.0) ? 1.0 : ((dial - 64.0) / 64.0);
}

static uint8_t modded(uint8_t byte, double amount) {
    return (uint8_t)lround(clamp(byte + (MOD_DEPTH * amount), 0.0, 127.0));
}

// notes §22a: the dial as the matrix moves it, not rounded - for a law read between table points
static double dial_moved(uint8_t byte, double amount) {
    return clamp(byte + (MOD_DEPTH * amount), 0.0, 127.0);
}

// The matrix and the fixed LFO routes; mod[] holds each destination's sum, -1..1 of full travel
static void voice_mods(const tTiVoices * v, const tTiSound * s, const tTiVoice * vc, const double * lfo, bool shared, double * mod) {
    memset(mod, 0, sizeof(double) * kDstCount);

    // notes §22: a slot may move another slot's amount, so those routes are summed first
    double extra[kDstCount] = {0.0};

    for (int pass = 0; pass < 2; pass++) {
        for (int p = 0; p < 6; p++) {
            uint8_t source = page_byte(s, kSlots[p].source);

            // notes §22: an envelope reaches none of the settings the voices share
            if ((source == 0) || (shared && ((source == kSrcAmpEnv) || (source == kSrcFilterEnv) || (source == kSrcEnv3) || (source == kSrcEnv4)))) {
                continue;
            }
            double  value  = source_value(v, vc, lfo, source);

            for (int d = 0; d < 3; d++) {
                uint8_t dst    = page_byte(s, kSlots[p].slot[d][0]);

                if ((dst == 0) || (dst >= kDstCount)) {
                    continue;
                }
                double  amount = amount_byte(page_byte(s, kSlots[p].slot[d][1]));

                if (pass == 0) {
                    extra[dst] += slot_amount_dst(dst) ? (value * amount) : 0.0;
                } else {
                    mod[dst] += value * moved_amount(page_byte(s, kSlots[p].slot[d][1]), extra[kSlotAmount[p][d]]);
                }
            }
        }
    }

    if ((s->b[79] != 0) && (s->b[79] < kDstCount)) {
        mod[s->b[79]] += 0.5 * lfo[0] * moved_amount(s->b[80], mod[kDstLfo1Assign]);
    }

    if ((s->b[81] != 0) && (s->b[81] < kDstCount)) {
        mod[s->b[81]] += 0.5 * lfo[1] * moved_amount(s->b[82], mod[kDstLfo2Assign]);
    }
}

// notes §12: a pitch amount byte as -1..1, with 127 counted as 128 so the top of the dial is the curve's end
static double pitch_amount_byte(double dial) {
    return ((dial >= 127.0) ? 64.0 : (dial - 64.0)) / 64.0;
}

// notes §12: semitones of pitch at an amount (-1..1), nine points either side of zero, straight between
static double lfo_pitch_amount(double amount) {
    static const double kTo[9] = {0.0, 0.09375, 0.3125, 0.8125, 2.0, 4.0, 8.0, 16.0, 32.0};
    double              x      = fmin(fabs(amount), 1.0) * 8.0;
    int                 i      = (int)fmin(floor(x), 7.0);
    double              v      = kTo[i] + ((kTo[i + 1] - kTo[i]) * (x - (double)i));

    return (amount < 0.0) ? -v : v;
}

static double wrap1(double p) {
    return p - floor(p);
}

// notes §7i: Noise Color, below the centre a low pass with make-up gain, above it a high pass
static void noise_tune(tTiVoice * vc, double color, double rate) {
    static const double kGain[5] = {1.0, 1.0, 0.40625, 0.203125, 0.125};
    double              tilt     = 1.5 * ((color / 128.0) - 0.5);

    if (color < 64.0) {
        double place = tilt + (127.0 / 128.0);
        int    i     = (int)(4.0 * place);

        vc->noiseB0    = ti_tone_b0(place, rate);
        vc->noiseGain  = 8.0 * (kGain[i] + (((4.0 * place) - i) * (kGain[i + 1] - kGain[i])));
        vc->noiseState = 0.5 * vc->noiseB0;    // notes §7i: the instrument loses the low pass's memory here
    } else if (color > 64.0) {
        vc->noiseB0 = ti_tone_b0(tilt, rate);
    }
}

static int32_t word24(uint32_t bits) {
    return (int32_t)(bits << 8) >> 8;
}

// notes §7i: a block of coloured noise - the generator runs on the ring its own filtered output lands in
static void noise_block(tTiVoice * vc) {
    int32_t * ring = vc->noiseRing;

    for (int i = 0; i < 4; i++) {    // stirred between blocks
        vc->noise = (vc->noise * 1664525u) + 1013904223u;
        ring[i]   = (int32_t)vc->noise >> 8;
    }

    uint32_t  sum  = (uint32_t)ring[0];
    uint32_t  add  = (uint32_t)ring[1];
    double    b0   = vc->noiseB0;
    double    feed = (vc->noiseColor < 64.0) ? (vc->noiseGain * b0) : (1.0 - b0);
    double    sign = (vc->noiseColor < 64.0) ? 1.0 : -1.0;
    double    y    = vc->noiseState;

    for (int i = 0; i < TI_NOISE_BLOCK; i++) {
        uint64_t total = (uint64_t)sum + add;
        double   x     = (double)word24((uint32_t)total) / SYNTHLIB_Q23;

        add               = (uint32_t)ring[(i + 1) % TI_NOISE_BLOCK];
        sum               = ((uint32_t)total & 0xFF000000u) | ((((uint32_t)total << 1) | (uint32_t)(total >> 32)) & 0xFFFFFFu);
        y                 = fmin(fmax((feed * (x + (sign * vc->noiseLast))) + ((1.0 - (2.0 * b0)) * y), -1.0), 1.0);
        vc->noiseLast     = x;
        vc->noiseBlock[i] = (float)y;
    }

    for (int i = 0; i < TI_NOISE_BLOCK; i++) {
        ring[i] = (int32_t)fmin((double)vc->noiseBlock[i] * SYNTHLIB_Q23, 8388607.0);
    }

    vc->noiseState = y;
}

static double noise_sample(tTiVoice * vc, double color, double rate) {
    if (vc->noiseAt == 0) {
        vc->noiseColor = color;

        if (color != 64.0) {
            noise_tune(vc, color, rate);
            noise_block(vc);
        }
    }
    uint32_t at = vc->noiseAt;

    vc->noiseAt = (at + 1u) % TI_NOISE_BLOCK;

    if (vc->noiseColor != 64.0) {
        return vc->noiseBlock[at];
    }
    vc->noise   = (vc->noise * 1664525u) + 1013904223u;
    return ((double)(int32_t)vc->noise) / 2147483648.0;
}

static void env_shape_mod(const uint8_t * base, const double * mod, int first, double rate, bool fixed, bool amplifier, tTiEnvShape * shape);

// notes §37: what the amplifier's and the filter's envelopes add to an envelope's five controls, per unit of their level
static bool env_routes(const tTiSound * s, int first, double gain[2][5]) {
    bool any = false;

    memset(gain, 0, sizeof(double) * 10);

    for (int p = 0; p < 6; p++) {
        uint8_t source = page_byte(s, kSlots[p].source);
        int     k      = (source == kSrcAmpEnv) ? 0 : ((source == kSrcFilterEnv) ? 1 : -1);

        for (int d = 0; (d < 3) && (k >= 0); d++) {
            int dst = page_byte(s, kSlots[p].slot[d][0]);

            if ((dst >= first) && (dst < first + 5)) {
                gain[k][dst - first] += amount_byte(page_byte(s, kSlots[p].slot[d][1]));
                any                   = true;
            }
        }
    }

    return any;
}

// notes §37: an envelope's controls again, with those routes read at the envelopes' levels now
static void env_reread(const uint8_t * base, const double * mod, int first, double gain[2][5], const double at[2], const double now[2],
                       double rate, bool fixed, bool amplifier, tTiEnvShape * shape) {
    double moved[kDstCount];

    for (int i = 0; i < 5; i++) {
        moved[first + i] = mod[first + i] + (gain[0][i] * (now[0] - at[0])) + (gain[1][i] * (now[1] - at[1]));
    }

    env_shape_mod(base, moved, first, rate, fixed, amplifier, shape);
}

static bool follower_on(const tTiSound * s) {
    return (s->b[38] >= 1) && (s->b[38] <= 3);
}

// notes §7l: LFO 1 moving the pulse width moves a pulse's phase too, as a pitch for one update
static double width_bend(const tTiVoices * v, uint8_t mode, double shape, double moved, double inc) {
    double pulse = fmin((shape - 95.0) / 32.0, 1.0);   // none until the shape is mostly pulse

    if ((mode != 0) || (pulse <= 0.0) || (moved == 0.0)) {
        return 1.0;
    }
    return exp2(-clamp((WIDTH_BEND * pulse * moved) / (inc * v->rate), -96.0, 96.0) / 12.0);
}

static void render_voice(tTiVoices * v, const tTiSound * s, tTiVoice * vc, const tTiFilterSet * set, const tTiEnvShape * amp, const tTiEnvShape * fenv,
                         const tTiEnvShape * e3, const tTiEnvShape * e4, const double * mod, float * left, float * right, uint32_t frames, const double level[4],
                         const float *const in[2]) {
    double          from[4];

    for (int k = 0; k < 4; k++) {
        from[k]    = vc->outSet ? vc->out[k] : level[k];
        vc->out[k] = level[k];
    }

    vc->outSet      = true;
    drift_advance(vc, (double)frames / v->rate);

    double          ampRoute[2][5], fenvRoute[2][5];
    bool            ampMoved    = env_routes(s, kDstAAttack, ampRoute);
    bool            fenvMoved   = env_routes(s, kDstFAttack, fenvRoute);
    bool            reread      = ampMoved || fenvMoved;
    double          readAt[2]   = {vc->amp.level, vc->filterEnv.level};            // where the block's routes were read
    tTiEnvShape     ampNow = *amp, fenvNow = *fenv;
    double          gainFrom    = vc->filtGainSet ? vc->filtGain : vc->filtGainTo; // notes §12c: a ramp across the block

    vc->filtGain    = vc->filtGainTo;
    vc->filtGainSet = true;
    double          note1       = key_pitch(vc->pitch, s->a[21]) + (dial_moved(s->a[93], mod[kDstTranspose]) - 64.0);
    double          note2       = key_pitch(vc->pitch, s->a[31]) + (dial_moved(s->a[93], mod[kDstTranspose]) - 64.0);
    double          scale       = pow(DETUNE_SLOPE, -((double)vc->note + ((double)s->a[93] - 64.0) - KEY_CENTRE) / 24.0);            // notes §7: Transpose included; §13b: the note played, not where a glide is
    const uint8_t * uni         = unison_bytes(s);                                                                                   // notes §13, §22a: the stack's detune and spread follow the matrix
    double          unison      = vc->stack * ti_unison_cents(modded(uni[1], mod[kDstUnisonDetune])) * scale * UNISON_AT_C3 / 100.0; // notes §13b
    uint8_t         smooth1     = modded(s->c[44], mod[kDstInterp1]);
    uint8_t         smooth2     = modded(s->c[64], mod[kDstInterp2]);
    double          bend        = (fabs(v->control[eTiCtlBend]) * ((v->control[eTiCtlBend] >= 0.0) ? bipolar(s->b[26]) : bipolar(s->b[27])) * 64.0) + voice_bend(v, vc);
    double          env         = vc->filterEnv.level;
    double          envPitch    = 2.0 * lfo_pitch_amount(pitch_amount_byte(dial_moved(s->a[29], mod[kDstEnvPitch]))) * env; // notes §7m: Osc 2's, and Osc 3's with it
    double          semi1       = note1 + bend + unison + pitch_offset(s->a[20], mod[kDstPitch1]) + vc->pitchFixed[0];
    double          semi2       = note2 + bend + unison + pitch_offset(s->a[25], mod[kDstPitch2]) + vc->pitchFixed[1] + ((detune2_cents(vc, s->a[26] + (127.0 * mod[kDstDetune])) * scale) / 100.0)
                                  + envPitch;
    double          semi3       = key_pitch(vc->pitch, s->a[31]) + (dial_moved(s->a[93], mod[kDstTranspose]) - 64.0) + bend + unison + vc->pitchFixed[1] + envPitch + semitone_interval(s->b[43]) - (osc3_ease(ti_osc3_detune_cents(dial_moved(s->b[44], mod[kDstOsc3Detune])) * scale) / 100.0) + (PITCH_MOD_DEPTH * mod[kDstOsc3Pitch]);

    if (s->b[41] == 1) {   // notes §7k: Slave is a second Osc 2, detuned as far the other way
        semi3 = semi2 - (2.0 * detune2_cents(vc, s->a[26] + (127.0 * mod[kDstDetune])) * scale / 100.0) - (SLAVE_FLAT / 100.0);
    }
    double          syncStart   = osc2_synced(s) ? (clamp(s->a[26] + (127.0 * mod[kDstDetune]), 0.0, 127.0) / 128.0) : 0.0; // notes §7g: Sync restarts Osc 2 at Detune/128
    double          played      = vc->pitch + ((double)s->a[93] - 64.0);
    double          next1       = semitones_to_increment(v, semi1, played, (s->c[30] <= 1) ? 0.0 : CLASSIC_SHARP);          // notes §7j
    double          next2       = semitones_to_increment(v, semi2, played, (s->c[35] <= 1) ? 0.0 : CLASSIC_SHARP);
    double          inc3        = semitones_to_increment(v, semi3, played, (s->b[41] <= 1) ? 0.0 : OSC3_FLAT);

    const double    push        = mod[kDstLfo1Width];

    if (!vc->incHeldSet) {   // notes §7l
        vc->widthBend  = push;
        vc->widthHeld  = push;
        vc->widthClock = 0.0;
    } else if ((vc->widthClock += frames / v->rate) >= (GLIDE_STEP - 1e-9)) {
        vc->widthBend  = (push - vc->widthHeld) * (GLIDE_STEP / vc->widthClock);
        vc->widthHeld  = push;
        vc->widthClock = 0.0;
    }
    next1           *= width_bend(v, s->c[30], s->a[17] + (MOD_DEPTH * mod[kDstShape1]), vc->widthBend, next1);
    next2           *= width_bend(v, s->c[35], s->a[22] + (MOD_DEPTH * mod[kDstShape2]), vc->widthBend, next2);

    bool            slow1       = (next1 * v->rate < PITCH_HOLD_LOWEST) || (vc->incHeld[0] * v->rate < PITCH_HOLD_LOWEST);   // notes §7j: a held pitch as low lets go too
    bool            slow2       = (next2 * v->rate < PITCH_HOLD_LOWEST) || (vc->incHeld[1] * v->rate < PITCH_HOLD_LOWEST);

    if (!vc->incHeldSet || slow1) {
        vc->incHeld[0] = next1;
    }

    if (!vc->incHeldSet || slow2 || (slow1 && osc2_synced(s))) {   // with Sync, Osc 2 waits on Osc 1's cycle
        vc->incHeld[1] = next2;
    }
    vc->incHeldSet   = true;
    double          inc1        = vc->incHeld[0];
    double          inc2        = vc->incHeld[1];
    double          shape1      = clamp(s->a[17] + (MOD_DEPTH * (mod[kDstShape1] + mod[kDstIndex1] + mod[kDstLfo2Shape] + (bipolar(s->b[47]) * vc->velocity))), 0.0, 127.0);
    double          shape2      = clamp(s->a[22] + (MOD_DEPTH * (mod[kDstShape2] + mod[kDstIndex2] + mod[kDstLfo2Shape] + (bipolar(s->b[48]) * vc->velocity))), 0.0, 127.0);
    double          width1      = clamp(clamp(s->a[18] + (MOD_DEPTH * mod[kDstWidth1]), 0.0, 127.0) + (MOD_DEPTH * (mod[kDstLfo1Width] + vc->lfo3Width[0] + (bipolar(s->b[49]) * vc->velocity))), -127.0, 127.0); // notes §23
    double          width2      = clamp(clamp(s->a[23] + (MOD_DEPTH * mod[kDstWidth2]), 0.0, 127.0) + (MOD_DEPTH * (mod[kDstLfo1Width] + vc->lfo3Width[1] + (bipolar(s->b[49]) * vc->velocity))), -127.0, 127.0); // notes §23
    double          width3      = clamp(clamp(s->a[23] + (MOD_DEPTH * mod[kDstWidth2]), 0.0, 127.0) + (MOD_DEPTH * (mod[kDstLfo1Width] + vc->lfo3Width[1])), -127.0, 127.0);                                      // notes §7m: velocity leaves it alone

    if (!vc->pulseHeldSet || slow1) {   // notes §7n: a Classic's pulse width is held for a cycle, as its pitch is
        vc->pulseHeld[0] = width1;
    }

    if (!vc->pulseHeldSet || slow2 || (slow1 && osc2_synced(s))) {
        vc->pulseHeld[1] = width2;
    }
    vc->pulseHeldSet = true;
    int             wave1       = moved_wave(s->a[19], mod[kDstWave1]);
    int             wave2       = moved_wave(s->a[24], mod[kDstWave2]);
    int             wt1         = (s->a[19] == TI_WAVETABLE_USER) ? TI_WAVETABLE_USER : s->a[19];           // tiOsc notes §5a: Wave 100 is the oscillator's own user table
    int             wt2         = (s->a[24] == TI_WAVETABLE_USER) ? (TI_WAVETABLE_USER + 1) : s->a[24];
    double          bal         = s->a[33] + (MOD_DEPTH * mod[kDstOscBalance]);
    double          g1          = balance_1(bal);
    double          g2          = balance_2(bal);
    double          oscLvl      = ti_osc_volume(s->a[36] + (MOD_DEPTH * mod[kDstOscVolume]));
    double          subVol      = s->a[34] + (MOD_DEPTH * mod[kDstSub]);
    double          subLvl      = (s->c[30] == 0) ? ti_mix_level(subVol) : 0.0; // notes §35: Classic only; a HyperSaw makes its own (tiOsc notes §4a)
    double          noise       = ti_mix_level(s->a[37] + (MOD_DEPTH * mod[kDstNoise]));
    double          color       = clamp(s->a[39] + (MOD_DEPTH * mod[kDstNoiseColor]), 0.0, 127.0);
    double          ring        = RING_GAIN * ti_mix_level((double)s->a[50] + (MOD_DEPTH * mod[kDstRing]));

    double          ringSign    = -1.0; // notes §7f: the Classic ring against oscillators that run the other way up

    if ((s->c[30] != 0) || (s->c[35] != 0)) {   // notes §7d: the other ring path, each model at its own level
        ring    *= RING_OTHER_PATH * osc_working_share(s->c[30]) * osc_working_share(s->c[35]);
        ringSign = 1.0;
    }
    bool            classicRing = (ring > 0.0) && (s->c[30] == 0) && (s->c[35] == 0);
    // notes §14b: FM Amount's own word plus Velocity, the Filter Envelope and LFO 2, each through the 9-point curve, in depth units
    double          fmDial      = modded(s->a[27], mod[kDstFm]);
    double          fmExtra     = (curve9(kOffsetCurve, s->b[50]) * vc->velocity) + mod[kDstLfo2Fm] + (curve9(kOffsetCurve, modded(s->a[30], mod[kDstEnvFm])) * env);
    bool            noFm        = (s->c[30] == 1) && (s->a[28] != 0) && (s->c[35] != 1);                                             // notes §21: Osc 2 takes no FM from a HyperSaw with Sync on
    double          fmAmt       = noFm ? 0.0 : fmax((fmDial / 128.0) + fmExtra, 0.0);                                                // the straight-line word: phase modulation and HyperSaw sync
    double          fm          = ((s->c[35] == 1) || noFm) ? 0.0 : (32.0 * fmax((fm_depth(fmDial / 127.0) / 32.0) + fmExtra, 0.0)); // notes §21: a HyperSaw Osc 2 reads it as sync
#ifdef TI_STATE_DUMP
    state_dump(v, vc, "fm", fmax((fm_depth(fmDial / 127.0) / 32.0) + fmExtra, 0.0), fmAmt);
#endif

    if (!noFm && (s->b[34] == 0) && ((s->c[35] == 2) || (s->c[35] == 3))) {   // notes §14a: FM Mode 0 on a Wavetable or Wave PWM Osc 2, not yet worked out - as it was
        fm = fm_depth(fmax((fmDial / 127.0) + (bipolar(s->b[50]) * vc->velocity) + (mod[kDstLfo2Fm] + (vc->lfoFmRaw * ((2.0 * bipolar(vc->lfoFmDial)) - curve9(kOffsetCurve, vc->lfoFmDial)))) + (bipolar(modded(s->a[30], mod[kDstEnvFm])) * env), 0.0));
    }
    double          syncUp      = ((s->c[35] == 1) && (fmAmt > 0.0)) ? pow(2.0, fmin(fmAmt * 127.0, 128.0) / 32.0) : 0.0;
    uint8_t         mode3       = s->b[41];
    double          shape3      = clamp(((mode3 < 4) ? (63.5 * (mode3 - 1)) : 0.0) + (MOD_DEPTH * mod[kDstLfo2Shape]), 0.0, 127.0);  // notes §7m
    double          lvl3        = (mode3 == 1) ? (SLAVE_GAIN * g2) : (OSC3_GAIN * clamp(s->b[42] + (MOD_DEPTH * mod[kDstOsc3Volume]), 0.0, 127.0));
    bool            sync        = osc2_synced(s);
    bool            sqSub       = (s->a[35] == 0);
    uint8_t         fmode       = (s->b[34] > 6) ? 0 : s->b[34];
    // notes §44: the input in the oscillators' place, and as FM's modulator
    bool            onInput     = (input_mode(s) != eInputOff);
    const float *   heard       = in[input_side(s->d[125], vc)];
    const float *   fmIn        = in[input_side((int)fmode - 4, vc)];
    double          inputLvl    = INPUT_UNIT * oscLvl * ((input_mode(s) == eInputStatic) ? INPUT_STATIC : 1.0);
    bool            follow      = follower_on(s);
    bool            vocoding    = (vocoder_mode(s) != eTiVocoderOff);
    double          pAmt        = clamp((s->b[36] + (MOD_DEPTH * mod[kDstPunch])) / 127.0, 0.0, 1.0);
    double          punch       = PUNCH_LEVEL * ti_env_sustain_level(127.0 * pAmt);                                           // notes §15: the dial through the amplifier's sustain curve
    double          punchTau    = PUNCH_TAU * pow(2.0, (36.0 - ((double)vc->note + (double)s->a[93] - 64.0)) / PUNCH_OCTAVE); // notes §15: by the note as transposed

    bool            table1      = (s->c[30] == 2);
    bool            table2      = (s->c[35] == 2);
    bool            pwm1        = (s->c[30] == 3); // notes §28: Wave PWM
    bool            pwm2        = (s->c[35] == 3);
    double          twinDown1 = 0.0, twinUp1 = 0.0, twinDown2 = 0.0, twinUp2 = 0.0;

    if (pwm1) {
        ti_osc_pwm_detune(s->c[43], &twinDown1, &twinUp1);
    }

    if (pwm2) {
        ti_osc_pwm_detune(s->c[63], &twinDown2, &twinUp2);
    }
    // notes §29: Grain (4, 5) and Formant (6, 7); the Complex ones (5, 7) run two streams
    int             grain1      = ((s->c[30] >= 4) && (s->c[30] <= 7)) ? s->c[30] : 0;
    int             grain2      = ((s->c[35] >= 4) && (s->c[35] <= 7)) ? s->c[35] : 0;
    double          gk1[2], gk2[2], gDown1 = 1.0, gUp1 = 1.0, gDown2 = 1.0, gUp2 = 1.0;

    if (grain1) {
        grain_ratios(grain1, modded(s->c[42], mod[kDstFShift1]), modded(s->c[37], mod[kDstFSpread1]), semi1, gk1);
        ti_osc_pwm_detune(s->c[43], &gDown1, &gUp1);
        gDown1 = 1.0 / gUp1;    // notes §29: the streams part evenly, unlike Wave PWM's copies
    }

    if (grain2) {
        grain_ratios(grain2, modded(s->c[62], mod[kDstFShift2]), modded(s->c[57], mod[kDstFSpread2]), semi2, gk2);
        ti_osc_pwm_detune(s->c[63], &gDown2, &gUp2);
        gDown2 = 1.0 / gUp2;
    }
    bool            hyper1      = (s->c[30] == 1);
    bool            hyper2      = (s->c[35] == 1);
    double          turn1       = grain1 ? -1.0 : 1.0; // notes §7f
    double          turn2       = grain2 ? -1.0 : 1.0;
    bool            classic1    = !(hyper1 || table1 || pwm1 || grain1);
    bool            classic2    = !(hyper2 || table2 || pwm2 || grain2);
    // notes §7h: the Classic part's two-tap emphasis, set by the higher-reaching of the two oscillators' pitches
    double          reach       = fmax(emphasis_reach(semi1), emphasis_reach(semi2));
    double          emA         = fmin(1.5 - reach, 1.0);
    double          emB         = 1.0 + fmax(reach - 0.5, 0.0);
    tTiHyper        stack1, stack2;

    // notes §4: Shape and Pulse Width are Density and Spread here
    if (hyper1) {
        ti_osc_hyper(shape1, width1, &stack1);
    }

    if (hyper2) {
        ti_osc_hyper(shape2, width2, &stack2);
    }
    double          syncLevel   = 1.0;

    // notes §21: restarting together the saws add in step; the stack keeps the level of one
    if (hyper2 && (syncUp > 0.0)) {
        double sum = 0.0;

        for (int k = 0; k < stack2.count; k++) {
            sum += stack2.gain[k];
        }

        syncLevel = 1.0 / sum;
    }
    // notes §7: what cannot be heard is not computed; the phases run on regardless
    bool            split       = (set->routing == eTiRoutingSplit);
    bool            useFm       = (fm != 0.0) && !onInput;
    bool            useO2       = ((g2 != 0.0) || (ring > 0.0)) && !onInput;
    bool            steady2     = !useFm && !sync;                                                                                                                               // tiOsc notes §2b
    bool            steadySync  = sync && !useFm && ti_osc_long_edges() && (inc1 > 0.0) && (inc1 < 0.5) && (inc2 > 0.0) && (inc2 < 0.5);                                         // §2c
    bool            pm2         = !onInput && (fmAmt > 0.0) && (table2 || pwm2 || (grain2 != 0)) && (fmode != 0);                                                                // notes §14a: an Osc 2 other than Classic or HyperSaw is phase modulated by Osc 1's own wave
    bool            fmWave      = !onInput && !sync && (fmAmt > 0.0) && (table2 || pwm2 || (grain2 != 0)) && (fmode == 0);                                                       // notes §14f: Mode 0 there moves its frequency by Osc 1's own wave
    double          pmDepth     = (((s->c[30] == 0) || (s->c[30] >= 4)) ? -PM_PER_STEP : PM_PER_STEP) * 128.0 * fmAmt * osc_working_share(s->c[30]);
    bool            useO1       = !onInput && ((g1 != 0.0) || (ring > 0.0) || (useFm && (fmode == 2)) || pm2 || fmWave || (!v->antiAlias && (subLvl > 0.0) && (s->a[35] == 0))); // tiOsc notes §9: the sub rides on Osc 1's points
    bool            useO3       = (mode3 != 0) && (lvl3 != 0.0) && !onInput;

    bool            aliased     = !v->antiAlias;                        // tiOsc notes §9
    int             points1     = aliased ? ti_osc_points_per_cycle(inc1 * v->rate, v->rate) : 0;
    double          from1       = vc->indexSet ? vc->index[0] : shape1; // notes §31
    double          from2       = vc->indexSet ? vc->index[1] : shape2;

    // tiOsc notes §9c: beside a Classic Osc 1, Osc 2's own points are counted from the note a fourth up
    int             pointsOwn   = aliased ? ti_osc_points_per_cycle(inc2 * v->rate * SECOND_NOTE, v->rate) : 1;
    tTiOscSecond    second      = {
        .fm = !useFm ? eTiFmValue : ((fmode == 0) ? eTiFmRaised : ((fmode == 1) ? eTiFmTriangle : ((fmode == 2) ? eTiFmWave : eTiFmValue))),
    };

    if (aliased) {
        ti_osc_second_steps(&second, points1, pointsOwn, inc1, inc2);
    }

    if (!vc->fmHeldSet) {
        vc->fmHeld    = fm;
        vc->fmHeldSet = true;
    }

    for (uint32_t f = 0; f < frames; f++) {
        double o1     = 0.0;
        double step   = (double)(f + 1) / (double)frames;
        double index1 = from1 + ((shape1 - from1) * step);
        double index2 = from2 + ((shape2 - from2) * step);

        if (!useO1) {
            // silent
        } else if (hyper1) {
            o1 = ti_osc_tone_run(&v->tone[eTiToneHyper], &vc->tonePast[2], ti_osc_hyper_sample(&stack1, vc->hyper[0], vc->hyperOdd[0], inc1, subVol, !aliased));
        } else if (grain1 & 1) {
            o1 = ti_osc_grain_pair(wt1, index1, smooth1, gk1, vc->grain[0], inc1);
        } else if (grain1) {
            o1 = ti_osc_grain(wt1, index1, smooth1, gk1[0], vc->phase[0], inc1);
        } else if (pwm1) {
            o1 = ti_osc_wave_pwm(wt1, index1, smooth1, vc->twin[0], width1, inc1);
        } else if (table1) {
            o1 = ti_osc_wavetable(wt1, index1, smooth1, vc->phase[0], inc1);
        } else if (aliased) {
            o1 = ti_osc_classic_points(&vc->points[0], points1, wave1, shape1, vc->pulseHeld[0], vc->phase[0], inc1);
        } else {
            o1 = ti_osc_classic(wave1, shape1, vc->pulseHeld[0], vc->phase[0], inc1, true);
        }

        if (vc->syncPlace) {   // notes §7g: with Sync on a note starts Osc 2 at its restart phase, whatever Init Phase says
            vc->syncPlace = false;

            if (sync) {
                vc->phase[1]   = wrap1(syncStart + (vc->phase[0] * (inc2 / inc1)));
                vc->twin[1][0] = vc->twin[1][1] = vc->phase[1];
            }
        }
        double modulator = 0.0;

        switch (useFm ? (int)fmode : -1) {
            case 1:  modulator = ti_osc_triangle(vc->phase[0] + (0.5 * inc1) + 0.25);                                                  // notes §14: from its peak at Osc 1's restart, read mid-sample
                break;
            case 2:  modulator = ti_osc_fm_wave(wave1, shape1, wrap1(vc->phase[0] + (0.5 * inc1)), vc->phase[0] + (0.5 * inc1), inc1); // notes §14
                break;
            case 3:  modulator = noise_sample(vc, 64.0, v->rate);
                break;
            case 4:
            case 5:
            case 6:  modulator = FM_INPUT * fmIn[f];   // notes §44c
                break;
            case -1: break;
            default: modulator = sync ? wrap1(vc->phase[0] + (0.5 * inc1))                                   // notes §14d: synced, Osc 1's own phase, rising
                                      : (0.5 + (0.5 * ti_osc_triangle(vc->phase[0] + (0.5 * inc1) + 0.25))); // free, a raised triangle peaking at Osc 1's restart
                break;
        }
        double i2        = pm2 ? inc2 : (fmWave ? (inc2 * (1.0 + (FM_WAVE * pmDepth * o1))) : (inc2 * (1.0 + ((sync ? vc->fmHeld : fm) * modulator))));   // notes §14c
        double o2        = 0.0;

        second.phase     = vc->phase[1];
        second.swing     = fm;
        second.modulator = modulator;
        second.wave      = wave1;
        second.shape     = shape1;

        if (!useO2) {
            // silent
        } else if (hyper2) {
            o2 = syncLevel * ti_osc_tone_run(&v->tone[eTiToneHyper], &vc->tonePast[3], ti_osc_hyper_sample(&stack2, vc->hyper[1], vc->hyperOdd[1], (syncUp > 0.0) ? (i2 * syncUp) : i2, subVol, steady2 && !aliased));
        } else if (pm2 && pwm2) {
            double pm      = pmDepth * o1;
            double twin[2] = {wrap1(vc->twin[1][0] + pm), wrap1(vc->twin[1][1] + pm)};

            o2 = ti_osc_wave_pwm(wt2, index2, smooth2, twin, width2, i2);
        } else if (pm2 && (grain2 & 1)) {
            double pm   = pmDepth * o1;
            double g[3] = {wrap1(vc->grain[1][0] + pm), vc->grain[1][1], vc->grain[1][2]};   // notes §14a: the half-rate phase moves by the whole amount

            o2 = ti_osc_grain_pair(wt2, index2, smooth2, gk2, g, i2);
        } else if (pm2 && grain2) {
            double pm = pmDepth * o1;

            o2 = ti_osc_grain(wt2, index2, smooth2, gk2[0], wrap1(vc->phase[1] + pm), i2);
        } else if (pm2) {
            o2 = ti_osc_wavetable(wt2, index2, smooth2, wrap1(vc->phase[1] + (pmDepth * o1)), i2);
        } else if (grain2 & 1) {
            o2 = ti_osc_grain_pair(wt2, index2, smooth2, gk2, vc->grain[1], i2);
        } else if (grain2) {
            o2 = ti_osc_grain(wt2, index2, smooth2, gk2[0], vc->phase[1], i2);
        } else if (pwm2) {
            o2 = ti_osc_wave_pwm(wt2, index2, smooth2, vc->twin[1], width2, i2);
        } else if (table2) {
            o2 = ti_osc_wavetable(wt2, index2, smooth2, vc->phase[1], i2);
        } else if (aliased && sync) {
            o2 = ti_osc_classic_points_synced(&vc->points[1], points1, wave2, shape2, vc->pulseHeld[1], vc->phase[0], inc1, vc->phase[1], i2, syncStart); // tiOsc notes §9
        } else if (aliased) {
            o2 = ti_osc_classic_points_second(&vc->points[1], points1, wave2, shape2, vc->pulseHeld[1], vc->phase[0], inc1, &second);                     // tiOsc notes §9c
        } else if (steadySync) {
            o2            = ti_osc_classic_synced(wave2, shape2, vc->pulseHeld[1], vc->phase[1], i2, vc->phase[0], inc1, syncStart);
            vc->syncCarry = 0.0;
            vc->syncJust  = false;
        } else {
            // tiOsc notes §2a: just after a restart the phase is small but no wrap happened - no wrap correction there
            o2            = ti_osc_classic(wave2, shape2, vc->pulseHeld[1], vc->phase[1], vc->syncJust ? 1e-12 : i2, steady2) + vc->syncCarry;
            vc->syncCarry = 0.0;
            vc->syncJust  = false;

            if (sync && ((vc->phase[0] + inc1) >= 1.0) && (inc1 > 0.0)) {   // tiOsc notes §2a: Osc 1 wraps within this sample
                double at     = (1.0 - vc->phase[0]) / inc1;                // where, 0..1 of the sample
                double before = vc->phase[1] + (at * i2);
                double step   = ti_osc_classic(wave2, shape2, vc->pulseHeld[1], syncStart + 1e-9, 1e-12, false) - ti_osc_classic(wave2, shape2, vc->pulseHeld[1], before - floor(before), 1e-12, false);

                o2           += step * (1.0 - at) * (1.0 - at) * 0.5;
                vc->syncCarry = -step * at * at * 0.5;
            }
        }
        double o3     = 0.0;

        if (useO3) {
            if (mode3 == 1) {
                o3 = aliased ? ti_osc_classic_box(wave2, shape2, width2, vc->phase[2], inc3) : ti_osc_classic(wave2, shape2, width2, vc->phase[2], inc3, true); // tiOsc notes §10
            } else if ((mode3 < 4) && (shape3 < 63.5)) {                                                                                                        // notes §7m: Saw and Pulse have no wave below the saw, only less of it
                o3 = (shape3 / 63.5) * (aliased ? ti_osc_box_saw(vc->phase[2], inc3) : ti_osc_saw(vc->phase[2], inc3, true));
            } else {
                o3 = aliased ? ti_osc_classic_box(mode3 - 4, shape3, width3, vc->phase[2], inc3) : ti_osc_classic(mode3 - 4, shape3, width3, vc->phase[2], inc3, true);
            }
        }
        double sub    = 0.0;

        if (subLvl > 0.0) {
            sub = sqSub ? (SUB_SQUARE * ((aliased && vc->points[0].started) ? ti_osc_points_sub(&vc->points[0]) : (2.0 * ti_osc_square(vc->subPhase, 0.5 * inc1, !aliased)))) : (SUB_TRIANGLE * ti_osc_triangle(vc->subPhase + 0.25));   // tiOsc notes §9: on Osc 1's points
        }
        o1  = synthlib_declick_run(&vc->click[0], o1);   // notes §47
        o2  = synthlib_declick_run(&vc->click[1], o2);
        o3  = synthlib_declick_run(&vc->click[2], o3);
        sub = synthlib_declick_run(&vc->click[3], sub);
        double side   = split ? 0.0 : 1.0;
        // notes §6: in Split, Filter 1 takes Osc 1 and the sub, Filter 2 Osc 2, Osc 3 and the noise
        double ringOn = ((ring > 0.0) && !split) ? 1.0 : 0.0; // notes §7e: with the ring on, the sub joins it and sounds only at Osc 1's share
        double w1     = turn1 * o1;                           // notes §7f: Grain and Formant turned over as the Classic ones are
        double w2     = turn2 * o2;
        double c1     = classic1 ? (g1 * w1) : 0.0;
        double c2     = classic2 ? (g2 * w2) : 0.0;
        double plain  = oscLvl * (((g1 * w1) - c1) + (side * ((g2 * w2) - c2)) + (side * lvl3 * o3));
        double plain2 = oscLvl * (((g2 * w2) - c2) + ((1.0 - side) * lvl3 * o3));
        double part   = oscLvl * (c1 + (side * c2) + (((ringOn > 0.0) ? g1 : 1.0) * subLvl * sub));
        double part2  = oscLvl * c2;

        // notes §15: Punch, a click at the start of a note, outside the emphasis
        if (vc->punchLeft > 0.0) {
            double age   = (PUNCH_SECONDS * v->rate) - vc->punchLeft;

            // notes §15: the sign of the first sample, without the correction at a wave's edge
            if (age < 1.0) {
                double n1 = (hyper1 || table1 || pwm1 || grain1) ? w1 : ti_osc_classic(wave1, shape1, width1, vc->phase[0] + 1e-7, 1e-9, false);
                double n2 = (hyper2 || table2 || pwm2 || grain2) ? w2 : ti_osc_classic(wave2, shape2, width2, vc->phase[1] + 1e-7, 1e-9, false);

                vc->punchSign = (((g1 * n1) + (g2 * n2)) > -1e-5) ? 1.0 : -1.0;
            }
            double click = vc->punchSign * punch * oscLvl * exp(-age / (punchTau * v->rate));

            plain         += click;
            plain2        += click;
            vc->punchLeft -= 1.0;
        }

        if (classicRing && !split) {                              // notes §7h: the Classic ring is written with the oscillators, so it is emphasised with them
            double product = (o1 + (oscLvl * subLvl * sub)) * o2; // notes §7e: the sub inside Osc Volume, Osc 1 not

            vc->ringDc += RING_DC * (product - vc->ringDc);       // notes §7: the product carries no DC
            part       += ringSign * ring * (product - vc->ringDc);
        }

        if (!aliased) {   // tiOsc notes §11: the points of §9 lose this much themselves
            part  = ti_osc_tone_run(&v->tone[eTiToneClassic], &vc->tonePast[0], part);
            part2 = split ? ti_osc_tone_run(&v->tone[eTiToneClassic], &vc->tonePast[1], part2) : part2;
        }
        double raw  = plain + (emB * part) - (emA * vc->emphasisLast[0]);
        double raw2 = plain2 + (emB * part2) - (emA * vc->emphasisLast[1]);

        vc->emphasisLast[0] = part;
        vc->emphasisLast[1] = part2;

        if (onInput) {   // notes §44a: the noise still joins it, nothing else does
            raw  = inputLvl * heard[f];
            raw2 = raw;
        }

        if (noise > 0.0) {
            double n = noise * NOISE_LEVEL * noise_sample(vc, color, v->rate);

            raw  += side * n;
            raw2 += (1.0 - side) * n;
        }

        if ((ring > 0.0) && !split && !classicRing && !onInput) { // notes §6: Split carries no ring
            double product = (o1 + (oscLvl * subLvl * sub)) * o2; // notes §7e: the sub inside Osc Volume, Osc 1 not

            vc->ringDc += RING_DC * (product - vc->ringDc);       // notes §7: the product carries no DC
            raw        += ringSign * ring * (product - vc->ringDc);
        }
        double r2;
        double fg        = gainFrom + ((vc->filtGainTo - gainFrom) * (double)(f + 1) / (double)frames);
#ifdef TI_STATE_DUMP
        raw_dump(v, vc, raw);
#endif
        double y1        = raw;

        if (vocoding) {   // notes §46: the vocoder has the filters
            r2 = 0.0;
        } else {
            y1 = filters_process(vc, set, fg * raw, fg * raw2, &r2, v->rate);
        }
        double levels[2] = {vc->amp.level, vc->filterEnv.level};

        if (reread && ti_env_update_due(&vc->amp, amp, f)) {   // notes §37: before each of the instrument's updates
            env_reread(&s->a[59], mod, kDstAAttack, ampRoute, readAt, levels, v->rate, amp->fixed, true, &ampNow);
        }

        if (reread && ti_env_update_due(&vc->filterEnv, fenv, f)) {
            env_reread(&s->a[54], mod, kDstFAttack, fenvRoute, readAt, levels, v->rate, fenv->fixed, false, &fenvNow);
        }
        double now       = ti_env_next(&vc->amp, &ampNow);

        double y         = vc->steady ? 1.0 : now;   // tiEnvelope notes §7, §7a: the instrument's own line between updates, in either Arithmetic

        if (!follow) {
            (void)ti_env_next(&vc->filterEnv, &fenvNow);
        }
        (void)ti_env_next(&vc->env3, e3);
        (void)ti_env_next(&vc->env4, e4);
        double gain      = y * OUTPUT_GAIN;
        double ramp      = (double)(f + 1) / (double)frames; // notes §7c: pan and level slide across the block

        // notes §13a: in Split each filter's side has its own place
        left[f]             += (float)(gain * ((y1 * (from[0] + ((level[0] - from[0]) * ramp))) + (r2 * (from[2] + ((level[2] - from[2]) * ramp)))));
        right[f]            += (float)(gain * ((y1 * (from[1] + ((level[1] - from[1]) * ramp))) + (r2 * (from[3] + ((level[3] - from[3]) * ramp)))));
#ifdef TI_STATE_DUMP
        {
            double row[9] = {
                raw, fg * raw, gTapF1, gTapSat, y1, r2, y, gain * ((y1 * (from[0] + ((level[0] - from[0]) * ramp))) + (r2 * (from[2] + ((level[2] - from[2]) * ramp)))),
                gain * ((y1 * (from[1] + ((level[1] - from[1]) * ramp))) + (r2 * (from[3] + ((level[3] - from[3]) * ramp))))
            };

            tap_dump(v, vc, row, 9);
        }
#endif

        vc->phase[0]        += inc1;
        vc->phase[1]        += i2;
        vc->phase[2]        += inc3;
        vc->subPhase        += 0.5 * inc1;
        vc->twin[0][0]       = wrap1(vc->twin[0][0] + (inc1 * twinDown1));
        vc->twin[0][1]       = wrap1(vc->twin[0][1] + (inc1 * twinUp1));
        vc->twin[1][0]       = wrap1(vc->twin[1][0] + (i2 * twinDown2));
        vc->twin[1][1]       = wrap1(vc->twin[1][1] + (i2 * twinUp2));
        advance_grain(vc->grain[0], inc1, gk1, gDown1, gUp1, grain1 & 1);
        advance_grain(vc->grain[1], i2, gk2, gDown2, gUp2, grain2 & 1);

        bool turned1 = vc->phase[0] >= 1.0;
        bool turned2 = sync ? turned1 : (vc->points[1].second ? vc->points[1].turned : ((vc->phase[1] >= 1.0) || (vc->phase[1] < 0.0)));

        vc->points[1].turned = false;

        if ((turned1 && (inc1 != next1)) || (turned2 && (inc2 != next2))) {   // notes §7j
            vc->incHeld[0] = inc1 = turned1 ? next1 : inc1;
            vc->incHeld[1] = inc2 = turned2 ? next2 : inc2;

            if (aliased) {
                points1   = ti_osc_points_per_cycle(inc1 * v->rate, v->rate);
                pointsOwn = ti_osc_points_per_cycle(inc2 * v->rate * SECOND_NOTE, v->rate);
                ti_osc_second_steps(&second, points1, pointsOwn, inc1, inc2);
            }
        }

        if (turned1) {   // notes §7n
            vc->pulseHeld[0] = width1;
        }

        if (turned2) {
            vc->pulseHeld[1] = width2;
        }

        if (vc->phase[0] >= 1.0) {
            vc->phase[0] -= 1.0;
            vc->fmHeld    = fm;

            if (sync) {
                vc->syncJust   = true;
                vc->phase[1]   = syncStart + (vc->phase[0] * (i2 / inc1));  // notes §7: hard, at the sample's own fraction; §7g: from Detune/128
                vc->twin[1][0] = vc->twin[1][1] = vc->phase[1];
            }

            if (syncUp > 0.0) {
                for (int k = 0; k < stack2.count; k++) {
                    vc->hyper[1][k] = wrap1(vc->phase[0] * syncUp * stack2.ratio[k] * (i2 / inc1));
                }
            }
        }
        vc->phase[1] = wrap1(vc->phase[1]);
        vc->phase[2] = wrap1(vc->phase[2]);
        vc->subPhase = wrap1(vc->subPhase);
    }

    vc->index[0] = shape1;
    vc->index[1] = shape2;
    vc->indexSet = true;

    if (ti_env_idle(&vc->amp)) {
        vc->active = false;
        vc->gate   = false;
    }
}

// notes §10: Portamento's share of the gap per step, a nine-point table read at the dial / 16
static double glide_coefficient(double dial) {
    static const double kShare[9] = {1.0, 1.0 / 4.0, 1.0 / 16.0, 5.0 / 128.0, 3.0 / 128.0, 1.0 / 64.0, 1.0 / 128.0, 1.0 / 256.0, 1.0 / 512.0};
    double              x         = clamp(dial, 0.0, 127.0) / 16.0;
    int                 i         = (int)fmin(floor(x), 7.0);

    return kShare[i] + ((kShare[i + 1] - kShare[i]) * (x - (double)i));
}

// the steps until the lead closes the last of the gap
double ti_glide_seconds(double dial) {
    double share = glide_coefficient(dial);

    return GLIDE_STEP * ((share >= 1.0) ? 1.0 : ceil(log(33.0) / -log(1.0 - share)));
}

// notes §10: the glide steps every GLIDE_STEP seconds by its share of the gap plus 1/32 of the whole interval, and
// stops on the note
static void glide_advance(tTiVoice * vc, double dial, double seconds) {
    double target = (double)vc->note;
    double share  = glide_coefficient(dial);
    double lead   = (target - vc->glideFrom) / 32.0;

    if (vc->pitch == target) {
        vc->glideClock = 0.0;
        vc->glideFresh = false;
        return;
    }

    if (vc->glideFresh) {   // notes §10: a note's first step is taken before it sounds
        vc->glideClock = GLIDE_STEP - seconds + 1e-9;
        vc->glideFresh = false;
    }

    for (vc->glideClock += seconds; vc->glideClock >= GLIDE_STEP; vc->glideClock -= GLIDE_STEP) {
        double next = vc->pitch + (share * ((target - vc->pitch) + lead));

        vc->pitch = (vc->pitch < target) ? fmin(next, target) : fmax(next, target);

        if (vc->pitch == target) {
            vc->glideClock = 0.0;
            break;
        }
    }
}

// notes §7n: the pulse width hears LFO 1 an update late
static double width_lfo(tTiVoice * vc, double lfo, double seconds) {
    int late = (int)fmin(floor((GLIDE_STEP / seconds) + 0.5), TI_WIDTH_LATE - 1);

    if (!vc->widthLateSet) {
        for (int k = 0; k < TI_WIDTH_LATE; k++) {
            vc->widthLate[k] = lfo;
        }

        vc->widthLateSet = true;
    }
    memmove(&vc->widthLate[1], &vc->widthLate[0], (TI_WIDTH_LATE - 1) * sizeof(vc->widthLate[0]));
    vc->widthLate[0] = lfo;
    return vc->widthLate[late];
}

// notes §12c: LFO 1's Filter Gain - its depth from a nine-point table, the LFO moved to 0..1 (turned over for a
// negative depth), through the sustain curve, offset and doubled, never below 0
static double filter_gain(uint8_t amount, double lfo, bool envMode) {
    static const double kDepth[9] = {-0.625, -0.5, -0.375, -0.25, 0.0, 0.25, 0.375, 0.5, 0.625};
    double              p         = amount / 16.0;
    int                 i         = (p >= 8.0) ? 7 : (int)p;
    double              d         = kDepth[i] + ((p - i) * (kDepth[i + 1] - kDepth[i]));
    double              u         = clamp(envMode ? (0.5 * lfo) : (0.5 + (0.5 * lfo)), 0.0, 1.0);   // notes §12c: Env Mode's 0..2 from its rest
    double              a         = fabs(d);

    if (d == 0.0) {
        return 1.0;
    }
    u = (d < 0.0) ? (1.0 - u) : u;
    return fmax(0.0, (2.0 * (ti_env_sustain_level(128.0 * a * u) + 1.0 - a)) - 1.0);
}

static void env_shape_mod(const uint8_t * base, const double * mod, int first, double rate, bool fixed, bool amplifier, tTiEnvShape * shape) {
    double m[5] = {0, 0, 0, 0, 0};

    if (first != 0) {
        for (int i = 0; i < 5; i++) {
            m[i] = MOD_DEPTH * mod[first + i];
        }
    }
    double a = clamp(base[0] + m[0], 0.0, 127.0), d = clamp(base[1] + m[1], 0.0, 127.0), s = clamp(base[2] + m[2], 0.0, 127.0);
    double t = clamp(base[3] + m[3], 0.0, 127.0), r = clamp(base[4] + m[4], 0.0, 127.0);

    if (fixed) {
        ti_env_shape_fixed(a, d, s, t, r, rate, amplifier, shape);   // tiEnvelope notes §7
    } else {
        ti_env_shape(a, d, s, t, r, rate, amplifier, shape);
    }
    shape->sustainHeld = (m[2] != 0.0);   // tiEnvelope notes §6
}

// notes §22: destinations that are effect settings, as the byte each one moves
static const struct {
    uint8_t dst, page, at;
} kFxDst[] = {
    { 62, 0, 105}, { 63, 0, 106}, {            64, 0, 107}, {65, 0, 108}, { 66, 0, 109}, {kDstDelaySend, 0, 113}, {kDstDelayTime, 0, 114}, { 69, 0, 115},
    { 70, 0, 116}, { 71, 0, 117}, {kDstDelayColor, 0, 119}, {95, 1, 101}, {102, 1,  85}, {          103, 1,  86}, {          104, 1,  87}, {105, 1,  88},
    {106, 1,  89}, {117, 1,  92}, {           118, 1,  93}, {72, 2,   2}, {108, 2,   4}, {          109, 2,   5}, {          110, 2,   6}, {111, 2,   7},
    { 96, 2,  21}, { 78, 2,  25}, {            79, 2,  23}, {81, 2,  24},
};

static void render_block(tTiVoices * v, const tTiSound * given, float * left, float * right, uint32_t frames);

// notes §33: the arpeggiator's notes, each at its own frame of the block
void ti_voices_render(tTiVoices * v, const tTiSound * given, float * left, float * right, uint32_t frames) {
    pedal_release(v);
    tTiArpEvent events[TI_ARP_EVENTS];
    uint32_t    n    = 0;
    uint32_t    done = 0;

    if (v->arpStop && arp_on(v)) {
        v->arp.keys    = 0;
        n              = ti_arp_stop(&v->arp, events);
        v->arp.running = false;
    } else if (arp_on(v)) {
        v->arp.pedal = (v->control[eTiCtlHold] >= 0.5); // tiArp notes §1
        uint8_t pageB[TI_PAGE];                         // notes §22a: Note Length, Swing and Pattern as the newest voice's matrix moves them

        memcpy(pageB, v->sound.b, sizeof(pageB));
        pageB[5]     = modded(pageB[5], v->fxMod[kDstArpLength]);
        pageB[6]     = modded(pageB[6], v->fxMod[kDstArpSwing]);
        pageB[2]     = (uint8_t)fmin(63.0, modded(pageB[2], v->fxMod[kDstArpPattern]));
        n            = ti_arp_run(&v->arp, v->sound.a, pageB, v->sound.c, v->sound.d, frames, v->rate, v->tempo, events);
    } else if (v->arp.soundingCount > 0) {
        n = ti_arp_stop(&v->arp, events);
        ti_arp_reset(&v->arp);
    }
    v->arpStop = false;

    for (uint32_t i = 0; i <= n; i++) {
        uint32_t at = (i < n) ? events[i].frame : frames;

        if (at > done) {
            render_block(v, given, left + done, right + done, at - done);

            for (int c = 0; c < 2; c++) {
                v->input[c] = (v->input[c] != NULL) ? (v->input[c] + (at - done)) : NULL;
            }

            done = at;
        }

        if (i < n) {
            if (events[i].on) {
                play_note_on(v, events[i].note, events[i].velocity);
            } else {
                play_note_off(v, events[i].note, 0.0f);
            }
        }
    }

    v->input[0] = v->input[1] = NULL;   // notes §44
}

static const float kSilence[SUB_BLOCK] = {0.0f};

static void atomize(tTiVoices * v, const tTiSound * s, float * left, float * right, uint32_t frames) {
    double bend = fabs(v->control[eTiCtlBend]) * ((v->control[eTiCtlBend] >= 0.0) ? bipolar(s->b[26]) : bipolar(s->b[27])) * 64.0;

    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t      n = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        const float * l = (v->input[0] != NULL) ? (v->input[0] + done) : kSilence;
        const float * r = (v->input[1] != NULL) ? (v->input[1] + done) : kSilence;

        ti_atomizer_render(&v->atomizer, s->d[126], bend, v->tempo, v->rate, l, r, left + done, right + done, n);
    }

    for (uint32_t f = 0; f < frames; f++) {
        left[f]  *= ATOM_GAIN;
        right[f] *= ATOM_GAIN;
    }
}

// notes §44b: Static's voices, one or a pair, started whenever they are not running
static void input_voices(tTiVoices * v, const tTiSound * s) {
    uint32_t wanted = (input_mode(s) != eInputStatic) ? 0u : ((s->d[125] == 1) ? 2u : 1u);

    for (uint32_t i = 0; i < TI_INPUT_VOICES; i++) {
        tTiVoice * vc    = &v->voice[TI_MAX_VOICES + i];
        double     place = (wanted == 2u) ? ((i == 0u) ? -1.0 : 1.0) : 0.0;

        vc->steady = true;

        if (i >= wanted) {
            vc->active = false;
            continue;
        }

        if (!vc->active) {
            bool glide = v->glideNow, legato = v->legatoNow;

            v->glideNow  = v->legatoNow = false;
            v->pairOwn   = false;
            start_voice(v, vc, INPUT_NOTE, 1.0f, 0.0, 0.0, place, 0.0, true);
            v->glideNow  = glide;
            v->legatoNow = legato;
        }
        vc->stack  = place;
        vc->place  = fabs(place);
    }
}

// notes §46: the voices, noise or the input itself through the vocoder's bands
static void vocode(tTiVoices * v, const tTiSound * s, float * left, float * right, uint32_t frames) {
    tTiVocoderMode     mode  = vocoder_mode(s);
    tTiVocoderSettings set;
    tTiEnvShape        env;
    float              carrier[SUB_BLOCK], modulator[SUB_BLOCK];
    double             lfo1 = 0.5 * v->lfoNow[0], lfo2 = 0.5 * v->lfoNow[1];
    double             drive = VOCODER_IN * fmin(fmax(s->a[36] / 64.0, 1.0), 2.0);
    double             level = ((mode == eTiVocoderNoise) ? VOCODER_NOISE : VOCODER_INPUT) * ti_osc_volume(s->a[36]);
    double             reso  = lfo1 * curve9(kOffsetCurve, s->a[77]);

    env_shape_mod(&s->a[54], NULL, 0, v->rate, true, false, &env);   // notes §46: the filter envelope's Attack and Decay
    set.mode            = mode;
    set.bands           = (s->a[58] >= TI_VOCODER_BANDS) ? TI_VOCODER_BANDS : (s->a[58] + 1);
    set.carrierCentre   = (v->cutoff.current / 128.0) + (lfo2 * curve9(kOffsetCurve, s->a[88]));
    set.modulatorCentre = (v->cutoff.current / 128.0) + (lfo2 * curve9(kOffsetCurve, s->a[89]));
    set.carrierSpread   = (s->a[46] - 64.0) / 128.0;
    set.modulatorSpread = (s->a[47] - 64.0) / 128.0;
    set.carrierQ        = clamp((v->resonance.current / 128.0) + reso, 0.0, 1.0);
    set.modulatorQ      = clamp((v->resonance2.current / 128.0) + reso, 0.0, 1.0);
    set.offset          = curve9(kOffsetCurve, v->cutoff2.current);
    set.spectral        = s->a[57] / 128.0;
    set.balance         = curve9(kBalanceCurve, v->balance.current);
    set.attack          = fmin(32.0 * (double)env.attackRate / 8388608.0, 1.0);
    set.release         = fmin(-16.0 * (double)env.decayRate / 8388608.0, 1.0);

    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t      n    = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        const float * in[2];
        const float * m[2];

        for (int c = 0; c < 2; c++) {
            in[c] = (v->input[c] != NULL) ? (v->input[c] + done) : kSilence;
        }

        m[0] = in[(s->d[125] == 2) ? 1 : 0];
        m[1] = in[(s->d[125] == 0) ? 0 : 1];
        const float * k[2] = {in[(mode == eTiVocoderInRight) ? 1 : 0], in[(mode == eTiVocoderInLeft) ? 0 : 1]};

        for (uint32_t f = 0; f < n; f++) {
            modulator[f] = 0.5f * (m[0][f] + m[1][f]);

            if (mode <= eTiVocoderOscHold) {
                carrier[f] = (float)(drive * (left[done + f] + right[done + f]));
            } else if (mode == eTiVocoderNoise) {
                carrier[f] = (float)(drive * level * noise_sample(&v->voice[TI_MAX_VOICES], 64.0, v->rate));
            } else {
                carrier[f] = (float)(drive * level * (k[0][f] + k[1][f]));
            }
            carrier[f]   = fminf(fmaxf(carrier[f], -1.0f), 1.0f);
        }

        ti_vocoder_render(&v->vocoder, &v->filterTables, &set, v->fixedPoint, modulator, carrier, n);

        for (uint32_t f = 0; f < n; f++) {
            left[done + f] = right[done + f] = (float)(VOCODER_OUT * carrier[f]);
        }
    }
}

static void mono_lfos(tTiVoices * v, const tTiSound * s, const double * none, double seconds, double mono[3]) {
    for (int l = 0; l < 3; l++) {
        tTiLfoShape shape;

        lfo_shape(v, s, l, -1, none, &shape);
        shape.envMode  = false;

        if (v->monoSync[l]) {   // notes §20: clocked or not, as a voice's own
            v->monoLfo[l].phase = free_phase(v, s, l, shape.rateHz);
        }
        v->monoSync[l] = v->monoSync[l] && (v->seconds < v->loaded);
        lfo_follow_clock(v, s, l, &shape, &v->monoLfo[l], &v->monoClock[l]);
        mono[l]        = ti_lfo_tick(&v->monoLfo[l], &shape, seconds);
    }
}

void ti_voices_idle(tTiVoices * v, uint32_t frames) {   // notes §48
    double none[kDstCount];
    double mono[3];

    memset(none, 0, sizeof(none));

    for (uint32_t done = 0; done < frames; done += IDLE_BLOCK) {
        double seconds = (((frames - done) < IDLE_BLOCK) ? (frames - done) : IDLE_BLOCK) / v->rate;

        v->seconds += seconds;
        mono_lfos(v, &v->sound, none, seconds, mono);
    }
}

static void render_block(tTiVoices * v, const tTiSound * given, float * left, float * right, uint32_t frames) {
    // notes §5: no Smooth Mode glides; the Quantise values hold a change to the next division of the tempo, then step
    const tTiSound * s         = &v->sound;
    bool             quantise  = quantise_mode(given);
    double           bpm       = v->tempo;
    double           wholes    = quantise ? kQuantiseWhole[given->b[25] - 4] : 1.0;
    double           was       = v->seconds;
    double           beatsWere = v->hostBeats;
    bool             passed    = false;

    v->seconds    += (double)frames / v->rate;

    if (v->hostPlaying) {
        v->hostBeats += ((double)frames / v->rate) * (bpm / 60.0);
    }

    // notes §5: the division passed in this block (a block early at most) - the host's beats while it plays, else the
    // instance's own clock at the tempo; or the transport started
    if (quantise && v->hostPlaying) {
        passed = (floor(v->hostBeats / (4.0 * wholes)) != floor(beatsWere / (4.0 * wholes)));
    } else if (quantise) {
        passed = (floor(v->seconds / ((60.0 / bpm) * 4.0 * wholes)) != floor(was / ((60.0 / bpm) * 4.0 * wholes)));
    }

    if (passed || v->releaseHeld) {
        v->sound = *given;
        v->heard = true;
    } else {
        hear(v, given);
    }
    v->releaseHeld = false;

    smooth_toward(&v->cutoff, s->a[40], v->rate, true);
    smooth_toward(&v->resonance, s->a[42], v->rate, true);
    smooth_toward(&v->cutoff2, s->a[41], v->rate, true);
    smooth_toward(&v->resonance2, s->a[43], v->rate, true);
    smooth_toward(&v->balance, s->a[48], v->rate, true);

    // notes §4: per voice every sub-block, because every voice's keyfollow, envelopes and modulation differ
    for (uint32_t done = 0; done < frames; done += SUB_BLOCK) {
        uint32_t      length    = ((frames - done) < SUB_BLOCK) ? (frames - done) : SUB_BLOCK;
        double        cutoff    = synthlib_smooth_advance(&v->cutoff, length);
        double        res       = synthlib_smooth_advance(&v->resonance, length);
        double        cutoff2   = synthlib_smooth_advance(&v->cutoff2, length);
        double        res2      = synthlib_smooth_advance(&v->resonance2, length);
        double        balance   = synthlib_smooth_advance(&v->balance, length);
        double        blockTime = length / v->rate;
        double        none[kDstCount];
        double        mono[3];
        bool          isMono[3] = {lfo_is_mono(s, 0), lfo_is_mono(s, 1), lfo_is_mono(s, 2)};

        memset(none, 0, sizeof(none));

        mono_lfos(v, s, none, blockTime, mono);

        uint64_t      newest    = 0u;

        const float * in[2]     = {(v->input[0] != NULL) ? (v->input[0] + done) : kSilence, (v->input[1] != NULL) ? (v->input[1] + done) : kSilence};
        bool          still     = (input_mode(s) == eInputStatic);

        input_voices(v, s);

        for (uint32_t i = 0; i < (TI_MAX_VOICES + TI_INPUT_VOICES); i++) {
            tTiVoice *    vc       = &v->voice[i];

            if (!vc->active || (still && !vc->steady)) {   // notes §44b: Static plays its own pair and none of the keys'
                continue;
            }

            if (vc->wait >= length) {   // notes §13c
                vc->wait -= length;
                continue;
            }
            uint32_t      late     = vc->wait;
            uint32_t      n        = length - late;
            double        seconds  = n / v->rate;

            const float * heard[2] = {in[0] + late, in[1] + late};

            vc->wait = 0u;
            double        lfo[3]   = {vc->lfo[0].value, vc->lfo[1].value, vc->lfo[2].value};
            double        mod[kDstCount];

            double        fade3    = (s->b[13] > 0) ? fmin(fmax(vc->lfo3Fade, 0.0), 1.0) : 1.0; // notes §37a

            for (int l = 0; l < 3; l++) {
                lfo[l] = isMono[l] ? mono[l] : lfo[l];
            }

            lfo[2]  *= fade3;
            voice_mods(v, s, vc, lfo, false, mod);

            if (!vc->lfoStarted) {   // notes §38a: a new note's LFOs find one another's first values, not silence
                for (int l = 0; l < 3; l++) {
                    if (!isMono[l]) {
                        tTiLfoShape shape;
                        tTiLfo      first = vc->lfo[l];

                        lfo_shape(v, s, l, vc->note, mod, &shape);
                        lfo[l] = ti_lfo_tick(&first, &shape, 0.0) * ((l == 2) ? fade3 : 1.0);
                    }
                }

                voice_mods(v, s, vc, lfo, false, mod);
                vc->lfoStarted = true;
            }
            double lfo1Ahead = lfo[0];       // notes §7b: LFO 1's fixed pitch routes read it an update ahead

            for (int l = 0; l < 3; l++) {
                if (!isMono[l]) {
                    tTiLfoShape shape;

                    lfo_shape(v, s, l, vc->note, mod, &shape);

                    lfo_follow_clock(v, s, l, &shape, &vc->lfo[l], &vc->lfoClock[l]);
                    lfo[l] = ti_lfo_tick(&vc->lfo[l], &shape, seconds);

                    if (l == 0) {
                        lfo1Ahead = ti_lfo_ahead(&vc->lfo[0], &shape);
                    }
                } else if (l == 0) {
                    lfo1Ahead = lfo[0];
                }
            }

            lfo[2]            *= isMono[2] ? 1.0 : fade3;  // a Mono LFO 3 took its fade above
            vc->lfo3Fade       = fmin(vc->lfo3Fade + (lfo3_fade_rate(s) * seconds), 1.0);
            voice_mods(v, s, vc, lfo, false, mod);         // notes §38: the matrix and the assigns read this block's LFOs, as the fixed routes do

            // the fixed routes
            vc->pitchFixed[0]  = lfo1Ahead * lfo_pitch_amount(pitch_amount_byte(dial_moved(s->a[74], mod[kDstLfo1Pitch1]))); // notes §7b: after the table
            vc->pitchFixed[1]  = lfo1Ahead * lfo_pitch_amount(pitch_amount_byte(dial_moved(s->a[75], mod[kDstLfo1Pitch2])));
            mod[kDstLfo1Width] = width_lfo(vc, lfo[0], seconds) * moved_amount(s->a[76], mod[kDstLfo1Width]);                // notes §22: the matrix moves these amounts, not what they reach
            vc->filtGainTo     = filter_gain(modded(s->a[78], mod[kDstLfo1Gain]), lfo[0], s->a[69] != 0);
            mod[kDstRes1]     += 0.5 * lfo[0] * curve9(kOffsetCurve, modded(s->a[77], mod[kDstLfo1Res]));
            mod[kDstRes2]     += 0.5 * lfo[0] * curve9(kOffsetCurve, modded(s->a[77], mod[kDstLfo1Res]));
            mod[kDstLfo2Shape] = 0.5 * lfo[1] * moved_amount(s->a[86], mod[kDstLfo2Shape]);
            vc->lfoFmDial      = modded(s->a[87], mod[kDstLfo2Fm]);
            mod[kDstLfo2Fm]    = 0.5 * lfo[1] * curve9(kOffsetCurve, vc->lfoFmDial);                   // notes §14b: in depth units
            vc->lfoFmRaw       = 0.5 * lfo[1];                                                         // for FM Mode 0 on a Wavetable Osc 2 (notes §14a)
            double lfoCut1 = 0.5 * lfo[1] * curve9(kOffsetCurve, modded(s->a[88], mod[kDstLfo2Cut1])); // notes §12: Filter 1's alone, not carried by the link
            double lfoCut2 = 0.5 * lfo[1] * curve9(kOffsetCurve, modded(s->a[89], mod[kDstLfo2Cut2])); // notes §11: after Cutoff 2's own curve
            mod[kDstPan]      += 0.5 * lfo[1] * curve9(kOffsetCurve, modded(s->a[90], mod[kDstLfo2Pan]));

            vc->lfo3Width[0]   = vc->lfo3Width[1] = 0.0;

            if (s->b[11] < 7) {
                static const int kPitch[7][3] = {{kDstPitch1,          0, 0}, {kDstPitch1, kDstPitch2, 0}, {kDstPitch2, 0, 0}, {kDstWidth1, 0, 0},
                                                 {kDstWidth1, kDstWidth2, 0}, {kDstWidth2,          0, 0}, {         0, 0, 0}};
                double           raw          = fmin(fmax((s->b[12] / 127.0) + mod[kDstLfo3Amount], 0.0), 1.0);
                double           amount       = lfo[2] * ((s->b[11] < 3) ? (lfo3_pitch_cents(127.0 * raw) / 100.0) : raw);

                for (int k = 0; k < 2; k++) {
                    int dst = kPitch[s->b[11]][k];

                    if ((dst == kDstPitch1) || (dst == kDstPitch2)) {
                        vc->pitchFixed[dst == kDstPitch2] += amount;                               // notes §7b: in semitones, after the table like LFO 1's
                    } else if (dst != 0) {
                        vc->lfo3Width[dst == kDstWidth2] = (dst == kDstWidth2) ? -amount : amount; // notes §23: the two pulses opposite ways
                    }
                }
            }

            if (vc->started >= newest) {
                newest = vc->started;
                voice_mods(v, s, vc, lfo, true, v->fxMod);
                memcpy(v->lfoNow, lfo, sizeof(v->lfoNow));
            }
            // the pitch glide
            glide_advance(vc, s->a[5] + (MOD_DEPTH * mod[kDstPortamento]), (double)n / v->rate);

            // notes §6: the filters, each from its own controls for this voice
            tTiEnvShape  fenv;

            env_shape_mod(&s->a[54], mod, kDstFAttack, v->rate, v->fixedPoint, false, &fenv);
            tTiEnv       ahead   = vc->filterEnv;

            if (follower_on(s)) {   // tiEnvelope notes §8
                env_shape_mod(&s->a[54], mod, kDstFAttack, v->rate, true, false, &fenv);
                ahead.level = ti_env_follow(&vc->filterEnv, &vc->follower, &fenv, heard[input_side(s->b[38] - 1, vc)], n, !v->antiAlias);
            }
            uint32_t     reach   = (n / 2u) + (uint32_t)lround(FILTER_ENV_LEAD * v->rate);   // notes §26

            for (uint32_t k = 0; (k < reach) && !follower_on(s); k++) {
                (void)ti_env_next(&ahead, &fenv);
            }

            double       env     = ahead.level;
            double       keyAmt  = KEY_DIAL_PER_SEMI * ((double)vc->pitch + ((double)s->a[93] - 64.0) - s->b[33]);   // notes §10
            double       sign1   = (s->b[30] == 0) ? -1.0 : 1.0;
            double       sign2   = (s->b[31] == 0) ? -1.0 : 1.0;
            double       vel     = vc->velocity;
            double       amt1    = sign1 * ti_env_amount(s->a[44] + (MOD_DEPTH * mod[kDstEnvAmt1])) * velocity_scale(s->b[54], vel) * env;
            double       amt2    = sign2 * ti_env_amount(s->a[45] + (MOD_DEPTH * mod[kDstEnvAmt2])) * velocity_scale(s->b[55], vel) * env;
            double       key1    = keyAmt * ((double)s->a[46] - 64.0) / 63.0;
            double       key2    = keyAmt * ((double)s->a[47] - 64.0) / 63.0;
            double       base1   = clamp(cutoff + (MOD_DEPTH * mod[kDstCutoff1]), 0.0, CUTOFF_DIAL_TOP);                                // notes §11: the dial and its matrix stop at 0 before the rest
            double       c1      = base1 + (MOD_DEPTH * lfoCut1) + amt1 + key1;
            double       base2   = (s->b[32] != 0) ? (base1 + (128.0 * curve9(kOffsetCurve, cutoff2 + (MOD_DEPTH * mod[kDstCutoff2])))) // notes §6, §11
                                                   : (cutoff2 + (MOD_DEPTH * mod[kDstCutoff2]));
            double       c2      = clamp(base2, (s->b[32] != 0) ? -CUTOFF_DIAL_TOP : 0.0, CUTOFF_DIAL_TOP) + (MOD_DEPTH * lfoCut2) + amt2 + key2;
            double       r1      = res + (MOD_DEPTH * mod[kDstRes1]) + (128.0 * curve9(kOffsetCurve, s->b[56]) * vel);
            double       r2      = res2 + (MOD_DEPTH * mod[kDstRes2]) + (128.0 * curve9(kOffsetCurve, s->b[57]) * vel);
            double       volume  = (double)modded(s->a[36], mod[kDstOscVolume]);
            double       drive   = ((volume >= 64.0) || (s->a[49] == 9) || (s->a[49] == 10)) ? ((volume - 64.0) / 64.0) : 0.0;   // notes §22a: the matrix moves the drive too
            tTiFilterSet set;

            double       floor   = -12.8 * log2(46875.0 / v->rate);  // notes §11: the control stops at 0 after the rate's shift, a little below the dial's 0

            filter_set(v, s, clamp(c1, floor, CUTOFF_TOP), fmax(r1, 0.0), clamp(c2, floor, CUTOFF_TOP), fmax(r2, 0.0), balance + (MOD_DEPTH * mod[kDstFilterBalance]), drive, &set);
#ifdef TI_STATE_DUMP
            state_dump(v, vc, "cut", state_cutoff_index(c1, v->rate), state_cutoff_index(c2, v->rate));
            state_dump(v, vc, "fenv", env, vc->filterEnv.level);
            state_dump(v, vc, "aenv", vc->amp.level, 0.0);
            state_dump(v, vc, "lfo", vc->lfo[0].value, vc->lfo[1].value);
#endif

            tTiEnvShape  amp, e3, e4;

            env_shape_mod(&s->a[59], mod, kDstAAttack, v->rate, v->fixedPoint, true, &amp);
            env_shape_mod(&s->c[80], mod, 0, v->rate, v->fixedPoint, false, &e3);
            env_shape_mod(&s->c[85], mod, 0, v->rate, v->fixedPoint, false, &e4);

            double       ampVel  = bipolar(s->b[60]);
            double       velDial = (ampVel >= 0.0) ? (127.0 - (ampVel * 127.0 * (1.0 - vel))) : (127.0 + (ampVel * 127.0 * vel)); // notes §11
            double       level   = (ampVel == 0.0) ? 1.0 : ti_mix_level(velDial);                                                 // notes §7: Patch Volume and its modulation are the part's, after the distortion
            double       foot    = 1.0 - (0.25 * vc->place);                                                                      // notes §13: 1 at the centre of a stack, 0.75 at its edges
            double       pan     = ((s->a[10] >= 127) ? 1.0 : bipolar(s->a[10])) + (2.0 * mod[kDstPan]) + (bipolar(s->b[61]) * vel);
            double       width   = fmax(2.0 * modded(unison_bytes(s)[2], mod[kDstUnisonSpread]) / 127.0, 0.0);                    // notes §13
            double       gains[4];

            if (vc->steady) {   // notes §44b: full scale and the envelope together, limited - a wide pair hears a little of the envelope
                level = fmin((vc->amp.level * level) + foot, 1.0) / ((set.routing == eTiRoutingSplit) ? SPLIT_FOOT : foot);
            }

            if (set.routing == eTiRoutingSplit) {   // notes §13a: the filters' sides take the stack's places, the voices none
                pan_gains(pan, -fmin(width, 1.0), level, &gains[0]);
                pan_gains(pan, fmin(width, 1.0), level, &gains[2]);
            } else {
                pan_gains(pan, clamp(vc->stack * width, -1.0, 1.0), level * foot, &gains[0]);
                gains[2] = 0.0;
                gains[3] = 0.0;
            }
            render_voice(v, s, vc, &set, &amp, &fenv, &e3, &e4, mod, left + done + late, right + done + late, n, gains, heard);
        }
    }

    if (vocoder_mode(s) != eTiVocoderOff) {
        vocode(v, s, left, right, frames);
        v->vocoder.running = true;
    } else if (v->vocoder.running) {
        ti_vocoder_reset(&v->vocoder);
    }
    // notes §7: the summed voices lose their DC before the effects, each side on its own
    double       pole    = pow(DC_BLOCK_POLE, 44100.0 / v->rate);
    double       gain    = 0.5 * (1.0 + pole);
    float *      side[2] = {left, right};

    for (int c = 0; c < 2; c++) {
        for (uint32_t f = 0; f < frames; f++) {
            double x = side[c][f];

            v->dcOut[c] = (gain * (x - v->dcIn[c])) + (pole * v->dcOut[c]);
            v->dcIn[c]  = x;
            side[c][f]  = (float)v->dcOut[c];
        }
    }

    // notes §45: the Atomizer in the voices' place, past the DC blocker, the filter bank and the distortion
    v->effects.fromVolume    = (s->d[126] > 0);

    if (v->effects.fromVolume) {
        atomize(v, s, left, right, frames);
    }
    // notes §22
    tTiSound     fx      = *s;

    for (size_t k = 0; k < sizeof(kFxDst) / sizeof(kFxDst[0]); k++) {
        uint8_t * page = (kFxDst[k].page == 0) ? fx.a : ((kFxDst[k].page == 1) ? fx.b : fx.c);

        page[kFxDst[k].at] = modded(page[kFxDst[k].at], v->fxMod[kFxDst[k].dst]);
    }

    v->effects.delayColour   = dial_moved(s->a[119], v->fxMod[kDstDelayColor]); // notes §22b
    v->effects.delaySendDial = dial_moved(s->a[113], v->fxMod[kDstDelaySend]);  // tiEffects notes §8
    v->effects.delayTime     = dial_moved(s->a[114], v->fxMod[kDstDelayTime]);  // notes §22c
#ifdef TI_STATE_DUMP
    static float dryL[8192], dryR[8192];
    uint32_t     kept    = (frames < 8192u) ? frames : 8192u;

    memcpy(dryL, left, kept * sizeof(float));
    memcpy(dryR, right, kept * sizeof(float));
#endif
    float        heard   = 0.0f;

    if (v->dryTap != NULL) {   // notes §42
        v->dryTap(v->dryTapUser, left, right, frames);
    }

    for (uint32_t f = 0; f < frames; f++) {
        heard = fmaxf(heard, fmaxf(fabsf(left[f]), fabsf(right[f])));
    }

    if ((heard > FX_QUIET) || (v->fxQuietFrames < FX_SLEEP_FRAMES)) {   // notes §41
        float made = 0.0f;

        v->effects.past  = v->effects.fromVolume && !v->atomizer.running;                                                                     // notes §45: with no slice playing the input goes past the effects
        ti_effects_render(&v->effects, fx.a, fx.b, fx.c, ti_patch_volume(dial_moved(s->a[91], v->fxMod[kDstVolume])), left, right, frames);   // notes §7

        for (uint32_t f = 0; f < frames; f++) {
            made = fmaxf(made, fmaxf(fabsf(left[f]), fabsf(right[f])));
        }

        v->fxQuietFrames = ((heard <= FX_QUIET) && (made <= FX_QUIET)) ? (v->fxQuietFrames + frames) : 0u;
    }
#ifdef TI_STATE_DUMP
    ti_voices_tap_mix(dryL, dryR, left, right, kept);
#endif

    // notes §18: the end of the chain clips hard at full scale, with no limiter before it
    for (uint32_t f = 0; f < frames; f++) {
        v->clipped = v->clipped || (fabsf(left[f]) > 1.0f) || (fabsf(right[f]) > 1.0f);
        left[f]    = fminf(fmaxf(left[f], -1.0f), 1.0f);
        right[f]   = fminf(fmaxf(right[f], -1.0f), 1.0f);
    }
}
