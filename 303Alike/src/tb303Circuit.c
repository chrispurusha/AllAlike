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

// Notes: Docs/code-notes/tb303Circuit.md - "// notes §k" refers there.

#include <complex.h>
#include <math.h>
#include <string.h>
#include "tb303Circuit.h"

static const struct {
    const char * name;
    double       value;
} kParts[eTbcParts] = {   // notes §2: the main board's, from its schematic
    {"C35", 220e-9}, {"R93", 100e3}, {"C18",  18e-9}, {"C19",  33e-9}, {"C24", 33e-9}, {"C26", 33e-9},
    {"C25", 100e-9}, {"VR4",  50e3}, {"C62",   1e-6}, {"R138",  68e3}, {"VR6",   1e6}, {"C13",  1e-6},
    {"R46",   47e3}, {"C42",  1e-6}, {"R123", 1.5e6},
};

#define C_REF                (33e-9)                                          // notes §3: the ladder's rate is ωc × C_REF / C
#define SCHEMATIC_LOADING    (1.0)                                            // notes §8: the schematic's ladder, as SPICE has it
#define Q21_BETA             (200.0)
#define Q21_IC               (92.0 * 2.0 * VT / 22e3)                         // notes §8: a side's current, from its gain at R110 22k
#define SCH_FEEDBACK_R       (1.0 / (1.0 / 100e3 + Q21_IC / (Q21_BETA * VT))) // notes §8: R113 || Q21's r_pi
#define SCHEMATIC_RES_MAX    (0.9)                                            // notes §8: under the loop's oscillation edge
#define TWO_VT_UNITS         (51.7 / 32.2)                                    // notes §8: 2 Vt, where the saw's 2 units p-p are 64.4 mV at Q12
#define CUTOFF_MID_OCT       (8.637318)                                       // notes §6: the ladder's octaves above 1 Hz at CUTOFF's middle, TM3's trim
#define PEAK_TRIM            (1.10)                                           // notes §6: the rungs' tanh sets the peak below the linear analysis's
#define SMOOTH_S             (0.003)
#define SCHEMATIC_GAIN       (1.200)                                          // notes §8: the output's scale
#define VCA_RAIL             (12.0)                                           // notes §8: the VCA's control, in volts
#define VBE                  (0.6)
#define MEG_PEAK_V           (11.07)                                          // C62 after the start pulse, D37 down from the rail
#define R119_R120            (69e3)                                           // the accent's resistors into Iabc
#define R131_R133            (222.2e3)                                        // the gate's
#define SCHEMATIC_TM3_OCT    (0.5)                                            // notes §8: TM3, trimmed for the service notes' 2 ms ring at TP6
#define R134_C41_R           (22e3)                                           // notes §8: the pulse into C41, which drives Q32
#define C41_F                (0.1e-6)
#define R142_R               (10e3)                                           // notes §8: the gate switch, Q36, its base held by R142 || C72 against R143
#define R143_R               (10e3)
#define C72_F                (10e-6)
#define R145_R               (10e3)
#define R147_R               (22.0)
#define Q36_IS               (1e-14)
#define Q36_BETA             (150.0)
#define Q37_SAT              (0.2)
#define GATE_HI_V            (11.8)        // Q36 saturated
#define R130_R132            (100.0)       // Q32's emitter and collector resistors
#define Q32_BETA             (250.0)
#define Q32_IS               (1e-14)
#define VT                   (0.02585)
#define SCH_PULSE_S          (0.047e-6 * 10e3)                                 // notes §9: C54 into R148, Q38's start pulse
#define R152_R               (100.0)                                           // C62's charge
#define A_TAPER_DECADES      (1.507)                                           // notes §9: a standard "A" pot, 15 % at half travel
#define STACK_IS             (2.5e-9)                                          // notes §9: D28, D27, D26
#define STACK_NVT            (1.75 * VT)
#define R117_R               (22e3)                                            // from the 5.333 V bus into D26
#define REF_V                (5.333)
#define R72                  (100e3)                                           // notes §8: the sweep into the cutoff's summing node
#define Q21_SWING_V          (92.0 * 0.0517)                                   // notes §8: its gain at R110 22k, times 2 Vt
#define OTA_DIV_3            (2.2 / 102.2)                                     // R122 100k into R124 2.2k
#define OTA_DIV_2            (2.2 / 222.2)                                     // R121 220k into R125 2.2k
#define OTA_TAU_3            (0.01e-6 * 102.2e3)                               // C22
#define OTA_TAU_2            (0.01e-6 * 222.2e3)                               // C21
#define OTA_TWO_VT           (0.0517)
#define WIPER_LOAD_R         (1.0 / (1.0 / 100e3 + 1.0 / 102.2e3))             // notes §8: R99 and R122 on VR4A's wiper
#define SCH_OUT_HP_HZ        (3.2)                                             // notes §8: C38 into VR8
#define SAW_TOP_V            (10.85)                                           // notes §8: Q28's source, falling to 5.6 V
#define SAW_SPAN_V           (5.25)
#define LADDER_UNIT_V        (32.2e-3 * 222.2 / 2.2)                           // notes §8: a ladder unit, at the VCO, through R62 and R70
#define C17_HP_HZ            (1.0 / (2.0 * M_PI * 222.2e3 * 1e-6))
#define Q8_OS                (4)                                               // the shaper's sub-steps a sample
#define Q8_IS                (1e-14)
#define Q8_BETA              (200.0)
#define R34_R                (10e3)
#define R35_R                (100e3)
#define C10_F                (10e-9)
#define R45_R                (22e3)
#define C11_F                (1e-6)
#define R36_R                (10e3)
#define Q8_SAT               (0.2)
#define REF_V                (5.333)
#define VQ9_V                (REF_V / 2.0 + VBE)                              // notes §8: Q9's emitter, R64 R65 halving the bus
#define VR3_R                (50e3)
#define R47_R                (10e3)
#define R73_R                (100e3)                                          // notes §11: R73; TM3 is separate
#define TM3_TRIM_R           (63e3)
#define R61_R                (10e3)
#define VR5_R                (50e3)
#define R63_R                (220e3)
#define R71_R                (2.2e3)
#define VR7_R                (50e3)
#define LADDER_MAX_A         (0.53e-3)                                        // R69 and Q11's headroom
static const double kFeedbackHz[3] = {13.0, 4.8, 1.6};                        // notes §8: C23, C14, C15
#define C36_TAU_S            (0.49e-3)                                        // C36 between R119 and R120

double tb303c_board(eTbcPart part) {
    return kParts[part].value;
}

const char * tb303c_part_name(eTbcPart part) {
    return kParts[part].name;
}

static double audio_taper(double p) {   // an "A" pot: a tenth at the middle
    return (pow(10.0, 2.0 * p) - 1.0) / 99.0;
}

// notes §3: the ladder's response at Ω (ωc = 1) with every rung linear, its four caps given

static double complex ladder_response(const double cap[4], double omega) {
    double complex d[4], lo[4], up[4], r[4];

    for (int k = 0; k < 4; k++) {   // notes §8: on the board Q12's current follows its bases alone and Q22 ends the top
        double w = C_REF / cap[k], tk = 1.0, tk1 = (k < 3) ? SCHEMATIC_LOADING : 1.0;

        d[k]  = I * omega + w * ((k == 0 ? 0.0 : tk) + tk1);
        lo[k] = -w * tk;
        up[k] = (k < 3) ? -w * tk1 : 0.0;
        r[k]  = (k == 0) ? w : 0.0;
    }

    for (int k = 1; k < 4; k++) {   // Thomas
        double complex m = lo[k] / d[k - 1];

        d[k] -= m * up[k - 1];
        r[k] -= m * r[k - 1];
    }

    return r[3] / d[3];
}

static double analyse_board(double * kOsc) {   // notes §3: where the loop turns half round, and its gain there
    double cap[4] = {kParts[eTbcC18].value, kParts[eTbcC19].value, kParts[eTbcC24].value, kParts[eTbcC26].value};
    double lo = 0.01, hi = 0.01;

    while ((hi < 100.0) && (cimag(ladder_response(cap, hi)) < 0.0)) {   // the first Ω where it is real and negative
        lo  = hi;
        hi *= 1.05;
    }

    for (int i = 0; i < 60; i++) {
        double mid = sqrt(lo * hi);

        if (cimag(ladder_response(cap, mid)) < 0.0) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    *kOsc = 1.0 / cabs(ladder_response(cap, lo));
    return lo;
}

static void board_reset(tTb303Circuit * c) { // notes §8
    c->peakRatio = analyse_board(&c->kOsc);
    c->v42       = VCA_RAIL;                 // C42 charged: the VCA shut
    memset(c->fbX, 0, sizeof(c->fbX));
    c->q8E       = 8.7;                      // C11 near its running charge
    c->c10V      = 0.0;
    c->c17S      = SAW_TOP_V - 0.5 * SAW_SPAN_V;
}

void tb303c_init(tTb303Circuit * c, double rate) {
    memset(c, 0, sizeof(*c));
    c->dt    = 1.0 / rate;

    for (int i = 0; i < eTbcParts; i++) {
        c->part[i] = kParts[i].value;
    }

    board_reset(c);
    c->noise = 0x9e3779b9u;
    c->tm3   = TM3_TRIM_R;
}

double tb303c_tm3_trim(void) {
    return TM3_TRIM_R;
}

void tb303c_tm3(tTb303Circuit * c, double ohms) {   // notes §11
    c->tm3 = fmax(ohms, 0.0);
}

void tb303c_part(tTb303Circuit * c, eTbcPart part, double value) {
    c->part[part] = value;
}

static double one_pole(double * state, double target, double seconds, double dt) {
    *state += (target - *state) * (1.0 - exp(-dt / seconds));
    return *state;
}

static double blep(double t, double dtp) {   // polyBLEP: t the phase past an edge, dtp the phase a sample moves
    if (t < dtp) {
        t /= dtp;
        return t + t - t * t - 1.0;
    }

    if (t > 1.0 - dtp) {
        t = (t - 1.0) / dtp;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

static double q8_collector(tTb303Circuit * c, double vs, double h) {       // notes §8: Q8, its base on R35 || C10 + R34, its emitter on R45 || C11
    double gB = 1.0 / R35_R + 1.0 / (R34_R + h / C10_F), vb = c->q8E - 0.6, ib = 0.0;
    double vth = (vs / R35_R + (vs - c->c10V) / (R34_R + h / C10_F)) / gB; // the base's Thevenin, no base current

    for (int i = 0; i < 6; i++) {   // (vth - vb) gB = -Ib, Ib = Is / beta exp((vE - vb) / Vt)
        double e = Q8_IS / Q8_BETA * exp(fmin((c->q8E - vb) / VT, 60.0));
        double f = (vb - vth) * gB - e;

        vb -= f / (gB + e / VT);
    }

    ib       = (vb - vth) * gB;
    double ic  = fmin(ib * Q8_BETA, fmax(c->q8E - Q8_SAT - REF_V, 0.0) / R36_R);
    double i34 = (vs - c->c10V - vb) / (R34_R + h / C10_F);

    c->c10V += h * i34 / C10_F;
    c->q8E  += h / C11_F * ((VCA_RAIL - c->q8E) / R45_R - ic - ib);
    return REF_V + ic * R36_R;
}

static double schematic_vco(tTb303Circuit * c, const tTbcIn * in, double dtp) {   // notes §8: Q28's saw, Q8's square, C17 into R62
    double v;

    if (in->wave != 0) {
        double sum = 0.0, h = c->dt / Q8_OS, shift = (1.0 - 1.0 / fmax(in->width, 1.0)) * SAW_SPAN_V;

        for (int i = 0; i < Q8_OS; i++) {
            double p = fmod(c->phase + dtp * (i + 0.5) / Q8_OS, 1.0);

            sum += q8_collector(c, SAW_TOP_V - SAW_SPAN_V * p + shift, h);
        }

        v = sum / Q8_OS;
    } else {
        v = SAW_TOP_V - SAW_SPAN_V * 0.5 * (2.0 * c->phase - blep(c->phase, dtp));
    }
    double lp = one_pole(&c->c17S, v, 1.0 / (2.0 * M_PI * C17_HP_HZ), c->dt);

    return (v - lp) / LADDER_UNIT_V;
}

static double oscillator(tTb303Circuit * c, const tTbcIn * in, double hz) {   // notes §1: the saw core and the square shaper
    double dtp = fmin(hz * c->dt, 0.5);
    double out = schematic_vco(c, in, dtp);

    c->phase += dtp;

    if (c->phase >= 1.0) {
        c->phase -= 1.0;
    }
    c->noise  = c->noise * 1664525u + 1013904223u;
    return out + in->noise * ((double)(c->noise >> 8) / 8388608.0 - 1.0);
}

static void gate_switch(tTb303Circuit * c, const tTbcIn * in) {   // notes §8: C72's voltage, then Q36's collector
    double g = (in->gate > 0.5f) ? 1.0 / R143_R : 0.0, v = c->v72;

    for (int i = 0; i < 8; i++) {   // backward Euler: C72 dv/dt = (12 - Vsat - v) / R143 - v / R142 - Ib
        double ib = Q36_IS * exp(v / VT) / Q36_BETA;
        double f  = C72_F * (v - c->v72) / c->dt - g * (VCA_RAIL - Q37_SAT - v) + v / R142_R + ib;
        double d  = f / (C72_F / c->dt + g + 1.0 / R142_R + ib / VT);

        v -= fmax(fmin(d, 0.1), -0.1);
    }

    c->v72   = fmax(v, 0.0);
    double ic = fmin(Q36_IS * exp(c->v72 / VT), 2.0 * GATE_HI_V / R145_R);

    for (int i = 0; i < 4; i++) {   // R147 in the emitter: VT ln(Ic / Is) + Ic R147 = v
        ic -= (VT * log(ic / Q36_IS) + ic * R147_R - c->v72) / (VT / ic + R147_R);
        ic  = fmax(ic, 1e-30);
    }

    c->gateV = fmin(ic * R145_R, GATE_HI_V);
}

static double accent_wiper(const tTb303Circuit * c, const tTbcIn * in) {   // notes §8: VR7's wiper, loaded by R119 R120 past D27
    double p = fmin(fmax(in->accent, 0.0f), 1.0f), vu = p * fmax(MEG_PEAK_V * c->meg - 2.0 * VBE, 0.0);
    double rs = VR7_R * p * (1.0 - p), t = 2.0 * VBE;

    return (vu > t) ? (vu * R119_R120 + t * rs) / (R119_R120 + rs) : vu;
}

static void vca_attack(tTb303Circuit * c, const tTbcIn * in) {   // notes §8: C41, Q32 and C42, in volts
    double vin = (c->trigger > 0.0) ? fmax(MEG_PEAK_V - c->v41, 0.0) / R134_C41_R : 0.0;
    double vbe = fmin(c->vbe32, c->v41);

    for (int i = 0; i < 4; i++) {   // Q32's base: v41 = Vbe + Ie R130
        double ie = Q32_IS * exp(vbe / VT) * (1.0 + 1.0 / Q32_BETA);
        double f  = vbe + ie * R130_R132 - c->v41;

        vbe -= f / (1.0 + ie * R130_R132 / VT);
    }

    c->vbe32 = vbe;
    double ie  = Q32_IS * exp(vbe / VT) * (1.0 + 1.0 / Q32_BETA);
    double ic  = fmin(ie / (1.0 + 1.0 / Q32_BETA), fmax(c->v42 - 0.1, 0.0) / (2.0 * R130_R132));  // saturates on C42

    c->v41   = fmax(c->v41 + c->dt * (vin - (ie - ic)) / C41_F, 0.0);
    c->v42   = fmin(fmax(c->v42 + c->dt * ((VCA_RAIL - c->v42) / c->part[eTbcR123] - ic) / c->part[eTbcC42], 0.0), VCA_RAIL);
    gate_switch(c, in);
}

static double stack_current(tTb303Circuit * c, double v, double r) {   // notes §9: C62 through r into D28, D27, D26
    double i = c->iMeg;

    for (int n = 0; n < 4; n++) {
        double v3  = STACK_NVT * log1p((i + (REF_V - 0.5) / R117_R) / STACK_IS);  // D26, with R117's current

        for (int m = 0; m < 2; m++) {
            double e = STACK_IS * expm1(v3 / STACK_NVT);

            v3 -= (e - i - (REF_V - v3) / R117_R) / ((e + STACK_IS) / STACK_NVT + 1.0 / R117_R);
        }

        double dv3 = 1.0 / ((STACK_IS * exp(v3 / STACK_NVT)) / STACK_NVT + 1.0 / R117_R);
        double f   = v - i * r - 2.0 * STACK_NVT * log1p(i / STACK_IS) - v3;

        i = fmax(i + f / (r + 2.0 * STACK_NVT / (STACK_IS + i) + dv3), 0.0);
    }

    c->iMeg = i;
    return i;
}

static void schematic_meg(tTb303Circuit * c, double decayPos) {   // notes §9: Q38 charges C62, VR6 and the stack drain it
    double cap = c->part[eTbcC62];
    double r   = c->part[eTbcR138] + ((c->accent > 0.5) ? 0.0
                                      : c->part[eTbcVr6] * (pow(10.0, A_TAPER_DECADES * decayPos) - 1.0) / (pow(10.0, A_TAPER_DECADES) - 1.0));
    double v   = MEG_PEAK_V * c->meg;

    v     -= c->dt * stack_current(c, v, r) / cap;

    if (c->trigger > 0.0) {
        v          += (MEG_PEAK_V - v) * (1.0 - exp(-c->dt / (R152_R * cap)));
        c->trigger -= c->dt;
    }
    c->meg = fmax(v, 0.0) / MEG_PEAK_V;
}

static void envelopes(tTb303Circuit * c, const tTbcIn * in, double decayPos) {   // notes §4, §5
    bool   rise = (in->gate > 0.5f) && (c->gate <= 0.5);

    if (rise && (in->slide < 0.5f)) {
        c->trigger = SCH_PULSE_S;
        c->accent  = in->accentOn;
    } else if (rise || ((in->gate > 0.5f) && (in->accentOn != (float)c->accent) && (in->slide > 0.5f))) {
        c->accent = in->accentOn;   // a slid note takes its own accent, the envelopes run on
    }
    c->gate   = in->gate;
    schematic_meg(c, decayPos);

    vca_attack(c, in);
    // notes §8: VR7's wiper, D24, R46 to VR4b's pin 1, C13 on pin 3, the wiper into R72
    double vs   = ((c->accent > 0.5) ? accent_wiper(c, in) : 0.0) - VBE - VQ9_V; // D24, against C13 resting at VQ9
    double gd   = (vs > c->sweepN) ? 1.0 / c->part[eTbcR46] : 0.0;
    double ga   = 1.0 / fmax(c->part[eTbcVr4] * c->in[1], 100.0);
    double gb   = 1.0 / fmax(c->part[eTbcVr4] * (1.0 - c->in[1]), 100.0);
    double hc   = c->part[eTbcC13] / c->dt;
    double A = ga * gd / (gd + ga), B = gb * hc / (hc + gb);
    double vw   = (A * vs + B * c->sweepC) / (A + B + 1.0 / (R72 + R71_R));

    c->sweepC = (hc * c->sweepC + gb * vw) / (hc + gb);
    c->sweepN = (gd * vs + ga * vw) / (gd + ga);
    c->sweepW = vw;
}

static double ladder(tTb303Circuit * c, double x, double hz, double k) {   // notes §3: one zero-delay step
    double h[4], t[5], d[4], lo[4], up[4], ra[4], rb[4];
    double prev[5] = {c->fbPrev, c->v[0], c->v[1], c->v[2], c->v[3]};

    for (int i = 0; i < 4; i++) {
        double z = (prev[i] - ((i == 0) ? 0.0 : prev[i + 1])) / TWO_VT_UNITS;

        t[i] = (fabs(z) < 1e-6) ? 1.0 : tanh(z) / z;
        h[i] = 0.5 * c->dt * 2.0 * M_PI * hz * C_REF / c->part[eTbcC18 + i];
    }

    double zt      = prev[4] / TWO_VT_UNITS; // notes §8: Q22 across the top

    t[4]   = (fabs(zt) < 1e-6) ? 1.0 : tanh(zt) / zt;

    for (int i = 0; i < 4; i++) {
        d[i]  = 1.0 + h[i] * (((i == 0) ? 0.0 : t[i]) + ((i < 3) ? SCHEMATIC_LOADING : 1.0) * t[i + 1]);
        lo[i] = -h[i] * t[i];
        up[i] = -h[i] * SCHEMATIC_LOADING * t[i + 1];
        ra[i] = c->s[i];
        rb[i] = (i == 0) ? h[0] * t[0] : 0.0;
    }

    double hL      = 0.5 * c->dt / (2.0 * SCH_FEEDBACK_R * c->part[eTbcC26]); // notes §8: Q21's bases, through C25 and C27, across C26

    d[3]  += hL;
    ra[3] += hL * c->fbS;

    for (int i = 1; i < 4; i++) {   // Thomas, twice: v = A + B u
        double m = lo[i] / d[i - 1];

        d[i]  -= m * up[i - 1];
        ra[i] -= m * ra[i - 1];
        rb[i] -= m * rb[i - 1];
    }

    ra[3] /= d[3];
    rb[3] /= d[3];

    for (int i = 2; i >= 0; i--) {
        ra[i] = (ra[i] - up[i] * ra[i + 1]) / d[i];
        rb[i] = (rb[i] - up[i] * rb[i + 1]) / d[i];
    }

    // the feedback: v4 through the coupling's high-pass, then a tanh pair, frozen at the last sample's gain
    double g     = tan(M_PI * fmin(1.0 / (2.0 * M_PI * SCH_FEEDBACK_R * c->part[eTbcC25]), 0.45 / c->dt) * c->dt);
    double G     = g / (1.0 + g);
    double z     = (1.0 - G) * (c->v[3] - c->fbS) / TWO_VT_UNITS; // Q21's pair
    double tf    = (fabs(z) < 1e-6) ? 1.0 : tanh(z) / z;
    double a = tf * (1.0 - G), b = -tf * (1.0 - G) * c->fbS;      // the pair's output, a v4 + b
    double Gx[3] = {0.0, 0.0, 0.0};

    for (int i = 0; i < 3; i++) {   // notes §8: C23, C14, C15
        double gx = tan(M_PI * kFeedbackHz[i] * c->dt);

        Gx[i] = gx / (1.0 + gx);
        a     = (1.0 - Gx[i]) * a;
        b     = (1.0 - Gx[i]) * (b - c->fbX[i]);
    }

    double u     = (x - k * (b + a * ra[3])) / (1.0 + k * a * rb[3]);

    for (int i = 0; i < 4; i++) {
        c->v[i] = ra[i] + rb[i] * u;
        c->s[i] = 2.0 * c->v[i] - c->s[i];
    }

    double y     = (1.0 - G) * (c->v[3] - c->fbS);

    c->q21In  = y;
    double lp    = c->fbS + G * (c->v[3] - c->fbS);

    c->fbS    = lp + G * (c->v[3] - c->fbS);

    double w     = TWO_VT_UNITS * tanh(y / TWO_VT_UNITS);

    for (int i = 0; i < 3; i++) {
        double l = c->fbX[i] + Gx[i] * (w - c->fbX[i]);

        w         = (1.0 - Gx[i]) * (w - c->fbX[i]);
        c->fbX[i] = 2.0 * l - c->fbX[i];
    }

    c->fbPrev = u;
    return c->v[3];
}

static double cutoff_current(double u, double tm3) {   // notes §8: VR3's wiper through R73 and TM3 into Q10's emitter
    double a = audio_taper(u), up = R47_R + a * VR3_R, total = R47_R + VR3_R;
    double vw = VQ9_V + (VCA_RAIL - VQ9_V) * up / total, rth = up * (total - up) / total;

    return fmax(vw - VQ9_V - VBE, 1e-3) / (R73_R + tm3 + rth);
}

static double converter_octaves(const tTb303Circuit * c, double envMod, double venv) { // notes §8: Q10 Q11, the cutoff current scaled at their base node
    double up = R61_R + envMod * VR5_R, total = R61_R + VR5_R;                         // envMod is VR5's wiper along its track
    double v5 = (venv - VQ9_V) * up / total, re = R63_R + up * (total - up) / total;
    double d    = (v5 / re + c->sweepW / (R72 + R71_R)) / (1.0 / R71_R + 1.0 / re + 1.0 / (R72 + R71_R));
    double iLad = fmin(cutoff_current(c->in[0], c->tm3) * exp(d / VT), LADDER_MAX_A);

    return CUTOFF_MID_OCT + log2(iLad / cutoff_current(0.5, TM3_TRIM_R));   // notes §11: the calibration is at TM3's trim
}

static double loaded_wiper(const tTb303Circuit * c) {   // notes §8: VR4A's wiper, its Thevenin into R99 and R122
    double r = c->in[1], vr = c->part[eTbcVr4];

    return r * WIPER_LOAD_R / (WIPER_LOAD_R + r * (1.0 - r) * vr);
}

void tb303c_soft(tTb303Circuit * c, double seconds) {   // notes §10
    c->softTau = (seconds > 0.0) ? seconds / 3.0 : 0.0;
}

float tb303c_sample(tTb303Circuit * c, const tTbcIn * in) {
    double raw[4] = {in->cutoff, fmin(fmax(in->resonance + in->resoTune, 0.0f), 1.0f), 0.0, in->decay};

    if (!c->started) {
        memcpy(c->in, raw, sizeof(raw));
        c->started = true;
        c->cv      = in->cv;
    }

    for (int i = 0; i < 4; i++) {
        one_pole(&c->in[i], raw[i], SMOOTH_S, c->dt);
    }

    // notes §1: pitch, through the slide's RC while a slid note holds
    double cv     = in->cv;   // notes §1: no octave fold

    if ((in->slide > 0.5f) && (in->gate > 0.5f)) {
        c->cv += (cv - c->cv) * (1.0 - exp(-c->dt / (c->part[eTbcR93] * c->part[eTbcC35])));
    } else if (in->gate > 0.5f) {
        c->cv = cv;
    }
    double hz     = 440.0 * exp2(c->cv + in->tune + in->master + in->bend + in->cvTune - 4.75);

    envelopes(c, in, c->in[3]);
    double osc    = oscillator(c, in, hz);

    double oct    = converter_octaves(c, in->envMod, fmax(MEG_PEAK_V * c->meg - 2.0 * VBE, 0.0)) + in->fcTune + SCHEMATIC_TM3_OCT;   // notes §9: Q41, Q40
    double fc     = fmin(exp2(oct) * PEAK_TRIM / c->peakRatio, 0.45 / c->dt);
    double res    = loaded_wiper(c);
    double k      = SCHEMATIC_RES_MAX * c->kOsc * res * (c->part[eTbcVr4] / kParts[eTbcVr4].value);
    ladder(c, osc, fc, k);
    // notes §8: the control current, in volts across its resistors; the gain after the input pair
    double main   = fmax(c->gateV - c->v42 - 2.0 * VBE, 0.0) / (VCA_RAIL - 2.0 * VBE); // through D35, R133, R131, Q31
    double wiper  = (c->accent > 0.5) ? accent_wiper(c, in) : 0.0;

    one_pole(&c->accentVca, fmax(wiper - 2.0 * VBE, 0.0) / R119_R120, C36_TAU_S, c->dt);
    double q21    = Q21_SWING_V * tanh(c->q21In / TWO_VT_UNITS); // VCF OUT, Q21 through Q19: R121 C21 from it, R122 C22 from the wiper
    double ota    = OTA_DIV_2 * (q21 - one_pole(&c->otaLp[1], q21, OTA_TAU_2, c->dt))
                    + OTA_DIV_3 * (res * q21 - one_pole(&c->otaLp[0], res * q21, OTA_TAU_3, c->dt));

    double ctl    = main + c->accentVca * R131_R133 / (VCA_RAIL - 2.0 * VBE);

    if ((c->softTau > 0.0) && (ctl > c->vcaCtl)) {   // notes §10: rising, slewed; falling as the board
        c->vcaCtl += (ctl - c->vcaCtl) * (1.0 - exp(-c->dt / c->softTau));
    } else {
        c->vcaCtl = ctl;
    }
    double v      = c->vcaCtl * tanh(ota / OTA_TWO_VT);

    double lp     = one_pole(&c->outS, v, 1.0 / (2.0 * M_PI * SCH_OUT_HP_HZ), c->dt);

    return (float)((v - lp) * SCHEMATIC_GAIN);
}
