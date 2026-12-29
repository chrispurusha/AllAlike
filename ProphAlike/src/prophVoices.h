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

#ifndef __TI_VOICES_H__
#define __TI_VOICES_H__

#include <stdbool.h>
#include <stdint.h>

#include "../../Shared/pzEnvelope.h"
#include "prophFilter.h"
#include "../../Shared/edgeCurve.h"
#include "../../Shared/pzOsc.h"
#include "prophStdOsc.h"
#include "prophCombOsc.h"
#include "prophReedOsc.h"
#include "prophBrassOsc.h"
#include "prophPluckOsc.h"
#include "prophVpmOsc.h"
#include "prophModOsc.h"
#include "../../Shared/pzSubOsc.h"
#include "prophModulators.h"
#include "synthlibDeclick.h"
#include "synthlibSynthParts.h"

#define PROPH_OSCS            (3)
#define PROPH_CLEAN_TAPS      (48)   // notes §17: the low-pass back from four times the rate
#define PROPH_MOD_ENVS        (2)    // Env 2 and 3
#define PROPH_LEVEL_SLOTS     (6)    // Osc 1-3, ring 1x3 and 2x3, noise
#define PROPH_LEVEL_ROUTES    (5)
#define PROPH_LFOS            (2)
#define PROPH_MAX_VOICES      (32)
#define PROPH_VOLUME_UNITY    (76.14) // voices notes §14: the Volume that plays at unity

// notes §6: how the two filters are put together
#define PROPH_SOURCE_CCS      (96) // notes §28: CC#0-95, as the program names them

typedef enum {
    eProphMixOsc1,
    eProphMixOsc2,
    eProphMixSub,
    eProphMixNoise,
    eProphMixFeedback,
    kProphMixInputs
} tProphMixInput;

typedef struct {
    bool                active;

    double              cleanHist[PROPH_OSCS][PROPH_CLEAN_TAPS]; // notes §17: each oscillator at four times the rate
    uint32_t            cleanAt;
    bool                gate;
    uint8_t             note;
    uint8_t             struckNote;   // pluckOsc notes §10: the key that last started the envelopes; a slurred one does not
    float               velocity;
    double              phase[PROPH_OSCS];
    tProphStdOsc        std;          // OSC 1
    tProphStdOsc        std2;         // OSC 2 when the OSC Set makes it Standard (notes §33)
    tProphCombOsc       comb[2];      // OSC 1 and OSC 2 when the OSC Set makes them Combs
    tProphReedOsc       reed;         // OSC 1 when the OSC Set makes it a Reed (reedOsc notes)
    tProphReedOscWords  reedWords;    // reedOsc notes §9: held from one control tick to the next
    double              reedTicks;    // samples to the next
    tProphPluckOscWords pluckWords;   // pluckOsc notes §11: the same for the Pluck
    double              pluckTicks;
    tProphBrassOsc      brass;        // OSC 1 when the OSC Set makes it a Brass (brassOsc notes)
    tProphPluckOsc      pluck;        // OSC 1 when the OSC Set makes it a Pluck (pluckOsc notes)
    tProphVpmOsc        vpm[2];       // OSC 1 and OSC 2 when the OSC Set makes them VPM
    tProphModOsc        mod;          // OSC 2 when the OSC Set makes it MOD
    tPzSubOsc           sub;          // subOsc notes
    double              lastFiltered; // modOsc notes §4: the voice's last filtered sample, MOD's F.B.
    double              vpmOther;     // vpmOsc notes §6: OSC 2's last sample, for OSC 1
    double              shaped[2];    // notes §29: each wave shaper's last output
    double              lastOut;      // notes §30: the voice's last output, the mixer's Feedback
    double              increment[PROPH_OSCS];
    tPzEg               amp;          // envelope notes §10: the amp EG
    double              glide;        // notes §12: semitones from the note
    double              glideRate;    // semitones a second, for a straight glide
    double              glideSpan;    // notes §40a: the whole glide, from where it began; 0 when none
    uint32_t            noiseSeed;
    double              noiseLow, noiseLast;
    uint32_t            lcg;                                  // notes §11: the noise generator
    tPzEnv              env[PROPH_MOD_ENVS];
    tProphModEg         eg[PROPH_MOD_EGS];                    // modulators notes: EG 1-4
    tProphModLfo        modLfo[PROPH_MOD_LFOS];               // LFO 1-4
    double              pitchSemis[2];                        // notes §22: OSC 1 and OSC 2 pitch modulation
    double              randomSemis;                          // notes §41: this note's Random Pitch
    double              formShift;                            // notes §25: OSC 1 Wave Form's modulation, in 99ths
    double              formShift2;                           // notes §33: OSC 2's
    double              filterTicks;                          // notes §23: samples to the next cutoff update
    tProphFilter        filter, filter2;
    tProphFilterSet     filter2Set;                           // notes §24
    tProphModEg         ampEg;                                // notes §24: the A.EG
    tProphModEg         pitchEg;                              // notes §34: the Pitch EG, mod source 5
    double              ampGain[2], ampTarget[2], ampStep[2]; // notes §24: Amp 1, Amp 2 and their glide
    tProphFilterSet     filterSet;                            // filter notes §2: what the panel asks of it
    double              lfoPhase[PROPH_LFOS];                 // 0..1
    double              lfoHeld[PROPH_LFOS];                  // sample and hold
    double              lfoValue[PROPH_LFOS];                 // this sub-block's, for the level routes
    double              lfoAge;                               // seconds since the note began
    double              lfoSemis[PROPH_OSCS];
    uint64_t            started;                              // for stealing the oldest
    tSynthLibDeclick    declick[PROPH_OSCS];                  // notes §49: Osc Reset's jump, each oscillator at the engine's rate
    tSynthLibDeclick    declickFast[PROPH_OSCS];              // and at four times it, before the low-pass
    tSynthLibDeclick    subDeclick;
    bool                oscRestart;                           // notes §49: the next sample marks the declicks
    uint8_t             modelsRan;                            // notes §52: eProphModel bits, the models to clear at the next start from silence
    double              mixLevel[2][kProphMixInputs];         // notes §53: the mixer's levels as heard, gliding to their settings
    bool                mixReached;                           // false from silence: the first block takes its levels at once
} tProphVoice;

// notes §24: Amp 1 or Amp 2
typedef struct {
    double   amplitude;                         // 0..99
    uint32_t lowKey, highKey;
    double   lowerIntensity, higherIntensity;   // -99..99
    uint32_t eg, source;                        // 0..5: EG1-4, P.EG, A.EG; a mod source number
    double   egIntensity, intensity;            // -99..99
} tProphAmp;

// notes §23: Filter 1's cutoff modulation
typedef struct {
    uint32_t eg, lfo, source;                       // 0..5: EG1-4, P.EG, A.EG; 0..3: LFO 1-4; a mod source number
    double   egIntensity, lfoIntensity, intensity;  // -99..99
    uint32_t lowKey, highKey;
    double   lowerIntensity, higherIntensity;       // -99..99
    uint32_t resSource;                             // notes §35: Resonance Mod.Source and Intensity
    double   resIntensity;
} tProphFilterMod;

// notes §22: an oscillator's pitch modulation
typedef struct {
    uint32_t lfo;                         // 0..3: LFO 1-4
    double   lfoIntensity, lfoCc1, lfoAt; // -99..99
    uint32_t source;                      // a mod source number
    double   intensity;                   // -99..99
} tProphPitchMod;

#define PROPH_LFOS    (2)

// voices notes §15: one LFO, as per-sound values
typedef struct {
    int    shape;       // 0 square, 1 saw, 2 triangle, 3 sample and hold
    double hz;
    double delay;       // seconds of fade in
    bool   fadeOut;     // voices notes §15: from full, dying away, in place of a fade in
    double offset;      // added to the wave
    bool   keyed;       // restarts with each note
} tProphLfoSound;

// One oscillator, in the panel's units
typedef struct {
    tPzOscShape shape;
    double      octaves, semitones, cents;
    double      width;                   // 0..2, 1 square
    double      soften;                  // 0..127
    double      level;                   // 0..1
    double      bendRange;               // semitones at full bend, negative inverts the wheel
    double      wheelPitch;              // semitones at full wheel
    double      lfoPitch[PROPH_LFOS];    // semitones at full swing
    double      lfoWidth[PROPH_LFOS];    // in width units
} tProphOscSound;

// Env 2 or 3, in the panel's units
typedef struct {
    double attack, decay, sustain, release, velocity, amount;
    double sustainTime, sustainRate;   // 0..127 (envelope notes §8)
} tProphModEnv;

// notes §29: one oscillator's wave shaper, in the panel's units
typedef struct {
    double inputGain, offset, feedback, crossLoop, shape, outputGain, thruGain; // 0..99; offset -99..99
    double gainIntensity, shapeIntensity;                                       // -99..99
    int    gainSource, shapeSource;                                             // mod source numbers
    int    table;                                                               // 0 CLIP, 1 RESO
} tProphShaperSound;

// notes §31: one mixer level and its modulation
typedef struct {
    double level, intensity;   // 0..99, -99..99
    int    source;             // mod source number
} tProphMixLevel;

// The sound as the voices play it, in the panel's units (notes §3)
typedef struct {
    tProphOscSound      osc[PROPH_OSCS];
    tProphStdOscSound   std;                                               // OSC 1, the Standard oscillator (stdOsc notes)
    tProphStdOscSound   std2;                                              // OSC 2, notes §33
    bool                std2On;
    tProphCombOscSound  comb[2];                                           // OSC 1 and OSC 2, the Comb Filter oscillator (combOsc notes)
    bool                combOn[2];                                         // the OSC Set puts a Comb in slot 1, slot 2
    tProphVpmOscSound   vpm[2];                                            // OSC 1 and OSC 2, the VPM oscillator (vpmOsc notes)
    bool                vpmOn[2];
    tProphReedOscSound  reed;                                              // OSC 1, the Reed oscillator (reedOsc notes)
    bool                reedOn;
    tProphPluckOscSound pluck;                                             // OSC 1, the Pluck oscillator (pluckOsc notes)
    bool                pluckOn;
    tProphBrassOscSound brass;                                             // OSC 1, the Brass oscillator (brassOsc notes)
    bool                brassOn;
    tProphModOscSound   mod;                                               // OSC 2, the MOD oscillator (modOsc notes)
    bool                modOn;
    tPzSubOscSound      sub;                                               // the sub oscillator (subOsc notes)
    double              osc2Out1, subOut1;                                 // mixer Output1 levels, 0..99 (voices notes §21)
    double              osc1Mix;                                           // 0..99, its mixer level into the filter
    double              filterTrim;                                        // 0..99, Filter 1 Input Trim
    double              cutoff;                                            // 0..127
    double              resonance;                                         // 0..127
    double              overdrive;                                         // 0..127
    double              normalise;                                         // 0..127, Q Normalise
    bool                oscsFree;                                          // Ensemble: phases run on between notes
    double              glideTime;                                         // 0..127
    int                 glideStyle;                                        // 0 Portamento, 1 Glissando
    int                 glideCurve;                                        // 0 Linear, 1 Exponential
    int                 glideType;                                         // 0 Normal, 1 Auto, then the fixed intervals
    bool                portaOn, portaFingered;                            // notes §40: the program's portamento, over the glide above
    double              portaTime, portaVelocity;                          // 0..99, -99..99
    double              ampVelocity;                                       // 0..127, 64 none
    uint32_t            filterType, filterSlope;
    double              ampAttack, ampDecay, ampSustain, ampRelease;       // 0..127 (envelope notes)
    double              ampSustainTime, ampSustainRate;                    // 0..127 (envelope notes §8)
    double              ampStart, ampAttackLevel, ampBreak, ampSlope;      // 0..99, envelope notes §10 (with ampAttack, ampDecay, ampSustain, ampRelease)
    tProphModEnv        env[PROPH_MOD_ENVS];
    double              noiseLevel, noiseSoften;                           // 0..1, 0..127
    double              ring13, ring23;                                    // 0..1
    bool                fm13, fm23, fmNoise;                               // notes §18: each turns its level into FM depth on Osc 3
    double              bend;                                              // -1..1
    double              wheel;                                             // 0..1
    double              aftertouch;                                        // 0..1, notes §28
    double              cc[PROPH_SOURCE_CCS];                              // 0..1 by controller number, notes §28
    double              wheelCutoff, wheelResonance;                       // -64..63
    bool                mono;                                              // one voice, last note priority
    bool                pedal;                                             // the sustain pedal is down
    double              levelRoute[PROPH_LEVEL_SLOTS][PROPH_LEVEL_ROUTES]; // notes §19: full level per unit of Wheel, Env 2, Env 3, LFO 1, LFO 2
    bool                oscsAround;                                        // voices notes §20: the oscillators skip the filter
    bool                oneShot;                                           // envelope notes §9: the key's release is ignored
    tProphLfoSound      lfo[PROPH_LFOS];
    double              lfoCutoff[PROPH_LFOS];                             // semitones at full swing
    bool                legato;                                            // mono: a change of note does not restart the envelopes
    uint32_t            keyPriority;                                       // notes §42: 0 Last, 1 High, 2 Low (mono)
    uint32_t            triggerMode;                                       // notes §42: 0 Multi, 1 Single, 2 Velocity (mono)
    uint32_t            thresholdVelocity;                                 // 1..127, notes §42
    bool                thresholdBelow;                                    // Velocity retriggers at or below the threshold
    bool                hold;                                              // notes §42: mono, the last note sounds on after its key
    double              randomPitch;                                       // 0..99, notes §41
    uint32_t            smoothSource;                                      // notes §43: Brass/Reed Smooth Bending, a mod source
    double              smoothIntensity;                                   // 0..12 semitones
    uint32_t            smoothDirection;                                   // 0 Up, 1 Down, 2 Both
    bool                piano;                                             // notes §21: Same Note Piano
    bool                ampFromCurrent;                                    // notes §47: a retriggered amp EG starts where it is
    bool                oscReset;                                          // notes §49: a retriggered voice's oscillators restart, sounding or not
    double              masterTune;                                        // notes §51: semitones from A4 = 440 Hz
    tProphModEgSound    eg[PROPH_MOD_EGS];                                 // modulators notes
    tProphModLfoSound   modLfo[PROPH_MOD_LFOS];
    tProphPitchMod      pitchMod[2];                                       // notes §22: OSC 1, OSC 2
    tProphPitchMod      formMod;                                           // notes §25: OSC 1 Wave Form's LFO and source
    tProphPitchMod      formMod2;                                          // notes §33: OSC 2's
    tProphModEgSound    pitchEg;                                           // notes §34
    double              pitchEgKeyLevel;                                   // notes §34: KBD TRK Level, -99..99
    double              bendUp, bendDown;                                  // notes §36: semitones at full bend up (+X) and down (-X)
    uint32_t            bendStepUp, bendStepDown;                          // notes §36: Step codes, 0..15
    double              atBend;                                            // notes §36: semitones at full After Touch
    double              freqOffset[2];                                     // notes §37: OSC 1, OSC 2 Frequency Offset, Hz
    uint32_t            slopeLowKey[2], slopeHighKey[2];                   // notes §38: Pitch Slope
    double              slopeLower[2], slopeHigher[2];                     // -99..99, 50 a semitone a key
    uint32_t            scaleType, scaleKey;                               // notes §39
    float               userScale[12];                                     // notes §39: semitones from equal temperament
    tProphFilterMod     filter1Mod;                                        // notes §23
    tProphFilterMod     filter2Mod;                                        // notes §24
    uint32_t            routing;                                           // notes §24: 0 SERI1, 1 SERI2, 2 PARA
    uint32_t            filter2Type;                                       // 0..4: THRU, LPF, HPF, BPF, BRF
    double              filter2Trim, filter2Cutoff, filter2Resonance;      // 0..99
    double              osc1Out2, osc2Out2, subOut2;                       // mixer Output2 levels, 0..99
    tProphAmp           amp[2];                                            // notes §24
    tProphModEgSound    ampEg;                                             // notes §24
    tProphShaperSound   shaper[2];                                         // notes §29: OSC 1's and OSC 2's wave shapers
    double              feedbackOut1, feedbackOut2;                        // notes §30: the mixer's Feedback levels, 0..99
    tProphMixLevel      mix[kProphMixInputs][2];                           // notes §31: every input into Output1 and Output2
    double              noiseLpf, noiseLpfTrack;                           // notes §32: 0..99, -99..99
} tProphSound;

// One oscillator's sound from normalised parameters
#define OSC_SOUND(values, shape_, width_, soften_, level_, octave_, semitone_, fine_)                   { \
       .shape     = (tPzOscShape)lround((values)[shape_] * 2.0),                                          \
       .octaves   = ((values)[octave_] * 4.0) - 2.0,                                                      \
       .semitones = ((values)[semitone_] * 24.0) - 12.0,                                                  \
       .cents     = ((values)[fine_] * 127.0) - 64.0,                                                     \
       .width     = (values)[width_] * 127.0 / 64.0,                                                      \
       .soften    = (values)[soften_] * 127.0,                                                            \
       .level     = (values)[level_] * 127.0 / 128.0,                                                     \
}

// A modulation envelope from normalised parameters
#define MOD_ENV_SOUND(values, attack_, decay_, sustain_, release_, velocity_, amount_, time_, rate_)    { \
       .attack      = (values)[attack_] * 127.0,                                                          \
       .decay       = (values)[decay_] * 127.0,                                                           \
       .sustain     = (values)[sustain_] * 127.0,                                                         \
       .release     = (values)[release_] * 127.0,                                                         \
       .velocity    = (values)[velocity_] * 127.0,                                                        \
       .amount      = ((values)[amount_] * 127.0) - 64.0,                                                 \
       .sustainTime = (values)[time_] * 127.0,                                                            \
       .sustainRate = (values)[rate_] * 127.0,                                                            \
}

typedef struct {
    tProphVoice     voice[PROPH_MAX_VOICES];
    tProphBrassRest brassRest; // brassOsc notes §6: before the fields a set carries to another
    tProphReedRest  reedRest;  // reedOsc notes §11: the same
    uint32_t        primeLeft; // combOsc notes §7: frames of priming still to spend
    tSynthLibSmooth cutoff, resonance;
    uint32_t        limit;     // 1..PROPH_MAX_VOICES (design §1: the instance's voice limit)
    double          rate;
    uint64_t        clock;
    int             lastNote;            // notes §12: -1 before the first
    uint8_t         heldNote[128];       // mono: the keys down, oldest first
    float           monoVelocity;        // notes §42: the last note's, which a return to a held key takes
    uint16_t        pitchRandom;         // notes §41: stepped at every note change
    uint32_t        heldCount;
    bool            pedal;               // as the last block saw it
    double          lfoFree[PROPH_LFOS]; // the phase of a free running LFO
    uint32_t        noiseRun;            // notes §11: samples since the start, where the noise has got to
    bool            freshProgram;        // notes §50: no note has played since a program arrived
    bool            pedalled[128];       // keys up while the pedal held them
    double          edge[EDGE_CURVE_POINTS];
    bool            clean;               // notes §17: Anti-alias - the oscillators at four times the rate, filtered back
    bool            fixedPoint;          // filter notes §8: fixed or floating point
    tPzEgShape      ampShape;            // envelope notes §10: this block's, for the keys
    double          dcIn, dcOut;         // notes §27: the DC-blocking highpass after the voices
} tProphVoices;

// voices notes §14: from the normalised Volume
static inline double proph_volume_gain(double normalized) {
    return (normalized * 127.0) / PROPH_VOLUME_UNITY;   // voices notes §14
}

// fx notes §3: LFO l (0..3) of the latest voice, -1..1 - what the instrument streams to its effects
double proph_voices_mod_lfo(const tProphVoices * v, uint32_t l);
// fx notes §5: mod source number `source` of the latest voice, -1..1
double proph_voices_mod_source(const tProphVoices * v, const tProphSound * sound, int source);
void proph_voices_init(tProphVoices * v);
void proph_voices_set_limit(tProphVoices * v, uint32_t limit);
void proph_voices_set_clean(tProphVoices * v, bool clean);   // notes §17: Anti-alias
void proph_voices_set_fixed(tProphVoices * v, bool fixedPoint);
void proph_voices_note_on(tProphVoices * v, const tProphSound * sound, uint8_t note, float velocity);
void proph_voices_note_off(tProphVoices * v, const tProphSound * sound, uint8_t note);
void proph_voices_all_off(tProphVoices * v);
void proph_voices_program_arrived(tProphVoices * v);                            // notes §50: a program arriving
void proph_voices_idle(tProphVoices * v, const tProphSound * sound, double ms); // notes §50: LFOs run while the engine sleeps
void proph_voices_carry(tProphVoices * to, const tProphVoices * from);          // notes §46
void proph_voices_release_all(tProphVoices * v, const tProphSound * sound);     // notes §22: Tails - every note let go, pedal or not
// Adds frames of every voice into out (mono); gain applied
void proph_voices_render(tProphVoices * v, const tProphSound * sound, float * out, uint32_t frames, double gain);

#endif // __TI_VOICES_H__

