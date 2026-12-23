/*
 * OneShot - a one-sample player, as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/osDrum.md - "// notes §k" refers there.

#ifndef __OS_DRUM_H__
#define __OS_DRUM_H__

#include <stdint.h>

// notes §1: an analogue drum voice, simulated part by part and rendered once into a sample
typedef enum {
    eOsDrum808Kick = 0,
    eOsDrum909Kick,
    eOsDrumModels
} tOsDrumModel;

typedef enum {   // notes §8: the 808's bridged T, in the circuit's order
    eOsKickC41 = 0,
    eOsKickC42,
    eOsKickR167,
    eOsKickR166,
    eOsKickParts,
    eOsKickC14 = 0,   // notes §9: the 909's oscillator and envelopes
    eOsKickR59,
    eOsKickC9,
    eOsKickC8
} tOsKickPart;

typedef struct {
    tOsDrumModel model;
    double       tuneHz;             // notes §4: the pitch it settles at; 0 for the circuit's own
    double       sweep;              // notes §6: how much of the drum's own drop in pitch, 1 as it is
    double       sweepTime;          // and how long it takes, 1 as it is
    double       tune;               // 0..1, the 909's Tune pot, notes §9
    double       attack;             // 0..1, its Attack pot
    double       tone;               // 0..1, the 808's Tone pot
    double       decay;              // 0..1, the Decay pot
    double       accent;             // 0..1, how hard the trigger strikes
    double       velocity;           // 1..127, notes §10: a note's, 127 the whole strike
    int          variation;          // notes §11: another strike of the same settings, 0 the first
    int          gain;               // 0..255, notes §8: the drive, 128 as it is
    double       part[eOsKickParts]; // notes §8: each a multiple of the board's value
} tOsDrum;

uint32_t os_drum_frames(const tOsDrum * drum, double rate);                               // the most a render can need
uint32_t os_drum_render(const tOsDrum * drum, double rate, float * out, uint32_t frames); // frames used; 0 if there was no memory
double os_drum_force(tOsDrumModel model, double accent, double velocity);                 // notes §10: a strike over the whole one, 0..1

#endif // __OS_DRUM_H__
