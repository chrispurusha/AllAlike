/*
 * 909Alike - the rim shot and the hand clap as circuits: the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909RimClap.md - "// notes §k" refers there.
#include <math.h>
#include <string.h>

#include "tr909RimClap.h"

#define B15_V          (15.0)
#define OPAMP_SAT_V    (13.5)     // notes §1: an M5218's swing on +-15 V
#define OPEN_R         (1e9)      // holds a node that meets only junctions and capacitors
#define TRIG_V         (5.0)      // notes §4: the TRIG latch, a 4174 on +5 V
#define TRIG_S         (2e-3)     // one panel scan
#define LATCH_R        (600.0)    // its output resistance
#define DAC_R          (2.69e3)   // notes §4: the accent DAC's source resistance
#define GATE_TOP       (36.5)     // notes §4: the gate at full velocity, the DAC's top code
#define NORMAL_CODE    (21.0)     // a normal step's code
#define QUIET_V        (3e-5)     // notes §5: asleep once the output stays under this
#define QUIET_S        (0.5)
#define CP_QUIET_V     (1e-3)     // notes §5: the clap's noise leak through Q37
#define SETTLE_S       (0.05)     // notes §5: the parts run in at start-up
#define C112_F         (0.01e-6)  // notes §2: the parts CIRCUIT's dials move
#define C115_F         (0.027e-6)
#define C117_F         (0.0047e-6)
#define RS_OUT         (0.0928)                         // notes §6
#define CP_OUT         (0.5256)                         // notes §6, §7
#define RS_SOFT        (0.76)                           // notes §4: under a normal step, a softer hit's level law
#define CP_FLOOR       (0.245)
#define CMP_ON_R       (50.0)                           // notes §3: AN6912, an open collector at 0.15-0.2 V
#define CMP_VCM        (-1.5)                           // its inputs' top, pin 3 at ground
#define CMP_VOS        (-2e-3)
#define OTA_LOAD_R     (82e3)                           // R237
#define OTA_VT         (0.02585)
#define OTA_PIN1_R     (450.0)                          // notes §3: the BA662's control pin over -15 V
#define CP_TM          (0.24)                           // notes §3: the ADJUSTMENT
#define CP_C65_F       (0.39e-6)                        // notes §7: the electrolytics as real units measure
#define CP_C57_F       (0.38e-6)
#define CP_Q37_BR      (2.0)                            // notes §7: Q37's reverse gain, from real units' tail
#define CP_RESTART     (3)                              // notes §5: samples solved by backward Euler after a step

static void npn(tPcCircuit * c, int e, bool selected) { // notes §1: 2SC2603; (S) the VCAs' selected ones
    pc_model(c, e, 1.1e-14, 1.0, 350.0, selected ? 6.5 : 6.0);
}

static void pnp(tPcCircuit * c, int e) {   // 2SA1115, and each half of Q38's 2SA798
    pc_model(c, e, 1.2e-14, 1.0, 370.0, 6.0);
}

static void diode(tPcCircuit * c, int e) {   // 1SS133
    pc_model(c, e, 1.45e-9, 1.71, 0.0, 0.0);
}

static double code_of(double gate) {   // notes §4
    return fmin(fmax(gate, 0.0), GATE_TOP) * 63.0 / GATE_TOP;
}

// ---- The rim shot - notes §2 ------------------------------------------------------------------------------------

enum {   // notes §2: the rim shot's nodes (service notes p.11)
    rTrig = 1,
    rAcc,
    rTl,
    rNa,
    rD89k,
    rNb,
    rQ63b,
    rQ63c,
    rD90a,
    rQ64b,
    rAp,
    rAm,
    rA3,
    rQ64c,
    rEnv,
    rM1,
    rT1,
    rO1,
    rM2,
    rT2,
    rO2,
    rM3,
    rT3,
    rO3,
    rSum,
    rQ65c,
    rQ65b,
    rSj,
    rO50a,
    rH,
    rP,
    rM50,
    rO50b,
    rJack,
    rRsNodes
};

static void rs_build(tTcRim * r, double rate) {   // notes §2: the rim shot, service notes p.11
    tPcCircuit * c = &r->c;

    pc_init(c, rRsNodes, rate);
    pc_input(c, pc_add(c, ePcV, rTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, rAcc, 0, 0, 0.0), 1);

    // C111 and D89 put the trigger's rising edge on the resonators' (+); R399 turns Q63 on for it
    pc_add(c, ePcR, rTrig, rTl, 0, LATCH_R);
    pc_add(c, ePcC, rTl, rNa, 0, 0.018e-6);
    diode(c, pc_add(c, ePcDiode, rNa, rD89k, 0, 0.0));
    pc_add(c, ePcR, rD89k, rNb, 0, 22e3);
    pc_add(c, ePcR, rNb, 0, 0, 22e3);
    pc_add(c, ePcR, rNa, rQ63b, 0, 22e3);
    pc_add(c, ePcR, rQ63b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, rQ63c, rQ63b, 0, 0), false);
    pc_add(c, ePcR, rQ63c, 0, 0, OPEN_R);

    // IC48b, x3.13 of the accent DAC; Q64 passes it to C119 while Q63 conducts
    pc_add(c, ePcR, rAcc, rAp, 0, DAC_R);
    pc_add(c, ePcOpamp, rAp, rAm, rA3, OPAMP_SAT_V);
    pc_add(c, ePcR, rAm, 0, 0, 4.7e3);
    pc_add(c, ePcR, rAm, rA3, 0, 10e3);
    diode(c, pc_add(c, ePcDiode, rD90a, rQ63c, 0, 0.0));
    pc_add(c, ePcR, rQ64b, rD90a, 0, 47e3);
    pc_add(c, ePcR, rQ64b, rA3, 0, 1e6);
    pnp(c, pc_add(c, ePcPnp, rQ64c, rQ64b, rA3, 0));
    pc_add(c, ePcR, rQ64c, rEnv, 0, 2.7e3);
    pc_add(c, ePcC, rEnv, 0, 0, 0.047e-6);

    // IC48a, IC49a and IC49b: a bridged T in each one's feedback, the pulse on each (+)
    pc_add(c, ePcOpamp, rNb, rM1, rO1, OPAMP_SAT_V);
    pc_add(c, ePcR, rM1, rO1, 0, 470e3);
    pc_add(c, ePcC, rM1, rT1, 0, 0.01e-6);
    r->c112 = pc_add(c, ePcC, rT1, rO1, 0, C112_F);
    pc_add(c, ePcR, rT1, 0, 0, 2.2e3);
    pc_add(c, ePcOpamp, rNb, rM2, rO2, OPAMP_SAT_V);
    pc_add(c, ePcR, rM2, rO2, 0, 330e3);
    pc_add(c, ePcC, rM2, rT2, 0, 0.027e-6);
    r->c115 = pc_add(c, ePcC, rT2, rO2, 0, C115_F);
    pc_add(c, ePcR, rT2, 0, 0, 2.2e3);
    pc_add(c, ePcOpamp, rNb, rM3, rO3, OPAMP_SAT_V);
    pc_add(c, ePcR, rM3, rO3, 0, 470e3);
    pc_add(c, ePcC, rM3, rT3, 0, 0.0047e-6);
    r->c117 = pc_add(c, ePcC, rT3, rO3, 0, C117_F);
    pc_add(c, ePcR, rT3, 0, 0, 2.2e3);

    // R408, R415, R417 (3.3k, the late boards') into D91/D92
    pc_add(c, ePcR, rO1, rSum, 0, 12e3);
    pc_add(c, ePcR, rO2, rSum, 0, 12e3);
    pc_add(c, ePcR, rO3, rSum, 0, 3.3e3);
    diode(c, pc_add(c, ePcDiode, rSum, 0, 0, 0.0));
    diode(c, pc_add(c, ePcDiode, 0, rSum, 0, 0.0));

    // R423 and R418 onto Q65's collector; C119 through R403 opens it into IC50a
    pc_add(c, ePcR, rSum, rQ65c, 0, 12e3);
    pc_add(c, ePcR, rQ65c, 0, 0, 680.0);
    npn(c, pc_add(c, ePcNpn, rQ65c, rQ65b, rSj, 0), true);
    pc_add(c, ePcR, rEnv, rQ65b, 0, 1e6);
    pc_add(c, ePcOpamp, 0, rSj, rO50a, OPAMP_SAT_V);
    pc_add(c, ePcR, rSj, rO50a, 0, 100e3);   // LEVEL (VR19 100k B) at full
    pc_add(c, ePcC, rSj, rO50a, 0, 220e-12);

    // IC50b's high-pass, then R515, C506 and the jack's two 12k
    pc_add(c, ePcC, rO50a, rH, 0, 0.01e-6);
    pc_add(c, ePcC, rH, rP, 0, 0.01e-6);
    pc_add(c, ePcR, rP, 0, 0, 220e3);
    pc_add(c, ePcR, rH, rM50, 0, 22e3);
    pc_add(c, ePcR, rM50, 0, 0, 4.7e3);
    pc_add(c, ePcR, rM50, rO50b, 0, 4.7e3);
    pc_add(c, ePcOpamp, rP, rM50, rO50b, OPAMP_SAT_V);
    pc_add(c, ePcR, rO50b, rJack, 0, 1e3);
    pc_add(c, ePcC, rJack, 0, 0, 0.01e-6);
    pc_add(c, ePcR, rJack, 0, 0, 6e3);
}

static double rs_one(tTcRim * r) {
    double trig = (r->trigLeft > 0.0) ? TRIG_V : 0.0;

    if (trig != r->c.input[0]) {
        pc_breakpoint(&r->c);
    }
    r->c.input[0] = trig;
    r->c.input[1] = r->acc;
    pc_step(&r->c);
    r->trigLeft  -= r->c.dt;
    return pc_node(&r->c, rJack);
}

void tr909rs_init(tTcRim * r, double rate) {
    memset(r, 0, sizeof(*r));
    r->acc        = NORMAL_CODE * 5.0 / 63.0;
    rs_build(r, rate);
    r->c.input[1] = r->acc;
    pc_dc(&r->c);

    for (int i = 0; i < (int)(SETTLE_S * rate); i++) {
        rs_one(r);
    }
}

void tr909rs_hit(tTcRim * r, double gate) {   // notes §4
    double code = code_of(gate);

    r->gain     = (code < NORMAL_CODE) ? pow(code / NORMAL_CODE, RS_SOFT) : 1.0;
    r->acc      = fmax(code, NORMAL_CODE) * 5.0 / 63.0;
    r->trigLeft = TRIG_S;
    r->awake    = true;
    r->quiet    = 0.0;
}

double tr909rs_step(tTcRim * r) {
    if (!r->awake) {
        return 0.0;
    }
    double out = rs_one(r);

    r->quiet = (fabs(out) < QUIET_V) ? r->quiet + r->c.dt : 0.0;

    if ((r->quiet > QUIET_S) && (r->trigLeft <= 0.0)) {   // notes §5
        r->awake = false;
    }
    return RS_OUT * r->gain * out;
}

bool tr909rs_awake(const tTcRim * r) {
    return r->awake;
}

void tr909rs_parts(tTcRim * r, double c112, double c115, double c117) {   // notes §2
    pc_set(&r->c, r->c112, C112_F * c112);
    pc_set(&r->c, r->c115, C115_F * c115);
    pc_set(&r->c, r->c117, C117_F * c117);
}

// ---- The hand clap - notes §3 -----------------------------------------------------------------------------------

enum {   // notes §3: the trigger's gate, IC26a's accent, and Q38 into IC30's control pin
    gTrig = 1,
    gAcc,
    gQ86cIn,
    gNB15,
    gAp,
    gAm,
    gA26,
    gQ35b,
    gQ35c,
    gQ36b,
    gG,
    gN4,
    gLb,
    gE38,
    gRb,
    gTmw,
    gLc,
    gQ,
    gGateNodes
};

enum {   // notes §3: IC29's four comparators and Q86 on C65
    eN4In = 1,
    eLbIn,
    eNB15,
    eM5,
    eM10,
    eC62,
    eOb,
    eP,
    eK,
    eOc,
    eE1,
    eDp,
    eOd,
    eQ86b,
    eQ86c,
    eEnvNodes
};

enum {   // notes §3: IC26b's band-pass, IC30's input and output, Q37's reverb with C59/C61 for its base, IC28a and the jack
    nNoiseIn = 1,
    nOtaIn,
    nGIn,
    nC59,
    nC61,
    nX,
    nNm,
    nO26b,
    nC56,
    nP2,
    nO6,
    nC55,
    nR1,
    nQ37c,
    nQ37b,
    nSj,
    nO28,
    nJack,
    nSoundNodes
};

static void cp_build(tTcClap * p, double rate) {   // notes §3: the hand clap, service notes p.11
    tPcCircuit * c = &p->gate;

    pc_init(c, gGateNodes, rate);
    pc_input(c, pc_add(c, ePcV, gTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, gAcc, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, gQ86cIn, 0, 0, 0.0), 2);
    pc_add(c, ePcV, gNB15, 0, 0, -B15_V);

    // IC26a: 3.23 x the accent DAC + 1.5 V (R496 to -15 V)
    pc_add(c, ePcR, gAcc, gAp, 0, DAC_R);
    pc_add(c, ePcOpamp, gAp, gAm, gA26, OPAMP_SAT_V);
    pc_add(c, ePcR, gAm, 0, 0, 4.7e3);
    pc_add(c, ePcR, gAm, gA26, 0, 10e3);
    pc_add(c, ePcR, gAm, gNB15, 0, 100e3);

    // Q35 and Q36 pass it to R213/R218 (and D52, in sound) for the trigger
    pc_add(c, ePcR, gTrig, gQ35b, 0, 22e3 + LATCH_R);
    pc_add(c, ePcR, gQ35b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, gQ35c, gQ35b, 0, 0), false);
    pc_add(c, ePcR, gQ35c, gQ36b, 0, 22e3);
    pc_add(c, ePcR, gQ36b, gA26, 0, 10e3);
    pnp(c, pc_add(c, ePcPnp, gG, gQ36b, gA26, 0));
    pc_add(c, ePcR, gG, gN4, 0, 22e3);
    pc_add(c, ePcR, gN4, gNB15, 0, 22e3);

    // Q38 shares R235's current between IC30's control pin and -15 V: R224/R238 from Q86 on one base, TM's offset
    // (R494, R230) on the other; the control pin a diode and 450 ohm over -15 V
    pc_add(c, ePcR, gQ86cIn, gLb, 0, 470e3);
    pc_add(c, ePcR, gLb, 0, 0, 15e3);
    pc_add(c, ePcR, gA26, gE38, 0, 15e3);
    pnp(c, pc_add(c, ePcPnp, gLc, gLb, gE38, 0));
    pnp(c, pc_add(c, ePcPnp, gNB15, gRb, gE38, 0));
    pc_add(c, ePcR, gTmw, gRb, 0, 47e3);
    pc_add(c, ePcR, gRb, 0, 0, 2.2e3);
    p->tmLow  = pc_add(c, ePcR, gNB15, gTmw, 0, 10e3 * CP_TM);
    p->tmHigh = pc_add(c, ePcR, gTmw, 0, 0, 10e3 * (1.0 - CP_TM));
    diode(c, pc_add(c, ePcDiode, gLc, gQ, 0, 0.0));
    pc_add(c, ePcR, gQ, gNB15, 0, OTA_PIN1_R);
    pc_add(c, ePcR, gLc, gNB15, 0, OPEN_R);

    c         = &p->env;
    pc_init(c, eEnvNodes, rate);
    pc_input(c, pc_add(c, ePcV, eN4In, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, eLbIn, 0, 0, 0.0), 1);
    pc_add(c, ePcV, eNB15, 0, 0, -B15_V);

    // R219, R217, R214: -5 V and -10 V; each comparator an open collector to -15 V
    pc_add(c, ePcR, 0, eM5, 0, 4.7e3);
    pc_add(c, ePcR, eM5, eM10, 0, 4.7e3);
    pc_add(c, ePcR, eM10, eNB15, 0, 4.7e3);
    p->cmp[0] = pc_add(c, ePcR, eC62, eNB15, 0, OPEN_R);    // a: 5+ -10 V, 4- the trigger
    pc_add(c, ePcC, eC62, 0, 0, 0.027e-6);
    pc_add(c, ePcR, eC62, 0, 0, 1e6);
    p->cmp[1] = pc_add(c, ePcR, eOb, eNB15, 0, OPEN_R);    // b: 9+ C62, 8- -5 V: the window
    pc_add(c, ePcR, eOb, eP, 0, 2.7e3);
    pc_add(c, ePcR, eP, 0, 0, 5.6e3);
    pc_add(c, ePcC, eOb, eK, 0, 0.001e-6);
    diode(c, pc_add(c, ePcDiode, eNB15, eK, 0, 0.0));
    pc_add(c, ePcR, eK, eQ86b, 0, 68e3);
    p->cmp[2] = pc_add(c, ePcR, eOc, eNB15, 0, CMP_ON_R);    // c: 7+ -5 V, 6- the window
    pc_add(c, ePcR, eOc, 0, 0, 82e3);
    diode(c, pc_add(c, ePcDiode, eOc, eE1, 0, 0.0));
    pc_add(c, ePcC, eE1, 0, 0, CP_C65_F);
    pc_add(c, ePcR, eE1, eDp, 0, 1e6);
    pc_add(c, ePcC, eOd, eDp, 0, 220e-12);
    p->cmp[3] = pc_add(c, ePcR, eOd, eNB15, 0, CMP_ON_R);    // d: 11+ C65 through R225, 10- the window's divider
    pc_add(c, ePcR, eOd, 0, 0, 10e3);
    pc_add(c, ePcR, eOd, eQ86b, 0, 18e3);

    // Q86 slams C65 to -15 V through R223; R224 to Q38's base
    npn(c, pc_add(c, ePcNpn, eQ86c, eQ86b, eNB15, 0), false);
    pc_add(c, ePcR, eE1, eQ86c, 0, 330.0);
    pc_add(c, ePcR, eQ86c, eLbIn, 0, 470e3);

    c         = &p->sound;
    pc_init(c, nSoundNodes, rate);
    pc_input(c, pc_add(c, ePcV, nNoiseIn, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, nOtaIn, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, nGIn, 0, 0, 0.0), 2);

    // IC26b's band-pass on the noise
    pc_add(c, ePcR, nNoiseIn, nX, 0, 47e3);
    pc_add(c, ePcR, nX, 0, 0, 10e3);
    pc_add(c, ePcC, nX, nNm, 0, 0.0047e-6);
    pc_add(c, ePcC, nX, nO26b, 0, 0.0047e-6);
    pc_add(c, ePcR, nNm, nO26b, 0, 150e3);
    pc_add(c, ePcOpamp, 0, nNm, nO26b, OPAMP_SAT_V);

    // C56, R202 and R201 into IC30's (-); its output current comes in as a source behind R237, C58 into IC28a
    pc_add(c, ePcC, nO26b, nC56, 0, 0.022e-6);
    pc_add(c, ePcR, nC56, nP2, 0, 39e3);
    pc_add(c, ePcR, nP2, 0, 0, 1e3);
    pc_add(c, ePcR, nOtaIn, nO6, 0, OTA_LOAD_R);
    pc_add(c, ePcC, nO6, nSj, 0, 0.001e-6);

    // D52 charges C59 from Q36; R233 into C61 (D53 holds it off -0.6 V), R234 to Q37's base
    diode(c, pc_add(c, ePcDiode, nGIn, nC59, 0, 0.0));
    pc_add(c, ePcC, nC59, 0, 0, 0.1e-6);
    pc_add(c, ePcR, nC59, nC61, 0, 470e3);
    pc_add(c, ePcC, nC61, 0, 0, 0.1e-6);
    diode(c, pc_add(c, ePcDiode, 0, nC61, 0, 0.0));
    pc_add(c, ePcR, nC61, nQ37b, 0, 470e3);

    // the reverb: C55, R204, C57, R205 and R203 onto Q37's collector
    pc_add(c, ePcC, nO26b, nC55, 0, 0.47e-6);
    pc_add(c, ePcR, nC55, nR1, 0, 1e3);
    pc_add(c, ePcC, nR1, 0, 0, CP_C57_F);
    pc_add(c, ePcR, nR1, nQ37c, 0, 3.3e3);
    pc_add(c, ePcR, nQ37c, 0, 0, 47.0);
    pc_model(c, pc_add(c, ePcNpn, nQ37c, nQ37b, nSj, 0), 1.1e-14, 1.0, 350.0, CP_Q37_BR);

    // IC28a with LEVEL (VR20 50k B) at full, R518, C507 and the jack's two 12k
    pc_add(c, ePcOpamp, 0, nSj, nO28, OPAMP_SAT_V);
    pc_add(c, ePcR, nSj, nO28, 0, 50e3);
    pc_add(c, ePcR, nO28, nJack, 0, 1e3);
    pc_add(c, ePcC, nJack, 0, 0, 0.01e-6);
    pc_add(c, ePcR, nJack, 0, 0, 6e3);
}

static double cmp_in(const tPcCircuit * c, int node) {   // notes §3: above -1.5 V an input reads -1.5 V
    return fmin(pc_node(c, node), CMP_VCM);
}

static void cp_comparators(tTcClap * p) {   // notes §3: each a switch, from the last sample's inputs
    tPcCircuit * e         = &p->env;
    int          was       = p->cmpOn;
    const int    pin[4][2] = {{eM10, eN4In}, {eC62, eM5}, {eM5, eOb}, {eDp, eP}};

    for (int i = 0; i < 4; i++) {
        double d = cmp_in(e, pin[i][0]) - cmp_in(e, pin[i][1]) + CMP_VOS;

        pc_set(e, p->cmp[i], (d < 0.0) ? CMP_ON_R : OPEN_R);
        p->cmpOn = (d < 0.0) ? (p->cmpOn | (1 << i)) : (p->cmpOn & ~(1 << i));
    }

    p->cmpRestart = (p->cmpOn != was) ? CP_RESTART : p->cmpRestart - 1;

    if (p->cmpRestart > 0) {   // notes §5
        pc_breakpoint(e);
    }
}

static double cp_one(tTcClap * p, double noise) {   // notes §3: gate, env, the OTA between, then sound
    double trig = (p->trigLeft > 0.0) ? TRIG_V : 0.0;

    p->restart        = (trig != p->gate.input[0]) ? CP_RESTART : p->restart - 1;

    if (p->restart > 0) {   // notes §5
        pc_breakpoint(&p->gate);
        pc_breakpoint(&p->sound);
    }
    p->gate.input[0]  = trig;
    p->gate.input[1]  = p->acc;
    p->gate.input[2]  = pc_node(&p->env, eQ86c);
    pc_step(&p->gate);

    cp_comparators(p);
    p->env.input[0]   = pc_node(&p->gate, gN4);
    p->env.input[1]   = pc_node(&p->gate, gLb);
    pc_step(&p->env);

    double iabc = fmax(pc_node(&p->gate, gQ) + B15_V, 0.0) / OTA_PIN1_R;
    double ota  = iabc * tanh(-pc_node(&p->sound, nP2) / (2.0 * OTA_VT)) * OTA_LOAD_R;

    p->sound.input[0] = noise;
    p->sound.input[1] = fmin(fmax(ota, -OPAMP_SAT_V), OPAMP_SAT_V);
    p->sound.input[2] = pc_node(&p->gate, gG);
    pc_step(&p->sound);

    p->trigLeft      -= p->gate.dt;
    return pc_node(&p->sound, nJack);
}

void tr909cp_init(tTcClap * p, double rate) {
    memset(p, 0, sizeof(*p));
    p->acc            = NORMAL_CODE * 5.0 / 63.0;
    cp_build(p, rate);
    p->gate.input[1]  = p->acc;
    p->sound.input[0] = 7.5;

    for (int k = 0; k < 3; k++) {   // notes §5: each part's operating point with the others'
        pc_dc(&p->gate);
        p->env.input[0]   = pc_node(&p->gate, gN4);
        p->env.input[1]   = pc_node(&p->gate, gLb);
        cp_comparators(p);
        pc_dc(&p->env);
        p->gate.input[2]  = pc_node(&p->env, eQ86c);
        p->sound.input[2] = pc_node(&p->gate, gG);
        pc_dc(&p->sound);
    }

    for (int i = 0; i < (int)(SETTLE_S * rate); i++) {
        cp_one(p, 7.5);
    }
}

void tr909cp_hit(tTcClap * p, double gate) {   // notes §4
    double code = code_of(gate);

    p->gain     = (code < NORMAL_CODE) ? CP_FLOOR + (1.0 - CP_FLOOR) * code / NORMAL_CODE : 1.0;
    p->acc      = fmax(code, NORMAL_CODE) * 5.0 / 63.0;
    p->trigLeft = TRIG_S;
    p->awake    = true;
    p->quiet    = 0.0;
}

double tr909cp_step(tTcClap * p, double noiseV) {
    if (!p->awake) {
        return 0.0;
    }
    double out = cp_one(p, noiseV);

    p->quiet = (fabs(out) < CP_QUIET_V) ? p->quiet + p->gate.dt : 0.0;

    if ((p->quiet > QUIET_S) && (p->trigLeft <= 0.0)) {   // notes §5
        p->awake = false;
    }
    return CP_OUT * p->gain * out;
}

bool tr909cp_awake(const tTcClap * p) {
    return p->awake;
}
