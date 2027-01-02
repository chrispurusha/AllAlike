/*
 * Z1Alike - the Z1's effects: Effect 1, Effect 2, the Master Effect and the 2-band EQ.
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
// Notes: Docs/code-notes/z1Effect.md - "// notes §k" refers there.

#ifndef __Z1_EFFECT_H__
#define __Z1_EFFECT_H__

#include <stdbool.h>
#include <stdint.h>
#include "z1Fx.h"

#define Z1_EFFECT_SETTINGS    (28)     // notes §2: a block's settings by their place, the MIDI Sync fields at 25-27
#define Z1_EFFECT_SLOTS       (3)      // Effect 1, Effect 2, the Master Effect
#define Z1_EFFECT_LINE        (65536u) // notes §8: 680 ms at 48 kHz, and a little
#define Z1_EFFECT_MOD_LINE    (16384u) // notes §5: 50 ms and the depth; §9: 200 ms of Pre Delay

enum {                                 // notes §1: the insert types, as the program numbers them
    kZ1FxOverDrive,
    kZ1FxCompressor,
    kZ1FxPeq,
    kZ1FxWah,
    kZ1FxExciter,
    kZ1FxDecimator,
    kZ1FxChorus,
    kZ1FxFlanger,
    kZ1FxPhaser,
    kZ1FxSmallRotary,
    kZ1FxDelay,
    kZ1FxTalking,
    kZ1FxMultitap,
    kZ1FxEnsemble,
    kZ1FxRotary,
    kZ1FxTypes
};
enum {
    kZ1MfxStereoDelay,
    kZ1MfxHall,
    kZ1MfxRoom,
    kZ1MfxTypes
};

// A program's effects: each slot's type and its settings as the panel shows them (notes §2)
typedef struct {
    int    type[Z1_EFFECT_SLOTS];
    double setting[Z1_EFFECT_SLOTS][Z1_EFFECT_SETTINGS];
    double source[Z1_EFFECT_SLOTS][Z1_EFFECT_SETTINGS];   // notes §3: where a setting is a Mod Source, that source now
    int    route[Z1_EFFECT_SLOTS][Z1_EFFECT_SETTINGS];    // and which of the engine's sources it is, 0 none
    int    sendRoute, panRoute;                           // the send's and the pan's sources
    double sendSetting, sendIntensity, panIntensity;      // what they move
    bool   on[Z1_EFFECT_SLOTS];                           // the SW functions' Effect Off/On
    double send;                                          // 0..100, moved by its source
    double eqLowFreq, eqHighFreq;                         // 0..49 (fx notes §6)
    double eqLowGain, eqHighGain;                         // dB
    double pan, panMod;                                   // fx notes §7
    double tempo;                                         // BPM, for MIDI Sync
} tZ1EffectSound;

typedef struct {
    float    line[2][Z1_EFFECT_LINE];   // notes §8: a delay's memory, one a side
    uint32_t write;
    double   low[2], high[2];           // the loop's damping
    double   mod[2][4];                 // notes §5: the modulated line's filters and taps' memories
    float    modLine[2][Z1_EFFECT_MOD_LINE];
    uint32_t modWrite;
    double   phase, phase2;             // an LFO's, 0..1
    double   smooth[4];                 // smoothed settings
    double   eq[2][4][4];               // notes §6: up to four bands, each side, x1 x2 y1 y2
    double   env[2];                    // a follower's
    double   hold[2];                   // the decimator's held sample, and its clock
    int      type;                      // what this state was last used for; a change clears it
} tZ1EffectState;

typedef struct {   // notes §9: the Room's own network, eight lines mixed each pass
    float    line[8][1024];
    uint32_t write;
    double   damp[8], in;
} tZ1Room;

typedef struct {
    tZ1EffectState slot[2];
    tZ1EffectState master;
    tZ1FxHall      hall;                       // notes §9: the Hall's reverb and its lines
    double         hallTop[2];                 // its output's roll-off, each side
    tZ1Room        room;
    double         panAngle;
    double         eqX[2][2][2], eqY[2][2][2]; // the 2-band EQ, each side
    double         dcIn[2], dcOut[2];          // notes §22: the DC blocker after the effects
    double         onGain[3];                  // notes §18: each slot's switch, faded; below 0 until the first block
} tZ1Effect;

void z1_effect_reset(tZ1Effect * e);
// in: the voices, mono at 48 kHz; out: left and right
void z1_effect_process(tZ1Effect * e, const tZ1EffectSound * s, const float * in, float * outL, float * outR, uint32_t frames);
// notes §1: whether the engine plays a slot's type yet (slot 3, 4: the inserts; 5: the Master Effect)
bool z1_effect_played(int slot, int type);

#endif
