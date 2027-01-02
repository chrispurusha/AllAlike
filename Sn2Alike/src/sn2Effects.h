/*
 * Sn2Alike - the effects section.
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
// Notes: Docs/code-notes/sn2Effects.md - "// notes §k" refers there.

#ifndef __SN2_EFFECTS_H__
#define __SN2_EFFECTS_H__

#include <stdbool.h>
#include <stdint.h>

#define SN2_COMB_LINE      (1024u)   // notes §4, §5: samples, powers of two
#define SN2_CHORUS_LINE    (1024u)
#define SN2_REVERB_RING    (32768u)
#define SN2_DELAY_RING     (32768u)
#define SN2_FX_ROUTES      (9)
#define SN2_FX_FRONT       (6)

typedef enum {
    eSn2ChorusQuad = 0,
    eSn2ChorusFlanger,
    eSn2ChorusPhaser,
    eSn2ChorusEnsemble,
    eSn2ChorusRotary,
} tSn2ChorusType;

// The panel's units: 0..127 unless said, and 64 none where a dial has two sides
typedef struct {
    double wheel;                                                       // 0..1
    double tempo;                                                       // BPM
    double dry;
    double distLevel, distWheel, distComp, distOutput;                  // notes §2
    double eqBass, eqTreble;                                            // notes §3
    double combFrequency, combBoost, combSpread, combSpeed, combDepth;  // notes §4
    double combFrequencyWheel, combBoostWheel;
    double chorusSend, chorusWheel, chorusSpeed, chorusDepth, chorusFeedback;
    double chorusSpeed2, chorusInertia, chorusDelay, chorusWave, chorusWidth;
    int    chorusType;                                                  // tSn2ChorusType
    int    chorusSync;
    bool   chorusWheelSpeed;                                            // notes §5: the wheel picks Speed 2, not more Send
    bool   delayOn;                                                     // the Global Delay switch
    double delaySend, delayWheel, delayTime, delayFeedback, delayDamp, delayWidth;
    int    delayRatio, delaySync;                                       // indices, notes §7
    bool   reverbOn;                                                    // the Global Reverb switch
    double reverbSend, reverbWheel, reverbDecay, reverbDamp;
    int    reverbType, reverbEarly;                                     // 0..15, 0..7
    int    order;                                                       // notes §8: 0..18
    double orderMorph;
    double pan, panSpeed, panDepth;
    int    panType, panSync;                                            // notes §9
    bool   panEffects;                                                  // the wet signal pans with the dry
} tSn2EffectsSound;

// What a sound comes to in the engine's units, worked out when it changes
typedef struct {
    float drive, distGain, eqBass, eqTreble;
    float combBoost[2], combFrequency, combDepth[2], combStep;
    float speed, speedLag[2], rate[4], shape[2], lead[2];
    float rotor, depth[2], centre, feedback, side[4];
    float taps[3][5], tank, absorb, reverbDamp, early;
    int   reverbLength[12];
    float delayTime[3], delayDamp, delayFeedback, delayCross;
    float panStep, panCentre, panMove[3];
    float route[SN2_FX_ROUTES];
    float out[3], dry;
    bool  combOn, wetPans;
} tSn2EffectsWords;

typedef struct {
    tSn2EffectsSound sound;   // the one words[] was worked out from
    tSn2EffectsWords words;
    bool             primed;  // false until the first block after a reset
    uint32_t         tick;
    // notes §1: the control rate's own state, and what glides between two of its steps
    float            speed[2], phase[4], lfo[4];
    float            combPhase, panPhase;
    float            combAt[2], combInc[2], tapAt[4], tapInc[4], tapGain[4], pole[2];
    float            route[SN2_FX_ROUTES], out[3];
    float            panAt[2], panInc[2];
    float            frontAt[SN2_FX_FRONT], frontInc[SN2_FX_FRONT]; // drive, its gain, bass, treble, the combs
    float            delayTime[3];                                  // samples: left, right, the loop
    // the audio's
    float            eqLow, eqHigh;
    bool             combRan;
    float            combLine[2][SN2_COMB_LINE], combBack[2];
    float            chorusLine[2][SN2_CHORUS_LINE], tapLow[4], crossLow, crossBand;
    float            stage[2][4][2], stageIn[2];
    uint32_t         lineWrite;
    float            reverbRing[SN2_REVERB_RING], tankLow[2];
    uint32_t         reverbWrite;
    float            delayRing[SN2_DELAY_RING], delayLow;
    uint32_t         delayWrite;
    float            send[4];              // chorus left and right, reverb, delay: what the last sample sent
    uint32_t         quiet[3];             // samples each of chorus, reverb and delay has had nothing to do
    bool             clipped;              // set when the output hits the ceiling; the caller clears it
} tSn2Effects;

// What the dials come to, unsynced: for the panel
double sn2_effects_delay_ms(double time);
double sn2_effects_chorus_hz(int type, double speed);
double sn2_effects_chorus_ms(double delay);
double sn2_effects_comb_hz(double frequency);        // the comb's lowest peak, boosted
double sn2_effects_comb_sweep_hz(double speed);
double sn2_effects_pan_hz(double speed);
double sn2_effects_eq_db(double dial, bool treble);  // at the shelf's far end, against the dial's middle
void sn2_effects_reset(tSn2Effects * e);
// The voices with every effect out; only the output ceiling is left
void sn2_effects_bypass(tSn2Effects * e, const float * in, float * left, float * right, uint32_t frames);
// A block of the voices' mono mix to stereo, all at the engine's rate
void sn2_effects_process(tSn2Effects * e, const tSn2EffectsSound * s, const float * in, float * left, float * right, uint32_t frames);

#endif // __SN2_EFFECTS_H__
