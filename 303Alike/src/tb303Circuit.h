/*
 * 303Alike - the TB-303's voice from its main board's schematic, solved sample by sample.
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

// Notes: Docs/code-notes/tb303Circuit.md.

#ifndef TB303_CIRCUIT_H
#define TB303_CIRCUIT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {   // notes §2: the parts, in the signal's order; ids are kept, a new one goes at the end
    eTbcC35,     // slide
    eTbcR93,
    eTbcC18,     // the ladder, bottom to top
    eTbcC19,
    eTbcC24,
    eTbcC26,
    eTbcC25,     // the resonance feedback's coupling
    eTbcVr4,     // the resonance pot, both gangs
    eTbcC62,     // the MEG
    eTbcR138,
    eTbcVr6,
    eTbcC13,     // the accent sweep
    eTbcR46,
    eTbcC42,     // the VCA's envelope
    eTbcR123,
    eTbcParts
} eTbcPart;

typedef struct {                          // notes §1: the voice's inputs, read each sample
    float cv, gate, slide, accentOn;
    float cutoff, resonance, accent;      // 0..1
    float envMod;                         // VR5's wiper along its track, 0..1: an "A" pot's law of the knob
    float decay;                          // the Decay knob's position, 0..1
    float tune, master, bend, cvTune;     // octaves
    float width, noise, fcTune, resoTune; // tolerances: the square's width factor, added noise, cutoff and resonance offsets
    int   wave;                           // 0 saw, 1 square
} tTbcIn;

typedef struct {
    double   dt;
    double   part[eTbcParts]; // in ohms and farads
    double   peakRatio, kOsc; // notes §3: the board's ladder, from its linear analysis
    double   in[4];           // cutoff, resonance, env mod, decay, smoothed
    double   cv, phase, meg, gate, accent;
    double   trigger;         // seconds left of the gate's attack pulse
    double   s[4], v[4], fbS, fbPrev, outS;
    double   accentVca, sweepN, sweepC, q21In, otaLp[2], v41, v42, vbe32, v72, gateV, fbX[3], q8E, c10V, c17S, sweepW;
    double   softTau, vcaCtl; // notes §10: the VCA control's rise time constant (0 off), and the control after it
    double   iMeg;            // notes §9: C62's discharge current, the last sample's
    double   tm3;             // notes §11: the cutoff's trimmer, ohms
    uint32_t noise;
    bool     started;
} tTb303Circuit;

double tb303c_board(eTbcPart part);                        // the board's value
const char * tb303c_part_name(eTbcPart part);              // as the schematic names it
void tb303c_init(tTb303Circuit * c, double rate);
void tb303c_part(tTb303Circuit * c, eTbcPart part, double value);
float tb303c_sample(tTb303Circuit * c, const tTbcIn * in); // one sample at the engine's rate
void tb303c_soft(tTb303Circuit * c, double seconds);       // notes §10: the VCA opens over about this long; 0 as the board
double tb303c_tm3_trim(void);                              // notes §11: TM3 as the service notes trim it, ohms
void tb303c_tm3(tTb303Circuit * c, double ohms);           // the VCF Trim: TM3's resistance

#endif // TB303_CIRCUIT_H
