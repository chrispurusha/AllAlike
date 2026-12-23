/*
 * 808Alike - the circuit voices: each instrument from the TR-808's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr808Circuit.md - "// notes §k" refers there.
#ifndef TR808_CIRCUIT_H
#define TR808_CIRCUIT_H
#include <stdbool.h>
#include <stdint.h>
#include "circuitSolver.h"

typedef enum {   // notes §2: the parts a dial reaches, in the CIRCUIT tab's order
    eTcBdC41,
    eTcBdC42,
    eTcBdR167,
    eTcBdR166,
    eTcLtC76,   // notes §13: the toms', their bridged T's two capacitors and feedback resistor
    eTcLtC78,
    eTcLtR228,
    eTcMtC90,
    eTcMtC92,
    eTcMtR257,
    eTcHtC103,
    eTcHtC105,
    eTcHtR284,
    eTcRsC116,   // notes §16: the rim shot's 455 Hz bridged T
    eTcRsC115,
    eTcRsR316,
    eTcRsR315,
    eTcCbC6,     // notes §20: the cowbell's two oscillators
    eTcCbR44,
    eTcCbC5,
    eTcCbR45,
    eTcParts
} eTcPart;

typedef struct {
    tPcCircuit c;
    int        part[eTcParts];     // their elements
    int        tone, decay, c41, c42;
    double     trigLeft, dataLeft; // seconds of the pulse still to run
    double     trigV;
    double     gain;               // notes §3: a soft hit's level
    double     quiet;              // seconds below the floor
    bool       awake;
    int        el[24];             // the elements a knob or part moves, by the voice's own enum
    bool       conga;              // notes §13: the tom's switch, set by each hit
} tTcVoice;

typedef enum {   // notes §9: the snare's parts, as the engine's tTr808SnareParts orders them
    eTcSdC58,
    eTcSdC59,
    eTcSdR196,
    eTcSdR197,
    eTcSdC60,
    eTcSdC61,
    eTcSdR195,
    eTcSdR198,
    eTcSdR191,
    eTcSdR200,
    eTcSdParts
} eTcSdPart;

typedef struct {   // notes §21: a metal voice's own six squares and IC3's two bands
    tPcCircuit c;
    double     phase[6];
} tTcMetal;

typedef struct {
    tTcVoice   bd, sd, tom[3], rs, cp, cb;
    tTcVoice   cl, ma;                   // notes §24: the claves and maracas, on the alternate keys
    tTcVoice   ch, oh, cy;               // notes §21: each one's envelope; the rest below
    tTcMetal   metal[3];                 // the closed hat's, the open hat's, the cymbal's
    tPcCircuit cyHi, cyMid, cyLo, cyOut; // notes §22
    tPcCircuit ohVca, chVca;             // notes §23
    bool       partOn[5];                // notes §21: cyHi, cyMid, cyLo, ohVca, chVca still solved
    double     partQuiet[5];             // and seconds their outputs have been quiet
    double     cyTone, cyDecay, ohDecay, chDecay;
    double     cbPhase[2], cbTune[2];    // notes §20: its oscillators, cycles; CB Tune's ratios
    tPcCircuit cpEnv;                    // notes §17: the clap's envelope
    int        cpCmp[4], cpTm3[2], cpC140, cpC144, cpR368, cpR371;
    double     cpDecay;                  // notes §17: the Decay extra
    double     rsDecay;                  // notes §16: the Decay extra
    double     tomTune[3], tomDecay[3];  // notes §13: Tuning 0..1; the Decay extra, a length factor
    double     sdPart[eTcSdParts];       // notes §9: farads and ohms
    double     sdTone, sdSnappy;         // 0..1
    uint32_t   seed;                     // notes §10: the white noise
    double     noise, noisePole, noiseScale;
    double     noiseNow;                 // notes §26: this sample's, the same for every voice
    double     rate;
    double     knob[8];                  // the voice's knobs, 0..1
    double     ratio[eTcParts];
} tTr808Circuit;

void tr808c_init(tTr808Circuit * c, double rate);
void tr808c_init_bass(tTr808Circuit * c, double rate);                           // the bass drum alone, for OneShot's Drum source
bool tr808c_has(int voice);                                                      // a circuit for this voice
void tr808c_hit(tTr808Circuit * c, int voice, double trigVolts, bool alternate); // notes §3; alternate: the conga
void tr808c_cb_tune(tTr808Circuit * c, double ratio1, double ratio2);            // notes §20
void tr808c_decay(tTr808Circuit * c, int voice, double factor);                  // notes §13: a tom's Decay extra
void tr808c_knobs(tTr808Circuit * c, int voice, double tune, double decay, double tone);
void tr808c_part(tTr808Circuit * c, eTcPart part, double ratio);                 // a part's value over the board's
void tr808c_snare(tTr808Circuit * c, const double part[eTcSdParts]);             // notes §9
void tr808c_frame(tTr808Circuit * c);                                            // notes §26: once a sample, before any voice
bool tr808c_awake(tTr808Circuit * c, int voice, bool alternate);                 // notes §25: still sounding
bool tr808c_sounding(tTr808Circuit * c, int voice);                              // notes §27: over its floor in the last few milliseconds
void tr808c_settle(tTr808Circuit * c);                                           // notes §27: asleep until hit
float tr808c_sample(tTr808Circuit * c, int voice);                               // one 96 kHz sample, at the mixer's scale
#endif
