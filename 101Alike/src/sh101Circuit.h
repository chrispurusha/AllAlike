/*
 * 101Alike - the circuit voice: the SH-101 from its service notes, solved sample by sample.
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

// Notes: Docs/code-notes/sh101Circuit.md - "// notes §k" refers there.

#ifndef SH101_CIRCUIT_H
#define SH101_CIRCUIT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {   // notes §2: the parts, in the signal's order; ids are kept, a new one goes at the end
    eShcC48,     // the IR3109's four stage caps
    eShcC47,
    eShcC50,
    eShcC51,
    eShcR130,    // pin 15's path into the VCA
    eShcC59,     // the envelope: its cap
    eShcR148,    // the release's, attack's and decay's fixed resistors
    eShcR141,
    eShcR164,
    eShcVr22,    // the attack, decay and release pots
    eShcVr23,
    eShcVr25,
    eShcParts
} eShcPart;

enum {   // an envelope's pots, 0..1
    eShcAttack,
    eShcDecay,
    eShcSustain,
    eShcRelease
};

typedef struct {   // notes §4: one ADSR around C59
    double level;
    bool   attack;
    float  pot[4];   // as the panel has them
    double smooth[4];
} tShcEnvelope;

typedef struct {                            // notes §1: the VCF, the envelope and the VCA
    double       dt;
    double       part[eShcParts];           // in ohms and farads
    double       peakRatio, kOsc;           // notes §3: the board's filter, from its linear analysis
    double       control;                   // the VCF's control, octaves above fZero
    double       fZero;                     // notes §5: a stage's pole at control 0, hertz
    bool         holdPeak;                  // notes §5: control names the resonant peak, whatever the caps
    double       inScale;                   // notes §5: volts at stage 1's input per unit of the filter's input
    double       outScale;                  // notes §5: the output's units per volt summed at C53
    double       dither;                    // notes §5: the noise at stage 1's input, in the input's units
    double       envPeakV, gateOnV;         // notes §5: the ENV's peak and the GATE level, volts above +5 V
    double       s[4], v[4], in, res;
    double       dFb;                       // notes §6: the clipping diodes' node, volts
    bool         vcaEnv;                    // notes §8: the VCA's switch, S6, at ENV
    bool         r196Board;                 // notes §8: R196 on S6's ENV contact, as the board diagram may have it
    double       vGate, xGate, xEnv, iPeak; // notes §8: C57's node above +5 V, TR28's states, its current at the envelope's peak
    uint32_t     noise;
    tShcEnvelope env[2];                    // two copies of the ENV: 0 for a caller's filter, 1 the VCA's (and the voice's)
    float        gateWas[2];
} tSh101Circuit;

double sh101c_board(eShcPart part);
const char * sh101c_part_name(eShcPart part);
void sh101c_init(tSh101Circuit * c, double rate);
void sh101c_part(tSh101Circuit * c, eShcPart part, double value);
void sh101c_env_volts(tSh101Circuit * c, double peak, double gate);                // notes §5: the ENV's peak and GATE's level above +5 V
float sh101c_vca(tSh101Circuit * c, float signal, float gate);                     // notes §8
double sh101c_lfo_current(double pot);                                             // notes §9: amps into C9 per volt of the square, at RATE's travel 0..1
double sh101c_lfo_hz(double pot, bool noise);                                      // notes §9: the MODULATOR's rate
void sh101c_pot(tSh101Circuit * c, int envelope, int pot, float value, bool jump); // notes §4
float sh101c_envelope(tSh101Circuit * c, int envelope, float gate);                // one sample of it, 0..1
float sh101c_filter(tSh101Circuit * c, float in, double control, float resonance); // notes §3

// ------------------------------------------------------------------------------------------------
// The whole voice: notes §10 onwards
// ------------------------------------------------------------------------------------------------

enum {   // S2 WAVEFORM
    eShvTriangle,
    eShvSquare,
    eShvRandom,
    eShvNoise
};

enum {   // S3 RANGE
    eShv16,
    eShv8,
    eShv4,
    eShv2
};

enum {   // S4, the PULSE WIDTH's source
    eShvPwmLfo,
    eShvPwmManual,
    eShvPwmEnv
};

enum {   // S5 SUB OSC
    eShvSub1OctSquare,
    eShvSub2OctSquare,
    eShvSub2OctPulse
};

enum {   // S6 VCA
    eShvVcaGate,
    eShvVcaEnv
};

enum {   // S7 ENV's trigger
    eShvTrigGateTrig,
    eShvTrigGate,
    eShvTrigLfo
};

enum {   // TRANSPOSE
    eShvTransposeLow,
    eShvTransposeMiddle,
    eShvTransposeHigh
};

typedef struct {   // notes §10: the panel, in the signal's order; pots 0..1 as the slider stands, switches by position
    float rate;    // MODULATOR
    int   wave;
    float vcoMod;  // VCO
    int   range;
    float pulseWidth;
    int   pwmSource;
    float pulse;   // SOURCE MIXER
    float saw;
    float sub;
    int   subMode;
    float noise;
    float freq;    // VCF
    float res;
    float env;
    float mod;
    float kybd;
    int   vcaMode; // VCA
    int   envTrig; // ENV
    float attack;
    float decay;
    float sustain;
    float release;
    float tune;    // the controller's: TUNE, PORTAMENTO, the bender's VCO, VCF and LFO MOD, TRANSPOSE
    float portamento;
    float bendVco;
    float bendVcf;
    float lfoMod;
    int   transpose;
    bool  vcfOwnEnv;  // notes §21: ours - the VCF's own ADSR in place of the ENV
    float fAttack, fDecay, fSustain, fRelease;
} tSh101Panel;

typedef struct {                              // notes §10: the pots and switches, as the circuit uses them
    double gSaw, gNoise, iPulse[2], iSub[3];  // the mixer: amps per volt, or amps for each state
    double gMixer;                            // its conductance, into C45
    double vcoMod, bendVco, gripVco;          // octaves per volt into IC12b
    double vcfBase, vcfEnv, vcfMod, vcfKybd;  // notes §17: IC18b, volts out, and volts per volt in
    double vcfBend, vcfGrip;
    double lfoCurrent;                        // notes §9: amps into C9 per volt of the square
    double tuneOct, glideTau;
    double pwmTop, pwmLfo, pwmEnv, pwmSlider; // notes §13: VR12's top, as a constant and per volt of its source
} tShvControls;

typedef struct {
    tSh101Circuit c;
    tSh101Panel   panel;
    tShvControls  target, now;               // set by the panel, and followed sample by sample
    double        rate, a4;                  // notes §11: A4's pitch at 8' and TRANSPOSE middle
    double        bendVolts;                 // notes §11: IC3b's swing at the lever's full travel
    double        smoothK, glideOffK;
    int           key;
    bool          gate, glide;
    double        kcv, kcvTarget;                               // notes §11: the key's CV, before and after the portamento
    double        bend, bendTarget, wheel;                      // the lever -1..1 and the grip 0..1
    double        c9Grip;                                       // notes §16: the bender's C9, volts
    double        ic12b;                                        // notes §11: IC12b's output above +5 V, through C35
    double        tri;                                          // notes §9: IC3a's output, volts
    bool          squareHigh;
    double        randomV;                                      // notes §9: IC11a's output, volts
    double        lfoNoiseHp, lfoNoiseLp;                       // notes §9: C61's and C60's states
    uint32_t      rng;
    double        noiseLp1, noiseLp2, noiseGain;                // notes §14
    double        kNoise1, kNoise2, kLfoHp, kLfoLp, kC35, kC37; // the one-pole steps, from the parts
    double        phase;                                        // notes §12: the CEM3340's saw over its 10 V
    bool          pulseHigh;                                    // notes §12: TR24's collector
    bool          q1, q2;                                       // notes §12: IC17's two flip-flops
    double        v5;                                           // notes §13: the CEM3340's pin 5
    double        c45;                                          // notes §15: C45's charge, as the current it has taken
    double        blep[4];                                      // notes §12: the mixer's current, two samples behind
    int           trigLeft;                                     // notes §18: samples of TRIG still to run
    double        bendScale;                                    // notes §22: the lever's pitch over the board's octave
    bool          oscReset;                                     // notes §23
    double        slideTau;                                     // notes §24: a slide's glide, seconds; 0 the portamento's
    double        accentAmount, accentGain, accentSweep;        // notes §25
    bool          accentOn;
    double        kAccentUp, kAccentDown;
} tSh101Voice;

void sh101v_init(tSh101Voice * v, double rate);                         // notes §10: 96 kHz is the voice's rate
void sh101v_panel(tSh101Voice * v, const tSh101Panel * panel);          // takes effect over 3 ms
void sh101v_note_on(tSh101Voice * v, int key, bool legato, bool glide); // notes §11: glide, VR2 in the CV's path
void sh101v_note_off(tSh101Voice * v);                                  // the gate falls; the CV stays
void sh101v_bend(tSh101Voice * v, float lever);                         // notes §16: -1..1
void sh101v_mod_wheel(tSh101Voice * v, float amount);                   // notes §16: the bender's LFO MOD, 0..1
void sh101v_tuning(tSh101Voice * v, double a4Hz, double bendSemitones); // notes §22: Master Tune, Bend Range
void sh101v_osc_reset(tSh101Voice * v, bool on);                        // notes §23: a note from silence starts the VCO afresh
void sh101v_slide(tSh101Voice * v, int key, double seconds);            // notes §24: glide to key, the envelopes left running
void sh101v_accent(tSh101Voice * v, double amount, bool on);            // notes §25: ours, the next note's accent
void sh101v_rest(tSh101Voice * v, const tSh101Voice * start);           // notes §26: silent, the VCO, LFO and pitch running on
float sh101v_sample(tSh101Voice * v);                                   // notes §19: 1.0 is 3 V at IC15's pin 8
void sh101v_idle(tSh101Voice * v, uint32_t samples);                    // notes §27: asleep, the LFO alone goes on

#endif // SH101_CIRCUIT_H
