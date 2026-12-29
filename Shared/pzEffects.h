/*
 * ProphAlike and Z1Alike - the effects section.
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
// Notes: Docs/code-notes/pzEffects.md - "// notes §k" refers there.

#ifndef __PZ_EFFECTS_H__
#define __PZ_EFFECTS_H__

#include <stdbool.h>
#include <stdint.h>

#define PZ_ENGINE_HZ       (48000.0) // the rate both instruments' voices run at: PROPH_ENGINE_HZ, Z1_ENGINE_HZ
#define PZ_CHORUS_LINE     (2048u)
#define PZ_REVERB_LINES    (8)
#define PZ_REVERB_LINE     (4096u)
#define PZ_REVERB_INPUT    (16384u)
#define PZ_DELAY_LINE      (33554u)  // the longest time, in samples, and a little

// The panel's units
typedef struct {
    bool   bypass;
    double dry;                                  // 0..127
    double chorusSend, chorusSpeed, chorusDepth; // 0..127
    double chorusFeedback;                       // 0..127, 64 none
    int    chorusType;                           // 0 Quad, 1 Chorus/Flanger, 2 Phaser
    bool   delayOn;                              // notes §4: the Global Delay switch
    double delaySend, delayTime, delayFeedback;  // 0..127
    double delayDamp, delayWidth;                // 0..127
    int    delayRatio, delaySync;                // indices
    double tempo;                                // BPM
    bool   reverbOn;                             // notes §5: the Global Reverb switch
    double reverbSend, reverbDecay, reverbDamp;  // 0..127
    int    reverbType;                           // 0..15
    int    order;                                // notes §6: 0..18
    double distLevel, distComp, distOutput;      // 0..127, notes §7
    double eqBass, eqTreble;                     // 0..127, 64 flat, notes §8
    double pan, panSpeed, panDepth;              // 0..127
    bool   panEffects;                           // the wet signal pans with the dry
} tPzEffectsSound;

typedef struct {
    float    line[PZ_CHORUS_LINE];
    uint32_t write;
    double   phase[4];
    double   feedback;
    float    delayLine[PZ_DELAY_LINE];
    uint32_t delayWrite;
    double   delayLow;
    float    reverbLine[PZ_REVERB_LINES][PZ_REVERB_LINE];
    float    reverbInput[PZ_REVERB_INPUT];
    double   reverbLow[PZ_REVERB_LINES];
    uint32_t reverbWrite, reverbInputWrite;
    double   eqLow[2], eqHigh[2];
    double   panPhase;  // 0..1
    bool     clipped;   // set when the output hits the ceiling; the caller clears it
} tPzEffects;

void pz_effects_reset(tPzEffects * e);
// The voices with every effect out; only the output ceiling is left
void pz_effects_clamp(tPzEffects * e, float * left, float * right, uint32_t frames, double ceiling);
void pz_effects_bypass(tPzEffects * e, const float * in, float * left, float * right, uint32_t frames);
// A block of the voices' mono mix to stereo, all at the engine's rate
void pz_effects_process(tPzEffects * e, const tPzEffectsSound * s, const float * in, float * left, float * right, uint32_t frames);

#endif // __PZ_EFFECTS_H__
