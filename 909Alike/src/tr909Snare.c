/*
 * 909Alike - the snare drum's circuit, from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Snare.md - "// notes §k" refers there.
#include <math.h>
#include <string.h>

#include "tr909Snare.h"

#define B15_V             (15.0)
#define OPAMP_SAT_V       (13.5)                        // an M5218's swing on +-15 V
#define ACC_GAIN          (1.0 + 10.0 / 4.7)            // notes §2: IC34b
#define CMP_SAT_V         (14.0)                        // notes §3: IC37a and IC38a, lightly loaded
#define CHANNEL_R         (200.0)                       // notes §3: three 4069UB outputs in parallel
#define OPEN_R            (1e9)                         // notes §2: a 1SS133's reverse leakage, or a node that meets only junctions
#define GATE_C            (12e-12)                      // notes §2: Q41's collector and the three diodes
#define Q42C_C            (8e-12)                       // Q42's collector and D60
#define TRIG_V            (5.0)                         // the TRIG latch, a 4174 on +5 V
#define TRIG_S            (2e-3)                        // one panel scan
#define LATCH_R           (600.0)                       // its output resistance
#define C69_F             (0.01e-6)                     // notes §3: the parts CIRCUIT's dials move
#define C71_F             (0.0068e-6)
#define NOISE_OVER        (2)                           // notes §4: the noise filter's steps a sample
#define SNAPPY_QUIET_V    (1e-4)                        // notes §4: the snappy stops once its output stays under this
#define SNAPPY_QUIET_S    (5e-3)
#define SNAPPY_OFF_V      (0.4)                         // and ENV4 and ENV5 are under this
#define R288_R            (1.5e3)                       // notes §5: the shapers into the VCAs
#define R304_R            (2.2e3)
#define OUT_TOL           (1e-4)                        // notes §8: the output part's Newton tolerance, volts
#define QUIET_V           (2.5e-4)                      // notes §5: asleep once the output stays under this
#define QUIET_S           (0.3)
#define SETTLE_S          (0.05)                        // notes §5: the run-in before the first hit
#define SD_OUT            (0.1223)                      // notes §7
#define GATE_TOP          (36.5)                        // notes §6: the gate at full velocity, the DAC's top code
#define NORMAL_CODE       (21.0)                        // a normal step's code
#define SOFT_POWER        (1.1)                         // under it, a softer hit's level law

static void npn(tPcCircuit * c, int e, bool selected) { // 2SC2603; (S) the VCAs' selected ones
    pc_model(c, e, 1.1e-14, 1.0, 350.0, selected ? 6.5 : 6.0);
}

static void pnp(tPcCircuit * c, int e) {   // 2SA1115
    pc_model(c, e, 1.2e-14, 1.0, 370.0, 6.0);
}

static void power_npn(tPcCircuit * c, int e) {   // notes §2: 2SD1469
    pc_model(c, e, 5e-14, 1.0, 260.0, 50.0);
}

static void diode(tPcCircuit * c, int e) {   // 1SS133
    pc_model(c, e, 1.45e-9, 1.71, 0.0, 0.0);
}

// ---- The trigger, the PULSE line and the rails - notes §3 -------------------------------------------------------

enum {
    lTrig = 1,
    lTh1,
    lTh2,
    lQ44b,
    lQ45b,
    lB15,
    lQ39b,
    lQ39c,
    lQ40b,
    lQ40e,
    lPulse,
    lD56k,
    lEnv1,
    lTop,
    lWiper,
    lBot,
    lVdd,
    lD62k,
    lP37,
    lD63k,
    lP38,
    lLineNodes
};

// ---- A VCO - notes §3 -------------------------------------------------------------------------------------------

enum {
    kDk = 1,
    kPulse,
    kP,
    kCmp,
    kInv,
    kCh,
    kM,
    kTri,
    kQb,
    kQc,
    kVcoNodes
};

// ---- The gated accent and its envelopes - notes §2 -------------------------------------------------------------

enum {
    gAc = 1,
    gQ39c,
    gPulse,
    gQ50b,
    gQ51b,
    gQ47b,
    gQ41b,
    gD58a,
    gGate,
    gEnv2,
    gC79,
    gEnv3,
    gC70,
    gEnv5,
    gQ46b,
    gQ49b,
    gGateNodes
};

// ---- ENV4 - notes §2 --------------------------------------------------------------------------------------------

enum {
    hAc = 1,
    hAc10,
    hQ39c,
    hQ48b,
    hC68n,
    hQ42b,
    hQ42c,
    hEnv4,
    hVr7,
    hHoldNodes
};

// ---- The noise's filters - notes §4 -----------------------------------------------------------------------------

enum {
    nIn = 1,
    nDiv,
    nC85,
    nM40,
    nP40,
    nOut40,
    nC76,
    nP39,
    nOut39,
    nNoiseNodes
};

// ---- The snappy's VCAs and IC39b - notes §4 ---------------------------------------------------------------------

enum {
    sLow = 1,
    sHigh,
    sEnv4,
    sEnv5,
    sPulse,
    sC80,
    sColA,
    sColB,
    sQ48b,
    sQ47b,
    sQ43b,
    sSj,
    sOut,
    sSnappyNodes
};

// ---- The shapers, the drum VCAs and IC40b - notes §5 ------------------------------------------------------------

enum {
    oSh1 = 1,
    oSh2,
    oEnv3,
    oEnv2,
    oSnappy,
    oCol1,
    oQ50b,
    oCol2,
    oQ51b,
    oC78,
    oSj,
    oOut,
    oJack,
    oOutNodes
};

static double shaper(double * v, double tri, double col, double r) {   // notes §5: R283 / R305 into D65-D66 / D69-D70, one node
    const double nvt = 1.71 * 0.025852, is = 1.45e-9;

    for (int i = 0; i < 60; i++) {
        double e = exp(fmin(*v / nvt, 80.0)), f = 1.0 / e;
        double g    = (tri - *v) / 10e3 - (*v - col) / r - is * (e - f);
        double d    = 1.0 / 10e3 + 1.0 / r + is * (e + f) / nvt;
        double step = fmin(fmax(g / d, -2.0 * nvt), 2.0 * nvt);

        *v += step;

        if (fabs(step) < 1e-7) {
            break;
        }
    }

    return *v;
}

static void input(tPcCircuit * c, int node, int which) {
    pc_input(c, pc_add(c, ePcV, node, 0, 0, 0.0), which);
}

static void line_build(tTcSnare * s, double rate) {   // notes §3: service notes p.11, grid P-Q 1-3
    tPcCircuit * c = &s->line;

    pc_init(c, lLineNodes, rate);
    input(c, lTrig, 0);
    input(c, lTh1, 1);
    input(c, lTh2, 2);
    input(c, lQ44b, 3);
    input(c, lQ45b, 4);
    pc_add(c, ePcV, lB15, 0, 0, B15_V);

    // Q39 and Q40: the PULSE line at +15 V for the trigger
    pc_add(c, ePcR, lTrig, lQ39b, 0, 22e3 + LATCH_R);
    pc_add(c, ePcR, lQ39b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, lQ39c, lQ39b, 0, 0), false);
    pc_add(c, ePcR, lB15, lQ40b, 0, 10e3);
    pc_add(c, ePcR, lQ40b, lQ39c, 0, 22e3);
    pnp(c, pc_add(c, ePcPnp, lPulse, lQ40b, lQ40e, 0));
    pc_add(c, ePcR, lB15, lQ40e, 0, 100.0);
    pc_add(c, ePcR, lPulse, 0, 0, 122e3 / 3.0);   // the mutes' three base dividers
    pc_add(c, ePcR, lPulse, lQ44b, 0, 1e6);
    pc_add(c, ePcR, lPulse, lQ45b, 0, 1e6);

    // D62 and D63 into the comparators' (+), each R260 / R262 from its output: 50k from half of it
    diode(c, pc_add(c, ePcDiode, lPulse, lD62k, 0, 0.0));
    pc_add(c, ePcR, lD62k, lP37, 0, 10e3);
    pc_add(c, ePcR, lP37, lTh1, 0, 50e3);
    diode(c, pc_add(c, ePcDiode, lPulse, lD63k, 0, 0.0));
    pc_add(c, ePcR, lD63k, lP38, 0, 10e3);
    pc_add(c, ePcR, lP38, lTh2, 0, 50e3);

    // ENV1 and V_DD: TUNE (VR6 10k B) between R287 and R284, R249 and R248 into IC35a
    diode(c, pc_add(c, ePcDiode, lPulse, lD56k, 0, 0.0));
    pc_add(c, ePcR, lD56k, lEnv1, 0, 47e3);
    pc_add(c, ePcC, lEnv1, 0, 0, 0.01e-6);
    pc_add(c, ePcR, lEnv1, lVdd, 0, 470e3);
    pc_add(c, ePcR, lVdd, lWiper, 0, 100e3);
    pc_add(c, ePcR, lB15, lTop, 0, 100e3);
    s->vr6a = pc_add(c, ePcR, lTop, lWiper, 0, 5e3);
    s->vr6b = pc_add(c, ePcR, lWiper, lBot, 0, 5e3);
    pc_add(c, ePcR, lBot, 0, 0, 10e3);
}

static void vco_build(tTcSnare * s, int k, double rate) {   // notes §3: service notes p.11, grid P 3-11
    tPcCircuit * c = &s->vco[k];

    pc_init(c, kVcoNodes, rate);
    input(c, kDk, 0);
    input(c, kPulse, 1);

    // the comparator (IC37a / IC38a), its thresholds +-7 V, and R275 / R274 from D62 / D63
    pc_add(c, ePcR, kDk, kP, 0, 10e3);
    pc_add(c, ePcR, kP, 0, 0, 100e3);
    pc_add(c, ePcR, kCmp, kP, 0, 100e3);
    pc_comparator(c, pc_add(c, ePcOpamp, kP, kTri, kCmp, CMP_SAT_V));

    // IC36's three inverters, swinging between V_DD and V_SS, into the integrator (IC37b / IC38b)
    s->inv[k] = pc_add(c, ePcOpamp, 0, kCmp, kInv, 2.0);
    pc_comparator(c, s->inv[k]);
    pc_add(c, ePcR, kInv, kCh, 0, CHANNEL_R);
    pc_add(c, ePcR, kCh, kM, 0, 47e3);
    s->cap[k] = pc_add(c, ePcC, kM, kTri, 0, (k == 0) ? C69_F : C71_F);
    pc_add(c, ePcOpamp, 0, kM, kTri, 0.0);

    // Q44 / Q45 empty the capacitor for the trigger
    npn(c, pc_add(c, ePcNpn, kQc, kQb, kM, 0), false);
    pc_add(c, ePcR, kQc, kTri, 0, 10e3);
    pc_add(c, ePcR, kPulse, kQb, 0, 1e6);
}

static void gate_build(tTcSnare * s, double rate) {   // notes §2: service notes p.11, grid Q-R 1-12
    tPcCircuit * c = &s->gate;

    pc_init(c, gGateNodes, rate);
    input(c, gAc, 0);
    input(c, gQ39c, 1);
    input(c, gPulse, 2);
    input(c, gQ50b, 3);
    input(c, gQ51b, 4);
    input(c, gQ47b, 5);

    // Q41 gates the accent while Q39 conducts
    pnp(c, pc_add(c, ePcPnp, gGate, gQ41b, gAc, 0));
    pc_add(c, ePcR, gQ41b, gD58a, 0, 100e3);
    diode(c, pc_add(c, ePcDiode, gD58a, gQ39c, 0, 0.0));
    pc_add(c, ePcR, gD58a, gQ39c, 0, OPEN_R);
    pc_add(c, ePcR, gGate, 0, 0, OPEN_R);
    pc_add(c, ePcC, gGate, 0, 0, GATE_C);

    // the gated accent into ENV2 (Q51), ENV3 (Q50) and ENV5 (Q47)
    diode(c, pc_add(c, ePcDiode, gGate, gEnv2, 0, 0.0));
    pc_add(c, ePcC, gEnv2, 0, 0, 0.047e-6);
    pc_add(c, ePcR, gEnv2, gC79, 0, 220e3);
    pc_add(c, ePcC, gC79, 0, 0, 0.01e-6);
    pc_add(c, ePcR, gC79, gQ51b, 0, 220e3);
    diode(c, pc_add(c, ePcDiode, gGate, gEnv3, 0, 0.0));
    pc_add(c, ePcC, gEnv3, 0, 0, 0.1e-6);
    pc_add(c, ePcR, gEnv3, gC70, 0, 220e3);
    pc_add(c, ePcC, gC70, 0, 0, 0.0047e-6);
    pc_add(c, ePcR, gC70, gQ50b, 0, 22e3);
    diode(c, pc_add(c, ePcDiode, gGate, gEnv5, 0, 0.0));
    pc_add(c, ePcC, gEnv5, 0, 0, 470e-12);
    pc_add(c, ePcR, gEnv5, gQ47b, 0, 220e3);

    // Q46 and Q49 hold ENV3 and ENV2 down for the trigger
    npn(c, pc_add(c, ePcNpn, gC70, gQ46b, 0, 0), false);
    pc_add(c, ePcR, gPulse, gQ46b, 0, 100e3);
    pc_add(c, ePcR, gQ46b, 0, 0, 22e3);
    npn(c, pc_add(c, ePcNpn, gC79, gQ49b, 0, 0), false);
    pc_add(c, ePcR, gPulse, gQ49b, 0, 100e3);
    pc_add(c, ePcR, gQ49b, 0, 0, 22e3);
}

static void hold_build(tTcSnare * s, double rate) {   // notes §2: service notes p.11, grid Q-R 1-4
    tPcCircuit * c = &s->hold;

    pc_init(c, hHoldNodes, rate);
    input(c, hAc, 0);
    input(c, hAc10, 1);
    input(c, hQ39c, 2);
    input(c, hQ48b, 3);

    // Q42 charges ENV4 and holds on after the trigger while C68 lets its base rise
    pnp(c, pc_add(c, ePcPnp, hQ42c, hQ42b, hAc, 0));
    pc_add(c, ePcR, hQ42b, hC68n, 0, 1e6);
    pc_add(c, ePcC, hAc, hC68n, 0, 0.0068e-6);
    diode(c, pc_add(c, ePcDiode, hC68n, hQ39c, 0, 0.0));
    pc_add(c, ePcR, hC68n, hQ39c, 0, OPEN_R);
    diode(c, pc_add(c, ePcDiode, hQ42c, hEnv4, 0, 0.0));
    pc_add(c, ePcR, hQ42c, hEnv4, 0, OPEN_R);
    pc_add(c, ePcC, hQ42c, 0, 0, Q42C_C);

    // ENV4: C67, D59, TONE (VR7 500k B) and R254 towards IC34a; R297 to Q48
    pc_add(c, ePcC, hEnv4, 0, 0, 0.47e-6);
    diode(c, pc_add(c, ePcDiode, 0, hEnv4, 0, 0.0));
    s->vr7 = pc_add(c, ePcR, hEnv4, hVr7, 0, 250e3);
    pc_add(c, ePcR, hVr7, hAc10, 0, 100e3);
    pc_add(c, ePcR, hEnv4, hQ48b, 0, 220e3);
}

static void noise_build(tTcSnare * s, double rate) {   // notes §4: service notes p.11, grid Q-R 3-7
    tPcCircuit * c = &s->noise;

    pc_init(c, nNoiseNodes, rate * NOISE_OVER);
    input(c, nIn, 0);

    // R286 / R285, C85 and R302, IC40a's Sallen-Key low-pass
    pc_add(c, ePcR, nIn, nDiv, 0, 10e3);
    pc_add(c, ePcR, nDiv, 0, 0, 3.3e3);
    pc_add(c, ePcC, nDiv, nC85, 0, 0.015e-6);
    pc_add(c, ePcR, nC85, 0, 0, 220e3);
    pc_add(c, ePcR, nC85, nM40, 0, 22e3);
    pc_add(c, ePcR, nM40, nP40, 0, 22e3);
    pc_add(c, ePcC, nP40, 0, 0, 220e-12);
    pc_add(c, ePcC, nM40, nOut40, 0, 0.0033e-6);
    pc_add(c, ePcOpamp, nP40, nOut40, nOut40, 0.0);

    // IC39a's Sallen-Key high-pass
    pc_add(c, ePcC, nOut40, nC76, 0, 0.0022e-6);
    pc_add(c, ePcC, nC76, nP39, 0, 0.0022e-6);
    pc_add(c, ePcR, nP39, 0, 0, 47e3);
    pc_add(c, ePcR, nC76, nOut39, 0, 6.8e3);
    pc_add(c, ePcOpamp, nP39, nOut39, nOut39, 0.0);
}

static void snappy_build(tTcSnare * s, double rate) {   // notes §4: service notes p.11, grid R 3-8
    tPcCircuit * c = &s->snappy;

    pc_init(c, sSnappyNodes, rate);
    input(c, sLow, 0);
    input(c, sHigh, 1);
    input(c, sEnv4, 2);
    input(c, sEnv5, 3);
    input(c, sPulse, 4);

    // path A: C80, R299 into R298's 47 ohm, Q48 opened by ENV4
    pc_add(c, ePcC, sLow, sC80, 0, 0.022e-6);
    pc_add(c, ePcR, sC80, sColA, 0, 4.7e3);
    pc_add(c, ePcR, sColA, 0, 0, 47.0);
    power_npn(c, pc_add(c, ePcNpn, sColA, sQ48b, sSj, 0));
    pc_add(c, ePcR, sEnv4, sQ48b, 0, 220e3);

    // path B: R278 into R279's 47 ohm, Q47 opened by ENV5; Q43 holds its base for the trigger
    pc_add(c, ePcR, sHigh, sColB, 0, 2.2e3);
    pc_add(c, ePcR, sColB, 0, 0, 47.0);
    power_npn(c, pc_add(c, ePcNpn, sColB, sQ47b, sSj, 0));
    pc_add(c, ePcR, sEnv5, sQ47b, 0, 220e3);
    npn(c, pc_add(c, ePcNpn, sQ47b, sQ43b, 0, 0), false);
    pc_add(c, ePcR, sPulse, sQ43b, 0, 100e3);
    pc_add(c, ePcR, sQ43b, 0, 0, 22e3);

    // IC39b, SNAPPY (VR9 10k B) and C77 in its feedback
    pc_add(c, ePcOpamp, 0, sSj, sOut, 0.0);   // notes §4: under 4.2 V at every setting
    s->vr9 = pc_add(c, ePcR, sSj, sOut, 0, 5e3);
    pc_add(c, ePcC, sSj, sOut, 0, 10e-12);
}

static void out_build(tTcSnare * s, double rate) {   // notes §5: service notes p.11, grid Q-R 7-12
    tPcCircuit * c = &s->out;

    pc_init(c, oOutNodes, rate);
    c->tol = OUT_TOL;
    input(c, oSh1, 0);
    input(c, oSh2, 1);
    input(c, oEnv3, 2);
    input(c, oEnv2, 3);
    input(c, oSnappy, 4);

    // each shaper (notes §5) through 1.5k / 2.2k onto 47 ohm and its VCA
    pc_add(c, ePcR, oSh1, oCol1, 0, R288_R);
    pc_add(c, ePcR, oCol1, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, oCol1, oQ50b, oSj, 0), true);
    pc_add(c, ePcR, oEnv3, oQ50b, 0, 22e3);
    pc_add(c, ePcR, oSh2, oCol2, 0, R304_R);
    pc_add(c, ePcR, oCol2, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, oCol2, oQ51b, oSj, 0), true);
    pc_add(c, ePcR, oEnv2, oQ51b, 0, 220e3);

    // the snappy through C78 and R294; IC40b with LEVEL (VR8 50k B) at full; R503, C502 and the jack's two 12k
    pc_add(c, ePcC, oSnappy, oC78, 0, 0.47e-6);
    pc_add(c, ePcR, oC78, oSj, 0, 47e3);
    pc_add(c, ePcOpamp, 0, oSj, oOut, OPAMP_SAT_V);
    pc_add(c, ePcR, oSj, oOut, 0, 50e3);
    pc_add(c, ePcR, oOut, oJack, 0, 1e3);
    pc_add(c, ePcC, oJack, 0, 0, 0.01e-6);
    pc_add(c, ePcR, oJack, 0, 0, 6e3);
}

static double sd_step(tTcSnare * s, double noiseV) {   // notes §1: each part in signal order, the loads back a sample late
    double trig = (s->trigLeft > 0.0) ? TRIG_V : 0.0;

    if (trig != s->line.input[0]) {
        pc_breakpoint(&s->line);
        pc_breakpoint(&s->gate);
        pc_breakpoint(&s->hold);
    }
    s->line.input[0] = trig;
    s->line.input[1] = 0.5 * pc_node(&s->vco[0], kCmp);
    s->line.input[2] = 0.5 * pc_node(&s->vco[1], kCmp);
    s->line.input[3] = pc_node(&s->vco[0], kQb);
    s->line.input[4] = pc_node(&s->vco[1], kQb);
    pc_step(&s->line);

    double vdd = pc_node(&s->line, lVdd), pulse = pc_node(&s->line, lPulse);

    for (int k = 0; k < 2; k++) {
        s->vco[k].elem[s->inv[k]].value = vdd;   // notes §3: a comparator's swing is a source, no rebuild
        s->vco[k].input[0]              = pc_node(&s->line, (k == 0) ? lD62k : lD63k);
        s->vco[k].input[1]              = pulse;
        pc_step(&s->vco[k]);
    }

    double ac = fmin(ACC_GAIN * s->accV, OPAMP_SAT_V), q39c = pc_node(&s->line, lQ39c);   // notes §2: IC34b and IC34a

    s->gate.input[0] = ac;
    s->gate.input[1] = q39c;
    s->gate.input[2] = pulse;
    s->gate.input[3] = pc_node(&s->out, oQ50b);
    s->gate.input[4] = pc_node(&s->out, oQ51b);
    s->gate.input[5] = pc_node(&s->snappy, sQ47b);
    pc_step(&s->gate);

    if (s->snappyOn) {   // notes §4: ENV4, the noise and the snappy, until they have gone quiet
        s->hold.input[0]   = ac;
        s->hold.input[1]   = -0.1 * ac;
        s->hold.input[2]   = q39c;
        s->hold.input[3]   = pc_node(&s->snappy, sQ48b);
        pc_step(&s->hold);

        s->noise.input[0]  = noiseV;

        for (int i = 0; i < NOISE_OVER; i++) {
            pc_step(&s->noise);
        }

        s->snappy.input[0] = pc_node(&s->noise, nOut40);
        s->snappy.input[1] = pc_node(&s->noise, nOut39);
        s->snappy.input[2] = pc_node(&s->hold, hEnv4);
        s->snappy.input[3] = pc_node(&s->gate, gEnv5);
        s->snappy.input[4] = pulse;
        pc_step(&s->snappy);
        bool quiet = (fabs(pc_node(&s->snappy, sOut)) < SNAPPY_QUIET_V) && (s->snappy.input[2] < SNAPPY_OFF_V) && (s->snappy.input[3] < SNAPPY_OFF_V);

        s->snappyQuiet     = quiet ? s->snappyQuiet + s->line.dt : 0.0;
        s->snappyOn        = (s->snappyQuiet < SNAPPY_QUIET_S) || (s->trigLeft > 0.0);
    }
    s->out.input[0] = shaper(&s->sh[0], pc_node(&s->vco[0], kTri), pc_node(&s->out, oCol1), R288_R);
    s->out.input[1] = shaper(&s->sh[1], pc_node(&s->vco[1], kTri), pc_node(&s->out, oCol2), R304_R);
    s->out.input[2] = pc_node(&s->gate, gC70);
    s->out.input[3] = pc_node(&s->gate, gC79);
    s->out.input[4] = pc_node(&s->snappy, sOut);
    pc_step(&s->out);

    s->trigLeft    -= s->line.dt;
    return pc_node(&s->out, oJack);
}

void tr909sd_init(tTcSnare * s, double rate) {
    memset(s, 0, sizeof(*s));
    line_build(s, rate);
    vco_build(s, 0, rate);
    vco_build(s, 1, rate);
    gate_build(s, rate);
    hold_build(s, rate);
    noise_build(s, rate);
    snappy_build(s, rate);
    out_build(s, rate);
    s->accV           = NORMAL_CODE * 5.0 / 63.0;
    tr909sd_knobs(s, 0.5, 0.5, 0.5);
    pc_dc(&s->line);   // notes §5: each part's operating point from the ones before it
    pc_dc(&s->vco[0]);
    pc_dc(&s->vco[1]);
    s->gate.input[0]  = ACC_GAIN * s->accV;
    s->gate.input[1]  = pc_node(&s->line, lQ39c);
    s->hold.input[0]  = s->gate.input[0];
    s->hold.input[1]  = -0.1 * s->gate.input[0];
    s->hold.input[2]  = s->gate.input[1];
    s->noise.input[0] = 0.5 * B15_V;
    pc_dc(&s->gate);
    pc_dc(&s->hold);
    pc_dc(&s->noise);
    pc_dc(&s->snappy);
    pc_dc(&s->out);

    for (int i = 0; i < (int)(SETTLE_S * rate); i++) {   // notes §5
        sd_step(s, 0.5 * B15_V);
    }
}

static void wake(tTcSnare * s) {   // notes §5: a part moved; the circuit settles to it
    if (s->line.dirty || s->vco[0].dirty || s->vco[1].dirty || s->hold.dirty || s->snappy.dirty) {
        s->awake    = true;
        s->snappyOn = true;
        s->quiet    = 0.0;
    }
}

void tr909sd_knobs(tTcSnare * s, double tune, double tone, double snappy) {   // notes §3, §2, §4: the pots, all B
    pc_set(&s->line, s->vr6a, fmax(10e3 * (1.0 - tune), 1.0));
    pc_set(&s->line, s->vr6b, fmax(10e3 * tune, 1.0));
    pc_set(&s->hold, s->vr7, fmax(500e3 * tone, 1.0));
    pc_set(&s->snappy, s->vr9, fmax(10e3 * snappy, 1.0));
    wake(s);
}

void tr909sd_hit(tTcSnare * s, double gate) {   // notes §6
    double code = fmin(fmax(gate, 0.0), GATE_TOP) * 63.0 / GATE_TOP;

    s->gain     = (code < NORMAL_CODE) ? pow(code / NORMAL_CODE, SOFT_POWER) : 1.0;
    s->accV     = fmax(code, NORMAL_CODE) * 5.0 / 63.0;
    s->trigLeft = TRIG_S;
    s->awake    = true;
    s->snappyOn = true;
    s->quiet    = 0.0;
}

double tr909sd_step(tTcSnare * s, double noiseV) {
    if (!s->awake) {
        return 0.0;
    }
    double out = sd_step(s, noiseV);

    s->quiet = (fabs(out) < QUIET_V) ? s->quiet + s->line.dt : 0.0;

    if ((s->quiet > QUIET_S) && (s->trigLeft <= 0.0)) {   // notes §5
        s->awake = false;
    }
    return SD_OUT * s->gain * out;
}

bool tr909sd_awake(const tTcSnare * s) {
    return s->awake;
}

void tr909sd_parts(tTcSnare * s, double c69, double c71) {   // notes §3
    pc_set(&s->vco[0], s->cap[0], C69_F * c69);
    pc_set(&s->vco[1], s->cap[1], C71_F * c71);
    wake(s);
}
