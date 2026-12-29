/*
 * TempestAlike - the main output's distortion and compressor.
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
// Notes: Docs/code-notes/tpBus.md - "// notes §k" refers there.

#ifndef TP_BUS_H
#define TP_BUS_H

#include <stdbool.h>

typedef struct {
    double g, k, s[2][2];
} tTpBusCut;                            // two poles, both sides

typedef struct {
    double    rate;
    double    drive;                       // notes §1: 0 out of the way
    double    from, makeUp;                // notes §2: the compressor's threshold and lift, dB
    double    fromTo, makeUpTo;            // where they are going
    int       attack, hold, decay, amount; // notes §3: 0..127 each, the amount -127..127
    int       stage;
    bool      again;                       // struck while it ran
    double    envelope, left;              // 0..1; seconds at the top
    double    pull, pullBy;                // what the envelope does to the gain, dB
    bool      set;
    double    blend, blendTo;              // the distortion fading in or out
    double    low[2], lift[2], top[2];     // its bass cut, the coupling after it, its treble cut
    tTpBusCut tame;                        // the treble cut before it
    tTpBusCut ear;                         // what the detector hears
    double    under[2], underBy, earLevel;
    double    level, taken;                // the compressor's detector, and what it takes off, dB
    double    lowBy, liftBy, topBy, levelBy, rise, fall, glide;
} tTpBus;

void tpb_init(tTpBus * b, double rate);
void tpb_set_rate(tTpBus * b, double rate);
void tpb_set(tTpBus * b, int distort, int compress);                            // 0..255 each
void tpb_set_envelope(tTpBus * b, int attack, int hold, int decay, int amount); // the compressor's
void tpb_strike(tTpBus * b);                                                    // starts it
void tpb_render(tTpBus * b, double * left, double * right, int count);

#endif // TP_BUS_H
