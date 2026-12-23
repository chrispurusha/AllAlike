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
#include <math.h>
#include <string.h>

#include "tr808Circuit.h"

#define TRIG_S         (1e-3)     // notes §3: the common trig's monostable
#define DATA_S         (2e-3)     // the instrument's data line, high through the trig
#define B2_V           (15.0)
#define A_TAPER        (1.507)    // an "A" pot, 15 % at half travel
#define QUIET_V        (3e-5)     // notes §4: asleep once the output stays under this
#define QUIET_S        (0.5)
#define SOUNDING_S     (0.03)     // notes §27
#define CP_QUIET_V     (2e-3)     // notes §17: the clap's noise leak through Q70
#define MA_QUIET_S     (0.05)     // notes §24: the maracas' window is shut by then
#define OPAMP_SAT_V    (13.5)     // notes §2: a 4558's swing on +-15 V
#define BD_OUT         (0.19)     // notes §5: volts at the mixer's input to the mixer's scale
#define NORMAL_V       (4.0)      // notes §3: the common trig on a step without accent
#define R165_R         (47e3)
#define R166_R         (6.8e3)

enum {                         // notes §2: the bass drum's nodes, service notes p.9
    nTrig = 1,
    nData,
    nQ39b,
    nQ39c,
    nQ40b,
    nT,
    nQ41b,
    nC38,
    nP,
    nQ43b,
    nU,
    nQ,
    nM,
    nN,
    nV,
    nW,
    nY,
    nY5,
    nZ,
    nC43,
    nB2,
    nNB2,
    nK,
    nL,
    nLev,
    nC49,
    nQ44b,
    nQ44e,
    nC50,
    nJack,
    nBdNodes
};

enum {   // notes §9: the snare's nodes, service notes p.9
    sTrig = 1,
    sData,
    sQ45b,
    sQ45c,
    sQ46b,
    sS,
    sP3,
    sP5,
    sVR9w,
    sVR9b,
    sQ47b,
    sQ47c,
    sC55,
    sE,
    sF,
    sG,
    sH,
    sQ48b,
    sQ48e,
    sWN,
    sI,
    sQ49b,
    sQ49e,
    sJ,
    sA,
    sAc,
    sAo,
    sB,
    sBc,
    sBo,
    sR200,
    sVR8a,
    sVR8c,
    sVR8w,
    sX13m,
    sX13p,
    sX13o,
    sC68,
    sB3,
    sNB3,
    sJack,
    sSdNodes
};

enum {   // the snare's elements a knob or part moves
    eSdVr9Top = eTcSdParts,
    eSdVr9Bottom,
    eSdVr8Lower,
    eSdVr8Upper,
    eSdR205
};

#define SD_OUT        (0.30)   // notes §5: volts at the mixer's input to the mixer's scale
#define R205_R        (27e3)
#define WN_RMS_V      (0.13)   // notes §10: the white noise, trimmed at TP4
#define WN_POLE_HZ    (7234.0) // R130 1M with C202 22p, from lot 6

enum {                         // notes §13: a tom's nodes, service notes p.9
    tTrig = 1,
    tData,
    tQb,
    tQc,
    tPb,
    tT,
    tA,
    tB,
    tV,
    tM,
    tO,
    tW,
    tP1,
    tInvM,
    tInv,
    tD55,
    tE,
    tF,
    tG,
    tQ52b,
    tQ52c,
    tH,
    tK,
    tNoise,
    tS,
    tMixM,
    tMixP,
    tMixO,
    tC82,
    tJack,
    tB4,
    tWN,
    tX,
    tPN,
    tP24,
    tTomNodes
};

enum {   // the tom's elements a knob, part or switch moves
    eTmCa,
    eTmCb,
    eTmRf,
    eTmCb2,
    eTmCa2,
    eTmR224,
    eTmVrLow,
    eTmVrHigh,
    eTmR231,
    eTmNoiseOn,
    eTmNoiseOff,
    eTmR230,
    eTmR233,
    eTmEls
};

typedef struct {   // notes §13: what differs between the low, mid and high
    double c73, r225, r224, ca, cb, cb2, ca2, c72, c74, c75, c81;
} tTomBoard;

static const tTomBoard kTomBoard[3]        = {
    {0.0068e-6, 4.7e3, 1.5e3, 0.056e-6,  0.012e-6, 0.047e-6,       0.0, 0.039e-6, 0.047e-6, 0.018e-6, 0.047e-6},
    {0.0027e-6, 6.8e3, 2.2e3, 0.027e-6,  0.012e-6, 0.027e-6, 0.0082e-6, 0.033e-6, 0.033e-6, 0.015e-6, 0.039e-6},
    {0.0027e-6, 5.6e3, 1.5e3, 0.027e-6, 0.0056e-6, 0.022e-6,       0.0, 0.033e-6, 0.027e-6,  0.01e-6, 0.033e-6},
};

#define TOM_OUT     (0.300)        // notes §5

#define OPEN_R      (1e9)          // a switch's open contact
#define SHUT_R      (1.0)
#define TOM_VR      (500.0)        // Tuning, 500R B
#define TOM_R231    (1e3)

static const double    kGainPower[11]      = {1.0 / 3.0, 1.0, 1.2, 1.2, 1.2, 1.1, 0.15, 1.0, 1.0, 1.0, 1.0}; // notes §3: a soft hit's level, by voice
static const double    kGainFloor[11]      = {0, 0, 0, 0, 0, 0, 0, 0.56, 0.55, 0.56, 0.56};                  // notes §3: the level a soft hit keeps, by voice

static const double    kSdLate[eTcSdParts] = { // notes §9: REV 2, the "portion changed"
    0.056e-6, 0.027e-6, 680.0, 820e3, 0.0068e-6, 0.015e-6, 2.2e3, 1e6, 10e3, 0.0
};

static double a_taper(double p) {
    return (pow(10.0, A_TAPER * p) - 1.0) / (pow(10.0, A_TAPER) - 1.0);
}

static void transistor(tPcCircuit * c, int e, bool pnp) {   // 2SC945 / 2SA733
    pc_model(c, e, pnp ? 1.2e-14 : 1.1e-14, 1.0, pnp ? 280.0 : 300.0, 6.0);
}

static void bd_build(tTcVoice * v, double rate) {   // notes §2: the bass drum, service notes p.9
    tPcCircuit * c = &v->c;

    pc_init(c, nBdNodes, rate);
    pc_input(c, pc_add(c, ePcV, nTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, nData, 0, 0, 0.0), 1);
    pc_add(c, ePcV, nB2, 0, 0, B2_V);
    pc_add(c, ePcV, nNB2, 0, 0, -B2_V);

    // Q39/Q40: the instrument's gate on the common trig
    pc_add(c, ePcR, nData, nQ39b, 0, 22e3);   // R152
    pc_add(c, ePcR, nQ39b, 0, 0, 10e3);       // R153
    transistor(c, pc_add(c, ePcNpn, nQ39c, nQ39b, 0, 0), false);
    pc_add(c, ePcR, nQ40b, nQ39c, 0, 10e3);   // R154
    pc_add(c, ePcR, nTrig, nQ40b, 0, 4.7e3);  // R155
    transistor(c, pc_add(c, ePcPnp, nT, nQ40b, nTrig, 0), true);

    // Q41-Q43: the attack, C38 and the retrigger through C39, D52, R161
    pc_add(c, ePcR, nT, nQ41b, 0, 8.2e3);     // R157
    pc_add(c, ePcR, nQ41b, 0, 0, 2.7e3);      // R158
    transistor(c, pc_add(c, ePcNpn, nC38, nQ41b, 0, 0), false);
    pc_add(c, ePcR, nB2, nC38, 0, 1e6);       // R156
    pc_add(c, ePcC, nC38, 0, 0, 0.1e-6);      // C38
    transistor(c, pc_add(c, ePcNpn, nP, nC38, 0, 0), false);
    pc_add(c, ePcR, nB2, nP, 0, 22e3);        // R160
    pc_add(c, ePcR, nP, nQ43b, 0, 100e3);     // R159

    transistor(c, pc_add(c, ePcNpn, nU, nQ43b, 0, 0), false);
    pc_add(c, ePcC, nP, nQ, 0, 0.033e-6);     // C39
    pc_add(c, ePcDiode, nQ, 0, 0, 0.0);       // D52
    pc_add(c, ePcR, nQ, nM, 0, 1e6);          // R161

    // the pulse shaper into IC12a's + input
    pc_add(c, ePcC, nT, nN, 0, 0.015e-6);     // C40
    pc_add(c, ePcR, nT, nN, 0, 100e3);        // R163
    pc_add(c, ePcR, nN, 0, 0, 4.7e3);         // R162
    pc_add(c, ePcDiode, 0, nN, 0, 0.0);       // D53

    // IC12a's bridged T
    v->c41             = pc_add(c, ePcC, nV, nM, 0, 0.015e-6); // C41
    v->c42             = pc_add(c, ePcC, nM, nW, 0, 0.015e-6); // C42
    v->part[eTcBdC41]  = v->c41;
    v->part[eTcBdC42]  = v->c42;
    v->part[eTcBdR167] = pc_add(c, ePcR, nV, nW, 0, 1e6);    // R167
    v->part[eTcBdR166] = pc_add(c, ePcR, nM, nU, 0, R166_R); // R166
    pc_add(c, ePcR, nU, 0, 0, R165_R);                       // R165
    pc_add(c, ePcOpamp, nN, nV, nW, OPAMP_SAT_V);

    // IC12b: DECAY, its output back to the centre through R170
    pc_add(c, ePcR, nW, nY, 0, 47e3);                         // R164
    pc_add(c, ePcR, nY, nZ, 0, 47e3);                         // R169
    v->decay           = pc_add(c, ePcR, nY, nC43, 0, 250e3); // VR6 500k B, a rheostat
    pc_add(c, ePcC, nC43, nZ, 0, 33e-6);                      // C43
    pc_add(c, ePcR, nY5, 0, 0, 22e3);                         // R168
    pc_add(c, ePcOpamp, nY5, nY, nZ, OPAMP_SAT_V);
    pc_add(c, ePcR, nZ, nM, 0, 470e3);                        // R170

    // TONE, LEVEL at full (the mixer holds the knob), Q44 and the jack
    pc_add(c, ePcR, nW, nK, 0, 220.0);                    // R171
    v->tone            = pc_add(c, ePcR, nK, nL, 0, 5e3); // VR5 10k C, a rheostat
    pc_add(c, ePcR, nK, nL, 0, 10e3);                     // R172
    pc_add(c, ePcC, nL, 0, 0, 0.1e-6);                    // C45
    pc_add(c, ePcC, nL, nLev, 0, 0.47e-6);                // C47
    pc_add(c, ePcR, nLev, 0, 0, 100e3);                   // VR4
    pc_add(c, ePcC, nLev, nC49, 0, 0.47e-6);              // C49
    pc_add(c, ePcR, nC49, nQ44b, 0, 82e3);                // R177
    pc_add(c, ePcR, nQ44b, 0, 0, 100e3);                  // R176
    transistor(c, pc_add(c, ePcNpn, nB2, nQ44b, nQ44e, 0), false);
    pc_add(c, ePcR, nQ44e, nNB2, 0, 6.8e3);               // R173
    pc_add(c, ePcC, nQ44e, 0, 0, 220e-12);                // C48
    pc_add(c, ePcC, nQ44e, nC50, 0, 1e-6);                // C50
    pc_add(c, ePcR, nC50, 0, 0, 100e3);                   // R174
    pc_add(c, ePcR, nC50, nJack, 0, 1e3);                 // R175
    pc_add(c, ePcR, nJack, 0, 0, 22e3);                   // R5, the mixer's input
    pc_dc(c);
}

static void sd_build(tTcVoice * v, double rate) {   // notes §9: the snare, service notes p.9
    tPcCircuit * c = &v->c;

    pc_init(c, sSdNodes, rate);
    pc_input(c, pc_add(c, ePcV, sTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, sData, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, sWN, 0, 0, 0.0), 2);

    pc_add(c, ePcV, sB3, 0, 0, B2_V);
    pc_add(c, ePcV, sNB3, 0, 0, -B2_V);

    // Q45/Q46: the gate, as the bass drum's
    pc_add(c, ePcR, sData, sQ45b, 0, 22e3);   // R180
    pc_add(c, ePcR, sQ45b, 0, 0, 10e3);       // R181
    transistor(c, pc_add(c, ePcNpn, sQ45c, sQ45b, 0, 0), false);
    pc_add(c, ePcR, sQ46b, sQ45c, 0, 10e3);   // R182
    pc_add(c, ePcR, sTrig, sQ46b, 0, 4.7e3);  // R183
    transistor(c, pc_add(c, ePcPnp, sS, sQ46b, sTrig, 0), true);

    // IC14a: the lower resonator, kicked through R189 and C57
    pc_add(c, ePcR, sS, sP3, 0, 100e3);       // R189
    pc_add(c, ePcC, sS, sP3, 0, 0.0068e-6);   // C57
    pc_add(c, ePcR, sP3, 0, 0, 680.0);        // R190
    v->el[eTcSdC58]     = pc_add(c, ePcC, sA, sAc, 0, 1e-9);
    v->el[eTcSdC59]     = pc_add(c, ePcC, sAc, sAo, 0, 1e-9);
    v->el[eTcSdR196]    = pc_add(c, ePcR, sAc, 0, 0, 1e3);
    v->el[eTcSdR197]    = pc_add(c, ePcR, sAo, sA, 0, 1e6);
    pc_add(c, ePcOpamp, sP3, sA, sAo, OPAMP_SAT_V);
    pc_add(c, ePcC, sAo, sVR8a, 0, 0.047e-6); // C63

    // IC14b: the upper, through R191 and R192
    v->el[eTcSdR191]    = pc_add(c, ePcR, sS, sP5, 0, 10e3);
    pc_add(c, ePcR, sP5, 0, 0, 220.0);        // R192
    v->el[eTcSdC60]     = pc_add(c, ePcC, sB, sBc, 0, 1e-9);
    v->el[eTcSdC61]     = pc_add(c, ePcC, sBc, sBo, 0, 1e-9);
    v->el[eTcSdR195]    = pc_add(c, ePcR, sBc, 0, 0, 1e3);
    v->el[eTcSdR198]    = pc_add(c, ePcR, sBo, sB, 0, 1e6);
    pc_add(c, ePcOpamp, sP5, sB, sBo, OPAMP_SAT_V);
    v->el[eTcSdR200]    = pc_add(c, ePcR, sBo, sR200, 0, 1.0);
    pc_add(c, ePcC, sR200, sVR8c, 0, 0.047e-6);   // C65

    // SD TONE: VR8 100k B between them, its wiper into the mixer
    v->el[eSdVr8Lower]  = pc_add(c, ePcR, sVR8a, sVR8w, 0, 50e3);
    v->el[eSdVr8Upper]  = pc_add(c, ePcR, sVR8w, sVR8c, 0, 50e3);
    pc_add(c, ePcR, sVR8w, sX13m, 0, 100e3);  // R204

    // SNAPPY: VR9 off the gated trig, Q47 charging C51; the envelope down R184, R185 into D54
    v->el[eSdVr9Top]    = pc_add(c, ePcR, sS, sVR9w, 0, 5e3);
    v->el[eSdVr9Bottom] = pc_add(c, ePcR, sVR9w, sVR9b, 0, 5e3);
    pc_add(c, ePcR, sVR9b, 0, 0, 1e3);        // R199
    pc_add(c, ePcR, sVR9w, sQ47b, 0, 33e3);   // R186
    transistor(c, pc_add(c, ePcNpn, sQ47c, sQ47b, sE, 0), false);
    pc_add(c, ePcR, sQ47c, sC55, 0, 330.0);   // R187
    pc_add(c, ePcR, sB3, sC55, 0, 100.0);     // R193
    pc_add(c, ePcC, sC55, 0, 0, 47e-6);       // C55
    pc_add(c, ePcC, sE, 0, 0, 0.47e-6);       // C51
    pc_add(c, ePcR, sE, sF, 0, 15e3);         // R184
    pc_add(c, ePcC, sF, 0, 0, 0.1e-6);        // C52
    pc_add(c, ePcR, sF, sG, 0, 15e3);         // R185
    pc_add(c, ePcC, sG, 0, 0, 0.001e-6);      // C53

    // Q48: the white noise on its base chops the envelope through D54
    pc_add(c, ePcDiode, sG, sH, 0, 0.0);      // D54
    pc_add(c, ePcC, sH, 0, 0, 0.0027e-6);     // C54
    transistor(c, pc_add(c, ePcNpn, sH, sQ48b, sQ48e, 0), false);
    pc_add(c, ePcR, sQ48e, 0, 0, 100.0);      // R188
    pc_add(c, ePcR, sB3, sQ48b, 0, 2.2e6);    // R194
    pc_add(c, ePcC, sWN, sQ48b, 0, 0.022e-6); // C56

    // its high-pass, C66, C67 with R201 bootstrapped from Q49, into the mixer through C69, R205
    pc_add(c, ePcC, sG, sI, 0, 0.0018e-6);    // C66
    pc_add(c, ePcR, sI, sQ49e, 0, 22e3);      // R201
    pc_add(c, ePcC, sI, sQ49b, 0, 0.0018e-6); // C67
    pc_add(c, ePcR, sQ49b, 0, 0, 47e3);       // R202
    transistor(c, pc_add(c, ePcNpn, sB3, sQ49b, sQ49e, 0), false);
    pc_add(c, ePcR, sQ49e, sNB3, 0, 22e3);    // R203
    pc_add(c, ePcC, sQ49e, sJ, 0, 0.01e-6);   // C69
    v->el[eSdR205] = pc_add(c, ePcR, sJ, sX13m, 0, R205_R);

    // IC13a, LEVEL at full (the mixer holds the knob), and the jack into the mix
    pc_add(c, ePcR, sX13p, 0, 0, 47e3);        // R206
    pc_add(c, ePcOpamp, sX13p, sX13m, sX13o, OPAMP_SAT_V);
    pc_add(c, ePcR, sX13m, sX13o, 0, 470e3);   // R210
    pc_add(c, ePcC, sX13m, sX13o, 0, 220e-12); // C70
    pc_add(c, ePcR, sX13m, sC68, 0, 100e3);    // VR7
    pc_add(c, ePcC, sC68, sX13o, 0, 33e-6);    // C68
    pc_add(c, ePcR, sX13o, sJack, 0, 1e3);     // R207
    pc_add(c, ePcR, sJack, 0, 0, 33e3);        // the mix resistor
}

static void sd_values(tTr808Circuit * c) {   // notes §9
    tTcVoice * v      = &c->sd;
    double     snappy = c->sdSnappy;
    double     tone   = c->sdTone;

    for (int i = 0; i < eTcSdParts; i++) {
        double part = c->sdPart[i];

        pc_set(&v->c, v->el[i], fmax(part, (i == eTcSdR200) ? 1.0 : 1e-15));
    }

    pc_set(&v->c, v->el[eSdVr8Lower], fmax(100e3 * tone, 1.0));
    pc_set(&v->c, v->el[eSdVr8Upper], fmax(100e3 * (1.0 - tone), 1.0));
    pc_set(&v->c, v->el[eSdVr9Top], fmax(10e3 * (1.0 - snappy), 1.0));
    pc_set(&v->c, v->el[eSdVr9Bottom], fmax(10e3 * snappy, 1.0));
    v->awake = true;
}

static double white_noise(tTr808Circuit * c) {   // notes §10: four uniforms summed, then R130/C202's pole
    double sum = 0.0;

    for (int i = 0; i < 4; i++) {
        c->seed ^= c->seed << 13;
        c->seed ^= c->seed >> 17;
        c->seed ^= c->seed << 5;
        sum     += (double)c->seed / 4294967296.0 - 0.5;
    }

    c->noise += c->noisePole * (sum - c->noise);
    return c->noiseScale * c->noise;
}

static void germanium(tPcCircuit * c, int e) {   // 1S188FM
    pc_model(c, e, 2e-7, 1.3, 0.0, 0.0);
}

static void tom_build(tTcVoice * v, int which, double rate) {   // notes §13: a tom, service notes p.9
    tPcCircuit *      c = &v->c;
    const tTomBoard * b = &kTomBoard[which];

    pc_init(c, tTomNodes, rate);
    pc_input(c, pc_add(c, ePcV, tTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, tData, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, tWN, 0, 0, 0.0), 2);
    pc_add(c, ePcV, tB4, 0, 0, B2_V);

    // the gate, as the bass drum's (R211-R215 on the low tom)
    pc_add(c, ePcR, tData, tQb, 0, 22e3);
    pc_add(c, ePcR, tQb, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, tQc, tQb, 0, 0), false);
    pc_add(c, ePcR, tPb, tQc, 0, 10e3);
    pc_add(c, ePcR, tTrig, tPb, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, tT, tPb, tTrig, 0), true);
    pc_add(c, ePcR, tT, 0, 0, 4.7e3);

    // the kick into the + input: C73, D56 clamping it, R226 and R225; the conga adds R224
    pc_add(c, ePcC, tT, tA, 0, b->c73);
    pc_add(c, ePcDiode, 0, tA, 0, 0.0);
    pc_add(c, ePcR, tA, tB, 0, 22e3);
    pc_add(c, ePcR, tB, 0, 0, b->r225);
    v->el[eTmR224]   = pc_add(c, ePcR, tB, 0, 0, OPEN_R);

    // the bridged T; the tom switches a second capacitor beside Cb (and on the mid, one beside Ca)
    v->el[eTmCa]     = pc_add(c, ePcC, tV, tM, 0, b->ca);
    v->el[eTmCb]     = pc_add(c, ePcC, tM, tO, 0, b->cb);
    v->el[eTmCb2]    = pc_add(c, ePcC, tM, tO, 0, b->cb2);
    v->el[eTmCa2]    = (b->ca2 > 0.0) ? pc_add(c, ePcC, tV, tM, 0, b->ca2) : -1;
    v->el[eTmRf]     = pc_add(c, ePcR, tO, tV, 0, 820e3);
    pc_add(c, ePcOpamp, tB, tV, tO, OPAMP_SAT_V);

    // its centre leg: R231 to Tuning's wiper, the pot to ground, and the germanium pair from the pot's far end
    v->el[eTmR231]   = pc_add(c, ePcR, tM, tW, 0, TOM_R231);
    v->el[eTmVrLow]  = pc_add(c, ePcR, tW, 0, 0, TOM_VR / 2.0);
    v->el[eTmVrHigh] = pc_add(c, ePcR, tW, tP1, 0, TOM_VR / 2.0);
    germanium(c, pc_add(c, ePcDiode, tM, tP1, 0, 0.0));
    germanium(c, pc_add(c, ePcDiode, tP1, tM, 0, 0.0));

    // IC15b inverts the output, and R230 feeds it back into the centre
    pc_add(c, ePcR, tO, tInvM, 0, 33e3);
    pc_add(c, ePcR, tInvM, tInv, 0, 33e3);
    pc_add(c, ePcOpamp, 0, tInvM, tInv, OPAMP_SAT_V);
    v->el[eTmR230]   = pc_add(c, ePcR, tInv, tM, 0, 820e3);

    // the pink noise, IC24b's low-pass of the white (R133, C32, R132, C33)
    pc_add(c, ePcR, tWN, tX, 0, 22e3);
    pc_add(c, ePcC, tX, tPN, 0, 0.039e-6);
    pc_add(c, ePcR, tX, tP24, 0, 22e3);
    pc_add(c, ePcC, tP24, 0, 0, 0.018e-6);
    pc_add(c, ePcOpamp, tP24, tPN, tPN, OPAMP_SAT_V);

    // the tom's noise: D55 holds the trig on C72, which opens Q52 through R218; the pink noise rides on its base
    pc_add(c, ePcR, tT, tD55, 0, 4.7e3);
    pc_add(c, ePcDiode, tD55, tE, 0, 0.0);
    pc_add(c, ePcC, tE, 0, 0, b->c72);
    pc_add(c, ePcR, tE, tF, 0, 2.2e6);
    pc_add(c, ePcC, tF, tG, 0, 0.047e-6);
    pc_add(c, ePcR, tPN, tG, 0, 15e3);
    pc_add(c, ePcR, tG, 0, 0, 3.3e3);
    pc_add(c, ePcR, tF, tQ52b, 0, 33e3);
    transistor(c, pc_add(c, ePcNpn, tQ52c, tQ52b, 0, 0), false);
    pc_add(c, ePcR, tB4, tQ52c, 0, 4.7e3);
    pc_add(c, ePcC, tQ52c, tH, 0, b->c74);
    pc_add(c, ePcR, tH, 0, 0, 22e3);
    pc_add(c, ePcR, tH, tK, 0, 22e3);
    pc_add(c, ePcC, tK, 0, 0, b->c75);
    v->el[eTmNoiseOn]  = pc_add(c, ePcR, tK, tNoise, 0, SHUT_R);   // the conga grounds the noise's resistor instead
    v->el[eTmNoiseOff] = pc_add(c, ePcR, tNoise, 0, 0, OPEN_R);

    // the mixer (IC13b on the low tom), LEVEL at full, and the jack into the mix
    v->el[eTmR233]     = pc_add(c, ePcR, tInv, tS, 0, 100e3);
    pc_add(c, ePcR, tNoise, tS, 0, 100e3);
    pc_add(c, ePcC, tS, tMixM, 0, b->c81);
    pc_add(c, ePcR, tMixP, 0, 0, 47e3);
    pc_add(c, ePcOpamp, tMixP, tMixM, tMixO, OPAMP_SAT_V);
    pc_add(c, ePcR, tMixM, tMixO, 0, 470e3);
    pc_add(c, ePcC, tMixM, tMixO, 0, 0.001e-6);
    pc_add(c, ePcR, tMixM, tC82, 0, 100e3);
    pc_add(c, ePcC, tC82, tMixO, 0, 33e-6);
    pc_add(c, ePcR, tMixO, tJack, 0, 1e3);
    pc_add(c, ePcR, tJack, 0, 0, 33e3);
}

static void tom_values(tTr808Circuit * c, int which) {   // notes §13
    tTcVoice *        v     = &c->tom[which];
    const tTomBoard * b     = &kTomBoard[which];
    const double *    r     = &c->ratio[eTcLtC76 + 3 * which];
    double            x     = c->tomTune[which];
    double            decay = c->tomDecay[which];
    double            off   = v->conga ? 1e-15 : 1.0;

    pc_set(&v->c, v->el[eTmCa], b->ca * r[0]);
    pc_set(&v->c, v->el[eTmCb], b->cb * r[1]);
    pc_set(&v->c, v->el[eTmRf], 820e3 * r[2] * decay);   // notes §13: Decay lengthens the T, its centre leg keeps the pitch
    pc_set(&v->c, v->el[eTmCb2], b->cb2 * off);

    if (v->el[eTmCa2] >= 0) {
        pc_set(&v->c, v->el[eTmCa2], b->ca2 * off);
    }
    pc_set(&v->c, v->el[eTmR224], v->conga ? b->r224 : OPEN_R);
    pc_set(&v->c, v->el[eTmNoiseOn], v->conga ? OPEN_R : SHUT_R);
    pc_set(&v->c, v->el[eTmNoiseOff], v->conga ? SHUT_R : OPEN_R);
    pc_set(&v->c, v->el[eTmR233], 100e3 * fmin(decay, 1.0)); // notes §13: a shorter T rings quieter
    pc_set(&v->c, v->el[eTmR231], TOM_R231 / decay);
    pc_set(&v->c, v->el[eTmR230], 820e3 * decay);            // notes §13: the undamping scaled with it, or it runs away
    pc_set(&v->c, v->el[eTmVrLow], fmax(TOM_VR * (1.0 - x) / decay, 1.0));
    pc_set(&v->c, v->el[eTmVrHigh], fmax(TOM_VR * x / decay, 1.0));
    v->awake = true;
}

// ---- The rim shot - notes §16 -----------------------------------------------------------------------------------

enum {   // notes §16: the rim shot's nodes, service notes p.9 (the claves' parts are left out)
    rTrig = 1,
    rData,
    rQ59b,
    rQ59c,
    rQ60b,
    rT,
    rQ61b,
    rG,
    rD61k,
    rE1,
    rD63a,
    rE,
    rQ62b,
    rVca,
    rHp,
    rQ63b,
    rE63,
    rRs,
    rC111,
    rD62k,
    rP21,
    rV21,
    rM21,
    rO21,
    rC114,
    rD64k,
    rP20,
    rV20,
    rM20,
    rO20,
    rN20b,
    rO20b,
    rN19,
    rS19,
    rP19,
    rO19,
    rC126,
    rJack,
    rB7,
    rNB7,
    rRsNodes
};

enum {   // the rim shot's elements a part or the mute moves
    eRsC116,
    eRsC115,
    eRsR316,
    eRsR315,
    eRsJ74
};

#define RS_OUT      (0.505)       // notes §5
#define J74_VTO     (-0.9)        // notes §16: 2SK30A-Y
#define J74_BETA    (2.5e-3)

static const double kRsBoard[4] = {4.7e-9, 4.7e-9, 1e6, 5.6e3};   // C116, C115, R316, R315

static void rs_build(tTcVoice * v, double rate) {   // notes §16: the rim shot, service notes p.9
    tPcCircuit * c = &v->c;

    pc_init(c, rRsNodes, rate);
    pc_input(c, pc_add(c, ePcV, rTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, rData, 0, 0, 0.0), 1);
    pc_add(c, ePcV, rB7, 0, 0, B2_V);
    pc_add(c, ePcV, rNB7, 0, 0, -B2_V);

    // the gate (R297-R300)
    pc_add(c, ePcR, rData, rQ59b, 0, 22e3);
    pc_add(c, ePcR, rQ59b, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, rQ59c, rQ59b, 0, 0), false);
    pc_add(c, ePcR, rQ60b, rQ59c, 0, 10e3);
    pc_add(c, ePcR, rTrig, rQ60b, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, rT, rQ60b, rTrig, 0), true);
    pc_add(c, ePcR, rT, 0, 0, 22e3);

    // the output's mute: Q61 pulls Q74's gate to -15 V on a trigger, and C113 lets it back up
    pc_add(c, ePcC, rT, rQ61b, 0, 0.022e-6);
    pc_add(c, ePcR, rQ61b, rNB7, 0, 47e3);
    transistor(c, pc_add(c, ePcNpn, rG, rQ61b, rNB7, 0), false);
    pc_add(c, ePcR, rG, 0, 0, 1e6);
    pc_add(c, ePcC, rG, 0, 0, 0.047e-6);
    pc_add(c, ePcR, rG, rO19, 0, 470e3);

    // the envelope on C24, which Q62 chops with the resonators' sum, then Q63's high-pass
    pc_add(c, ePcDiode, rT, rD61k, 0, 0.0);
    pc_add(c, ePcR, rD61k, rE1, 0, 1e3);
    pc_add(c, ePcC, rE1, 0, 0, 0.47e-6);
    pc_add(c, ePcR, rE1, rD63a, 0, 10e3);
    pc_add(c, ePcDiode, rD63a, rE, 0, 0.0);
    transistor(c, pc_add(c, ePcNpn, rE, rQ62b, 0, 0), false);
    pc_add(c, ePcR, rB7, rQ62b, 0, 2.2e6);
    pc_add(c, ePcC, rQ62b, rVca, 0, 10e-6);
    pc_add(c, ePcC, rE, rHp, 0, 0.0047e-6);
    pc_add(c, ePcC, rHp, rQ63b, 0, 0.0047e-6);
    pc_add(c, ePcR, rHp, rE63, 0, 10e3);
    pc_add(c, ePcR, rQ63b, 0, 0, 330e3);
    transistor(c, pc_add(c, ePcNpn, rB7, rQ63b, rE63, 0), false);
    pc_add(c, ePcR, rE63, rNB7, 0, 22e3);
    pc_add(c, ePcR, rE63, rRs, 0, 150e3);   // R324, unprinted

    // IC21's bridged T, about 455 Hz
    pc_add(c, ePcC, rT, rC111, 0, 0.01e-6);
    pc_add(c, ePcR, rC111, 0, 0, 100e3);
    pc_add(c, ePcDiode, rC111, rD62k, 0, 0.0);
    pc_add(c, ePcR, rD62k, rP21, 0, 47e3);
    pc_add(c, ePcR, rP21, 0, 0, 10e3);
    pc_add(c, ePcOpamp, rP21, rV21, rO21, OPAMP_SAT_V);
    v->el[eRsC116] = pc_add(c, ePcC, rV21, rM21, 0, kRsBoard[0]);
    v->el[eRsC115] = pc_add(c, ePcC, rM21, rO21, 0, kRsBoard[1]);
    v->el[eRsR316] = pc_add(c, ePcR, rV21, rO21, 0, kRsBoard[2]);
    v->el[eRsR315] = pc_add(c, ePcR, rM21, 0, 0, kRsBoard[3]);
    pc_add(c, ePcR, rO21, rVca, 0, 220e3);
    pc_add(c, ePcR, rVca, 0, 0, 10e3);

    // IC20a's bridged T, about 1.7 kHz with C118, and IC20b inverting it
    pc_add(c, ePcC, rT, rC114, 0, 0.001e-6);
    pc_add(c, ePcR, rC114, 0, 0, 22e3);
    pc_add(c, ePcDiode, rC114, rD64k, 0, 0.0);
    pc_add(c, ePcR, rD64k, rP20, 0, 33e3);
    pc_add(c, ePcR, rP20, 0, 0, 10e3);
    pc_add(c, ePcOpamp, rP20, rV20, rO20, OPAMP_SAT_V);
    pc_add(c, ePcC, rV20, rM20, 0, 0.0022e-6);
    pc_add(c, ePcC, rM20, rO20, 0, 0.0022e-6);
    pc_add(c, ePcC, rM20, rO20, 0, 0.0022e-6);
    pc_add(c, ePcR, rM20, 0, 0, 1e3);
    pc_add(c, ePcR, rV20, rO20, 0, 820e3);
    pc_add(c, ePcR, rO20, rN20b, 0, 33e3);
    pc_add(c, ePcR, rN20b, rO20b, 0, 33e3);
    pc_add(c, ePcOpamp, 0, rN20b, rO20b, OPAMP_SAT_V);
    pc_add(c, ePcR, rO20b, rVca, 0, 22e3);

    // IC19a with LEVEL (VR16, at full) in its feedback, Q74 across it, and the jack into the mix
    pc_add(c, ePcC, rRs, rN19, 0, 0.01e-6);
    pc_add(c, ePcR, rN19, rS19, 0, 10e3);
    pc_add(c, ePcR, rP19, 0, 0, 47e3);
    pc_add(c, ePcOpamp, rP19, rS19, rO19, OPAMP_SAT_V);
    pc_add(c, ePcR, rS19, rO19, 0, 470e3);
    pc_add(c, ePcC, rS19, rO19, 0, 22e-12);
    pc_add(c, ePcC, rS19, rC126, 0, 33e-6);
    pc_add(c, ePcR, rC126, rO19, 0, 100e3);
    v->el[eRsJ74] = pc_add(c, ePcG, rC126, rO19, 0, 0.0);
    pc_add(c, ePcR, rO19, rJack, 0, 1e3);
    pc_add(c, ePcR, rJack, 0, 0, 33e3);
}

static void rs_values(tTr808Circuit * c) {   // notes §16
    tTcVoice *     v = &c->rs;
    const double * r = &c->ratio[eTcRsC116];

    pc_set(&v->c, v->el[eRsC116], kRsBoard[0] * r[0]);
    pc_set(&v->c, v->el[eRsC115], kRsBoard[1] * r[1]);
    pc_set(&v->c, v->el[eRsR316], kRsBoard[2] * r[2] * c->rsDecay);
    pc_set(&v->c, v->el[eRsR315], kRsBoard[3] * r[3]);
    v->awake = true;
}

static void rs_mute(tTcVoice * v) {   // notes §16: Q74 as a channel conductance, from its gate a sample late
    double vgs = pc_node(&v->c, rG) - fmin(pc_node(&v->c, rC126), pc_node(&v->c, rO19));

    pc_conduct(&v->c, v->el[eRsJ74], 2.0 * J74_BETA * fmax(vgs - J74_VTO, 0.0));
}

// ---- The hand clap - notes §17 -----------------------------------------------------------------------------------

enum {   // notes §17: the clap's envelope, service notes p.9: the gate, IC23's four comparators, Q73 and the exponential pair
    eTrig = 1,
    eData,
    eQ28b,
    eQ28c,
    eQ29b,
    eT,
    eB8,
    eNB8,
    eQ69e,
    eC143,
    eTmW,
    eQ71b,
    eN8,
    eNa,
    eNb,
    eO14,
    eO1,
    eN4,
    eC141,
    eO13,
    eC144,
    eN5,
    eO2,
    eQ73b,
    eQ73c,
    eQ72b,
    eE7,
    eQ72c,
    eP1,
    eQ,
    eCpEnvNodes
};

enum {   // notes §17: the clap's sound: the gate again, Q69/Q70's reverb, IC21b's band-pass, the OTA's output and IC19b
    bTrig = 1,
    bData,
    bQ28b,
    bQ28c,
    bQ29b,
    bT,
    bB8,
    bNB8,
    bN8,
    bQ69e,
    bC139,
    bC138,
    bQ70b,
    bQ70e,
    bQ70c,
    bC152,
    bNoise,
    bN21,
    bN6,
    bO21,
    bN346,
    bC136,
    bP2,
    bBuf,
    bC150,
    bS19,
    bP19,
    bO19,
    bC145,
    bJack,
    bCpNodes
};

#define CP_OUT        (0.1360)    // notes §5
#define CMP_ON_S      (0.02)      // notes §17: AN6912, an open collector at 0.15-0.2 V
#define CMP_VCM       (-1.5)      // its inputs' top
#define CMP_VOS       (-2e-3)
#define CMP_VG        (0.5e-3)
#define OTA_LOAD_R    (82e3)                                                                                 // R383
#define OTA_VT        (0.02585)
#define CP_C140       (0.027e-6)                                                                             // notes §17: printed .0027, the notes' 30 ms pulse
#define CP_C144       (0.40e-6)                                                                              // notes §17: the electrolytic, 0.47 printed
#define CP_TM3        (0.65)                                                                                 // notes §17: the notes' calibration

static void cp_gate(tPcCircuit * c, int trig, int data, int b29, int c28, int b28, int t, int n8, int nb8) { // Q28, Q29 and R360/R361
    pc_add(c, ePcR, data, b28, 0, 22e3);
    pc_add(c, ePcR, b28, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, c28, b28, 0, 0), false);
    pc_add(c, ePcR, b29, c28, 0, 10e3);
    pc_add(c, ePcR, trig, b29, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, t, b29, trig, 0), true);
    pc_add(c, ePcR, t, n8, 0, 27e3);
    pc_add(c, ePcR, n8, nb8, 0, 22e3);
}

static void cp_build(tTr808Circuit * cc, double rate) {   // notes §17: the clap, service notes p.9
    tPcCircuit * c = &cc->cpEnv;
    tTcVoice *   v = &cc->cp;

    pc_init(c, eCpEnvNodes, rate);
    pc_input(c, pc_add(c, ePcV, eTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, eData, 0, 0, 0.0), 1);
    pc_add(c, ePcV, eB8, 0, 0, B2_V);
    pc_add(c, ePcV, eNB8, 0, 0, -B2_V);
    cp_gate(c, eTrig, eData, eQ29b, eQ28c, eQ28b, eT, eN8, eNB8);

    // Q69's accent memory, D68 and C143, and TM3's offset, into Q71's base
    transistor(c, pc_add(c, ePcNpn, eB8, eT, eQ69e, 0), false);
    pc_add(c, ePcR, eQ69e, eC143, 0, OPEN_R);   // notes §17: holds the emitter at C143 while both junctions sleep
    pc_add(c, ePcDiode, eQ69e, eC143, 0, 0.0);
    pc_add(c, ePcC, eC143, 0, 0, 1e-6);
    pc_add(c, ePcR, eC143, eQ71b, 0, 330e3);
    cc->cpTm3[0] = pc_add(c, ePcR, 0, eTmW, 0, 5e3);
    cc->cpTm3[1] = pc_add(c, ePcR, eTmW, eNB8, 0, 5e3);
    pc_add(c, ePcR, eTmW, eQ71b, 0, 47e3);
    pc_add(c, ePcR, eQ71b, 0, 0, 2.2e3);

    // IC23: R353, R352, R351 set -5 V and -10 V; each output an open collector to -15 V
    pc_add(c, ePcR, 0, eNa, 0, 4.7e3);
    pc_add(c, ePcR, eNa, eNb, 0, 4.7e3);
    pc_add(c, ePcR, eNb, eNB8, 0, 4.7e3);
    cc->cpCmp[0] = pc_add(c, ePcG, eO14, eNB8, 0, 0.0);       // C: 9+ -10 V, 8- the trig
    pc_add(c, ePcR, eO14, 0, 0, 1e6);
    cc->cpC140   = pc_add(c, ePcC, eO14, 0, 0, CP_C140);
    cc->cpCmp[1] = pc_add(c, ePcG, eO1, eNB8, 0, 0.0);        // B: 7+ C's output, 6- -5 V: the window
    pc_add(c, ePcR, eO1, eN4, 0, 2.7e3);
    pc_add(c, ePcR, eN4, 0, 0, 5.6e3);
    pc_add(c, ePcC, eO1, eC141, 0, 0.001e-6);
    pc_add(c, ePcDiode, eNB8, eC141, 0, 0.0);
    cc->cpCmp[2] = pc_add(c, ePcG, eO13, eNB8, 0, CMP_ON_S);  // A: 11+ -5 V, 10- the window
    pc_add(c, ePcR, eO13, 0, 0, 82e3);
    pc_add(c, ePcDiode, eO13, eC144, 0, 0.0);
    cc->cpC144   = pc_add(c, ePcC, eC144, 0, 0, CP_C144);
    pc_add(c, ePcR, eC144, eN5, 0, 1e6);
    pc_add(c, ePcC, eN5, eO2, 0, 220e-12);
    cc->cpCmp[3] = pc_add(c, ePcG, eO2, eNB8, 0, CMP_ON_S);   // D: 5+ C144, 4- the window's divider
    pc_add(c, ePcR, eO2, 0, 0, 10e3);

    // Q73 slams C144 to -15 V; R368/R371 take it to Q72
    pc_add(c, ePcR, eO2, eQ73b, 0, 68e3);
    pc_add(c, ePcR, eC141, eQ73b, 0, 68e3);
    transistor(c, pc_add(c, ePcNpn, eQ73c, eQ73b, eNB8, 0), false);
    pc_add(c, ePcR, eQ73c, eC144, 0, 330.0);
    cc->cpR368   = pc_add(c, ePcR, eQ73c, eQ72b, 0, 470e3);
    cc->cpR371   = pc_add(c, ePcR, eQ72b, 0, 0, 15e3);

    // the exponential pair, Q72's collector into IC22's pin 1: a diode and 450 ohm to -15 V
    pc_add(c, ePcR, eB8, eE7, 0, 15e3);
    transistor(c, pc_add(c, ePcPnp, eQ72c, eQ72b, eE7, 0), true);
    transistor(c, pc_add(c, ePcPnp, eNB8, eQ71b, eE7, 0), true);
    pc_add(c, ePcR, eQ72c, eP1, 0, 10e3);
    pc_add(c, ePcR, eP1, eNB8, 0, OPEN_R);   // notes §17: holds the node when Q72 and the diode both sleep
    pc_add(c, ePcDiode, eP1, eQ, 0, 0.0);
    pc_add(c, ePcR, eQ, eNB8, 0, 450.0);

    c            = &v->c;
    pc_init(c, bCpNodes, rate);
    pc_input(c, pc_add(c, ePcV, bTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, bData, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, bNoise, 0, 0, 0.0), 2);
    pc_input(c, pc_add(c, ePcV, bBuf, 0, 0, 0.0), 3);
    pc_add(c, ePcV, bB8, 0, 0, B2_V);
    pc_add(c, ePcV, bNB8, 0, 0, -B2_V);
    cp_gate(c, bTrig, bData, bQ29b, bQ28c, bQ28b, bT, bN8, bNB8);

    // Q69's slow envelope, D69, C139, C138, into Q70's base, with the band-passed noise through C137
    transistor(c, pc_add(c, ePcNpn, bB8, bT, bQ69e, 0), false);
    pc_add(c, ePcR, bQ69e, bC139, 0, OPEN_R);
    pc_add(c, ePcDiode, bQ69e, bC139, 0, 0.0);
    pc_add(c, ePcC, bC139, 0, 0, 0.018e-6);
    pc_add(c, ePcR, bC139, bC138, 0, 1e6);
    pc_add(c, ePcC, bC138, 0, 0, 0.047e-6);
    pc_add(c, ePcR, bC138, bQ70b, 0, 1e6);

    // IC21b's band-pass on the white noise (R332 27k, the late value)
    pc_add(c, ePcR, bNoise, bN21, 0, 27e3);
    pc_add(c, ePcC, bNoise, bN21, 0, 0.0018e-6);
    pc_add(c, ePcR, bN21, 0, 0, 10e3);
    pc_add(c, ePcC, bN21, bO21, 0, 0.0047e-6);
    pc_add(c, ePcC, bN21, bN6, 0, 0.0047e-6);
    pc_add(c, ePcR, bN6, bO21, 0, 100e3);
    pc_add(c, ePcOpamp, 0, bN6, bO21, OPAMP_SAT_V);
    pc_add(c, ePcR, bO21, bN346, 0, 15e3);
    pc_add(c, ePcR, bN346, 0, 0, 680.0);
    pc_add(c, ePcC, bN346, bQ70b, 0, 0.033e-6);

    // Q70, with R200 (10k from its emitter to -15 V, the late boards')
    transistor(c, pc_add(c, ePcNpn, bQ70c, bQ70b, bQ70e, 0), false);
    pc_add(c, ePcR, bQ70e, 0, 0, 330.0);
    pc_add(c, ePcR, bQ70e, bNB8, 0, 10e3);
    pc_add(c, ePcR, bB8, bQ70c, 0, 10e3);
    pc_add(c, ePcC, bQ70c, 0, 0, 0.018e-6);
    pc_add(c, ePcC, bQ70c, bC152, 0, 0.0047e-6);
    pc_add(c, ePcR, bC152, bS19, 0, 47e3);

    // IC22's inputs; its buffered output comes in as a source, C150 and R378 into IC19b
    pc_add(c, ePcC, bO21, bC136, 0, 0.022e-6);
    pc_add(c, ePcR, bC136, bP2, 0, 39e3);
    pc_add(c, ePcR, bP2, 0, 0, 1e3);
    pc_add(c, ePcC, bBuf, bC150, 0, 0.001e-6);
    pc_add(c, ePcR, bC150, bS19, 0, 100e3);

    // IC19b with LEVEL (VR17, at full) and the jack into the mix
    pc_add(c, ePcR, bP19, 0, 0, 47e3);
    pc_add(c, ePcOpamp, bP19, bS19, bO19, OPAMP_SAT_V);
    pc_add(c, ePcR, bS19, bO19, 0, 470e3);
    pc_add(c, ePcC, bS19, bO19, 0, 220e-12);
    pc_add(c, ePcR, bS19, bC145, 0, 100e3);
    pc_add(c, ePcC, bC145, bO19, 0, 33e-6);
    pc_add(c, ePcR, bO19, bJack, 0, 1e3);
    pc_add(c, ePcR, bJack, 0, 0, 33e3);
}

static void cp_values(tTr808Circuit * c) {   // notes §17: TM3, C140 and C144
    double tm3 = CP_TM3;

    pc_set(&c->cpEnv, c->cpTm3[0], fmax(10e3 * tm3, 1.0));
    pc_set(&c->cpEnv, c->cpTm3[1], fmax(10e3 * (1.0 - tm3), 1.0));
    pc_set(&c->cpEnv, c->cpC140, CP_C140);
    pc_set(&c->cpEnv, c->cpC144, CP_C144);
    pc_set(&c->cpEnv, c->cpR368, 470e3 * c->cpDecay);   // the Decay extra: C144's slow fall
    pc_set(&c->cpEnv, c->cpR371, 15e3 * c->cpDecay);
    c->cp.awake = true;
}

static double cmp_in(const tPcCircuit * c, int node) {   // notes §17: above -1.5 V an input reads -1.5 V
    return fmin(pc_node(c, node), CMP_VCM);
}

static void cp_env(tTr808Circuit * c, double trig, double data) {   // notes §17: the comparators a sample late, the envelope, then the OTA
    tPcCircuit * e         = &c->cpEnv;
    const int    pin[4][3] = {{eNb, eN8, 0}, {eO14, eNa, 1}, {eNa, eO1, 2}, {eN5, eN4, 3}};

    for (int i = 0; i < 4; i++) {
        double d = cmp_in(e, pin[i][0]) - cmp_in(e, pin[i][1]) + CMP_VOS;

        pc_conduct(e, c->cpCmp[pin[i][2]], CMP_ON_S * fmin(fmax(0.5 - d / CMP_VG, 0.0), 1.0));
    }

    if ((trig != e->input[0]) || (data != e->input[1])) {
        pc_breakpoint(e);
    }
    e->input[0]      = trig;
    e->input[1]      = data;
    pc_step(e);
    double       iabc      = fmax(pc_node(e, eQ) + B2_V, 0.0) / 450.0;
    double       out       = iabc * tanh(-pc_node(&c->cp.c, bP2) / (2.0 * OTA_VT)) * OTA_LOAD_R;

    c->cp.c.input[2] = c->noiseNow;
    c->cp.c.input[3] = fmin(fmax(out, -OPAMP_SAT_V), OPAMP_SAT_V);
}

// ---- The claves and the maracas - notes §24 ----------------------------------------------------------------------

enum {   // notes §24: the claves, SW11 at CL: the rim shot's gate, its loads on t, IC20 and IC19a
    kTrig = 1,
    kData,
    kQ59b,
    kQ59c,
    kQ60b,
    kT,
    kQ61b,
    kG,
    kD61k,
    kE1,
    kD63a,
    kE,
    kQ62b,
    kVca,
    kC111,
    kD62k,
    kP21,
    kC114,
    kD64k,
    kP20,
    kV20,
    kM20,
    kO20,
    kN20b,
    kO20b,
    kCl,
    kN19,
    kS19,
    kP19,
    kO19,
    kC126,
    kJack,
    kB7,
    kNB7,
    kClNodes
};

#define CL_R313    (500e3)                        // notes §24: the printed 390k oscillates; 500k decays as the notes table

static void cl_build(tTcVoice * v, double rate) { // notes §24: the claves, service notes p.9
    tPcCircuit * c = &v->c;

    pc_init(c, kClNodes, rate);
    pc_input(c, pc_add(c, ePcV, kTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, kData, 0, 0, 0.0), 1);
    pc_add(c, ePcV, kB7, 0, 0, B2_V);
    pc_add(c, ePcV, kNB7, 0, 0, -B2_V);

    pc_add(c, ePcR, kData, kQ59b, 0, 22e3);
    pc_add(c, ePcR, kQ59b, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, kQ59c, kQ59b, 0, 0), false);
    pc_add(c, ePcR, kQ60b, kQ59c, 0, 10e3);
    pc_add(c, ePcR, kTrig, kQ60b, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, kT, kQ60b, kTrig, 0), true);
    pc_add(c, ePcR, kT, 0, 0, 22e3);

    pc_add(c, ePcC, kT, kQ61b, 0, 0.022e-6);
    pc_add(c, ePcR, kQ61b, kNB7, 0, 47e3);
    transistor(c, pc_add(c, ePcNpn, kG, kQ61b, kNB7, 0), false);
    pc_add(c, ePcR, kG, 0, 0, 1e6);
    pc_add(c, ePcC, kG, 0, 0, 0.047e-6);
    pc_add(c, ePcR, kG, kO19, 0, 470e3);

    // the rim shot's envelope and IC21's input still load t; Q62 empties C24 with IC20b's swing
    pc_add(c, ePcDiode, kT, kD61k, 0, 0.0);
    pc_add(c, ePcR, kD61k, kE1, 0, 1e3);
    pc_add(c, ePcC, kE1, 0, 0, 0.47e-6);
    pc_add(c, ePcR, kE1, kD63a, 0, 10e3);
    pc_add(c, ePcDiode, kD63a, kE, 0, 0.0);
    transistor(c, pc_add(c, ePcNpn, kE, kQ62b, 0, 0), false);
    pc_add(c, ePcR, kE, 0, 0, OPEN_R);
    pc_add(c, ePcR, kB7, kQ62b, 0, 2.2e6);
    pc_add(c, ePcC, kQ62b, kVca, 0, 10e-6);
    pc_add(c, ePcR, kVca, 0, 0, 10e3);
    pc_add(c, ePcC, kT, kC111, 0, 0.01e-6);
    pc_add(c, ePcR, kC111, 0, 0, 100e3);
    pc_add(c, ePcDiode, kC111, kD62k, 0, 0.0);
    pc_add(c, ePcR, kD62k, kP21, 0, 47e3);
    pc_add(c, ePcR, kP21, 0, 0, 10e3);

    // IC20a's bridged T without C118, R313 from IC20b into its centre: about 2.5 kHz
    pc_add(c, ePcC, kT, kC114, 0, 0.001e-6);
    pc_add(c, ePcR, kC114, 0, 0, 22e3);
    pc_add(c, ePcDiode, kC114, kD64k, 0, 0.0);
    pc_add(c, ePcR, kD64k, kP20, 0, 33e3);
    pc_add(c, ePcR, kP20, 0, 0, 10e3);
    pc_add(c, ePcOpamp, kP20, kV20, kO20, OPAMP_SAT_V);
    pc_add(c, ePcC, kV20, kM20, 0, 0.0022e-6);
    pc_add(c, ePcC, kM20, kO20, 0, 0.0022e-6);
    pc_add(c, ePcR, kM20, 0, 0, 1e3);
    pc_add(c, ePcR, kV20, kO20, 0, 820e3);
    v->el[1] = pc_add(c, ePcR, kM20, kO20b, 0, CL_R313);
    pc_add(c, ePcR, kO20, kN20b, 0, 33e3);
    pc_add(c, ePcR, kN20b, kO20b, 0, 33e3);
    pc_add(c, ePcOpamp, 0, kN20b, kO20b, OPAMP_SAT_V);
    pc_add(c, ePcR, kO20b, kVca, 0, 22e3);

    // R319 straight into IC19a, with LEVEL (VR16, at full), Q74 across it, and the jack
    pc_add(c, ePcR, kO20b, kCl, 0, 220e3);
    pc_add(c, ePcC, kCl, kN19, 0, 0.01e-6);
    pc_add(c, ePcR, kN19, kS19, 0, 10e3);
    pc_add(c, ePcR, kP19, 0, 0, 47e3);
    pc_add(c, ePcOpamp, kP19, kS19, kO19, OPAMP_SAT_V);
    pc_add(c, ePcR, kS19, kO19, 0, 470e3);
    pc_add(c, ePcC, kS19, kO19, 0, 22e-12);
    pc_add(c, ePcC, kS19, kC126, 0, 33e-6);
    pc_add(c, ePcR, kC126, kO19, 0, 100e3);
    v->el[2] = pc_add(c, ePcG, kC126, kO19, 0, 0.0);
    pc_add(c, ePcR, kO19, kJack, 0, 1e3);
    pc_add(c, ePcR, kJack, 0, 0, 33e3);
}

static void cl_mute(tTcVoice * v) {   // notes §16: Q74, as the rim shot's
    double vgs = pc_node(&v->c, kG) - fmin(pc_node(&v->c, kC126), pc_node(&v->c, kO19));

    pc_conduct(&v->c, v->el[2], 2.0 * J74_BETA * fmax(vgs - J74_VTO, 0.0));
}

enum {   // notes §24: the maracas, SW12 at MA: the clap's gate, Q67/Q66's window, Q65's noise, Q68 and IC19b
    aTrig = 1,
    aData,
    aNoise,
    aQ28b,
    aQ28c,
    aQ29b,
    aT,
    aM1,
    aQ67b,
    aM2,
    aM3,
    aQ66e,
    aX,
    aR335,
    aQ65b,
    aQ65c,
    aY,
    aH,
    aQ68b,
    aE68,
    aC151,
    aS19,
    aP19,
    aO19,
    aC145,
    aJack,
    aB8,
    aNB8,
    aMaNodes
};

static void ma_build(tTcVoice * v, double rate) {   // notes §24: the maracas, service notes p.9
    tPcCircuit * c = &v->c;

    pc_init(c, aMaNodes, rate);
    pc_input(c, pc_add(c, ePcV, aTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, aData, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, aNoise, 0, 0, 0.0), 2);
    pc_add(c, ePcV, aB8, 0, 0, B2_V);
    pc_add(c, ePcV, aNB8, 0, 0, -B2_V);

    pc_add(c, ePcR, aData, aQ28b, 0, 22e3);
    pc_add(c, ePcR, aQ28b, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, aQ28c, aQ28b, 0, 0), false);
    pc_add(c, ePcR, aQ29b, aQ28c, 0, 10e3);
    pc_add(c, ePcR, aTrig, aQ29b, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, aT, aQ29b, aTrig, 0), true);
    pc_add(c, ePcR, aT, 0, 0, OPEN_R);   // notes §24: holds the gate's output while Q29 and D67 sleep

    // the window: C135 and R345 hold Q67 on, C134 holds Q66 off until it lets go
    pc_add(c, ePcDiode, aT, aM1, 0, 0.0);
    pc_add(c, ePcC, aM1, 0, 0, 0.1e-6);
    pc_add(c, ePcR, aM1, 0, 0, 150e3);
    pc_add(c, ePcR, aM1, aQ67b, 0, 220e3);
    transistor(c, pc_add(c, ePcNpn, aM2, aQ67b, 0, 0), false);
    pc_add(c, ePcR, aB8, aM2, 0, 100e3);
    pc_add(c, ePcR, aM2, aM3, 0, 470e3);
    pc_add(c, ePcDiode, aM2, aM3, 0, 0.0);
    pc_add(c, ePcC, aM3, 0, 0, 0.033e-6);
    transistor(c, pc_add(c, ePcPnp, 0, aM3, aQ66e, 0), true);
    pc_add(c, ePcR, aQ66e, aX, 0, 10e3);

    // Q65's noise-driven current through D65 into the window
    pc_add(c, ePcR, aNoise, aR335, 0, 6.8e3);
    pc_add(c, ePcC, aR335, aQ65b, 0, 0.047e-6);
    pc_add(c, ePcR, aQ65b, 0, 0, 1e6);
    transistor(c, pc_add(c, ePcPnp, aQ65c, aQ65b, aB8, 0), true);
    pc_add(c, ePcR, aQ65c, 0, 0, OPEN_R);
    pc_add(c, ePcDiode, aQ65c, aX, 0, 0.0);
    pc_add(c, ePcR, aX, 0, 0, OPEN_R);

    // C131/R338, then Q68's bootstrapped high-pass, about 10.6 kHz
    pc_add(c, ePcC, aX, aY, 0, 0.01e-6);
    pc_add(c, ePcR, aY, 0, 0, 15e3);
    pc_add(c, ePcC, aY, aH, 0, 0.001e-6);
    pc_add(c, ePcR, aH, aE68, 0, 3.3e3);
    pc_add(c, ePcC, aH, aQ68b, 0, 0.001e-6);
    pc_add(c, ePcR, aQ68b, 0, 0, 68e3);
    transistor(c, pc_add(c, ePcNpn, aB8, aQ68b, aE68, 0), false);
    pc_add(c, ePcR, aE68, aNB8, 0, 22e3);
    pc_add(c, ePcC, aE68, aC151, 0, 0.01e-6);
    pc_add(c, ePcR, aC151, aS19, 0, 100e3);

    // IC19b with LEVEL (VR17, at full) and the jack, as the clap's
    pc_add(c, ePcR, aP19, 0, 0, 47e3);
    pc_add(c, ePcOpamp, aP19, aS19, aO19, OPAMP_SAT_V);
    pc_add(c, ePcR, aS19, aO19, 0, 470e3);
    pc_add(c, ePcC, aS19, aO19, 0, 220e-12);
    pc_add(c, ePcR, aS19, aC145, 0, 100e3);
    pc_add(c, ePcC, aC145, aO19, 0, 33e-6);
    pc_add(c, ePcR, aO19, aJack, 0, 1e3);
    pc_add(c, ePcR, aJack, 0, 0, 33e3);
}

// ---- The cowbell - notes §20 ------------------------------------------------------------------------------------

enum {   // notes §20: the cowbell's nodes, service notes p.13
    wTrig = 1,
    wData,
    wO1,
    wO2,
    wB1,
    wP2,
    wD1,
    wN2,
    wNt,
    wQ1b,
    wQ1c,
    wQ5b,
    wQ5c,
    wD2,
    wEnv,
    wC34,
    wSq1,
    wQ15b,
    wQ15c,
    wQ15e,
    wSq2,
    wQ14b,
    wQ14c,
    wQ14e,
    wV1,
    wV2,
    wC30,
    wC31,
    wP,
    wN2b,
    wBp,
    wC75,
    wLv,
    wP6,
    wO6,
    wJack,
    wCbNodes
};

#define CB_OUT       (0.1377)                     // notes §5
#define NTRIG_SAT    (12.8)                       // notes §20: IC2a's swing on B1
#define OSC_V        (4.7)                        // notes §20: IC1's squares
#define OSC_DUTY     (0.48)
#define OSC_K        (0.483)                      // a period over RC, at the HD14584's typical thresholds
#define CB_TM1       (24.1e3)                     // notes §20: trimmed for 1.85 ms
#define CB_TM2       (43.8e3)                     // and 1.25 ms

static void cb_build(tTcVoice * v, double rate) { // notes §20: the cowbell, service notes p.13
    tPcCircuit * c = &v->c;

    pc_init(c, wCbNodes, rate);
    pc_input(c, pc_add(c, ePcV, wTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, wData, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, wO1, 0, 0, 0.0), 2);
    pc_input(c, pc_add(c, ePcV, wO2, 0, 0, 0.0), 3);
    pc_add(c, ePcV, wB1, 0, 0, B2_V);

    // IC2a narrows the common trig (R18-R23, D1)
    pc_add(c, ePcR, wTrig, wP2, 0, 100e3);
    pc_add(c, ePcR, wTrig, wD1, 0, 3.3e3);
    pc_add(c, ePcDiode, wD1, 0, 0, 0.0);
    pc_add(c, ePcR, wD1, wP2, 0, 15e3);
    pc_add(c, ePcR, wP2, 0, 0, 3.3e3);
    pc_add(c, ePcR, wN2, 0, 0, 3.3e3);
    pc_add(c, ePcR, wN2, wNt, 0, 100e3);
    pc_add(c, ePcOpamp, wP2, wN2, wNt, NTRIG_SAT);

    // the gate, Q1 and Q5 on the narrowed trig, into C9 through R122 and D2; R82 and C34 across it
    pc_add(c, ePcR, wData, wQ1b, 0, 22e3);
    pc_add(c, ePcR, wQ1b, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, wQ1c, wQ1b, 0, 0), false);
    pc_add(c, ePcR, wQ1c, wQ5b, 0, 22e3);
    pc_add(c, ePcR, wNt, wQ5b, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, wQ5c, wQ5b, wNt, 0), true);
    pc_add(c, ePcR, wQ5c, wD2, 0, 1e3);
    pc_add(c, ePcDiode, wD2, wEnv, 0, 0.0);
    pc_add(c, ePcC, wEnv, 0, 0, 0.47e-6);
    pc_add(c, ePcR, wEnv, wC34, 0, 33e3);
    pc_add(c, ePcC, wC34, 0, 0, 1e-6);

    // the two swing VCAs: each square through 33k / 2.2k and 10u into a transistor's base
    pc_add(c, ePcR, wO1, wSq1, 0, 33e3);
    pc_add(c, ePcR, wSq1, 0, 0, 2.2e3);
    pc_add(c, ePcC, wSq1, wQ15b, 0, 10e-6);
    pc_add(c, ePcR, wB1, wQ15b, 0, 470e3);
    transistor(c, pc_add(c, ePcNpn, wQ15c, wQ15b, wQ15e, 0), false);
    pc_add(c, ePcR, wQ15e, 0, 0, 100.0);
    pc_add(c, ePcR, wO2, wSq2, 0, 33e3);
    pc_add(c, ePcR, wSq2, 0, 0, 2.2e3);
    pc_add(c, ePcC, wSq2, wQ14b, 0, 10e-6);
    pc_add(c, ePcR, wB1, wQ14b, 0, 470e3);
    transistor(c, pc_add(c, ePcNpn, wQ14c, wQ14b, wQ14e, 0), false);
    pc_add(c, ePcR, wQ14e, 0, 0, 100.0);
    pc_add(c, ePcR, wEnv, wV1, 0, 100e3);
    pc_add(c, ePcDiode, wV1, wQ15c, 0, 0.0);
    pc_add(c, ePcR, wEnv, wV2, 0, 100e3);
    pc_add(c, ePcDiode, wV2, wQ14c, 0, 0.0);

    // IC2b's band-pass
    pc_add(c, ePcR, wV1, wC30, 0, 10e3);
    v->el[0] = pc_add(c, ePcC, wC30, wP, 0, 2.2e-9);
    pc_add(c, ePcR, wV2, wC31, 0, 10e3);
    v->el[1] = pc_add(c, ePcC, wC31, wP, 0, 2.2e-9);
    pc_add(c, ePcR, wP, 0, 0, 2.2e3);
    v->el[2] = pc_add(c, ePcC, wP, wBp, 0, 3.3e-9);
    v->el[3] = pc_add(c, ePcC, wP, wN2b, 0, 0.01e-6);
    pc_add(c, ePcR, wN2b, wBp, 0, 470e3);
    pc_add(c, ePcOpamp, 0, wN2b, wBp, OPAMP_SAT_V);

    // LEVEL (VR5 5k A, at full) before IC6a's follower, R163 and the mix's 47k
    pc_add(c, ePcC, wBp, wC75, 0, 1e-6);
    pc_add(c, ePcR, wC75, wLv, 0, 8.2e3);
    pc_add(c, ePcR, wLv, 0, 0, 5e3);
    pc_add(c, ePcC, wLv, wP6, 0, 0.022e-6);
    pc_add(c, ePcR, wP6, 0, 0, 22e3);
    pc_add(c, ePcOpamp, wP6, wO6, wO6, OPAMP_SAT_V);
    pc_add(c, ePcR, wO6, wJack, 0, 1e3);
    pc_add(c, ePcR, wJack, 0, 0, 47e3);
}

static double osc_hz(const tTr808Circuit * c, int which) {   // notes §20: T = 0.483 R C
    const double * r = &c->ratio[eTcCbC6];

    return (which == 0) ? c->cbTune[0] / (OSC_K * (CB_TM1 + 150e3 * r[1]) * 22e-9 * r[0])
           : c->cbTune[1] / (OSC_K * (CB_TM2 + 100e3 * r[3]) * 18e-9 * r[2]);
}

static double blep(double t, double dt) {   // notes §20: the step's correction, two samples wide
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0;
    }

    if (t > 1.0 - dt) {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

static double osc_square(double * phase, double hz, double rate) {   // notes §20: high while C charges
    double dt = hz / rate, p = *phase, x = (p < OSC_DUTY) ? 1.0 : 0.0, q = p - OSC_DUTY;

    x     += 0.5 * blep(p, dt);
    x     -= 0.5 * blep((q < 0.0) ? q + 1.0 : q, dt);
    p     += dt;
    *phase = p - floor(p);
    return OSC_V * x;
}

static void cb_settle(tTr808Circuit * c) {   // notes §20: C32 and C33 to where the squares leave them
    tTcVoice * v = &c->cb;

    pc_dc(&v->c);

    for (int i = 0; i < (int)(2.0 * c->rate); i++) {
        v->c.input[2] = osc_square(&c->cbPhase[0], osc_hz(c, 0), c->rate);
        v->c.input[3] = osc_square(&c->cbPhase[1], osc_hz(c, 1), c->rate);
        pc_step(&v->c);
    }
}

// ---- The metal voices: the cymbal and the hats - notes §21-§23 --------------------------------------------------

enum {   // notes §21: IC3's band-passes, fed the six squares' mix
    mSrc = 1,
    mMix,
    mC11,
    mN3b,
    mM3b,
    mHi,
    mC10,
    mN3a,
    mM3a,
    mLo,
    mNodes
};

#define METAL_GAIN      (1e3 / 21e3) // notes §21: six 120k into R53 1k, as one source behind 20k || 1k
#define METAL_R         (1e3 * 20e3 / 21e3)
#define METAL_TOL       (1e-4)       // notes §21: the swing VCAs' Newton tolerance
#define PART_QUIET_V    (1e-4)       // notes §21: a VCA block's output this quiet
#define PART_QUIET_S    (5e-3)       // this long stops being solved
#define METAL_WAKE      (480)        // samples run on a wake, for IC3's bands
#define CY_OUT          (0.0974)     // notes §5
#define OH_OUT          (0.0646)
#define CH_OUT          (0.0827)

static void metal_build(tTcMetal * m, double rate) {   // notes §21: service notes p.13, IC3
    tPcCircuit * c = &m->c;

    pc_init(c, mNodes, rate);
    pc_input(c, pc_add(c, ePcV, mSrc, 0, 0, 0.0), 0);
    pc_add(c, ePcR, mSrc, mMix, 0, METAL_R);
    pc_add(c, ePcC, mMix, mC11, 0, 0.001e-6);   // IC3b, the high band
    pc_add(c, ePcR, mC11, mN3b, 0, 22e3);
    pc_add(c, ePcC, mN3b, mM3b, 0, 0.0033e-6);
    pc_add(c, ePcC, mM3b, mHi, 0, 0.0033e-6);
    pc_add(c, ePcR, mM3b, 0, 0, 560.0);
    pc_add(c, ePcR, mN3b, mHi, 0, 82e3);
    pc_add(c, ePcOpamp, 0, mN3b, mHi, OPAMP_SAT_V);
    pc_add(c, ePcC, mMix, mC10, 0, 0.0033e-6);  // IC3a, the low band
    pc_add(c, ePcR, mC10, mN3a, 0, 33e3);
    pc_add(c, ePcC, mN3a, mM3a, 0, 0.0068e-6);
    pc_add(c, ePcC, mM3a, mLo, 0, 0.0068e-6);
    pc_add(c, ePcR, mM3a, 0, 0, 560.0);
    pc_add(c, ePcR, mN3a, mLo, 0, 82e3);
    pc_add(c, ePcOpamp, 0, mN3a, mLo, OPAMP_SAT_V);

    for (int i = 0; i < 6; i++) {
        m->phase[i] = 0.17 * i;
    }
}

static double metal_hz(const tTr808Circuit * c, int i) {   // notes §21: o1 and o2 are the cowbell's, without CB Tune
    static const double kRc[4] = {220e3 * 0.018e-6, 680e3 * 0.01e-6, 560e3 * 0.01e-6, 560e3 * 0.018e-6};
    const double *      r      = &c->ratio[eTcCbC6];

    return (i == 0) ? 1.0 / (OSC_K * (CB_TM1 + 150e3 * r[1]) * 22e-9 * r[0])
           : ((i == 1) ? 1.0 / (OSC_K * (CB_TM2 + 100e3 * r[3]) * 18e-9 * r[2]) : 1.0 / (OSC_K * kRc[i - 2]));
}

static void part_step(tTr808Circuit * c, int k, tPcCircuit * p, int node) {   // notes §21: solved until its output stays quiet
    if (c->partOn[k]) {
        pc_step(p);
        c->partQuiet[k] = (fabs(pc_node(p, node)) < PART_QUIET_V) ? c->partQuiet[k] + p->dt : 0.0;
        c->partOn[k]    = (c->partQuiet[k] < PART_QUIET_S);
    }
}

static void metal_step(tTr808Circuit * c, tTcMetal * m) {
    double sum = 0.0;

    for (int i = 0; i < 6; i++) {
        sum += osc_square(&m->phase[i], metal_hz(c, i), c->rate);
    }

    m->c.input[0] = METAL_GAIN * sum / 6.0;
    pc_step(&m->c);
}

static void in_node(tPcCircuit * c, int node, int input) {   // a node another circuit sets, a sample late where it loops
    pc_input(c, pc_add(c, ePcV, node, 0, 0, 0.0), input);
}

static void ntrig(tPcCircuit * c, int trig, int p2, int d1, int n2, int nt) {   // notes §20: IC2a
    pc_add(c, ePcR, trig, p2, 0, 100e3);
    pc_add(c, ePcR, trig, d1, 0, 3.3e3);
    pc_add(c, ePcDiode, d1, 0, 0, 0.0);
    pc_add(c, ePcR, d1, p2, 0, 15e3);
    pc_add(c, ePcR, p2, 0, 0, 3.3e3);
    pc_add(c, ePcR, n2, 0, 0, 3.3e3);
    pc_add(c, ePcR, n2, nt, 0, 100e3);
    pc_add(c, ePcOpamp, p2, n2, nt, NTRIG_SAT);
}

static void metal_gate(tPcCircuit * c, int data, int nt, int nb, int nc, int pb, int pc) {   // notes §21: Q2-Q4, Q6-Q8
    pc_add(c, ePcR, data, nb, 0, 22e3);
    pc_add(c, ePcR, nb, 0, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, nc, nb, 0, 0), false);
    pc_add(c, ePcR, nc, pb, 0, 22e3);
    pc_add(c, ePcR, nt, pb, 0, 4.7e3);
    transistor(c, pc_add(c, ePcPnp, pc, pb, nt, 0), true);
}

static void swing_vca(tPcCircuit * c, int band, int b, int base, int mid, int col, int em) {   // notes §21: 0.022u, 1M + 1M, 100
    pc_add(c, ePcC, band, base, 0, 0.022e-6);
    pc_add(c, ePcR, b, mid, 0, 1e6);
    pc_add(c, ePcR, mid, base, 0, 1e6);
    transistor(c, pc_add(c, ePcNpn, col, base, em, 0), false);
    pc_add(c, ePcR, em, 0, 0, 100.0);
}

enum {   // notes §22: the cymbal's envelopes
    yeTrig = 1,
    yeData,
    yeB1n,
    yeB2n,
    yeL0,
    yeB1,
    yeP2,
    yeD1,
    yeN2,
    yeNt,
    yeQ2b,
    yeQ2c,
    yeQ6b,
    yeQ6c,
    yeQ19b,
    yeC35,
    yeQ19c,
    yeE0,
    yeA1,
    yeC37,
    yeA2,
    yeC39,
    yeC41,
    yeVr2,
    yeE20,
    yeJ,
    yeC45,
    yeNodes
};

enum {   // the high band's VCA and IC5a
    yhA1 = 1,
    yhHi,
    yhB1,
    yhB1n,
    yhQc,
    yhQb,
    yhR,
    yhQe,
    yhC49,
    yhS,
    yhP,
    yhN,
    yhO,
    yhNodes
};

enum {   // the middle band's VCA and IC5b
    ymC39 = 1,
    ymJ,
    ymHi,
    ymB1,
    ymB2n,
    ymQc,
    ymQb,
    ymR,
    ymQe,
    ymS,
    ymP,
    ymN,
    ymO,
    ymNodes
};

enum {   // the low band's VCA and Q25
    ylC45 = 1,
    ylLo,
    ylB1,
    ylNB2,
    ylL0,
    ylQc,
    ylQb,
    ylR,
    ylQe,
    ylH,
    ylQ25b,
    ylE25,
    ylNodes
};

enum {   // TONE and IC6b
    yoO5a = 1,
    yoO5b,
    yoE25,
    yoC58,
    yoC57,
    yoC55,
    yoC56,
    yoT1,
    yoT2,
    yoR125,
    yoM,
    yoN,
    yoP,
    yoO,
    yoC78,
    yoJack,
    yoNodes
};

enum {   // the cymbal's elements a knob moves
    eCyDecay,
    eCyTone1,
    eCyTone2
};

static void cy_build(tTr808Circuit * cc, double rate) {   // notes §22: the cymbal, service notes p.13
    tPcCircuit * c = &cc->cy.c;

    pc_init(c, yeNodes, rate);
    in_node(c, yeTrig, 0);
    in_node(c, yeData, 1);
    in_node(c, yeB1n, 2);
    in_node(c, yeB2n, 3);
    in_node(c, yeL0, 4);
    pc_add(c, ePcV, yeB1, 0, 0, B2_V);
    ntrig(c, yeTrig, yeP2, yeD1, yeN2, yeNt);
    metal_gate(c, yeData, yeNt, yeQ2b, yeQ2c, yeQ6b, yeQ6c);
    pc_add(c, ePcR, yeQ6c, 0, 0, 22e3);

    // Q19, fed from C35, charges the three envelopes through D6, D7 and D8
    pc_add(c, ePcR, yeQ6c, yeQ19b, 0, 10e3);
    pc_add(c, ePcR, yeB1, yeC35, 0, 100.0);
    pc_add(c, ePcC, yeC35, 0, 0, 47e-6);
    pc_add(c, ePcR, yeC35, yeQ19c, 0, 100.0);
    transistor(c, pc_add(c, ePcNpn, yeQ19c, yeQ19b, yeE0, 0), false);
    pc_add(c, ePcR, yeE0, 0, 0, 10e6);         // notes §22: e0 meets only junctions; this keeps it solved while they sleep
    pc_add(c, ePcDiode, yeE0, yeA1, 0, 0.0);   // the high band's: C38, R87 and C37, R94 to its VCA
    pc_add(c, ePcC, yeA1, 0, 0, 1e-6);
    pc_add(c, ePcR, yeA1, yeC37, 0, 22e3);
    pc_add(c, ePcC, yeC37, 0, 0, 2.2e-6);
    pc_add(c, ePcR, yeA1, yeB1n, 0, 39e3);
    pc_add(c, ePcDiode, yeE0, yeA2, 0, 0.0);   // the middle's: C40, R88 and C39, R90 to its VCA
    pc_add(c, ePcC, yeA2, 0, 0, 1e-6);
    pc_add(c, ePcR, yeA2, yeC39, 0, 33e3);
    pc_add(c, ePcC, yeC39, 0, 0, 0.47e-6);
    pc_add(c, ePcR, yeC39, yeB2n, 0, 33e3);
    pc_add(c, ePcDiode, yeE0, yeC41, 0, 0.0);  // the low band's: C41, R93 and DECAY
    pc_add(c, ePcC, yeC41, 0, 0, 1e-6);
    pc_add(c, ePcR, yeC41, yeVr2, 0, 470e3);
    cc->cy.el[eCyDecay] = pc_add(c, ePcR, yeVr2, 0, 0, 1e6);

    // Q20 follows it: into the low band through R105, C45 and R104, and onto the middle's through R92, R89 and R91
    transistor(c, pc_add(c, ePcNpn, yeB1, yeC41, yeE20, 0), false);
    pc_add(c, ePcR, yeE20, yeJ, 0, 33e3);
    pc_add(c, ePcR, yeJ, 0, 0, 10e3);
    pc_add(c, ePcR, yeB2n, yeJ, 0, 33e3);
    pc_add(c, ePcR, yeE20, yeC45, 0, 33e3);
    pc_add(c, ePcC, yeC45, 0, 0, 2.2e-6);
    pc_add(c, ePcR, yeC45, yeL0, 0, 22e3);

    c                   = &cc->cyHi; // the high band: C47, D5 into Q16; C49, R106 and IC5a's high-pass
    pc_init(c, yhNodes, rate);
    in_node(c, yhA1, 0);
    in_node(c, yhHi, 1);
    pc_add(c, ePcV, yhB1, 0, 0, B2_V);
    pc_add(c, ePcR, yhA1, yhB1n, 0, 39e3);
    pc_add(c, ePcC, yhB1n, 0, 0, 0.0015e-6);
    pc_add(c, ePcDiode, yhB1n, yhQc, 0, 0.0);
    pc_add(c, ePcC, yhQc, 0, 0, 0.0015e-6);
    swing_vca(c, yhHi, yhB1, yhQb, yhR, yhQc, yhQe);
    pc_add(c, ePcC, yhB1n, yhC49, 0, 0.0033e-6);
    pc_add(c, ePcR, yhC49, 0, 0, 6.8e3);
    pc_add(c, ePcC, yhC49, yhS, 0, 0.001e-6);
    pc_add(c, ePcC, yhS, yhP, 0, 0.001e-6);
    pc_add(c, ePcR, yhP, 0, 0, 18e3);
    pc_add(c, ePcR, yhS, yhO, 0, 18e3);
    pc_add(c, ePcR, yhN, 0, 0, 22e3);
    pc_add(c, ePcR, yhN, yhO, 0, 39e3);
    pc_add(c, ePcOpamp, yhP, yhN, yhO, OPAMP_SAT_V);

    c                   = &cc->cyMid; // the middle band: C50, D11 into Q17; IC5b's high-pass
    pc_init(c, ymNodes, rate);
    in_node(c, ymC39, 0);
    in_node(c, ymJ, 1);
    in_node(c, ymHi, 2);
    pc_add(c, ePcV, ymB1, 0, 0, B2_V);
    pc_add(c, ePcR, ymC39, ymB2n, 0, 33e3);
    pc_add(c, ePcR, ymB2n, ymJ, 0, 33e3);
    pc_add(c, ePcC, ymB2n, 0, 0, 0.0015e-6);
    pc_add(c, ePcDiode, ymB2n, ymQc, 0, 0.0);
    pc_add(c, ePcC, ymQc, 0, 0, 0.0015e-6);
    swing_vca(c, ymHi, ymB1, ymQb, ymR, ymQc, ymQe);
    pc_add(c, ePcC, ymB2n, ymS, 0, 0.001e-6);
    pc_add(c, ePcC, ymS, ymP, 0, 0.001e-6);
    pc_add(c, ePcR, ymP, 0, 0, 18e3);
    pc_add(c, ePcR, ymS, ymO, 0, 18e3);
    pc_add(c, ePcR, ymN, 0, 0, 39e3);
    pc_add(c, ePcR, ymN, ymO, 0, 39e3);
    pc_add(c, ePcOpamp, ymP, ymN, ymO, OPAMP_SAT_V);

    c                   = &cc->cyLo; // the low band: D12 into Q18; C48, C59 and Q25's bootstrapped high-pass
    pc_init(c, ylNodes, rate);
    in_node(c, ylC45, 0);
    in_node(c, ylLo, 1);
    pc_add(c, ePcV, ylB1, 0, 0, B2_V);
    pc_add(c, ePcV, ylNB2, 0, 0, -B2_V);
    pc_add(c, ePcR, ylC45, ylL0, 0, 22e3);
    pc_add(c, ePcDiode, ylL0, ylQc, 0, 0.0);
    swing_vca(c, ylLo, ylB1, ylQb, ylR, ylQc, ylQe);
    pc_add(c, ePcC, ylL0, ylH, 0, 0.0015e-6);
    pc_add(c, ePcR, ylH, ylE25, 0, 22e3);
    pc_add(c, ePcC, ylH, ylQ25b, 0, 0.0015e-6);
    pc_add(c, ePcR, ylQ25b, 0, 0, 82e3);
    transistor(c, pc_add(c, ePcNpn, ylB1, ylQ25b, ylE25, 0), false);
    pc_add(c, ePcR, ylE25, ylNB2, 0, 22e3);

    c                   = &cc->cyOut; // R123 and C57's low-pass, TONE (VR4 20k B) and IC6b with LEVEL (VR6, at full)
    pc_init(c, yoNodes, rate);
    in_node(c, yoO5a, 0);
    in_node(c, yoO5b, 1);
    in_node(c, yoE25, 2);
    pc_add(c, ePcC, yoE25, yoC58, 0, 0.01e-6);
    pc_add(c, ePcR, yoC58, yoC57, 0, 100e3);
    pc_add(c, ePcC, yoC57, 0, 0, 0.0033e-6);
    pc_add(c, ePcR, yoC57, yoT2, 0, 10e3);
    pc_add(c, ePcC, yoO5a, yoC55, 0, 0.01e-6);
    pc_add(c, ePcR, yoC55, yoT1, 0, 22e3);
    pc_add(c, ePcC, yoO5b, yoC56, 0, 0.01e-6);
    pc_add(c, ePcR, yoC56, yoT2, 0, 10e3);
    cc->cy.el[eCyTone1] = pc_add(c, ePcR, yoT1, 0, 0, 10e3);
    cc->cy.el[eCyTone2] = pc_add(c, ePcR, yoR125, 0, 0, 10e3);
    pc_add(c, ePcR, yoR125, yoT2, 0, 2.2e3);
    pc_add(c, ePcR, yoT1, yoM, 0, 22e3);
    pc_add(c, ePcR, yoT2, yoM, 0, 15e3);
    pc_add(c, ePcC, yoM, yoN, 0, 0.01e-6);
    pc_add(c, ePcR, yoP, 0, 0, 47e3);
    pc_add(c, ePcOpamp, yoP, yoN, yoO, OPAMP_SAT_V);
    pc_add(c, ePcR, yoN, yoO, 0, 470e3);
    pc_add(c, ePcC, yoN, yoO, 0, 220e-12);
    pc_add(c, ePcR, yoN, yoC78, 0, 100e3);
    pc_add(c, ePcC, yoC78, yoO, 0, 33e-6);
    pc_add(c, ePcR, yoO, yoJack, 0, 1e3);
    pc_add(c, ePcR, yoJack, 0, 0, 47e3);
}

static void cy_values(tTr808Circuit * c) {   // notes §22: DECAY 2M B as a rheostat, TONE 20k B with its wiper to ground
    pc_set(&c->cy.c, c->cy.el[eCyDecay], fmax(2e6 * c->cyDecay, 1.0));
    pc_set(&c->cyOut, c->cy.el[eCyTone1], fmax(20e3 * c->cyTone, 1.0));
    pc_set(&c->cyOut, c->cy.el[eCyTone2], fmax(20e3 * (1.0 - c->cyTone), 1.0));
}

static void cy_inputs(tTr808Circuit * c) {   // notes §22: the envelopes, then the bands, then the output
    tTcMetal * m = &c->metal[2];

    metal_step(c, m);
    c->cy.c.input[2] = pc_node(&c->cyHi, yhB1n);
    c->cy.c.input[3] = pc_node(&c->cyMid, ymB2n);
    c->cy.c.input[4] = pc_node(&c->cyLo, ylL0);
}

static double cy_after(tTr808Circuit * c) {
    double hi = pc_node(&c->metal[2].c, mHi);

    c->cyHi.input[0]  = pc_node(&c->cy.c, yeA1);
    c->cyHi.input[1]  = hi;
    c->cyMid.input[0] = pc_node(&c->cy.c, yeC39);
    c->cyMid.input[1] = pc_node(&c->cy.c, yeJ);
    c->cyMid.input[2] = hi;
    c->cyLo.input[0]  = pc_node(&c->cy.c, yeC45);
    c->cyLo.input[1]  = pc_node(&c->metal[2].c, mLo);
    part_step(c, 0, &c->cyHi, yhO);
    part_step(c, 1, &c->cyMid, ymO);
    part_step(c, 2, &c->cyLo, ylE25);
    c->cyOut.input[0] = pc_node(&c->cyHi, yhO);
    c->cyOut.input[1] = pc_node(&c->cyMid, ymO);
    c->cyOut.input[2] = pc_node(&c->cyLo, ylE25);
    pc_step(&c->cyOut);
    return pc_node(&c->cyOut, yoJack);
}

enum {   // notes §23: the open hat's envelope, timer and choke
    oeTrig = 1,
    oeData,
    oeEch,
    oeNoh,
    oeB3,
    oeP2,
    oeD1,
    oeN2,
    oeNt,
    oeQ3b,
    oeQ3c,
    oeQ7b,
    oeQ7c,
    oeJ0,
    oeS3,
    oeQ24c,
    oeQ24b,
    oeEoh,
    oeQ22c,
    oeK,
    oeR132,
    oeQ22b,
    oeQ23b,
    oeQ29b,
    oeE29,
    oeNodes
};

enum {   // the closed hat's envelope
    ceTrig = 1,
    ceData,
    ceNch,
    ceB3,
    ceP2,
    ceD1,
    ceN2,
    ceNt,
    ceQ4b,
    ceQ4c,
    ceQ8b,
    ceQ8c,
    ceS3,
    ceQ28c,
    ceQ28b,
    ceEch,
    ceNodes
};

enum {   // a hat's VCA, high-pass and output stage
    hvEnv = 1,
    hvHi,
    hvB3,
    hvNB3,
    hvN,
    hvQc,
    hvQb,
    hvR,
    hvQe,
    hvH,
    hvE,
    hvQb2,
    hvC80,
    hvM,
    hvP,
    hvO,
    hvC81,
    hvJack,
    hvNodes
};

enum {   // the hats' elements a knob or the Decay extra moves
    eOhDecay,
    eChC63
};

static void hat_vca(tPcCircuit * c, bool open, double rate) {   // notes §23: Q27 / Q30, Q26 / Q31, IC7a / IC7b
    double hp = open ? 0.0015e-6 : 0.001e-6;

    pc_init(c, hvNodes, rate);
    in_node(c, hvEnv, 0);
    in_node(c, hvHi, 1);
    pc_add(c, ePcV, hvB3, 0, 0, B2_V);
    pc_add(c, ePcV, hvNB3, 0, 0, -B2_V);
    pc_add(c, ePcR, hvEnv, hvN, 0, 33e3);   // R144 / R142
    pc_add(c, ePcC, hvN, 0, 0, 0.0015e-6);
    pc_add(c, ePcDiode, hvN, hvQc, 0, 0.0);
    pc_add(c, ePcC, hvQc, 0, 0, 0.0015e-6);
    swing_vca(c, hvHi, hvB3, hvQb, hvR, hvQc, hvQe);
    pc_add(c, ePcC, hvN, hvH, 0, hp);
    pc_add(c, ePcR, hvH, hvE, 0, 2.7e3);
    pc_add(c, ePcC, hvH, hvQb2, 0, hp);
    pc_add(c, ePcR, hvQb2, 0, 0, 68e3);
    transistor(c, pc_add(c, ePcNpn, hvB3, hvQb2, hvE, 0), false);
    pc_add(c, ePcR, hvE, hvNB3, 0, 22e3);
    pc_add(c, ePcC, hvE, hvC80, 0, 470e-12);
    pc_add(c, ePcR, hvC80, hvM, 0, open ? 39e3 : 33e3);
    pc_add(c, ePcR, hvP, 0, 0, 47e3);
    pc_add(c, ePcOpamp, hvP, hvM, hvO, OPAMP_SAT_V);
    pc_add(c, ePcR, hvM, hvO, 0, 470e3);
    pc_add(c, ePcC, hvM, hvO, 0, 220e-12);
    pc_add(c, ePcR, hvM, hvC81, 0, 100e3);   // LEVEL (VR7 / VR8, 100k A) at full
    pc_add(c, ePcC, hvC81, hvO, 0, 33e-6);
    pc_add(c, ePcR, hvO, hvJack, 0, 1e3);
    pc_add(c, ePcR, hvJack, 0, 0, open ? 56e3 : 47e3);
}

static void oh_build(tTr808Circuit * cc, double rate) {   // notes §23: the open hat, service notes p.13
    tPcCircuit * c = &cc->oh.c;

    pc_init(c, oeNodes, rate);
    in_node(c, oeTrig, 0);
    in_node(c, oeData, 1);
    in_node(c, oeEch, 2);
    in_node(c, oeNoh, 3);
    pc_add(c, ePcV, oeB3, 0, 0, B2_V);
    ntrig(c, oeTrig, oeP2, oeD1, oeN2, oeNt);
    metal_gate(c, oeData, oeNt, oeQ3b, oeQ3c, oeQ7b, oeQ7c);
    pc_add(c, ePcR, oeQ7c, oeJ0, 0, 22e3);
    pc_add(c, ePcR, oeJ0, 0, 0, 10e3);

    // Q24 charges C62 from the local rail; R139 leaks it, Q29 buffers it into the VCA through R144
    pc_add(c, ePcR, oeB3, oeS3, 0, 100.0);
    pc_add(c, ePcC, oeS3, 0, 0, 47e-6);
    pc_add(c, ePcR, oeS3, oeQ24c, 0, 470.0);
    pc_add(c, ePcR, oeQ7c, oeQ24b, 0, 10e3);
    transistor(c, pc_add(c, ePcNpn, oeQ24c, oeQ24b, oeEoh, 0), false);
    pc_add(c, ePcC, oeEoh, 0, 0, 0.47e-6);
    pc_add(c, ePcR, oeEoh, 0, 0, 1e6);
    pc_add(c, ePcR, oeEoh, oeQ29b, 0, 33e3);
    transistor(c, pc_add(c, ePcNpn, oeB3, oeQ29b, oeE29, 0), false);
    pc_add(c, ePcR, oeE29, 0, 0, 33e3);
    pc_add(c, ePcR, oeE29, oeNoh, 0, 33e3);

    // DECAY's timer: Q21 empties C60, which charges through VR3 and R132 until Q22 empties C62 through R134
    transistor(c, pc_add(c, ePcNpn, oeK, oeJ0, 0, 0), false);
    cc->oh.el[eOhDecay] = pc_add(c, ePcR, oeR132, oeB3, 0, 1e6);
    pc_add(c, ePcR, oeR132, oeK, 0, 100e3);
    pc_add(c, ePcC, oeK, 0, 0, 10e-6);
    pc_add(c, ePcR, oeK, oeQ22b, 0, 10e3);
    pc_add(c, ePcR, oeEoh, oeQ22c, 0, 100e3);
    transistor(c, pc_add(c, ePcNpn, oeQ22c, oeQ22b, 0, 0), false);

    // the choke: the closed hat's envelope turns Q23, beside Q22, on through R173
    pc_add(c, ePcR, oeEch, oeQ23b, 0, 330e3);
    transistor(c, pc_add(c, ePcNpn, oeQ22c, oeQ23b, 0, 0), false);

    hat_vca(&cc->ohVca, true, rate);
}

static void ch_build(tTr808Circuit * cc, double rate) {   // notes §23: the closed hat
    tPcCircuit * c = &cc->ch.c;

    pc_init(c, ceNodes, rate);
    in_node(c, ceTrig, 0);
    in_node(c, ceData, 1);
    in_node(c, ceNch, 2);
    pc_add(c, ePcV, ceB3, 0, 0, B2_V);
    ntrig(c, ceTrig, ceP2, ceD1, ceN2, ceNt);
    metal_gate(c, ceData, ceNt, ceQ4b, ceQ4c, ceQ8b, ceQ8c);
    pc_add(c, ePcR, ceQ8c, 0, 0, 22e3);
    pc_add(c, ePcR, ceB3, ceS3, 0, 100.0);   // its own copy of R136 and C61
    pc_add(c, ePcC, ceS3, 0, 0, 47e-6);
    pc_add(c, ePcR, ceS3, ceQ28c, 0, 470.0);
    pc_add(c, ePcR, ceQ8c, ceQ28b, 0, 33e3);
    transistor(c, pc_add(c, ePcNpn, ceQ28c, ceQ28b, ceEch, 0), false);
    cc->ch.el[eChC63] = pc_add(c, ePcC, ceEch, 0, 0, 0.47e-6);
    pc_add(c, ePcR, ceEch, ceNch, 0, 33e3);

    hat_vca(&cc->chVca, false, rate);
}

static void hats_values(tTr808Circuit * c) {   // notes §23: OH DECAY 2M B as a rheostat; the closed hat's Decay extra on C63
    pc_set(&c->oh.c, c->oh.el[eOhDecay], fmax(2e6 * c->ohDecay, 1.0));
    pc_set(&c->ch.c, c->ch.el[eChC63], 0.47e-6 * c->chDecay);
}

static void oh_inputs(tTr808Circuit * c) {
    metal_step(c, &c->metal[1]);
    c->oh.c.input[2] = pc_node(&c->ch.c, ceEch);
    c->oh.c.input[3] = pc_node(&c->ohVca, hvN);
}

static double oh_after(tTr808Circuit * c) {
    c->ohVca.input[0] = pc_node(&c->oh.c, oeE29);
    c->ohVca.input[1] = pc_node(&c->metal[1].c, mHi);
    part_step(c, 3, &c->ohVca, hvO);
    return pc_node(&c->ohVca, hvJack);
}

static void ch_inputs(tTr808Circuit * c) {
    metal_step(c, &c->metal[0]);
    c->ch.c.input[2] = pc_node(&c->chVca, hvN);
}

static double ch_after(tTr808Circuit * c) {
    c->chVca.input[0] = pc_node(&c->ch.c, ceEch);
    c->chVca.input[1] = pc_node(&c->metal[0].c, mHi);
    part_step(c, 4, &c->chVca, hvO);
    return pc_node(&c->chVca, hvJack);
}

static void metal_dc(tTr808Circuit * c) {   // notes §21: each part's operating point, then 0.1 s with the squares
    tPcCircuit * all[]     = {
        &c->metal[0].c, &c->metal[1].c, &c->metal[2].c, &c->cy.c, &c->cyHi, &c->cyMid, &c->cyLo, &c->cyOut,
        &c->oh.c,       &c->ohVca,      &c->ch.c,       &c->chVca
    };

    for (int i = 0; i < (int)(sizeof(all) / sizeof(all[0])); i++) {
        pc_dc(all[i]);
    }

    tPcCircuit * chopped[] = {&c->cyHi, &c->cyMid, &c->cyLo, &c->ohVca, &c->chVca};   // notes §21: the swing VCAs never sleep

    for (int i = 0; i < 5; i++) {
        c->partOn[i]         = true;
        chopped[i]->allAwake = true;
        chopped[i]->tol      = METAL_TOL;
    }

    for (int i = 0; i < (int)(0.1 * c->rate); i++) {
        cy_inputs(c);
        pc_step(&c->cy.c);
        cy_after(c);
        ch_inputs(c);
        pc_step(&c->ch.c);
        ch_after(c);
        oh_inputs(c);
        pc_step(&c->oh.c);
        oh_after(c);
    }
}

void tr808c_decay(tTr808Circuit * c, int voice, double factor) {
    if ((voice >= 2) && (voice <= 4)) {
        c->tomDecay[voice - 2] = factor;
        tom_values(c, voice - 2);
    } else if (voice == 6) {
        c->cpDecay = factor;
        cp_values(c);
    } else if (voice == 5) {
        c->rsDecay = factor;
        rs_values(c);
    } else if (voice == 7) {
        c->chDecay = factor;
        hats_values(c);
    }
}

void tr808c_snare(tTr808Circuit * c, const double part[eTcSdParts]) {
    memcpy(c->sdPart, part, sizeof(c->sdPart));
    sd_values(c);
}

void tr808c_init_bass(tTr808Circuit * c, double rate) {
    memset(c, 0, sizeof(*c));
    c->rate = rate;

    for (int i = 0; i < eTcParts; i++) {
        c->ratio[i] = 1.0;
    }

    bd_build(&c->bd, rate);
    tr808c_knobs(c, 0, 0.5, 0.5, 0.5);
    pc_dc(&c->bd.c);
}

void tr808c_init(tTr808Circuit * c, double rate) {
    tr808c_init_bass(c, rate);

    double a = 1.0 - exp(-2.0 * M_PI * WN_POLE_HZ / rate);   // notes §10: the sum's rms 1/sqrt(3), then the pole's

    c->seed       = 0x808u;
    c->noisePole  = a;
    c->noiseScale = WN_RMS_V * sqrt(3.0) * sqrt((2.0 - a) / a);
    memcpy(c->sdPart, kSdLate, sizeof(c->sdPart));
    c->sdTone     = 0.5;
    c->sdSnappy   = 0.5;
    sd_build(&c->sd, rate);
    sd_values(c);
    pc_dc(&c->sd.c);
    c->sd.awake   = false;

    for (int i = 0; i < 3; i++) {
        c->tomTune[i]   = 0.5;
        c->tomDecay[i]  = 1.0;
        tom_build(&c->tom[i], i, rate);
        tom_values(c, i);
        pc_dc(&c->tom[i].c);
        c->tom[i].awake = false;
    }

    c->rsDecay    = 1.0;
    c->cpDecay    = 1.0;
    rs_build(&c->rs, rate);
    rs_values(c);
    pc_dc(&c->rs.c);
    c->rs.awake   = false;
    cl_build(&c->cl, rate);
    pc_dc(&c->cl.c);
    c->cl.awake   = false;
    cp_build(c, rate);
    cp_values(c);
    pc_dc(&c->cpEnv);
    pc_dc(&c->cp.c);
    c->cp.awake   = false;
    ma_build(&c->ma, rate);
    pc_dc(&c->ma.c);
    c->ma.awake   = false;
    c->cbTune[0]  = 1.0;
    c->cbTune[1]  = 1.0;
    cb_build(&c->cb, rate);
    cb_settle(c);
    c->cb.awake   = false;

    for (int i = 0; i < 3; i++) {
        metal_build(&c->metal[i], rate);
    }

    c->cyTone     = 0.5;
    c->cyDecay    = 0.5;
    c->ohDecay    = 0.5;
    c->chDecay    = 1.0;
    cy_build(c, rate);
    oh_build(c, rate);
    ch_build(c, rate);
    cy_values(c);
    hats_values(c);
    metal_dc(c);
    c->cy.awake   = false;
    c->oh.awake   = false;
    c->ch.awake   = false;
}

void tr808c_cb_tune(tTr808Circuit * c, double ratio1, double ratio2) {   // notes §20: the band-pass moves with them
    static const double kBp[4] = {2.2e-9, 2.2e-9, 3.3e-9, 0.01e-6};
    double              k      = sqrt(ratio1 * ratio2);

    c->cbTune[0] = ratio1;
    c->cbTune[1] = ratio2;

    for (int i = 0; i < 4; i++) {
        pc_set(&c->cb.c, c->cb.el[i], kBp[i] / k);
    }
}

static void bd_values(tTr808Circuit * c);

bool tr808c_has(int voice) {
    return (voice >= 0) && (voice <= 10);
}

static tTcVoice * voice_of(tTr808Circuit * c, int voice) {
    return (voice == 0) ? &c->bd : ((voice == 1) ? &c->sd : (((voice >= 2) && (voice <= 4)) ? &c->tom[voice - 2] : ((voice == 5) ? &c->rs : ((voice == 6) ? &c->cp : ((voice == 10) ? &c->cb : ((voice == 9) ? &c->cy : ((voice == 8) ? &c->oh : ((voice == 7) ? &c->ch : NULL))))))));
}

static void bd_values(tTr808Circuit * c) {      // notes §2: the knobs and parts into the netlist
    tTcVoice * v    = &c->bd;
    double     tune = 1.5 / (1.0 + c->knob[0]); // notes §6: TUNE, an addition to the board, on C41 and C42

    pc_set(&v->c, v->decay, fmax(500e3 * c->knob[1], 1.0));
    pc_set(&v->c, v->tone, fmax(10e3 * a_taper(1.0 - c->knob[2]), 1.0));
    pc_set(&v->c, v->c41, 0.015e-6 * c->ratio[eTcBdC41] * tune);
    pc_set(&v->c, v->c42, 0.015e-6 * c->ratio[eTcBdC42] * tune);
    pc_set(&v->c, v->part[eTcBdR167], 1e6 * c->ratio[eTcBdR167]);
    pc_set(&v->c, v->part[eTcBdR166], R166_R * c->ratio[eTcBdR166]);
    v->awake = true;
}

void tr808c_knobs(tTr808Circuit * c, int voice, double tune, double decay, double tone) {   // the snare: Tone, Snappy
    if (voice == 0) {
        c->knob[0] = tune;
        c->knob[1] = decay;
        c->knob[2] = tone;
        bd_values(c);
    } else if (voice == 1) {
        c->sdTone   = tune;
        c->sdSnappy = decay;
        sd_values(c);
    } else if ((voice >= 2) && (voice <= 4)) {   // a tom: its Tuning
        c->tomTune[voice - 2] = tune;
        tom_values(c, voice - 2);
    } else if (voice == 9) {                     // the cymbal: Tone, Decay
        c->cyTone  = tune;
        c->cyDecay = decay;
        cy_values(c);
    } else if (voice == 8) {                     // the open hat: Decay
        c->ohDecay = decay;
        hats_values(c);
    }
}

void tr808c_part(tTr808Circuit * c, eTcPart part, double ratio) {
    c->ratio[part] = ratio;

    if (part <= eTcBdR166) {
        bd_values(c);
    } else if (part <= eTcHtR284) {
        tom_values(c, (part - eTcLtC76) / 3);
    } else if (part <= eTcRsR315) {
        rs_values(c);
    }
}

void tr808c_hit(tTr808Circuit * c, int voice, double trigVolts, bool alternate) {                                      // notes §3: under a normal step, a quieter normal step
    tTcVoice * v = ((voice == 5) && alternate) ? &c->cl : (((voice == 6) && alternate) ? &c->ma : voice_of(c, voice)); // notes §24

    if (v != NULL) {
        if ((voice >= 7) && (voice <= 9)) {   // notes §21: its VCA blocks back in the solve
            int from = (voice == 9) ? 0 : ((voice == 8) ? 3 : 4), to = (voice == 9) ? 2 : from;

            for (int k = from; k <= to; k++) {
                c->partOn[k]    = true;
                c->partQuiet[k] = 0.0;
            }
        }

        if ((voice >= 7) && (voice <= 9) && !v->awake) {   // notes §21: IC3's bands ring up
            for (int i = 0; i < METAL_WAKE; i++) {
                metal_step(c, &c->metal[voice - 7]);
            }
        }
        v->gain     = (trigVolts < NORMAL_V) ? kGainFloor[voice] + (1.0 - kGainFloor[voice]) * pow(fmax(trigVolts, 0.0) / NORMAL_V, kGainPower[voice]) : 1.0;
        v->trigV    = fmax(trigVolts, NORMAL_V);

        if (((voice >= 2) && (voice <= 4)) && (v->conga != alternate)) {   // notes §13: the tom/conga switch
            v->conga = alternate;
            tom_values(c, voice - 2);
        }
        v->trigLeft = TRIG_S;
        v->dataLeft = DATA_S;
        v->awake    = true;
        v->quiet    = 0.0;
    }
}

static double one_sample(tTr808Circuit * c, int voice, tTcVoice * v) {
    if ((v == NULL) || !v->awake) {
        return 0.0;
    }
    double dt = v->c.dt;
    double trig = (v->trigLeft > 0.0) ? v->trigV : 0.0, data = (v->dataLeft > 0.0) ? 5.0 : 0.0;

    if (v == &c->cl) {   // notes §24
        cl_mute(v);
    } else if (v == &c->ma) {
        v->c.input[2] = c->noiseNow;
    } else if (voice == 10) {
        v->c.input[2] = osc_square(&c->cbPhase[0], osc_hz(c, 0), c->rate);
        v->c.input[3] = osc_square(&c->cbPhase[1], osc_hz(c, 1), c->rate);
    } else if (voice == 9) {
        cy_inputs(c);
    } else if (voice == 8) {
        oh_inputs(c);
    } else if (voice == 7) {
        ch_inputs(c);
    } else if (voice == 6) {
        cp_env(c, trig, data);
    } else if (voice == 5) {
        rs_mute(v);
    } else if (voice >= 2) {
        v->c.input[2] = c->noiseNow;
    } else if (voice == 1) {
        v->c.input[2] = c->noiseNow;
    }

    if ((trig != v->c.input[0]) || (data != v->c.input[1])) {   // notes §3: an edge is a breakpoint
        pc_breakpoint(&v->c);
    }
    v->c.input[0] = trig;
    v->c.input[1] = data;
    v->trigLeft  -= dt;
    v->dataLeft  -= dt;
    pc_step(&v->c);
    double out   = (v == &c->cl) ? pc_node(&v->c, kJack) : (v == &c->ma) ? pc_node(&v->c, aJack) : (voice == 9) ? cy_after(c) : (voice == 8) ? oh_after(c) : (voice == 7) ? ch_after(c) : pc_node(&v->c, (voice == 0) ? nJack : ((voice == 1) ? sJack : ((voice == 5) ? rJack : ((voice == 6) ? bJack : ((voice == 10) ? wJack : tJack)))));

    v->quiet      = (fabs(out) < (((v == &c->cp) || (v == &c->ma)) ? CP_QUIET_V : QUIET_V)) ? v->quiet + dt : 0.0;

    if ((v->quiet > ((v == &c->ma) ? MA_QUIET_S : QUIET_S)) && (v->trigLeft <= 0.0)) {   // notes §4, §24
        v->awake = false;
    }
    double scale = (voice == 10) ? CB_OUT : (voice == 9) ? CY_OUT : (voice == 8) ? OH_OUT : (voice == 7) ? CH_OUT : (voice == 6) ? CP_OUT : (voice == 5) ? RS_OUT : (voice >= 2) ? TOM_OUT : ((voice == 1) ? SD_OUT : BD_OUT);

    return scale * v->gain * out;
}

void tr808c_frame(tTr808Circuit * c) {   // notes §26: one noise source for every voice, stepped once a sample
    c->noiseNow = white_noise(c);
}

bool tr808c_awake(tTr808Circuit * c, int voice, bool alternate) {   // notes §25
    tTcVoice * v = ((voice == 5) && alternate) ? &c->cl : (((voice == 6) && alternate) ? &c->ma : voice_of(c, voice));

    return (v != NULL) && v->awake;
}

bool tr808c_sounding(tTr808Circuit * c, int voice) {   // notes §27
    for (int alternate = 0; alternate < 2; alternate++) {
        tTcVoice * v = ((voice == 5) && alternate) ? &c->cl : (((voice == 6) && alternate) ? &c->ma : voice_of(c, voice));

        if ((v != NULL) && v->awake && (v->quiet < SOUNDING_S)) {
            return true;
        }
    }

    return false;
}

void tr808c_settle(tTr808Circuit * c) {   // notes §27
    tTcVoice * all[] = {&c->bd, &c->sd, &c->tom[0], &c->tom[1], &c->tom[2], &c->rs, &c->cp, &c->cb, &c->cl, &c->ma, &c->ch, &c->oh, &c->cy};

    for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        all[i]->awake = false;
        all[i]->quiet = 2.0 * QUIET_S;
    }
}

float tr808c_sample(tTr808Circuit * c, int voice) {   // notes §24: the rim shot and claves, the clap and maracas, sound together
    double out = one_sample(c, voice, voice_of(c, voice));

    if (voice == 5) {
        out += one_sample(c, voice, &c->cl);
    } else if (voice == 6) {
        out += one_sample(c, voice, &c->ma);
    }
    return (float)out;
}
