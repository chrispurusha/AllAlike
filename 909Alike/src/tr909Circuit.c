/*
 * 909Alike - the circuit voices: each instrument from the TR-909's service notes, solved sample by sample.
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
// Notes: Docs/code-notes/tr909Circuit.md - "// notes §k" refers there.
#include <math.h>
#include <string.h>

#include "tr909Circuit.h"

#define B15_V           (15.0)
#define OPAMP_SAT_V     (13.5)     // notes §1: an M5218's swing on +-15 V
#define CMP_SAT_V       (14.0)     // notes §2: IC13b, lightly loaded
#define A_TAPER         (1.507)    // an "A" pot, 15 % at half travel
#define OPEN_R          (1e9)      // holds a node that meets only junctions and capacitors
#define TRIG_V          (5.0)      // notes §3: the TRIG latch, a 4174 on +5 V
#define TRIG_S          (2e-3)     // one panel scan
#define LATCH_R         (600.0)    // its output resistance
#define DAC_R           (2.69e3)   // notes §3: the accent DAC's source resistance
#define NOISE_HZ        (320e3)    // notes §1: IC31's clock
#define QUIET_V         (3e-5)     // notes §2: asleep once the output stays under this
#define QUIET_S         (0.5)
#define SOUNDING_S      (0.03)     // notes §7
#define SETTLE_S        (0.5)      // notes §2: the VCO has no DC point; it runs in
#define C14_F           (0.033e-6) // notes §2: the parts CIRCUIT's dials move
#define R59_R           (47e3)
#define C9_F            (0.33e-6)  // 0.22u before serial 381500
#define C8_F            (0.33e-6)
#define BD_OUT          (0.1566)   // notes §4
#define GATE_TOP        (36.5)     // notes §3: the gate at full velocity, the DAC's top code
#define NORMAL_CODE     (21.0)     // a normal step's code
#define METAL_ACCENT    (0.39)     // notes §5: hats and cymbals, about +8 dB at code 63 where the drawn pair gives +20
#define SOFT_POWER      (0.85)     // under it, a softer hit's level law

static double a_taper(double p) {
    return (pow(10.0, A_TAPER * p) - 1.0) / (pow(10.0, A_TAPER) - 1.0);
}

static void npn(tPcCircuit * c, int e, bool selected) {   // notes §1: 2SC2603; (S) the VCAs' selected ones
    pc_model(c, e, 1.1e-14, 1.0, 350.0, selected ? 6.5 : 6.0);
}

static void pnp(tPcCircuit * c, int e) {   // 2SA1115
    pc_model(c, e, 1.2e-14, 1.0, 370.0, 6.0);
}

static void diode(tPcCircuit * c, int e) {   // 1SS133
    pc_model(c, e, 1.45e-9, 1.71, 0.0, 0.0);
}

// ---- The noise generator - notes §1 -----------------------------------------------------------------------------

static double noise_volts(tTr909Circuit * c) {   // x^31 + x^13 + 1, the output 35 clocks late, averaged over the sample
    double high = 0.0, n = 0.0;

    c->clock += NOISE_HZ / c->rate;

    while (c->clock >= 1.0) {
        uint32_t bit = ((c->lfsr >> 12) ^ (c->lfsr >> 30)) & 1u;

        c->clock -= 1.0;
        c->lfsr   = (c->lfsr << 1) | bit;
        high     += (double)((c->lfsr >> 31) & 1u);   // stages 32-36 delay it; a sample's average is all a voice sees
        n        += 1.0;
    }
    return (n > 0.0) ? B15_V * high / n : B15_V * (double)((c->lfsr >> 31) & 1u);
}

// ---- The bass drum - notes §2 -----------------------------------------------------------------------------------

enum {   // notes §2: the trigger, the accent and the three envelopes (service notes p.11)
    eTrig = 1,
    eAcc,
    eQ7bIn,
    eQ8bIn,
    eQ12bIn,
    eQ6bIn,
    eB15,
    eQ1b,
    eN1,
    eX4,
    eC6,
    eQ2b,
    eN2,
    eP1,
    eAp,
    eAm,
    eAc,
    eQ5b,
    eQ5d,
    eE2,
    eC12,
    eD6k,
    eC7,
    eQ3b,
    eQ3c,
    eQ4b,
    eE1,
    eJ,
    eC8,
    eK8,
    eVr5,
    eD7k,
    eC9,
    eR57,
    eEnvNodes
};

enum {   // notes §2: the VCO, its reset and the shaper
    vC9In = 1,
    vP1In,
    vQ12cIn,
    vB15,
    vM12a,
    vVa,
    vM12b,
    vP12b,
    vVb,
    vQ10b,
    vCo,
    vM13a,
    vTri,
    vP13b,
    vQ7b,
    vQ7c,
    vQ11b,
    vQ11c,
    vD12a,
    vSh,
    vVcoNodes
};

enum {   // notes §2: the attack pulse through Q9's Sallen-Key, and the noise
    kN2In = 1,
    kNoiseIn,
    kSumIn,
    kB15,
    kNB15,
    kQ8b,
    kQ8c,
    kC2,
    kSka,
    kQ9b,
    kQ9e,
    kC11,
    kNz,
    kC15,
    kC13,
    kClickNodes
};

enum {   // notes §2: the two VCAs, IC11a and the jack
    aShIn = 1,
    aC8In,
    aC12In,
    aC11In,
    aC13In,
    aQ12c,
    aQ12b,
    aSum,
    aQ6c,
    aQ6b,
    aSj,
    aOut,
    aJack,
    aVcaNodes
};

static void bd_build(tTcBd * v, double rate) {   // notes §2: the bass drum, service notes p.11
    tPcCircuit * c = &v->env;

    pc_init(c, eEnvNodes, rate);
    pc_input(c, pc_add(c, ePcV, eTrig, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, eAcc, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, eQ7bIn, 0, 0, 0.0), 2);
    pc_input(c, pc_add(c, ePcV, eQ8bIn, 0, 0, 0.0), 3);
    pc_input(c, pc_add(c, ePcV, eQ12bIn, 0, 0, 0.0), 4);
    pc_input(c, pc_add(c, ePcV, eQ6bIn, 0, 0, 0.0), 5);
    pc_add(c, ePcV, eB15, 0, 0, B15_V);

    // Q1 and Q2: n2 to +15 V for the trigger, and a little after
    pc_add(c, ePcR, eTrig, eQ1b, 0, 22e3 + LATCH_R);
    pc_add(c, ePcR, eQ1b, 0, 0, 10e3);
    npn(c, pc_add(c, ePcNpn, eN1, eQ1b, 0, 0), false);
    pc_add(c, ePcR, eN1, 0, 0, OPEN_R);
    pc_add(c, ePcR, eB15, eQ2b, 0, 47e3);
    pc_add(c, ePcR, eQ2b, eX4, 0, 100e3);
    diode(c, pc_add(c, ePcDiode, eX4, eN1, 0, 0.0));
    pc_add(c, ePcR, eX4, eC6, 0, 4.7e3);
    pc_add(c, ePcC, eC6, 0, 0, 0.0022e-6);
    pnp(c, pc_add(c, ePcPnp, eN2, eQ2b, eB15, 0));
    pc_add(c, ePcR, eN2, 0, 0, 2.2e3);
    pc_add(c, ePcC, eN1, eP1, 0, 0.068e-6);
    pc_add(c, ePcR, eP1, eQ7bIn, 0, 100e3);
    pc_add(c, ePcR, eN2, eQ8bIn, 0, 100e3);

    // IC11b, x3.13 of the accent DAC; Q5 passes it to ENV2 while Q1 conducts
    pc_add(c, ePcR, eAcc, eAp, 0, DAC_R);
    pc_add(c, ePcOpamp, eAp, eAm, eAc, OPAMP_SAT_V);
    pc_add(c, ePcR, eAm, 0, 0, 4.7e3);
    pc_add(c, ePcR, eAm, eAc, 0, 10e3);
    pnp(c, pc_add(c, ePcPnp, eE2, eQ5b, eAc, 0));
    pc_add(c, ePcR, eQ5b, eAc, 0, 1e6);
    pc_add(c, ePcR, eQ5b, eQ5d, 0, 100e3);
    diode(c, pc_add(c, ePcDiode, eQ5d, eN1, 0, 0.0));
    pc_add(c, ePcR, eE2, eC12, 0, 22e3);
    pc_add(c, ePcC, eC12, 0, 0, 0.033e-6);
    pc_add(c, ePcR, eC12, eQ6bIn, 0, 470e3);

    // the hold: C7 keeps Q3 on, Q3 keeps Q4 on, Q4 passes the accent to ENV1
    diode(c, pc_add(c, ePcDiode, eN2, eD6k, 0, 0.0));
    pc_add(c, ePcR, eD6k, eC7, 0, 6.8e3);
    pc_add(c, ePcC, eC7, 0, 0, 0.033e-6);
    pc_add(c, ePcR, eC7, eQ3b, 0, 470e3);
    pc_add(c, ePcR, eQ3b, 0, 0, 470e3);
    npn(c, pc_add(c, ePcNpn, eQ3c, eQ3b, 0, 0), false);
    pc_add(c, ePcR, eQ3c, eQ4b, 0, 47e3);
    pnp(c, pc_add(c, ePcPnp, eE1, eQ4b, eAc, 0));
    pc_add(c, ePcR, eQ4b, eAc, 0, 1e6);

    // ENV1 on C8, D8's knee, DECAY (VR5 1M A) with R58, R54 to Q12
    pc_add(c, ePcR, eE1, eJ, 0, 1.8e3);
    pc_add(c, ePcR, eJ, 0, 0, OPEN_R);
    diode(c, pc_add(c, ePcDiode, eJ, eC8, 0, 0.0));
    v->c8    = pc_add(c, ePcC, eC8, 0, 0, C8_F);
    diode(c, pc_add(c, ePcDiode, eJ, eK8, 0, 0.0));
    pc_add(c, ePcR, eB15, eK8, 0, 47e3);
    pc_add(c, ePcR, eK8, 0, 0, 10e3);
    v->decay = pc_add(c, ePcR, eC8, eVr5, 0, 500e3);
    pc_add(c, ePcR, eVr5, 0, 0, 47e3);
    pc_add(c, ePcR, eC8, eQ12bIn, 0, 470e3);

    // ENV3 on C9, TUNE (VR2 100k A) with R57, and R26 into IC12a's virtual ground
    diode(c, pc_add(c, ePcDiode, eN2, eD7k, 0, 0.0));
    pc_add(c, ePcR, eD7k, eC9, 0, 2.2e3);
    v->c9    = pc_add(c, ePcC, eC9, 0, 0, C9_F);
    pc_add(c, ePcR, eC9, eR57, 0, 22e3);
    v->tune  = pc_add(c, ePcR, eR57, 0, 0, 50e3);
    pc_add(c, ePcR, eC9, 0, 0, 330e3);

    c        = &v->vco;
    pc_init(c, vVcoNodes, rate);
    pc_input(c, pc_add(c, ePcV, vC9In, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, vP1In, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, vQ12cIn, 0, 0, 0.0), 2);
    pc_add(c, ePcV, vB15, 0, 0, B15_V);

    // IC12a: -(0.4545 C9 + 1.5 V); IC12b: x1, or x-1 while Q10 grounds its (+)
    pc_add(c, ePcR, vC9In, vM12a, 0, 330e3);
    pc_add(c, ePcR, vB15, vM12a, 0, 1.5e6);
    pc_add(c, ePcR, vM12a, vVa, 0, 150e3);
    pc_add(c, ePcOpamp, 0, vM12a, vVa, OPAMP_SAT_V);
    pc_add(c, ePcR, vVa, vM12b, 0, 100e3);
    pc_add(c, ePcR, vM12b, vVb, 0, 100e3);
    pc_add(c, ePcR, vVa, vP12b, 0, 100e3);
    pc_add(c, ePcOpamp, vP12b, vM12b, vVb, OPAMP_SAT_V);
    pnp(c, pc_add(c, ePcPnp, vP12b, vQ10b, 0, 0));
    pc_add(c, ePcR, vCo, vQ10b, 0, 100e3);
    pc_add(c, ePcR, vQ10b, 0, 0, 22e3);

    // IC13a's integrator, IC13b's comparator at +-4.48 V
    v->r59 = pc_add(c, ePcR, vVb, vM13a, 0, R59_R);
    v->c14 = pc_add(c, ePcC, vM13a, vTri, 0, C14_F);
    pc_add(c, ePcOpamp, 0, vM13a, vTri, OPAMP_SAT_V);
    pc_comparator(c, pc_add(c, ePcOpamp, vP13b, vTri, vCo, CMP_SAT_V));
    pc_add(c, ePcR, vCo, vP13b, 0, 100e3);
    pc_add(c, ePcR, vP13b, 0, 0, 47e3);

    // the reset: Q7 for the trigger, Q11 empties C14, D12 holds the comparator high
    pc_add(c, ePcR, vP1In, vQ7b, 0, 100e3);
    pc_add(c, ePcR, vQ7b, vB15, 0, 47e3);
    pnp(c, pc_add(c, ePcPnp, vQ7c, vQ7b, vB15, 0));
    pc_add(c, ePcR, vQ7c, 0, 0, OPEN_R);
    pc_add(c, ePcR, vQ7c, vQ11b, 0, 330e3);
    npn(c, pc_add(c, ePcNpn, vQ11c, vQ11b, vM13a, 0), false);
    pc_add(c, ePcR, vQ11c, vTri, 0, 2.2e3);
    pc_add(c, ePcR, vQ7c, vD12a, 0, 22e3);
    diode(c, pc_add(c, ePcDiode, vD12a, vP13b, 0, 0.0));

    // the shaper: R52 into D10 and D11
    pc_add(c, ePcR, vTri, vSh, 0, 10e3);
    diode(c, pc_add(c, ePcDiode, vSh, 0, 0, 0.0));
    diode(c, pc_add(c, ePcDiode, 0, vSh, 0, 0.0));
    pc_add(c, ePcR, vSh, vQ12cIn, 0, 2.2e3);

    c = &v->click;
    pc_init(c, kClickNodes, rate);
    pc_input(c, pc_add(c, ePcV, kN2In, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, kNoiseIn, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, kSumIn, 0, 0, 0.0), 2);
    pc_add(c, ePcV, kB15, 0, 0, B15_V);
    pc_add(c, ePcV, kNB15, 0, 0, -B15_V);

    // Q8 drops its collector for the trigger; the edge rings Q9's Sallen-Key
    pc_add(c, ePcR, kB15, kQ8b, 0, 22e3);
    pc_add(c, ePcR, kN2In, kQ8b, 0, 100e3);
    pnp(c, pc_add(c, ePcPnp, kQ8c, kQ8b, kB15, 0));
    pc_add(c, ePcR, kQ8c, 0, 0, 22e3);
    pc_add(c, ePcC, kQ8c, 0, 0, 0.0068e-6);
    pc_add(c, ePcC, kQ8c, kC2, 0, 0.0033e-6);
    pc_add(c, ePcR, kC2, kSka, 0, 100e3);
    pc_add(c, ePcR, kSka, 0, 0, 100e3);
    pc_add(c, ePcR, kSka, kQ9b, 0, 39e3);
    pc_add(c, ePcC, kQ9b, 0, 0, 100e-12);
    pc_add(c, ePcC, kSka, kQ9e, 0, 0.0047e-6);
    npn(c, pc_add(c, ePcNpn, kB15, kQ9b, kQ9e, 0), false);
    pc_add(c, ePcR, kQ9e, kNB15, 0, 10e3);
    pc_add(c, ePcC, kQ9e, kC11, 0, 0.47e-6);
    pc_add(c, ePcR, kC11, kSumIn, 0, 22e3);

    // the noise, low-passed by R46 and C13
    pc_add(c, ePcR, kNoiseIn, kNz, 0, 12e3);
    pc_add(c, ePcR, kNz, 0, 0, 4.7e3);
    pc_add(c, ePcC, kNz, kC15, 0, 0.47e-6);
    pc_add(c, ePcR, kC15, kC13, 0, 4.7e3);
    pc_add(c, ePcC, kC13, 0, 0, 0.1e-6);
    pc_add(c, ePcR, kC13, kSumIn, 0, 4.7e3);

    c         = &v->vca;
    pc_init(c, aVcaNodes, rate);
    pc_input(c, pc_add(c, ePcV, aShIn, 0, 0, 0.0), 0);
    pc_input(c, pc_add(c, ePcV, aC8In, 0, 0, 0.0), 1);
    pc_input(c, pc_add(c, ePcV, aC12In, 0, 0, 0.0), 2);
    pc_input(c, pc_add(c, ePcV, aC11In, 0, 0, 0.0), 3);
    pc_input(c, pc_add(c, ePcV, aC13In, 0, 0, 0.0), 4);

    // Q12 chops the shaped triangle by ENV1, Q6 the attack by ENV2; IC11a sums their emitters
    pc_add(c, ePcR, aShIn, aQ12c, 0, 2.2e3);
    pc_add(c, ePcR, aQ12c, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, aQ12c, aQ12b, aSj, 0), true);
    pc_add(c, ePcR, aC8In, aQ12b, 0, 470e3);
    pc_add(c, ePcR, aC11In, aSum, 0, 22e3);
    pc_add(c, ePcR, aC13In, aSum, 0, 4.7e3);
    pc_add(c, ePcR, aSum, 0, 0, 330.0);
    v->attack = pc_add(c, ePcR, aSum, aQ6c, 0, 250.0);
    pc_add(c, ePcR, aQ6c, 0, 0, 47.0);
    npn(c, pc_add(c, ePcNpn, aQ6c, aQ6b, aSj, 0), true);
    pc_add(c, ePcR, aC12In, aQ6b, 0, 470e3);

    // IC11a with LEVEL (VR4 100k B, at full), R500, C500 and the jack's two 12k
    pc_add(c, ePcOpamp, 0, aSj, aOut, OPAMP_SAT_V);
    pc_add(c, ePcR, aSj, aOut, 0, 100e3);
    pc_add(c, ePcR, aOut, aJack, 0, 1e3);
    pc_add(c, ePcC, aJack, 0, 0, 0.01e-6);
    pc_add(c, ePcR, aJack, 0, 0, 6e3);
}

static void bd_values(tTr909Circuit * c) {   // notes §2: the knobs into their pots
    tTcBd * v = &c->bd;

    pc_set(&v->env, v->tune, fmax(100e3 * a_taper(c->knob[0]), 1.0));
    pc_set(&v->vca, v->attack, fmax(500.0 * (1.0 - c->knob[1]), 0.1));
    pc_set(&v->env, v->decay, fmax(1e6 * a_taper(c->knob[2]), 1.0));
}

static double bd_step(tTr909Circuit * c, double noise) {   // notes §2: each part in signal order, the loads back a sample late
    tTcBd * v    = &c->bd;
    double  trig = (v->trigLeft > 0.0) ? TRIG_V : 0.0;

    if (trig != v->env.input[0]) {
        pc_breakpoint(&v->env);
    }
    v->env.input[0]   = trig;
    v->env.input[1]   = v->acc;
    v->env.input[2]   = pc_node(&v->vco, vQ7b);
    v->env.input[3]   = pc_node(&v->click, kQ8b);
    v->env.input[4]   = pc_node(&v->vca, aQ12b);
    v->env.input[5]   = pc_node(&v->vca, aQ6b);
    pc_step(&v->env);

    v->vco.input[0]   = pc_node(&v->env, eC9);
    v->vco.input[1]   = pc_node(&v->env, eP1);
    v->vco.input[2]   = pc_node(&v->vca, aQ12c);
    pc_step(&v->vco);

    v->click.input[0] = pc_node(&v->env, eN2);
    v->click.input[1] = noise;
    v->click.input[2] = pc_node(&v->vca, aSum);
    pc_step(&v->click);

    v->vca.input[0]   = pc_node(&v->vco, vSh);
    v->vca.input[1]   = pc_node(&v->env, eC8);
    v->vca.input[2]   = pc_node(&v->env, eC12);
    v->vca.input[3]   = pc_node(&v->click, kC11);
    v->vca.input[4]   = pc_node(&v->click, kC13);
    pc_step(&v->vca);

    v->trigLeft      -= v->env.dt;
    return pc_node(&v->vca, aJack);
}

// ---- The machine ------------------------------------------------------------------------------------------------

void tr909c_init_bass(tTr909Circuit * c, double rate) {
    memset(c, 0, sizeof(*c));
    c->rate    = rate;
    c->lfsr    = 0xffffffffu; // notes §1: every power-on fills it with ones
    c->knob[0] = 0.5;
    c->knob[1] = 0.5;
    c->knob[2] = 0.5;
    bd_build(&c->bd, rate);
    bd_values(c);
    pc_dc(&c->bd.env);
    pc_dc(&c->bd.click);
    pc_dc(&c->bd.vca);

    for (int i = 0; i < (int)(SETTLE_S * rate); i++) {   // notes §2: the VCO runs in
        bd_step(c, noise_volts(c));
    }
}

void tr909c_init(tTr909Circuit * c, double rate) {
    tr909c_init_bass(c, rate);
    tr909sd_init(&c->sd, rate);

    for (int i = 0; i < 3; i++) {
        tr909tom_init(&c->tom[i], i, rate);
    }

    tr909rs_init(&c->rs, rate);
    tr909cp_init(&c->cp, rate);
    tr909metal_init(&c->hats, TR909METAL_HATS, rate);
    tr909metal_init(&c->crash, TR909METAL_CRASH, rate);
    tr909metal_init(&c->ride, TR909METAL_RIDE, rate);
    tr909metal_pair(&c->crash, &c->ride);   // tr909Metal.md §6: one accent latch
    c->hatClock[0] = 1.0;
    c->hatClock[1] = 1.0;
}

void tr909c_metal_rom(tTr909Circuit * c, const uint8_t * hats, const uint8_t * crash, const uint8_t * ride, int length) {
    tr909metal_rom(&c->hats, hats, length);
    tr909metal_rom(&c->crash, crash, length);
    tr909metal_rom(&c->ride, ride, length);
}

bool tr909c_clocked(int voice) {
    return (voice >= 7) && (voice <= 10);
}

void tr909c_clock(tTr909Circuit * c, int voice, double ratio) {   // notes §5
    if ((voice == 7) || (voice == 8)) {
        c->hatClock[voice - 7] = ratio;
    } else if (voice == 9) {
        tr909metal_clock(&c->crash, ratio);
    } else if (voice == 10) {
        tr909metal_clock(&c->ride, ratio);
    }
}

void tr909c_decay(tTr909Circuit * c, int voice, double factor) {
    if (voice == 9) {
        tr909metal_decay(&c->crash, factor);
    } else if (voice == 10) {
        tr909metal_decay(&c->ride, factor);
    }
}

bool tr909c_has(int voice) {   // notes §5
    return (voice >= 0) && (voice <= 10);
}

void tr909c_hit(tTr909Circuit * c, int voice, double gate) {   // notes §3
    if ((voice >= 7) && (voice <= 10)) {   // notes §5: the accent's range above a normal hit, narrowed
        double normal = NORMAL_CODE * GATE_TOP / 63.0;

        gate = (gate > normal) ? normal + (gate - normal) * METAL_ACCENT : gate;
    }

    if ((voice == 7) || (voice == 8)) {   // notes §5: one circuit, the CLOSED line latched with the trigger
        tr909metal_clock(&c->hats, c->hatClock[voice - 7]);
        tr909metal_hit(&c->hats, gate, voice == 7);
    } else if (voice == 9) {
        tr909metal_hit(&c->crash, gate, false);
    } else if (voice == 10) {
        tr909metal_hit(&c->ride, gate, false);
    } else if ((voice >= 2) && (voice <= 4)) {
        tr909tom_hit(&c->tom[voice - 2], gate);
    } else if (voice == 1) {
        tr909sd_hit(&c->sd, gate);
    } else if (voice == 5) {
        tr909rs_hit(&c->rs, gate);
    } else if (voice == 6) {
        tr909cp_hit(&c->cp, gate);
    } else if (voice == 0) {
        double code = fmin(fmax(gate, 0.0), GATE_TOP) * 63.0 / GATE_TOP;

        c->bd.gain     = (code < NORMAL_CODE) ? pow(code / NORMAL_CODE, SOFT_POWER) : 1.0;
        c->bd.acc      = fmax(code, NORMAL_CODE) * 5.0 / 63.0;
        c->bd.trigLeft = TRIG_S;
        c->bd.awake    = true;
        c->bd.quiet    = 0.0;
    }
}

void tr909c_knobs(tTr909Circuit * c, int voice, double a, double b, double third) {   // notes §5: each voice's panel, in its order
    if ((voice == 7) || (voice == 8)) {   // both DECAY pots reach both hats, as on the board
        tr909metal_knobs(&c->hats, a, b);
    } else if (voice == 9) {
        tr909metal_knobs(&c->crash, a, 0.0);
    } else if (voice == 10) {
        tr909metal_knobs(&c->ride, a, 0.0);
    } else if ((voice >= 2) && (voice <= 4)) {
        tr909tom_knobs(&c->tom[voice - 2], a, b);
    } else if (voice == 1) {
        tr909sd_knobs(&c->sd, a, b, third);
    } else if (voice == 0) {
        c->knob[0] = a;
        c->knob[1] = b;
        c->knob[2] = third;
        bd_values(c);
    }
}

void tr909c_bd_parts(tTr909Circuit * c, double c14, double r59, double c9, double c8) {   // notes §2
    pc_set(&c->bd.vco, c->bd.c14, C14_F * c14);
    pc_set(&c->bd.vco, c->bd.r59, R59_R * r59);
    pc_set(&c->bd.env, c->bd.c9, C9_F * c9);
    pc_set(&c->bd.env, c->bd.c8, C8_F * c8);
}

void tr909c_frame(tTr909Circuit * c) {                                          // notes §1: it runs whether or not a voice listens
    c->noiseNow = noise_volts(c);
    c->hatsOut  = tr909metal_awake(&c->hats) ? tr909metal_step(&c->hats) : 0.0; // notes §5: one jack for both hats
}

void tr909c_stop(tTr909Circuit * c, int voice) {   // notes §6
    if ((voice == 7) || (voice == 8)) {
        tr909metal_stop(&c->hats);
        c->hatsOut = 0.0;
    }
}

bool tr909c_awake(const tTr909Circuit * c, int voice) {   // notes §6
    if ((voice == 7) || (voice == 8)) {
        return tr909metal_awake(&c->hats) && (tr909metal_closed(&c->hats) == (voice == 7));
    }

    switch (voice) {
        case 0:
            return c->bd.awake;

        case 1:
            return tr909sd_awake(&c->sd);

        case 2:
        case 3:
        case 4:
            return tr909tom_awake(&c->tom[voice - 2]);

        case 5:
            return tr909rs_awake(&c->rs);

        case 6:
            return tr909cp_awake(&c->cp);

        case 9:
            return tr909metal_awake(&c->crash);

        case 10:
            return tr909metal_awake(&c->ride);

        default:
            return false;
    }
}

bool tr909c_sounding(const tTr909Circuit * c, int voice) {   // notes §7
    const tTr909Metal * m     = ((voice == 7) || (voice == 8)) ? &c->hats : ((voice == 9) ? &c->crash : &c->ride);
    double              quiet = (voice == 0) ? c->bd.quiet : (voice == 1) ? c->sd.quiet : (voice <= 4) ? c->tom[voice - 2].quiet : (voice == 5) ? c->rs.quiet : (voice == 6) ? c->cp.quiet : (m->running ? 0.0 : m->quiet);

    return tr909c_awake(c, voice) && (quiet < SOUNDING_S);
}

void tr909c_settle(tTr909Circuit * c) {   // notes §7
    c->bd.awake = c->sd.awake = c->rs.awake = c->cp.awake = false;
    c->bd.quiet = c->sd.quiet = c->rs.quiet = c->cp.quiet = 2.0 * QUIET_S;

    for (int i = 0; i < 3; i++) {
        c->tom[i].awake = false;
        c->tom[i].quiet = 2.0 * QUIET_S;
    }
}

float tr909c_sample(tTr909Circuit * c, int voice) {
    double noise = c->noiseNow;

    if ((voice == 7) || (voice == 8)) {   // notes §5
        return (tr909metal_closed(&c->hats) == (voice == 7)) ? (float)c->hatsOut : 0.0f;
    }

    if ((voice == 9) || (voice == 10)) {
        tTr909Metal * m = (voice == 9) ? &c->crash : &c->ride;

        return tr909metal_awake(m) ? (float)tr909metal_step(m) : 0.0f;
    }

    if ((voice >= 2) && (voice <= 4)) {
        return tr909tom_awake(&c->tom[voice - 2]) ? (float)tr909tom_step(&c->tom[voice - 2], noise) : 0.0f;
    }

    if (voice == 1) {
        return tr909sd_awake(&c->sd) ? (float)tr909sd_step(&c->sd, noise) : 0.0f;
    }

    if (voice == 5) {
        return tr909rs_awake(&c->rs) ? (float)tr909rs_step(&c->rs) : 0.0f;
    }

    if (voice == 6) {
        return tr909cp_awake(&c->cp) ? (float)tr909cp_step(&c->cp, noise) : 0.0f;
    }

    if ((voice != 0) || !c->bd.awake) {
        return 0.0f;
    }
    double out = bd_step(c, noise);

    c->bd.quiet = (fabs(out) < QUIET_V) ? c->bd.quiet + c->bd.env.dt : 0.0;

    if ((c->bd.quiet > QUIET_S) && (c->bd.trigLeft <= 0.0)) {   // notes §2
        c->bd.awake = false;
    }
    return (float)(BD_OUT * c->bd.gain * out);
}

void tr909c_rs_parts(tTr909Circuit * c, double c112, double c115, double c117) {
    tr909rs_parts(&c->rs, c112, c115, c117);
}

void tr909c_sd_parts(tTr909Circuit * c, double c69, double c71) {
    tr909sd_parts(&c->sd, c69, c71);
}

void tr909c_tom_parts(tTr909Circuit * c, int which, double vco1, double vco2, double vco3) {
    tr909tom_parts(&c->tom[which], vco1, vco2, vco3);
}

float tr909c_bass_sample(tTr909Circuit * c) {
    c->noiseNow = noise_volts(c);
    return tr909c_sample(c, 0);
}
