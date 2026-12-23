/*
 * PpgAlike - the control program: envelopes, LFO, modulation and pitch, in its own integers.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/wvControl.md - "// notes §k" refers there.

#ifndef WV_CONTROL_H
#define WV_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "wvRom.h"

#define WV_VOICES     (8)
#define WV_TICK_HZ    (1.5e6 / 7751.0) // the interrupt, measured with its own latency

#define WV_PASS       (0.0366)         // between a voice's turns with every voice used, seconds. notes §1

typedef enum {                         // the panel's knobs, 0-127, then the digital display's codes
    eWvLfoDelay,
    eWvLfoShape,
    eWvLfoRate,
    eWvEnv3Attack,
    eWvEnv3Decay,
    eWvEnv3Amount,
    eWvModWheel,
    eWvAttack1,
    eWvDecay1,
    eWvSustain1,
    eWvRelease1,
    eWvAttack2,
    eWvDecay2,
    eWvSustain2,
    eWvRelease2,
    eWvCutoff,
    eWvEmphasis,
    eWvEnv1Vcf,
    eWvEnv2Loud,
    eWvEnv1Waves,
    eWvWavesOsc,
    eWvWavesSub,
    eWvKnobs,
    eWvUw = eWvKnobs,
    eWvSw,
    eWvKw,
    eWvKf,
    eWvKl,
    eWvMw,
    eWvMf,
    eWvMl,
    eWvTw,
    eWvTf,
    eWvTl,
    eWvTm,
    eWvVf,
    eWvVl,
    eWvBd,
    eWvBi,
    eWvDetune,
    eWvMo,
    eWvMs,
    eWvEo,
    eWvEs,
    eWvSettings
} eWvSetting;

typedef struct {                                     // notes §2
    uint8_t level, was, state, count, slope, before; // before: the slope until the last step
} tWvEnv;

typedef struct {
    tWvEnv   env[2];                       // 1 the filter's, 2 the loudness
    uint8_t  waveEnv, env3;                // envelope 1's copy for the waves, notes §2; envelope 3
    bool     env3Decay, held, fresh, used; // fresh: the LFO's fade restarts at this voice's pass
    uint8_t  note, touch, captured, age, accent, midi;
    int      semitones;
    uint8_t  loudness, cutoff, emphasis, wave, subWave, smoothing, taking;   // taking: the smoothing while the new values are taken. wvEngine notes §8   // what the hardware is given. notes §3
    uint16_t inc, subInc;
} tWvVoiceCtl;

typedef struct {
    const tWvRom * rom;
    uint8_t        set[eWvSettings];
    tWvVoiceCtl    v[WV_VOICES];
    uint16_t       lfoPhase;
    uint8_t        lfoFade, lfoRaw, lfo; // raw 96 to 223, the depth-scaled one about 128
    uint8_t        ticks, pressure;
    uint16_t       bend;                 // 0-16383
    int            tune;                 // 0-127, 40 concert
    bool           pedal;
} tWvControl;

void wv_control_init(tWvControl * c, const tWvRom * rom);
void wv_control_rest(tWvControl * c);                        // every voice unplayed; the settings and the LFO stay
void wv_control_tick(tWvControl * c);                        // WV_TICK_HZ times a second
void wv_control_pass(tWvControl * c, int v);                 // one voice's turn, notes §1
int wv_control_pick(const tWvControl * c, uint32_t allowed); // the voice for a new note, notes §5
void wv_control_note_on(tWvControl * c, int v, int midi, int velocity, int semitones);
void wv_control_note_off(tWvControl * c, int v);

double wv_control_turn(const tWvControl * c, int v);   // seconds this voice's turn takes the program, notes §1
// Notes §7: how long a stage takes over its whole range, seconds; 0 attack, 1 decay or release, 2 either of envelope 3
double wv_control_seconds(const tWvRom * rom, int stage, int value);

#endif // WV_CONTROL_H
