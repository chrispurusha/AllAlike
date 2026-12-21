/*
 * 909Alike - the low, mid and high toms: each from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Tom.md - "// notes §k" refers there.
#include <math.h>
#include <string.h>

#include "tr909Tom.h"

#define B15_V          (15.0)
#define OPAMP_SAT_V    (13.5)   // an M5218's swing on +-15 V
#define LINEAR         (0.0)    // notes §2: an op-amp that never nears its swing
#define NEWTON_TOL     (1e-4)   // notes §2: volts, the junctions' tolerance
#define CMP_SAT_V      (14.0)   // notes §3: the VCOs' comparators, lightly loaded
#define CMP_THRESH     (0.5)    // R128 / (R128 + R130)
#define R134_R         (47e3)   // notes §3: the inverters into the integrator
#define GATE_OHM_V     (1000.0) // notes §3: the two 4069UB gates' channel, ohms x supply volts
#define OPEN_R         (1e9)    // holds a node that meets only junctions and capacitors
#define STRAY_F        (47e-12) // notes §2: a floating line's wiring and junctions
#define TRIG_V         (5.0)    // the TRIG latch, a 4174 on +5 V
#define TRIG_S         (2e-3)   // one panel scan
#define LATCH_R        (600.0)  // its output resistance
#define DAC_R          (2.69e3) // the accent DAC's source resistance
#define QUIET_V        (3e-4)   // notes §2: asleep once the jack stays under this, volts
#define QUIET_S        (0.5)
#define SETTLE_S       (0.1)    // notes §2: the VCOs have no DC point; they run in
#define GATE_TOP       (36.5)   // notes §5: the gate at full velocity, the DAC's top code
#define NORMAL_CODE    (21.0)   // a normal step's code
#define SOFT_POWER     (0.78)   // notes §5: under it, a softer hit's level law

typedef struct {                // notes §1: what differs between the three toms
    double vco[3];              // VCO1, VCO2, VCO3
    double clip;                // the clipper's capacitor
    double env1, env3, env2;
    double pan;                 // the jack board's two resistors in parallel
    double out;                 // notes §6
} tTomParts;

static const tTomParts kTom[3] = {
    {{22e-9, 33e-9,  12e-9},   0.01e-6, 0.22e-6, 0.056e-6, 0.68e-6, 8.2e3 * 15e3 / 23.2e3, 0.1873}, // C18-20, C24, C22, C25, C21/23
    {{18e-9, 27e-9,  10e-9}, 0.0068e-6, 0.15e-6, 0.056e-6, 0.47e-6,                   6e3, 0.1870}, // C32-34, C38, C36, C39, C35/37
    {{15e-9, 22e-9, 8.2e-9}, 0.0056e-6, 0.15e-6, 0.047e-6, 0.47e-6, 8.2e3 * 15e3 / 23.2e3, 0.1951}, // C97/102/103, C101, C99, C106, C98/100
};

static void npn(tPcCircuit * c, int e, bool selected) {   // 2SC2603; (S) the VCAs' selected ones
    pc_model(c, e, 1.1e-14, 1.0, 350.0, selected ? 6.5 : 6.0);
}

static void pnp(tPcCircuit * c, int e) {   // 2SA1115
    pc_model(c, e, 1.2e-14, 1.0, 370.0, 6.0);
}

static void diode(tPcCircuit * c, int e, double count) {   // 1SS133, count of them in parallel
    pc_model(c, e, 1.45e-9 * count, 1.71, 0.0, 0.0);
}

// ---- The partitions - notes §2 ----------------------------------------------------------------------------------

enum {   // notes §2: the trigger, the accent, line A, TUNE's VDD and VSS, the envelopes and the noise burst's gate
    tTrig = 1,
    tAcc,
    tTriMin,
    tB1In,
    tB2In,
    tB3In,
    tQ33bIn,
    tB15,
    tNB15,
    tTrL,
    tQ25b,
    tQ25c,
    tQ24b,
    tQ24e,
    tLineA,
    tAp,
    tAm,
    tAo,
    tQ29e,
    tQ29b,
    tD42a,
    tG,
    tC36,
    tC39,
    tC35,
    tVr,
    tC37,
    tD35k,
    tCm,
    tQ30b,
    tC30,
    tC31,
    tTop,
    tWiper,
    tBot,
    tVddO,
    tVdd,
    tVssM,
    tVssO,
    tVss,
    tD2k,
    tQ34b,
    tQ34c,
    tC54,
    tTrigNodes
};

enum {   // notes §3: the three VCOs' resets and integrators; each one's comparator and inverters are its input vInv
    vLineA    = 1,
    vInv,
    vD35k     = vInv + 3,
    vCm       = vD35k + 3,
    vSj       = vCm + 3,
    vTri      = vSj + 3,
    vQb       = vTri + 3,
    vQc       = vQb + 3,
    vVcoNodes = vQc + 3
};

enum {   // notes §4: the three shapers and VCO1's clipper
    sTri1 = 1,
    sTri2,
    sTri3,
    sLineA,
    sN1,
    sN2,
    sN3,
    sS1,
    sS2,
    sS3,
    sC38,
    sQb,
    sQc,
    sShapeNodes
};

enum {   // notes §4: the tom noise, the three VCAs, IC23a and the jack
    aS1 = 1,
    aS2,
    aS3,
    aC36,
    aC37,
    aC39,
    aNoise,
    aQ34c,
    aNa,
    aNb,
    aNp,
    aNo,
    aC53,
    aN47,
    aQ33b,
    aNsj,
    aBus,
    aN1,
    aN2,
    aN3,
    aB1,
    aB2,
    aB3,
    aSj,
    aOut,
    aJack,
    aVcaNodes
};

static void input(tPcCircuit * c, int node, int which) {
    pc_input(c, pc_add(c, ePcV, node, 0, 0, 0.0), which);
}

static void trig_build(tTcTom * t, const tTomParts * p, double rate) {   // notes §2, MT designators
    tPcCircuit * c = &t->trig;

    pc_init(c, tTrigNodes, rate);
    input(c, tTrig, 0);
    input(c, tAcc, 1);
    input(c, tTriMin, 2);
    input(c, tB1In, 3);
    input(c, tB2In, 4);
    input(c, tB3In, 5);
    input(c, tQ33bIn, 6);
    pc_add(c, ePcV, tB15, 0, 0, B15_V);
    pc_add(c, ePcV, tNB15, 0, 0, -B15_V);

    // Q25 for the trigger; Q24 lifts line A to +15 V through R152
    pc_add(c, ePcR, tTrig, tTrL, 0, LATCH_R);
    pc_add(c, ePcR, tTrL, tQ25b, 0, 22e3);
    pc_add(c, ePcR, tQ25b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, tQ25c, tQ25b, 0, 0), false);
    pc_add(c, ePcR, tQ25c, tQ24b, 0, 22e3);
    pc_add(c, ePcR, tB15, tQ24b, 0, 10e3);
    pc_add(c, ePcR, tB15, tQ24e, 0, 100.0);
    pnp(c, pc_add(c, ePcPnp, tLineA, tQ24b, tQ24e, 0));
    pc_add(c, ePcR, tLineA, 0, 0, OPEN_R);
    pc_add(c, ePcC, tLineA, 0, 0, STRAY_F);

    // notes §2: line A's loads between hits, the three VCOs' D35 and R123/R124 as one, to the lowest triangle
    diode(c, pc_add(c, ePcDiode, tLineA, tD35k, 0, 0.0), 3.0);
    pc_add(c, ePcR, tD35k, tCm, 0, 10e3 / 3.0);
    pc_add(c, ePcR, tCm, tTriMin, 0, 100e3 / 3.0);
    pc_add(c, ePcR, tLineA, tQ30b, 0, 1e6 / 3.0);   // and the three R133 into Q30's base-emitter junction
    pc_model(c, pc_add(c, ePcDiode, tQ30b, 0, 0, 0.0), 3.0 * 1.1e-14, 1.0, 0.0, 0.0);

    // IC23b, 3.17 x the accent DAC + 0.68 V; Q29 puts it on G while Q25 conducts (D42)
    pc_add(c, ePcR, tAcc, tAp, 0, DAC_R);
    pc_add(c, ePcOpamp, tAp, tAm, tAo, OPAMP_SAT_V);
    pc_add(c, ePcR, tAm, 0, 0, 4.7e3);
    pc_add(c, ePcR, tAm, tAo, 0, 10e3);
    pc_add(c, ePcR, tAm, tNB15, 0, 220e3);
    pc_add(c, ePcR, tAo, tQ29e, 0, 100.0);
    pc_add(c, ePcR, tAo, tD42a, 0, 100e3);
    pc_add(c, ePcR, tD42a, tQ29b, 0, 100e3);
    diode(c, pc_add(c, ePcDiode, tD42a, tQ25c, 0, 0.0), 1.0);
    pnp(c, pc_add(c, ePcPnp, tG, tQ29b, tQ29e, 0));
    pc_add(c, ePcR, tG, 0, 0, OPEN_R);
    pc_add(c, ePcC, tG, 0, 0, STRAY_F);

    // ENV1 (D29, C36) to Q26 through R168; ENV3 (D43, C39) to Q28 through R174
    diode(c, pc_add(c, ePcDiode, tG, tC36, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC36, 0, 0, p->env1);
    pc_add(c, ePcR, tC36, tB1In, 0, 470e3);
    diode(c, pc_add(c, ePcDiode, tG, tC39, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC39, 0, 0, p->env3);
    pc_add(c, ePcR, tC39, tB3In, 0, 470e3);

    // ENV2: D30 into C35, DECAY (VR14 500k B) and R171 drain it, R161 fills C37, which R170 and R169 take to Q27, Q26
    diode(c, pc_add(c, ePcDiode, tG, tC35, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC35, 0, 0, p->env2);
    t->decay  = pc_add(c, ePcR, tC35, tVr, 0, 250e3);
    pc_add(c, ePcR, tVr, 0, 0, 56e3);
    pc_add(c, ePcR, tC35, tC37, 0, 100e3);
    pc_add(c, ePcC, tC37, 0, 0, p->env2);
    pc_add(c, ePcR, tC37, tB2In, 0, 220e3);
    pc_add(c, ePcR, tC37, tB1In, 0, 220e3);

    // notes §3: TUNE (R172 68k, VR13 10k B, R173 10k), IC20a's VDD; the pitch envelope (D37/C30, D36/C31) on IC20b's VSS
    pc_add(c, ePcR, tB15, tTop, 0, 68e3);
    t->tuneHi = pc_add(c, ePcR, tTop, tWiper, 0, 5e3);
    t->tuneLo = pc_add(c, ePcR, tWiper, tBot, 0, 5e3);
    pc_add(c, ePcR, tBot, 0, 0, 10e3);
    pc_add(c, ePcOpamp, tWiper, tVdd, tVddO, LINEAR);
    pc_add(c, ePcR, tVddO, tVdd, 0, 1e3);
    diode(c, pc_add(c, ePcDiode, tLineA, tC30, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC30, 0, 0, 0.1e-6);
    diode(c, pc_add(c, ePcDiode, tLineA, tC31, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC31, 0, 0, 0.047e-6);
    pc_add(c, ePcR, tVdd, tVssM, 0, 100e3);
    pc_add(c, ePcR, tC30, tVssM, 0, 2.2e6);
    pc_add(c, ePcR, tC31, tVssM, 0, 470e3);
    pc_add(c, ePcR, tVssM, tVss, 0, 100e3);
    pc_add(c, ePcOpamp, 0, tVssM, tVssO, LINEAR);
    pc_add(c, ePcR, tVssO, tVss, 0, 1e3);

    // notes §4: the tom noise's gate: TRIG through D2 turns Q34 on; G fills C54 through D44, which R198/R200 empty into Q33
    diode(c, pc_add(c, ePcDiode, tTrL, tD2k, 0, 0.0), 1.0);
    pc_add(c, ePcR, tD2k, tQ34b, 0, 22e3);
    pc_add(c, ePcR, tQ34b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, tQ34c, tQ34b, 0, 0), false);
    diode(c, pc_add(c, ePcDiode, tG, tC54, 0, 0.0), 1.0);
    pc_add(c, ePcC, tC54, 0, 0, 0.0022e-6);   // notes §4: C54 as drawn
    pc_add(c, ePcR, tC54, tQ34c, 0, 100e3);
    pc_add(c, ePcR, tQ34c, tQ33bIn, 0, 100e3);
}

static void vco_build(tTcTom * t, const tTomParts * p, double rate) {   // notes §3: IC21, Q30, C32 and their kin, three times
    tPcCircuit * c = &t->vco;

    pc_init(c, vVcoNodes, rate);
    input(c, vLineA, 0);

    for (int k = 0; k < 3; k++) {
        input(c, vInv + k, 1 + k);

        // the reset: line A through D35 and R123 holds the comparator's (-) high, and through R133 turns Q30 on across C32
        diode(c, pc_add(c, ePcDiode, vLineA, vD35k + k, 0, 0.0), 1.0);
        pc_add(c, ePcR, vD35k + k, vCm + k, 0, 10e3);
        pc_add(c, ePcR, vCm + k, vTri + k, 0, 100e3);
        pc_add(c, ePcR, vLineA, vQb + k, 0, 1e6);
        npn(c, pc_add(c, ePcNpn, vQc + k, vQb + k, vSj + k, 0), false);
        pc_add(c, ePcR, vQc + k, vTri + k, 0, 10e3);

        // IC21b integrates the inverters' VDD or VSS through R134
        pc_add(c, ePcR, vInv + k, vSj + k, 0, R134_R);
        t->cap[k] = pc_add(c, ePcC, vSj + k, vTri + k, 0, p->vco[k]);
        pc_add(c, ePcOpamp, 0, vSj + k, vTri + k, OPAMP_SAT_V);
    }
}

static void shape_build(tTcTom * t, const tTomParts * p, double rate) {   // notes §4
    tPcCircuit * c = &t->shape;

    pc_init(c, sShapeNodes, rate);
    input(c, sTri1, 0);
    input(c, sTri2, 1);
    input(c, sTri3, 2);
    input(c, sLineA, 3);
    input(c, sN1, 4);
    input(c, sN2, 5);
    input(c, sN3, 6);

    // VCO1: R164 into D38/D39, Q23 (R163) across it while C38 (from line A through D31) holds its base through R162
    pc_add(c, ePcR, sTri1, sS1, 0, 10e3);
    pc_add(c, ePcR, sTri1, sQc, 0, 1e3);
    npn(c, pc_add(c, ePcNpn, sQc, sQb, sS1, 0), false);
    pc_add(c, ePcR, sC38, sQb, 0, 1e6);
    pc_add(c, ePcC, sC38, 0, 0, p->clip);
    pc_add(c, ePcR, sC38, 0, 0, OPEN_R);
    diode(c, pc_add(c, ePcDiode, sLineA, sC38, 0, 0.0), 1.0);
    diode(c, pc_add(c, ePcDiode, sS1, 0, 0, 0.0), 1.0);
    diode(c, pc_add(c, ePcDiode, 0, sS1, 0, 0.0), 1.0);
    pc_add(c, ePcR, sS1, sN1, 0, 2.2e3);

    // VCO2: R166, D40/D41, R167; VCO3: R181, D46/D47, R176
    pc_add(c, ePcR, sTri2, sS2, 0, 10e3);
    diode(c, pc_add(c, ePcDiode, sS2, 0, 0, 0.0), 1.0);
    diode(c, pc_add(c, ePcDiode, 0, sS2, 0, 0.0), 1.0);
    pc_add(c, ePcR, sS2, sN2, 0, 2.2e3);
    pc_add(c, ePcR, sTri3, sS3, 0, 10e3);
    diode(c, pc_add(c, ePcDiode, sS3, 0, 0, 0.0), 1.0);
    diode(c, pc_add(c, ePcDiode, 0, sS3, 0, 0.0), 1.0);
    pc_add(c, ePcR, sS3, sN3, 0, 2.2e3);
}

static void vca_build(tTcTom * t, const tTomParts * p, double rate) {   // notes §4: TOM NOISE (IC27), Q26, Q27, Q28 into IC23a
    tPcCircuit * c = &t->vca;

    pc_init(c, aVcaNodes, rate);
    input(c, aS1, 0);
    input(c, aS2, 1);
    input(c, aS3, 2);
    input(c, aC36, 3);
    input(c, aC37, 4);
    input(c, aC39, 5);
    input(c, aNoise, 6);
    input(c, aQ34c, 7);

    // the noise: R190/C161, then IC27b's Sallen-Key high-pass (C51, C52, R191, R192)
    pc_add(c, ePcR, aNoise, aNa, 0, 22e3);
    pc_add(c, ePcC, aNa, 0, 0, 0.0047e-6);
    pc_add(c, ePcC, aNa, aNb, 0, 0.0047e-6);
    pc_add(c, ePcC, aNb, aNp, 0, 0.0047e-6);
    pc_add(c, ePcR, aNp, 0, 0, 220e3);
    pc_add(c, ePcR, aNb, aNo, 0, 10e3);
    pc_add(c, ePcOpamp, aNp, aNo, aNo, LINEAR);

    // into IC27a: R194 always, and through C53, R195 and the VCA Q33 (R199) while C54 runs down into its base
    pc_add(c, ePcC, aNo, aC53, 0, 0.047e-6);
    pc_add(c, ePcR, aC53, aN47, 0, 1e3);
    pc_add(c, ePcR, aN47, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, aN47, aQ33b, aNsj, 0), true);
    pc_add(c, ePcR, aQ34c, aQ33b, 0, 100e3);
    pc_add(c, ePcR, aNo, aNsj, 0, 47e3);             // R194 as drawn
    pc_add(c, ePcR, aNsj, aBus, 0, 22e3);
    pc_add(c, ePcOpamp, 0, aNsj, aBus, OPAMP_SAT_V); // a loud burst reaches its swing

    pc_add(c, ePcR, aS1, aN1, 0, 2.2e3);
    pc_add(c, ePcR, aN1, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, aN1, aB1, aSj, 0), true);
    pc_add(c, ePcR, aC36, aB1, 0, 470e3);
    pc_add(c, ePcR, aC37, aB1, 0, 220e3);

    pc_add(c, ePcR, aS2, aN2, 0, 2.2e3);
    pc_add(c, ePcR, aN2, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, aN2, aB2, aSj, 0), true);
    pc_add(c, ePcR, aC37, aB2, 0, 220e3);

    pc_add(c, ePcR, aS3, aN3, 0, 2.2e3);
    pc_add(c, ePcR, aN3, 0, 0, 47.0);
    pc_add(c, ePcR, aBus, aN3, 0, 22e3);   // R177
    npn(c, pc_add(c, ePcNpn, aN3, aB3, aSj, 0), true);
    pc_add(c, ePcR, aC39, aB3, 0, 470e3);

    // IC23a with LEVEL (VR15 50k B, at full), R509 1k, C504 0.01u and the jack's two resistors
    pc_add(c, ePcOpamp, 0, aSj, aOut, LINEAR);
    pc_add(c, ePcR, aSj, aOut, 0, 50e3);
    pc_add(c, ePcR, aOut, aJack, 0, 1e3);
    pc_add(c, ePcC, aJack, 0, 0, 0.01e-6);
    pc_add(c, ePcR, aJack, 0, 0, p->pan);
}

// ---- One sample - notes §2 --------------------------------------------------------------------------------------

static double inverter_volts(bool rising, double vdd, double vss) {   // notes §3: the two gates' output, their channel
    double gate = GATE_OHM_V / fmax(vdd - vss, 1.0);

    return (rising ? vss : vdd) * R134_R / (R134_R + gate);
}

static double tom_step(tTcTom * t, double noiseV) {   // notes §2: each part in signal order, the loads back a sample late
    double trig = (t->trigLeft > 0.0) ? TRIG_V : 0.0;
    bool   edge = (trig != t->trig.input[0]);
    double tri[3], triMin;

    for (int k = 0; k < 3; k++) {
        tri[k] = pc_node(&t->vco, vTri + k);
    }

    triMin            = fmin(tri[0], fmin(tri[1], tri[2]));

    if (edge) {
        pc_breakpoint(&t->trig);
    }
    t->trig.input[0]  = trig;
    t->trig.input[1]  = t->acc;
    t->trig.input[2]  = triMin;
    t->trig.input[3]  = pc_node(&t->vca, aB1);
    t->trig.input[4]  = pc_node(&t->vca, aB2);
    t->trig.input[5]  = pc_node(&t->vca, aB3);
    t->trig.input[6]  = pc_node(&t->vca, aQ33b);
    pc_step(&t->trig);

    double lineA = pc_node(&t->trig, tLineA), vdd = pc_node(&t->trig, tVdd), vss = pc_node(&t->trig, tVss);

    for (int k = 0; k < 3; k++) {   // notes §3: the comparator and inverters, a crossing placed within its sample
        double now = inverter_volts(t->rising[k], vdd, vss);

        if (t->flipAt[k] >= 0.0) {
            double f = t->flipAt[k], was = inverter_volts(!t->rising[k], vdd, vss);

            now          = (f - 1.5) * was + (2.5 - f) * now;
            t->flipAt[k] = -1.0;
        }
        t->vco.input[1 + k] = now;
    }

    if (edge) {
        pc_breakpoint(&t->vco);
    }
    t->vco.input[0]   = lineA;
    pc_step(&t->vco);

    for (int k = 0; k < 3; k++) {
        double cm = pc_node(&t->vco, vCm + k), at = CMP_THRESH * CMP_SAT_V;

        if (t->rising[k] ? (cm >= at) : (cm <= -at)) {
            double edgeV = t->rising[k] ? at : -at, span = cm - t->cmPrev[k];

            t->flipAt[k] = (fabs(span) > 1e-12) ? fmin(fmax((edgeV - t->cmPrev[k]) / span, 0.0), 1.0) : 1.0;
            t->rising[k] = !t->rising[k];
        }
        t->cmPrev[k] = cm;
        tri[k]       = pc_node(&t->vco, vTri + k);
    }

    if (edge) {
        pc_breakpoint(&t->shape);
    }
    t->shape.input[0] = tri[0];
    t->shape.input[1] = tri[1];
    t->shape.input[2] = tri[2];
    t->shape.input[3] = lineA;
    t->shape.input[4] = pc_node(&t->vca, aN1);
    t->shape.input[5] = pc_node(&t->vca, aN2);
    t->shape.input[6] = pc_node(&t->vca, aN3);
    pc_step(&t->shape);

    t->vca.input[0]   = pc_node(&t->shape, sS1);
    t->vca.input[1]   = pc_node(&t->shape, sS2);
    t->vca.input[2]   = pc_node(&t->shape, sS3);
    t->vca.input[3]   = pc_node(&t->trig, tC36);
    t->vca.input[4]   = pc_node(&t->trig, tC37);
    t->vca.input[5]   = pc_node(&t->trig, tC39);
    t->vca.input[6]   = noiseV;
    t->vca.input[7]   = pc_node(&t->trig, tQ34c);
    pc_step(&t->vca);

    t->trigLeft      -= t->trig.dt;
    return pc_node(&t->vca, aJack);
}

// ---- The interface ----------------------------------------------------------------------------------------------

void tr909tom_init(tTcTom * t, int which, double rate) {
    const tTomParts * p;

    memset(t, 0, sizeof(*t));
    t->which     = (which < 0) ? 0 : (which > 2) ? 2 : which;
    p            = &kTom[t->which];
    trig_build(t, p, rate);

    vco_build(t, p, rate);

    for (int k = 0; k < 3; k++) {
        t->flipAt[k] = -1.0;
    }

    shape_build(t, p, rate);
    vca_build(t, p, rate);
    t->trig.tol  = NEWTON_TOL;
    t->shape.tol = NEWTON_TOL;
    t->vca.tol   = NEWTON_TOL;
    tr909tom_knobs(t, 0.5, 0.5);
    pc_dc(&t->trig);
    pc_dc(&t->shape);
    pc_dc(&t->vca);
    t->acc       = NORMAL_CODE * 5.0 / 63.0;

    for (int i = 0; i < (int)(SETTLE_S * rate); i++) {   // notes §2: the VCOs run in
        tom_step(t, 0.5 * B15_V);
    }
}

void tr909tom_knobs(tTcTom * t, double tune, double decay) {   // notes §3, §4: TUNE 10k B as a divider, DECAY 500k B
    tune  = fmin(fmax(tune, 0.0), 1.0);
    decay = fmin(fmax(decay, 0.0), 1.0);
    pc_set(&t->trig, t->tuneHi, fmax(10e3 * (1.0 - tune), 1.0));
    pc_set(&t->trig, t->tuneLo, fmax(10e3 * tune, 1.0));
    pc_set(&t->trig, t->decay, fmax(500e3 * decay, 1.0));
}

void tr909tom_parts(tTcTom * t, double vco1, double vco2, double vco3) {   // notes §3
    double r[3] = {vco1, vco2, vco3};

    for (int k = 0; k < 3; k++) {
        pc_set(&t->vco, t->cap[k], kTom[t->which].vco[k] * r[k]);
    }
}

void tr909tom_hit(tTcTom * t, double gate) {   // notes §5
    double code = fmin(fmax(gate, 0.0), GATE_TOP) * 63.0 / GATE_TOP;

    t->gain     = (code < NORMAL_CODE) ? pow(code / NORMAL_CODE, SOFT_POWER) : 1.0;
    t->acc      = fmax(code, NORMAL_CODE) * 5.0 / 63.0;
    t->trigLeft = TRIG_S;
    t->awake    = true;
    t->quiet    = 0.0;
}

double tr909tom_step(tTcTom * t, double noiseV) {
    if (!t->awake) {
        return 0.0;
    }
    double out = tom_step(t, noiseV);

    t->quiet = (fabs(out) < QUIET_V) ? t->quiet + t->trig.dt : 0.0;

    if ((t->quiet > QUIET_S) && (t->trigLeft <= 0.0)) {   // notes §2
        t->awake = false;
    }
    return kTom[t->which].out * t->gain * out;
}

bool tr909tom_awake(const tTcTom * t) {
    return t->awake;
}
