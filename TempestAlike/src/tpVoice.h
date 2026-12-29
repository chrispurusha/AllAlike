/*
 * TempestAlike - one voice: the oscillators, both filters and the amplifier the control engine drives.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpVoice.md - "// notes §k" refers there.

#ifndef TP_VOICE_H
#define TP_VOICE_H

#include "tpControl.h"
#include "tpSamples.h"

typedef struct {                 // notes §1
    double at;                   // the ramp, 0..1
    bool   high;                 // the pulse
    int    shape;
    double waiting[4];           // corrections for the last two samples and the next two
    double out[2];               // the last two, not yet handed on
} tTpOsc;

typedef struct {
    double now, step;
} tTpRamp;

#define TP_CHIP_RATE    (44100.0)               // the sound chip's
#define TP_TAPS         (40)
#define TP_WAVE         (1024)                  // a loop no longer than this is a wave

typedef struct {                                // notes §2
    const tTpSample * sample;
    double            at, step;                 // step: a sample's own rate over ours
    bool              reverse, on, reading;     // reading: not yet at its end, though its last points may still sound
    double            chipStep, clock, toClock; // the sound chip's own rate: notes §4
    double            past[2 * TP_TAPS];        // its last output samples, twice over
    int               newest, left;
} tTpPlayer;

enum {
    eTpRampCutoff,
    eTpRampHighpass,
    eTpRampVca,
    eTpRampMix,
    eTpRampMix2,
    eTpRampSub,
    eTpRampFeedback,
    eTpRampAudioMod,
    eTpRampResonance,
    eTpRampLeft,
    eTpRampRight,
    eTpRampPost,
    eTpRampLevel3,
    eTpRampLevel4,
    eTpRampWidth1,
    eTpRampWidth2,
    eTpRamps
};

typedef struct {
    tTpControl control;
    double     rate;             // what it runs at, over the host's
    double     toStep;           // samples
    tTpOsc     osc[2];
    double     subSign, subWaiting[4], subOut[2];
    tTpPlayer  player[2];
    int        sample[2];        // the sound's, 0 off
    bool       clean;            // samples without the sound chip's faults - notes §4
    double     tune;             // the whole voice, as a ratio
    tTpRamp    ramp[eTpRamps];
    double     stage[4], bend[4], high[2], bass, left, held, round;
    double     cutoff, vca, highpass;        // where those three controls have got to
    double     gain[2];                      // the samples' levels, on their way
    int        late;                         // steps until the samples start
    double     away;                         // what the way out does not pass
    uint32_t   noise;
    double     fade, fadeStep;               // notes §6: a drone let go
    bool       awake;
    bool       waking;                       // until its first step
    double     asleep;                       // samples
    int        nextNote, nextVelocity, wait; // a stolen voice's new note, in steps
    tTpTouch   nextTouch;
} tTpVoice;

void tpv_init(tTpVoice * v, double rate, uint32_t seed);
void tpv_set_rate(tTpVoice * v, double rate);
void tpv_on(tTpVoice * v, int note, int velocity, bool legato, const tTpTouch * touch);   // NULL: as it was
void tpv_steal(tTpVoice * v, int note, int velocity, const tTpTouch * touch);
void tpv_off(tTpVoice * v);
void tpv_render(tTpVoice * v, double * left, double * right, int count);   // adds

#endif // TP_VOICE_H
