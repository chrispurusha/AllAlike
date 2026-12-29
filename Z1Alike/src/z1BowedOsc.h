/*
 * Z1Alike - the Bowed String oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/z1BowedOsc.md - "// notes §k" refers there.

#ifndef __Z1_BOWED_OSC_H__
#define __Z1_BOWED_OSC_H__

#include <stdbool.h>
#include <stdint.h>

#define Z1_BOWED_LINE         (8192) // notes §1: each half of the string, a power of two
#define Z1_BOWED_ALLPASSES    (4)    // notes §6: the dispersion's sections

// The Bowed String's controls, in the panel's units
#define Z1_BOWED_HEADROOM     (16.0)  // notes §10: the voice's word this far above the Bowed's output

typedef struct {
    int    speedEg;                         // an engine mod source number (EG1-4, A.EG)
    double speedEgAmount;                   // -99..99
    int    speedSource[2];                  // engine mod source numbers
    double speedAmount[2];                  // -99..99
    bool   differential;                    // notes §3: the bow moves by the change of the sum
    int    pressureEg;                      // an engine mod source number
    double pressureEgAmount;                // -99..99
    int    pressureSource;
    double pressureAmount;                  // -99..99
    double rosin;                           // 0..99
    double position;                        // 0..99
    int    positionSource;
    double positionAmount;                  // -99..99
    double damping;                         // 0..99
    int    dampingKey;                      // 0..127, the keyboard track's centre
    double dampingLow, dampingHigh;         // -99..99, below and above it
    int    dampingSource;
    double dampingAmount;                   // -99..99
    double dispersion;                      // 0..99
    int    dispersionSource;
    double dispersionAmount;                // -99..99
    double reflection;                      // 0..99
    int    reflectionSource;
    double reflectionAmount;                // -99..99
    double peqFreq, peqQ, peqGain;          // notes §10: 0..49, 0..29, -18..18
} tZ1BowedOscSound;

// notes §2: the modulators, each a 15-bit signed value (32767 is full)
typedef struct {
    int32_t speedEg, speed[2], pressureEg, pressure, position, damping, dispersion, reflection;
} tZ1BowedOscMods;

// notes §2: the per-block words
typedef struct {
    double  target;                                                                                             // notes §3: the bow's speed
    double  slope, offset;                                                                                      // notes §4: the friction curve
    int32_t whole[2], fraction[2];                                                                              // notes §5: bridge and nut halves, samples and Q30
    double  lossGain, lossPole, nutGain;                                                                        // notes §6: the ends' reflections, the bridge's low-pass
    double  allpass;                                                                                            // notes §6: the dispersion's coefficient
    double  pb0, pb1, pb2, pa1, pa2;                                                                            // notes §10: the peaking band
    int32_t pb0Q, pb1Q, pb2Q, pa1Q, pa2Q;                                                                       // Q28
    bool    peqOn;
    bool    dispersed;
    double  glide;                                                                                              // notes §3: the bow's approach to its speed a sample
    double  dcPole;                                                                                             // notes §7: the output's DC blocker
    double  still, keep;                                                                                        // notes §6: the held deflection's share a sample, its reflection
    int32_t targetQ, slopeQ, offsetQ, lossGainQ, lossPoleQ, nutGainQ, allpassQ, glideQ, dcPoleQ, stillQ, keepQ; // the same as Q-words (notes §8)
} tZ1BowedOscWords;

typedef struct {
    int32_t  bridge[Z1_BOWED_LINE], nut[Z1_BOWED_LINE];          // notes §1: the two halves, velocity waves
    float    fbridge[Z1_BOWED_LINE], fnut[Z1_BOWED_LINE];
    uint32_t at;
    int32_t  bow, grip, low, apX[Z1_BOWED_ALLPASSES], apY[Z1_BOWED_ALLPASSES], dcX, dcY, dc2X, dc2Y, held[2]; // held: notes §6; grip: §4, 0 before the first sample
    int32_t  px[2], py[2];                                                                                    // notes §10
    double   fpx[2], fpy[2];
    double   fbow, fgrip, flow, fapX[Z1_BOWED_ALLPASSES], fapY[Z1_BOWED_ALLPASSES], fdcX, fdcY, fdc2X, fdc2Y, fheld[2];
    double   wander;                                                                        // notes §5: seconds into the bow's wander
    double   rateOfSum;                                                                     // notes §3: its change a second, smoothed
    double   lastSum;                                                                       // notes §3: the speed's sum a block ago
    bool     started;
} tZ1BowedOsc;

// notes §2: increment is the note's step a sample with a cycle running -1..1; note the key, for the damping's track
tZ1BowedOscWords z1_bowed_osc_words(tZ1BowedOsc * o, const tZ1BowedOscSound * sound, double increment, double rate, int note, const tZ1BowedOscMods * mods, uint32_t frames);

double z1_bowed_osc_fixed(tZ1BowedOsc * o, const tZ1BowedOscWords * w);
double z1_bowed_osc_float(tZ1BowedOsc * o, const tZ1BowedOscWords * w);

void z1_bowed_osc_reset(tZ1BowedOsc * o);

#endif // __Z1_BOWED_OSC_H__
