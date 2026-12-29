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

#include <complex.h>
#include <math.h>
#include <string.h>
#include "sh101Circuit.h"

static const struct {
    const char * name;
    double       value;
} kParts[eShcParts] = {   // notes §2: the synth board's and control board's, from the schematic
    {"C48",  240e-12}, {"C47",  240e-12}, {"C50",  240e-12}, {"C51",  240e-12}, {"R130", 150e3}, {"C59",  4.7e-6},
    {"R148",   220.0}, {"R141",   270.0}, {"R164",   150.0}, {"VR22",     1e6}, {"VR23",   1e6}, {"VR25",    1e6},
};

#define BUS_V                (5.0)                  // notes §10: IC2a's +5 V, which the audio and most CVs swing about
#define RAIL15_V             (15.0)                 // IC1b, three times the bus through R5 and R6
#define RAIL14_V             (14.4)                 // TR3's emitter, a base-emitter drop below it
#define C_REF                (240e-12)              // notes §3: a stage's rate is ωc × C_REF / C
#define POLE_AT_ZERO         (250.0)                // notes §3: a stage's pole with pin 9 at 0 V, the IR3109's data sheet
#define FADE_FROM            (34000.0)              // notes §3: the loop fades out toward the top of the chip's range
#define FADE_TO              (40000.0)
#define LOOP_TOP             (0.9)                  // notes §3: the loop left at the very top, of what it takes to sing
#define NOISE_FLOOR_V        (0.35e-3)              // notes §3: the noise at stage 1's input that starts it singing
#define SMOOTH_S             (0.003)
#define SCH_GAMMA            (6.38)                 // notes §6: 2 Vt (68k + 2 x 560) / 560
#define SCH_FIRST            (0.968)                // notes §6: stage 1's node, with the mix and R113 + R129 on it
#define SCH_REST             (5.0)                  // notes §6: the IR3109's rail, pin 15 at rest
#define VT                   (0.02585)
#define TR26_VBE             (0.66)
#define TR26_SAT             (0.1)
#define R136_R131            (1.5)                                              // TR26's collector over its emitter, at DC
#define TR26_AC_GAIN         (15e3 / (1.0 / (1.0 / 10e3 + 1.0 / 150e3) + 59.0)) // notes §6: R136 over R131 || R132, and re
#define TR27_GAIN            (0.99)                                             // a follower into R137 33k
#define STAGE_FLOOR_V        (-1.1)                                             // notes §6: the IR3109's stages, below the bus
#define STAGE_TOP_ODD_V      (2.52)                                             // stages 1 and 3, above it
#define STAGE_TOP_EVEN_V     (3.8)                                              // stages 2 and 4
#define STAGE_KNEE_V         (0.2)
#define C54_V                (13.7)                                             // R135/C54, TR26's and TR27's supply
#define R129_R               (5.6e3)
#define R113_R               (15e3)
#define R114_R               (68e3)
#define SCH_ATTACK_TARGET    (1.80)                      // notes §7: (82k + 100k) / 100k of the peak, less TR34's saturation
#define SCH_TAPER            (1.507)                     // notes §7: an "A" pot, 15 % at half travel
#define R163_R               (47.0)                      // notes §7: TR31's emitter, in the release's path
#define TR28_IS              (1e-14)                     // notes §8: the VCA's control, a PNP on the +5 V line
#define R197_R133            (15.3e3)
#define R133_R               (12e3)
#define R197_R               (3.3e3)
#define R196_R               (120e3)                     // notes §8: from the ENV GEN's rail
#define GATE_ON_R            (8.8e3)                     // R142 12k against R41 33k
#define R41_R                (33e3)
#define C57_F                (0.047e-6)
#define OTA_IN               (987.0 / 150e3)             // R130 and R132 into R139: volts at pin 3 per volt at C53
#define R140_R               (47e3)                      // notes §19: the BA662's load
#define OUT_UNIT_V           (3.0)                       // notes §19: volts at pin 8 for an output of 1
#define VR10_R               (100e3)                     // notes §9: RATE, an "A" pot from IC3b's square to +5 V through R168
#define R168_R               (220.0)
#define R15_R                (120e3)                     // into IC3a's C9
#define C9_F                 (0.1e-6)
#define SQUARE_V             (8.0)                       // notes §9: IC3b's square, either side of the bus
#define LFO_LOW_V            (0.04)                      // notes §9: TR5 saturated
#define R35_R                (47e3)                      // notes §9: not printed
#define R31_R                (47e3)
#define R169_R               (47e3)
#define R188_R               (47e3)
#define R32_R                (220e3)
#define VBE_V                (0.6)
#define R170_R               (47e3)                      // notes §9: the waves into IC18a
#define R175_R               (33e3)
#define R172_R               (1e3)
#define R173_R               (100e3)
#define R174_R               (2.2e6)
#define C60_F                (0.01e-6)
#define C61_F                (10e-6)
#define RANDOM_STEP_V        (2.0 / 12.0)                // notes §9: IC11a, twice the D/A's twelfth of a volt
#define RANDOM_CODES         (64)
#define D30_IS               (2.52e-9)
#define D30_NVT              (1.752 * VT)
#define KEY_AT_0V            (36)                        // notes §11: C two octaves below middle C
#define A4_CV                (2.75)
#define A4_HZ                (440.0)
#define C10_F                (0.33e-6)                   // notes §11: the portamento, VR2 2M "A" into C10
#define VR2_R                (2e6)
#define TR1_ON_R             (500.0)
#define R89_R                (100e3)                     // IC12b
#define C35_F                (680e-12)
#define R90_R                (4.7e6)
#define R3_R                 (100e3)                     // the bender's IC3a, and its inputs
#define R1_R                 (150e3)
#define R2_R                 (150e3)
#define R4_R                 (100e3)
#define POT_R                (100e3)
#define BEND_V               (1.0)                       // notes §11: IC3b's swing at the lever's ends
#define R7_R                 (2.2e3)                     // notes §16: the grip's LFO MOD
#define R13_R                (100e3)
#define R25_R                (68e3)
#define R22_R                (1e6)
#define C9_GRIP_F            (0.47e-6)
#define C9_GRIP_TOP_V        (5.0)                         // TR3 saturates there
#define GRIP_R               (22e3 * 68e3 / (22e3 + 68e3)) // R8 or R12 against R10 or R11
#define GRIP_RELEASE_S       (47e-6)                       // R27 100 ohm into C9
#define R111_R               (470e3)                       // notes §15: the mixer, into stage 1
#define R110_R               (680e3)
#define R112_R               (820e3)
#define R109_R               (150e3)
#define C45_F                (10e-6)
#define R92_R                (68e3)                      // notes §12: TR24's collector
#define TR24_SAT_V           (0.01)
#define R181_R               (47e3)                      // notes §12: IC17's outputs into S5
#define D38_V                (0.6)
#define R96_R                (100e3)                     // notes §13: TR25 into pin 5
#define C37_F                (0.01e-6)
#define TR25_VBE             (0.55)
#define R176_R               (82e3)
#define R177_R               (150e3)
#define R178_R               (120e3)
#define R190_R               (18e3)
#define NOISE_RMS_V          (2.887 * R109_R / R111_R)   // notes §14: the saw's 10 V ramp in rms, through R109 against R111
#define R83_R                (47e3)                      // notes §14: TR22
#define R85_R                (470e3)
#define R87_R                (47e3)
#define C31_F                (0.01e-6)
#define TR22_BETA            (300.0)
#define TR23_RD              (1e3)
#define R86_R                (220e3)                     // IC12a
#define R88_R                (10e3)
#define C32_F                (240e-12)
#define R192_R               (33e3)                      // notes §17: IC18b and its inputs
#define R186_R               (200e3)
#define R187_R               (680e3)
#define R189_R               (100e3)
#define R191_R               (100e3)
#define R193_R               (150e3)
#define R185_R               (100e3)
#define R184_R               (220e3)
#define TR42_VEB             (0.62)
#define IC18_LOW_V           (2.0)                       // an IR9022, 2 V inside its supply
#define R125_R               (820.0)                     // the divider into pin 9
#define R126_R               (1.8e3)
#define R127_R               (5.6e3)
#define R128_R               (4.7e3)
#define TH1_R                (1e3)
#define EXPO_V               (0.019)                     // the IR3109: volts at pin 9 an octave
#define TRIG_S               (1e-3)                      // notes §18: TRIG's pulse
#define ACCENT_UP_S          (0.047)                     // notes §25: ours, the sweep's charge (a TB-303's C13 x R46)
#define ACCENT_DOWN_S        (0.25)                      // and its fall, slow enough for accents in a row to build
#define ACCENT_VCF_OCT       (1.5)                       // the sweep's reach at full Accent
#define ACCENT_VCA           (1.0)                       // the VCA's rise at the ENV's peak: x2, +6 dB

double sh101c_board(eShcPart part) {
    return kParts[part].value;
}

const char * sh101c_part_name(eShcPart part) {
    return kParts[part].name;
}

static double complex cascade_response(const double cap[4], double omega) {   // notes §3: four stages, linear
    double complex h = 1.0;

    for (int k = 0; k < 4; k++) {
        double w = C_REF / cap[k];

        h *= w / (I * omega + w);
    }

    return h;
}

static void analyse_board(tSh101Circuit * c) {   // notes §3: where the loop turns half round, and its gain there
    double cap[4] = {kParts[eShcC48].value, kParts[eShcC47].value, kParts[eShcC50].value, kParts[eShcC51].value};
    double lo = 0.01, hi = 0.01;

    while ((hi < 100.0) && (cimag(cascade_response(cap, hi)) < 0.0)) {
        lo  = hi;
        hi *= 1.05;
    }

    for (int i = 0; i < 60; i++) {
        double mid = sqrt(lo * hi);

        if (cimag(cascade_response(cap, mid)) < 0.0) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    c->peakRatio = lo;
    c->kOsc      = 1.0 / cabs(cascade_response(cap, lo));
}

static double tr28_current(double * x, double v, double r, int steps) {   // notes §8: Ie with v across r and the emitter, x = ln(Ie / Is)
    for (int n = 0; n < steps; n++) {
        double ir = TR28_IS * exp(*x) * r;

        *x = fmin(fmax(*x + fmin(fmax((v - ir - VT * *x) / (ir + VT), -2.0), 2.0), -60.0), 40.0);
    }

    return TR28_IS * exp(*x);
}

void sh101c_env_volts(tSh101Circuit * c, double peak, double gate) {   // notes §8
    c->envPeakV = peak;
    c->gateOnV  = gate;
    c->xEnv     = 20.0;
    c->iPeak    = tr28_current(&c->xEnv, c->envPeakV, R197_R133, 100);
}

void sh101c_init(tSh101Circuit * c, double rate) {
    memset(c, 0, sizeof(*c));
    c->dt       = 1.0 / rate;
    c->xGate    = 20.0;
    sh101c_env_volts(c, (RAIL14_V - BUS_V) * 100.0 / 182.0, (RAIL14_V - BUS_V) * R41_R / (R41_R + 12e3));
    c->fZero    = POLE_AT_ZERO;
    c->inScale  = 1.0;
    c->outScale = R140_R * c->iPeak / (2.0 * VT) * OTA_IN / OUT_UNIT_V;
    c->dither   = NOISE_FLOOR_V;

    for (int i = 0; i < eShcParts; i++) {
        c->part[i] = kParts[i].value;
    }

    analyse_board(c);

    for (int e = 0; e < 2; e++) {
        for (int p = 0; p < 4; p++) {
            c->env[e].pot[p] = c->env[e].smooth[p] = 0.5f;
        }
    }
}

void sh101c_part(tSh101Circuit * c, eShcPart part, double value) {
    c->part[part] = value;
}

void sh101c_pot(tSh101Circuit * c, int envelope, int pot, float value, bool jump) {
    c->env[envelope].pot[pot] = value;

    if (jump) {
        c->env[envelope].smooth[pot] = value;
    }
}

static double taper(double p, double decades) {   // notes §4
    return (pow(10.0, decades * p) - 1.0) / (pow(10.0, decades) - 1.0);
}

static double rate_current(double p) {   // notes §9: the share of the square at the wiper, over R15 and the wiper's source
    double below = VR10_R * taper(p, SCH_TAPER) + R168_R, above = VR10_R + R168_R - below;

    return (below / (VR10_R + R168_R)) / (R15_R + (above * below / (VR10_R + R168_R)));
}

double sh101c_lfo_current(double pot) {   // notes §9
    return rate_current(fmin(fmax(pot, 0.0), 1.0));
}

static double lfo_top(bool noise) {   // notes §9: node N with TR5 off: R35 from +15 V against R31 and R169, and R32 into TR8
    double g = 1.0 / R35_R + 1.0 / R32_R + (noise ? 0.0 : 1.0 / (R31_R + R169_R));

    return (RAIL15_V / R35_R + VBE_V / R32_R + (noise ? 0.0 : BUS_V / (R31_R + R169_R))) / g;
}

double sh101c_lfo_hz(double pot, bool noise) {   // notes §9: the triangle runs between TR5's saturation and node N
    return SQUARE_V * sh101c_lfo_current(pot) / C9_F / (2.0 * (lfo_top(noise) - LFO_LOW_V));
}

static void schematic_envelope(tSh101Circuit * c, tShcEnvelope * env, float gate) {   // notes §7
    double cap = c->part[eShcC59];

    if (gate <= 0.5f) {   // TR31 discharges C59 through VR25, R148 and R163
        env->attack = false;
        double r = c->part[eShcR148] + R163_R + c->part[eShcVr25] * taper(env->smooth[eShcRelease], SCH_TAPER);

        env->level *= exp(-c->dt / (r * cap));
        env->level  = (env->level < 1e-20) ? 0.0 : env->level;
    } else if (env->attack) {   // TR34 charges it through VR22 and R141 until IC16a trips at the peak
        double r = c->part[eShcR141] + c->part[eShcVr22] * taper(env->smooth[eShcAttack], SCH_TAPER);

        env->level += (SCH_ATTACK_TARGET - env->level) * (1.0 - exp(-c->dt / (r * cap)));

        if (env->level >= 1.0) {
            env->level  = 1.0;
            env->attack = false;
        }
    } else if (env->level > env->smooth[eShcSustain]) {   // TR35 into TR36 only sinks: the decay only falls
        double r = c->part[eShcR164] + c->part[eShcVr23] * taper(env->smooth[eShcDecay], SCH_TAPER);

        env->level += (env->smooth[eShcSustain] - env->level) * (1.0 - exp(-c->dt / (r * cap)));
    }
}

float sh101c_envelope(tSh101Circuit * c, int e, float gate) {   // notes §4
    tShcEnvelope * env = &c->env[e];
    double         k   = 1.0 - exp(-c->dt / SMOOTH_S);

    for (int p = 0; p < 4; p++) {
        env->smooth[p] += (env->pot[p] - env->smooth[p]) * k;
    }

    if ((gate > 0.5f) && (c->gateWas[e] <= 0.5f)) {   // a rising edge, whatever made it: a key, TRIG or the LFO
        env->attack = true;
    }
    c->gateWas[e] = gate;

    schematic_envelope(c, env, gate);
    return (float)env->level;
}

static double stage_limit(double v, double top) {   // notes §6: soft stops at a stage's buffer and its OTA's floor
    double hi = top - STAGE_KNEE_V, lo = STAGE_FLOOR_V + STAGE_KNEE_V;

    if (v > hi) {
        return top - STAGE_KNEE_V * exp(-(v - hi) / STAGE_KNEE_V);
    }
    return (v < lo) ? STAGE_FLOOR_V + STAGE_KNEE_V * exp((v - lo) / STAGE_KNEE_V) : v;
}

static double ladder_step(tSh101Circuit * c, double x, double wd, double kk, double gamma, double first) {   // notes §3: one zero-delay step
    double prev[5] = {c->in, c->v[0], c->v[1], c->v[2], c->v[3]};
    double h[4], t[4], d[4], lo[4], ra[4], rb[4];

    for (int i = 0; i < 4; i++) {
        double g = (i == 0) ? first : 1.0;
        double z = (prev[i] - prev[i + 1]) * g / gamma;

        t[i]  = (fabs(z) < 1e-6) ? 1.0 : tanh(z) / z;
        h[i]  = wd * g * C_REF / c->part[eShcC48 + i];
        d[i]  = 1.0 + h[i] * t[i];
        lo[i] = -h[i] * t[i];
        ra[i] = c->s[i];
        rb[i] = (i == 0) ? h[0] * t[0] : 0.0;
    }

    for (int i = 1; i < 4; i++) {   // lower bidiagonal: v = A + B u
        ra[i]      = (ra[i] - lo[i] * (ra[i - 1] / d[i - 1]));
        rb[i]      = (rb[i] - lo[i] * (rb[i - 1] / d[i - 1]));
        ra[i - 1] /= d[i - 1];
        rb[i - 1] /= d[i - 1];
    }

    ra[3] /= d[3];
    rb[3] /= d[3];
    double u = (x - kk * ra[3]) / (1.0 + kk * rb[3]);

    for (int i = 0; i < 4; i++) {
        c->v[i] = ra[i] + rb[i] * u;

        double sign = (i % 2 == 0) ? -1.0 : 1.0;   // notes §6: each stage inverts, so the board's volts alternate in sign

        c->v[i] = sign * stage_limit(sign * c->v[i], (i % 2 == 0) ? STAGE_TOP_ODD_V : STAGE_TOP_EVEN_V);
        c->s[i] = 2.0 * c->v[i] - c->s[i];
    }

    c->in  = u;
    return c->v[3];
}

static double tr26_emitter(double base) {   // notes §6: an emitter follower into R131, off below its Vbe
    double z = (base - TR26_VBE) / VT;

    return (z > 30.0) ? base - TR26_VBE : VT * log1p(exp(z));
}

static double tr26_collector(double emitter, double rest) {   // notes §6: R136 inverted, R132 loading the emitter above DC, held above saturation
    return fmax(C54_V - R136_R131 * rest - TR26_AC_GAIN * (emitter - rest), emitter + TR26_SAT);
}

static double clip_node(tSh101Circuit * c, double drive) {   // notes §6: R129 into D30/D31 and R113
    double d = c->dFb;

    for (int i = 0; i < 8; i++) {
        double e    = exp(fmin(fabs(d) / D30_NVT, 60.0));
        double id   = D30_IS * (e - 1.0 / e) * ((d < 0.0) ? -1.0 : 1.0);
        double gd   = D30_IS * (e + 1.0 / e) / D30_NVT;
        double f    = (drive - d) / R129_R - d / R113_R - id;
        double step = f / (1.0 / R129_R + 1.0 / R113_R + gd);

        d += fmax(fmin(step, 0.1), -0.1);

        if (fabs(step) < 1e-9) {
            break;
        }
    }

    c->dFb = (fabs(d) < 1e-20) ? 0.0 : d;
    return c->dFb;
}

static double feedback(tSh101Circuit * c, double out, double r) {                                               // notes §6: pin 15 to the input, in its volts
    double e0    = tr26_emitter(SCH_REST);                                                                      // notes §6: VR18's bottom on the bus, so TR26 sits still
    double drive = TR27_GAIN * (tr26_collector(tr26_emitter(SCH_REST + r * out), e0) - tr26_collector(e0, e0)); // C52 drops the rest

    return R114_R / R113_R * clip_node(c, drive);
}

static float schematic_filter(tSh101Circuit * c, double x, double wd, double fade) {   // notes §6
    double r     = c->res;
    double u4    = (fabs(c->v[3]) < 1e-4) ? ((c->v[3] < 0.0) ? -1e-4 : 1e-4) : c->v[3];
    double was   = c->dFb;
    double kk    = -feedback(c, u4, r) / u4; // the loop's gain at the last sample's level, solved with it

    if ((fade < 1.0) && (kk > LOOP_TOP * c->kOsc)) {   // notes §3: near the top of the range only what would sing fades, so the bass stays held down
        kk = LOOP_TOP * c->kOsc + fade * (kk - LOOP_TOP * c->kOsc);
    }
    c->dFb = was;
    double v     = ladder_step(c, c->inScale * x, wd, kk, SCH_GAMMA, SCH_FIRST);

    feedback(c, v, r);                                                                      // the diodes' node at this sample's level, where the next one starts
    double boost = tr26_emitter(SCH_REST + r * v) - tr26_emitter(SCH_REST);                 // R132's share, C53 drops the rest

    return (float)(c->outScale * (v * kParts[eShcR130].value / c->part[eShcR130] + boost)); // R130 and R132 meet at C53
}

float sh101c_vca(tSh101Circuit * c, float signal, float gate) {   // notes §8: TR28 into the BA662's Iabc
    double ie;

    if (c->vcaEnv && c->r196Board) {   // notes §8: R196 lifts S6's contact above the ENV through R197
        double rail = c->envPeakV * 182.0 / 100.0;
        double v    = (c->envPeakV * c->env[1].level * R196_R + rail * R197_R) / (R196_R + R197_R);

        ie = tr28_current(&c->xEnv, v, R197_R * R196_R / (R196_R + R197_R) + R133_R, 4);
    } else if (c->vcaEnv) {
        ie = tr28_current(&c->xEnv, c->envPeakV * c->env[1].level, R197_R133, 4);
    } else {   // TR30 through R142, R41 to +5 V, C57
        double src = (gate > 0.5f) ? c->gateOnV : 0.0, rs = (gate > 0.5f) ? GATE_ON_R : R41_R;

        ie        = tr28_current(&c->xGate, c->vGate, R133_R, 4);
        c->vGate += c->dt * ((src - c->vGate) / rs - ie) / C57_F;
    }
    double vd = signal / c->outScale * OTA_IN;

    return (float)(ie / c->iPeak * c->outScale * (2.0 * VT / OTA_IN) * tanh(vd / (2.0 * VT)));
}

float sh101c_filter(tSh101Circuit * c, float in, double control, float resonance) {   // notes §3
    double nominal = c->fZero * exp2(control) / (c->holdPeak ? c->peakRatio : 1.0);
    double fade    = fmin(fmax((FADE_TO - nominal) / (FADE_TO - FADE_FROM), 0.0), 1.0);
    double wd      = tan(M_PI * fmin(nominal, 0.42 / c->dt) * c->dt); // prewarped

    c->res  += (resonance - c->res) * (1.0 - exp(-c->dt / SMOOTH_S));

    c->noise = c->noise * 1664525u + 1013904223u;
    double dither  = c->dither * ((double)(int32_t)c->noise / 2147483648.0);

    return schematic_filter(c, in + dither, wd, fade);
}

// ------------------------------------------------------------------------------------------------
// The whole voice
// ------------------------------------------------------------------------------------------------

static double wiper_current(double vTop, double rTop, double vBottom, double travel, double rLoad, double vNode) {   // notes §10: a pot's wiper into a resistor
    double below = travel * POT_R, above = rTop + (1.0 - travel) * POT_R;
    double vw = vBottom + (vTop - vBottom) * below / (above + below);

    return (vw - vNode) / (rLoad + above * below / (above + below));
}

static double per_volt(double travel, double rLoad) {   // a pot from a source to the bus, into a resistor to a node held at the bus
    return wiper_current(BUS_V + 1.0, 0.0, BUS_V, travel, rLoad, BUS_V);
}

static double pin9_share(void) {   // notes §17: IC18b's output into pin 9
    double rt = R127_R * (R126_R + TH1_R) / (R127_R + R126_R + TH1_R);

    return R125_R / (R128_R + rt + R125_R);
}

static double one_pole(double hz, double dt) {
    return 1.0 - exp(-2.0 * M_PI * hz * dt);
}

static void follow(double * y, double target, double k) {
    *y += (target - *y) * k;

    if (fabs(target - *y) < 1e-15 * (1.0 + fabs(target))) {
        *y = target;
    }
}

static void controls(tSh101Voice * v, tShvControls * t) {   // notes §10: the panel as the circuit sees it
    const tSh101Panel * p     = &v->panel;
    double              share = pin9_share();
    double              aGrip = taper(p->lfoMod, SCH_TAPER), rGrip = aGrip * (1.0 - aGrip) * POT_R;
    double              rBoth = R2_R * R184_R / (R2_R + R184_R);
    double              gGrip = aGrip * rBoth / (rGrip + rBoth);          // VR6's wiper per volt, loaded by R2 and R184

    memset(t, 0, sizeof(*t));
    t->gSaw       = per_volt(p->saw, R111_R);                             // notes §15
    t->gNoise     = per_volt(p->noise, R109_R);
    t->iPulse[0]  = wiper_current(TR24_SAT_V, 0.0, BUS_V, p->pulse, R110_R, BUS_V);
    t->iPulse[1]  = wiper_current(RAIL14_V, R92_R, BUS_V, p->pulse, R110_R, BUS_V);

    if (p->subMode == eShvSub2OctPulse) {   // notes §12: D38 and D39 or the two flip-flops into VR15
        t->iSub[0] = 0.0;
        t->iSub[1] = wiper_current(RAIL14_V - D38_V, R181_R, BUS_V, p->sub, R112_R, BUS_V);
        t->iSub[2] = wiper_current(RAIL14_V - D38_V, R181_R / 2.0, BUS_V, p->sub, R112_R, BUS_V);
    } else {
        t->iSub[0] = wiper_current(0.0, R181_R, BUS_V, p->sub, R112_R, BUS_V);
        t->iSub[1] = wiper_current(RAIL14_V, R181_R, BUS_V, p->sub, R112_R, BUS_V);
    }
    t->gMixer     = t->gSaw + t->gNoise + 1.0 / (R110_R + POT_R / 4.0) + 1.0 / (R112_R + POT_R / 4.0);

    t->vcoMod     = R3_R * per_volt(taper(p->vcoMod, SCH_TAPER), R1_R);   // notes §11: octaves per volt
    t->bendVco    = R3_R * per_volt(p->bendVco, R4_R);
    t->gripVco    = R3_R * gGrip / R2_R;
    t->tuneOct    = R89_R / R90_R * BUS_V * (p->tune - 0.5);
    t->glideTau   = VR2_R * taper(p->portamento, SCH_TAPER) * C10_F;

    t->vcfBase    = -R192_R * (wiper_current(RAIL15_V, 0.0, 0.0, p->freq, R186_R, BUS_V) + (RAIL15_V - BUS_V) / R187_R +
                               (TR42_VEB - BUS_V) / R193_R);              // notes §17: IC18b, volts above the bus
    t->vcfEnv     = -R192_R * per_volt(p->env, R189_R);
    t->vcfMod     = -R192_R * per_volt(taper(p->mod, SCH_TAPER), R191_R);
    t->vcfKybd    = -R192_R * p->kybd * (EXPO_V * R193_R / (R192_R * share)) / R193_R; // VR8 trimmed for an octave a volt
    t->vcfBend    = -R192_R * per_volt(p->bendVcf, R185_R);
    t->vcfGrip    = -R192_R * gGrip / R184_R;

    t->lfoCurrent = sh101c_lfo_current(p->rate);                          // notes §9

    double gTop = 1.0 / POT_R;                                            // notes §13: VR12's top, by S4

    if (p->pwmSource == eShvPwmLfo) {
        gTop     += 1.0 / R176_R + 1.0 / R177_R;
        t->pwmTop = (BUS_V / POT_R + RAIL14_V / R177_R) / gTop;
        t->pwmLfo = (1.0 / R176_R) / gTop;
    } else if (p->pwmSource == eShvPwmManual) {
        gTop     += 1.0 / R178_R;
        t->pwmTop = (BUS_V / POT_R + RAIL14_V / R178_R) / gTop;
    } else {
        gTop     += 1.0 / R190_R;
        t->pwmTop = BUS_V;
        t->pwmEnv = (1.0 / R190_R) / gTop;
    }
    t->pwmSlider  = p->pulseWidth;
}

static void kcv_target(tSh101Voice * v) {   // notes §11: a twelfth of a volt a key, TRANSPOSE a volt
    v->kcvTarget = (v->key - KEY_AT_0V) / 12.0 + (v->panel.transpose - eShvTransposeMiddle);
}

void sh101v_panel(tSh101Voice * v, const tSh101Panel * panel) {
    v->panel    = *panel;
    controls(v, &v->target);
    kcv_target(v);
    v->c.vcaEnv = (panel->vcaMode == eShvVcaEnv);

    for (int e = 0; e < 2; e++) {   // notes §21: env[0] the VCF's own when asked
        bool own = (e == 0) && panel->vcfOwnEnv;

        sh101c_pot(&v->c, e, eShcAttack, own ? panel->fAttack : panel->attack, false);
        sh101c_pot(&v->c, e, eShcDecay, own ? panel->fDecay : panel->decay, false);
        sh101c_pot(&v->c, e, eShcSustain, own ? panel->fSustain : panel->sustain, false);
        sh101c_pot(&v->c, e, eShcRelease, own ? panel->fRelease : panel->release, false);
    }
}

static double noise_white(tSh101Voice * v) {   // xorshift32, -1..1
    v->rng ^= v->rng << 13;
    v->rng ^= v->rng >> 17;
    v->rng ^= v->rng << 5;
    return (double)(int32_t)v->rng / 2147483648.0;
}

static double noise_shape(tSh101Voice * v, double white) {   // notes §14: TR22's pole, then IC12a's shelf
    v->noiseLp1 += (white - v->noiseLp1) * v->kNoise1;
    v->noiseLp2 += (v->noiseLp1 - v->noiseLp2) * v->kNoise2;
    return v->noiseLp1 + R86_R / R88_R * v->noiseLp2;
}

static double tr22_pole(void) {   // notes §14: TR22's output resistance, with R87, on C31
    double ib  = (RAIL14_V - VBE_V) / (R85_R + (TR22_BETA + 1.0) * R83_R);
    double gm  = TR22_BETA * ib / VT;
    double out = 1.0 / (1.0 / R83_R + (1.0 + gm * TR23_RD) / (R85_R + TR23_RD) + 1.0 / R87_R);

    return 1.0 / (2.0 * M_PI * out * C31_F);
}

static double pwm_trim(void) {   // notes §13: R94 + VR4, trimmed for a square at PULSE WIDTH 0
    return R96_R * 2.5 / (BUS_V - TR25_VBE - 2.5);
}

static double lfo_noise_rest(void) {   // notes §9: C60's node at DC, R173 and R174 through R172 against R188
    double ra = R173_R * R174_R / (R173_R + R174_R), va = BUS_V * R174_R / (R173_R + R174_R);

    return BUS_V + (va - BUS_V) * R188_R / (ra + R172_R + R188_R);
}

void sh101v_init(tSh101Voice * v, double rate) {
    memset(v, 0, sizeof(*v));
    sh101c_init(&v->c, rate);
    v->rate        = rate;
    v->a4          = A4_HZ;
    v->bendVolts   = BEND_V;
    v->smoothK     = 1.0 - exp(-v->c.dt / SMOOTH_S);
    v->glideOffK   = 1.0 - exp(-v->c.dt / (TR1_ON_R * C10_F));
    v->kNoise1     = one_pole(tr22_pole(), v->c.dt);
    v->kNoise2     = one_pole(1.0 / (2.0 * M_PI * R86_R * C32_F), v->c.dt);
    v->kLfoHp      = one_pole(1.0 / (2.0 * M_PI * C61_F * (1.0 / (1.0 / R173_R + 1.0 / R174_R + 1.0 / (R172_R + R188_R)))), v->c.dt);
    v->kLfoLp      = one_pole(1.0 / (2.0 * M_PI * C60_F * (R172_R * R188_R / (R172_R + R188_R))), v->c.dt);
    v->kC35        = one_pole(1.0 / (2.0 * M_PI * R89_R * C35_F), v->c.dt);
    v->kC37        = 1.0 - exp(-v->c.dt / (C37_F * R96_R * pwm_trim() / (R96_R + pwm_trim())));
    v->key         = KEY_AT_0V + 24;
    v->bendScale   = 1.0;
    v->accentGain  = 1.0;
    v->kAccentUp   = 1.0 - exp(-v->c.dt / ACCENT_UP_S);
    v->kAccentDown = 1.0 - exp(-v->c.dt / ACCENT_DOWN_S);
    v->tri         = LFO_LOW_V;
    v->randomV     = BUS_V;
    v->rng         = 0x2545f491u;
    v->lfoNoiseLp  = lfo_noise_rest();
    v->v5          = 2.5;

    double      sum = 0.0; // notes §14: the noise's level, from its shaping's own response

    for (int n = 0; n < (int)(rate / 2.0); n++) {
        double y = noise_shape(v, (n == 0) ? 1.0 : 0.0);

        sum += y * y;
    }

    v->noiseGain   = NOISE_RMS_V / sqrt(sum / 3.0); // white of -1..1 has a variance of 1/3
    v->noiseLp1    = v->noiseLp2 = 0.0;

    tSh101Panel p   = {
        .rate    =              0.5f, .wave    = eShvTriangle, .range   = eShv8, .pwmSource = eShvPwmManual, .saw     =             1.0f,
        .subMode = eShvSub1OctSquare, .freq    =         0.6f, .kybd    =  0.5f, .vcaMode   = eShvVcaEnv,    .envTrig = eShvTrigGateTrig,
        .decay   =              0.4f, .sustain =         0.6f, .release =  0.2f, .tune      =          0.5f, .bendVco =             1.0f,.transpose= eShvTransposeMiddle,
    };

    sh101v_panel(v, &p);
    v->now         = v->target;
    v->kcv         = v->kcvTarget;

    for (int e = 0; e < 2; e++) {
        for (int k = 0; k < 4; k++) {
            v->c.env[e].smooth[k] = v->c.env[e].pot[k];
        }
    }
}

static double vco_current(const tSh101Voice * v);
static void blep_add(tSh101Voice * v, double frac, double jump);

static void reset_vco(tSh101Voice * v) {   // notes §23: the saw from its foot, the dividers cleared, the step band-limited
    double before = vco_current(v);

    v->phase     = 0.0;
    v->pulseHigh = false;
    v->q1        = false;
    v->q2        = false;
    blep_add(v, 1e-9, vco_current(v) - before);
}

void sh101v_note_on(tSh101Voice * v, int key, bool legato, bool glide) {   // notes §11, §18
    bool fresh = !legato || !v->gate;

    if (!v->gate && v->oscReset) {
        reset_vco(v);
    }
    v->key      = key;
    v->glide    = glide;
    v->slideTau = 0.0;
    kcv_target(v);

    if (fresh && (v->panel.envTrig == eShvTrigLfo)) {   // notes §18: CLK RST, the LFO from its foot
        v->tri        = LFO_LOW_V;
        v->squareHigh = false;
    }

    if (v->gate && (!legato || (v->panel.envTrig == eShvTrigGateTrig))) {
        v->trigLeft = (int)lrint(TRIG_S * v->rate);
    }
    v->gate     = true;
}

void sh101v_note_off(tSh101Voice * v) {
    v->gate = false;
}

void sh101v_tuning(tSh101Voice * v, double a4Hz, double bendSemitones) {   // notes §22
    v->a4        = a4Hz;
    v->bendScale = bendSemitones / 12.0;
}

void sh101v_osc_reset(tSh101Voice * v, bool on) {
    v->oscReset = on;
}

void sh101v_slide(tSh101Voice * v, int key, double seconds) {   // notes §24
    v->key      = key;
    v->glide    = true;
    v->slideTau = seconds;
    kcv_target(v);
}

void sh101v_accent(tSh101Voice * v, double amount, bool on) {   // notes §25
    v->accentAmount = amount;
    v->accentOn     = on && (amount > 0.0);
}

void sh101v_rest(tSh101Voice * v, const tSh101Voice * start) {   // notes §26
    memcpy(v->c.s, start->c.s, sizeof(v->c.s));
    memcpy(v->c.v, start->c.v, sizeof(v->c.v));
    memcpy(v->c.gateWas, start->c.gateWas, sizeof(v->c.gateWas));
    v->c.in        = start->c.in;
    v->c.dFb       = start->c.dFb;
    v->c.vGate     = start->c.vGate;
    v->c.xGate     = start->c.xGate;
    v->c.xEnv      = start->c.xEnv;

    for (int e = 0; e < 2; e++) {
        v->c.env[e].level  = start->c.env[e].level;
        v->c.env[e].attack = start->c.env[e].attack;
    }

    v->gate        = false;
    v->trigLeft    = 0;
    v->slideTau    = 0.0;
    v->accentOn    = false;
    v->accentGain  = 1.0;
    v->accentSweep = 0.0;
}

void sh101v_bend(tSh101Voice * v, float lever) {
    v->bendTarget = fmin(fmax(lever, -1.0f), 1.0f);
}

void sh101v_mod_wheel(tSh101Voice * v, float amount) {
    v->wheel = fmin(fmax(amount, 0.0f), 1.0f);
}

static double lfo_step(tSh101Voice * v, double noise) {   // notes §9: IC3a into C9, IC3b and TR5, and S2's wave at IC18a
    double top = lfo_top(v->panel.wave == eShvNoise);

    v->tri        += (v->squareHigh ? -1.0 : 1.0) * SQUARE_V * v->now.lfoCurrent / C9_F * v->c.dt;

    if (!v->squareHigh && (v->tri >= top)) {
        v->squareHigh = true;   // the clock rises: a new random level
        noise_white(v);
        v->randomV    = RANDOM_STEP_V * (double)(v->rng % RANDOM_CODES);
    } else if (v->squareHigh && (v->tri <= LFO_LOW_V)) {
        v->squareHigh = false;
    }
    v->tri         = fmin(fmax(v->tri, LFO_LOW_V - 0.5), top + 0.5);

    v->lfoNoiseHp += (noise - v->lfoNoiseHp) * v->kLfoHp;
    v->lfoNoiseLp += (lfo_noise_rest() + (noise - v->lfoNoiseHp) * R188_R / (R172_R + R188_R) - v->lfoNoiseLp) * v->kLfoLp;

    switch (v->panel.wave) {
        case eShvSquare:
            return ((v->squareHigh ? LFO_LOW_V : top) - BUS_V) * R188_R / (R31_R + R188_R);

        case eShvRandom:
            return (v->randomV - BUS_V) * R188_R / (R175_R + R188_R);

        case eShvNoise:
            return v->lfoNoiseLp - BUS_V;

        default:
            return (v->tri - BUS_V) * R188_R / (R170_R + R188_R);
    }
}

static double grip_step(tSh101Voice * v) {   // notes §16: TR2's pair on the triangle, its tail from C9 through TR3
    if (v->wheel > 0.0) {
        v->c9Grip += (RAIL14_V - v->c9Grip) * (1.0 - exp(-v->c.dt / (R22_R * C9_GRIP_F)));
        v->c9Grip  = fmin(v->c9Grip, C9_GRIP_TOP_V);
    } else {
        v->c9Grip *= exp(-v->c.dt / GRIP_RELEASE_S);
        v->c9Grip  = (v->c9Grip < 1e-9) ? 0.0 : v->c9Grip;
    }
    double tail = fmax(v->c9Grip - VBE_V, 0.0) / R25_R;

    return v->wheel * GRIP_R * tail * tanh((v->tri - BUS_V) * R7_R / (R13_R + R7_R) / (2.0 * VT));
}

static double blep_residual(double x) {   // notes §12: an integrated cubic B-spline less the step, over -2..2
    double a = fabs(x), c;

    if (a >= 2.0) {
        return 0.0;
    }
    c = (a >= 1.0) ? (2.0 - a) * (2.0 - a) * (2.0 - a) * (2.0 - a) / 24.0 : 0.5 - 2.0 * a / 3.0 + a * a * a / 3.0 - a * a * a * a / 8.0;
    return (x < 0.0) ? c : -c;
}

static void blep_add(tSh101Voice * v, double frac, double jump) {   // notes §12: a step of `jump`, frac (0..1] into this sample
    for (int m = 0; m < 4; m++) {
        v->blep[m] += jump * blep_residual(m - 1.0 - frac);
    }
}

static double sub_current(const tSh101Voice * v) {   // notes §12: S5's contact
    int state = (v->panel.subMode == eShvSub1OctSquare) ? v->q1 : ((v->panel.subMode == eShvSub2OctSquare) ? v->q2 : v->q1 + v->q2);

    return v->now.iSub[state];
}

static double vco_current(const tSh101Voice * v) {   // the mixer's current from the VCO as it stands
    return v->now.gSaw * (10.0 * v->phase - BUS_V) + v->now.iPulse[v->pulseHigh] + sub_current(v);
}

static double vco_step(tSh101Voice * v, double octaves) {   // notes §12: the CEM3340's saw and pulse, IC17's sub; the mixer's current
    double inc   = fmin(v->a4 * exp2(octaves) * v->c.dt, 0.45);
    double w     = fmin(fmax(v->v5 / 5.0, 0.0), 1.0);
    double p0 = v->phase, p = p0 + inc;
    double pulse = v->now.iPulse[1] - v->now.iPulse[0];

    if ((p0 >= w) != v->pulseHigh) {   // the width moved past the phase between samples
        blep_add(v, 1e-9, v->pulseHigh ? -pulse : pulse);
        v->pulseHigh = !v->pulseHigh;
    }

    if (!v->pulseHigh && (p0 < w) && (p >= w) && (w < 1.0)) {   // the saw reaches twice pin 5: TR24 lets go
        blep_add(v, (w - p0) / inc, pulse);
        v->pulseHigh = true;
    }

    if (p >= 1.0) {   // the wrap: the saw falls, the pulse with it, and TR41 clocks IC17
        double jump = -10.0 * v->now.gSaw - sub_current(v);

        v->q1 = !v->q1;
        v->q2 = v->q1 ? !v->q2 : v->q2;
        jump += sub_current(v);

        if (v->pulseHigh && (w > 0.0)) {
            jump        -= pulse;
            v->pulseHigh = false;
        }
        blep_add(v, (1.0 - p0) / inc, jump);
        p    -= 1.0;

        if (!v->pulseHigh && (p >= w)) {
            blep_add(v, (1.0 - p0 + w) / inc, pulse);
            v->pulseHigh = true;
        }
    }
    v->phase = p;
    return v->now.gSaw * (10.0 * p - BUS_V) + v->now.iPulse[v->pulseHigh] + sub_current(v);
}

void sh101v_idle(tSh101Voice * v, uint32_t samples) {   // notes §27: only the LFO goes on
    v->now  = v->target;
    v->bend = v->bendTarget;

    for (uint32_t i = 0; i < samples; i++) {
        lfo_step(v, v->noiseGain * noise_shape(v, noise_white(v)));
    }
}

float sh101v_sample(tSh101Voice * v) {   // notes §10
    double * now    = (double *)&v->now;
    double * target = (double *)&v->target;

    for (size_t i = 0; i < sizeof(tShvControls) / sizeof(double); i++) {
        follow(&now[i], target[i], v->smoothK);
    }

    follow(&v->bend, v->bendTarget, v->smoothK);

    double   noise  = v->noiseGain * noise_shape(v, noise_white(v));                                          // notes §14: IC12a's output above the bus
    double   lfo    = lfo_step(v, noise);                                                                     // notes §9: IC18a's
    double   grip   = grip_step(v);                                                                           // notes §16: IC2a's
    double   lever  = v->bend * v->bendVolts;                                                                 // notes §11: IC3b's
    bool     gate   = v->gate && (v->trigLeft == 0) && ((v->panel.envTrig != eShvTrigLfo) || !v->squareHigh); // notes §18

    v->trigLeft    -= (v->trigLeft > 0);
    double   envV   = v->c.envPeakV * sh101c_envelope(&v->c, 1, gate ? 1.0f : 0.0f);
    double   fEnvV  = v->panel.vcfOwnEnv ? v->c.envPeakV * sh101c_envelope(&v->c, 0, gate ? 1.0f : 0.0f) : envV; // notes §21

    double   tau    = (v->slideTau > 0.0) ? v->slideTau : v->now.glideTau;                                       // notes §11: VR2 and C10, or TR1 across VR2; §24
    double   k      = !v->glide ? v->glideOffK : ((tau > 1e-7) ? 1.0 - exp(-v->c.dt / tau) : 1.0);

    follow(&v->kcv, v->kcvTarget, k);
    follow(&v->ic12b, v->now.vcoMod * lfo + v->now.bendVco * lever * v->bendScale + v->now.gripVco * grip, v->kC35);

    double   top    = v->now.pwmTop + v->now.pwmLfo * v->tri + v->now.pwmEnv * envV; // notes §13: VR12, TR25, R96 and C37
    double   v5     = (BUS_V + v->now.pwmSlider * (top - BUS_V) - TR25_VBE) * pwm_trim() / (R96_R + pwm_trim());

    follow(&v->v5, v5, v->kC37);

    double   i      = vco_step(v, v->kcv + (v->panel.range - eShv8) - A4_CV + v->now.tuneOct + v->ic12b); // notes §12

    v->blep[2]     += i;
    i               = v->blep[0] + v->now.gNoise * noise;
    memmove(v->blep, v->blep + 1, 3 * sizeof(double));
    v->blep[3]      = 0.0;
    follow(&v->c45, i, 1.0 - exp(-v->now.gMixer * v->c.dt / C45_F)); // notes §15: C45 into pin 2

    double   v18    = v->now.vcfBase + v->now.vcfEnv * fEnvV + v->now.vcfMod * lfo + v->now.vcfKybd * v->kcv +
                      v->now.vcfBend * lever + v->now.vcfGrip * grip;  // notes §17

    v18             = fmin(fmax(v18, IC18_LOW_V - BUS_V), RAIL14_V - IC18_LOW_V - BUS_V);
    double   level  = envV / v->c.envPeakV;                                // notes §25: the accent rides the ENV
    double   aim    = v->accentOn ? level : 0.0;

    v->accentSweep += (aim - v->accentSweep) * ((aim > v->accentSweep) ? v->kAccentUp : v->kAccentDown);
    v->accentGain   = 1.0 + v->accentAmount * (v->accentOn ? ACCENT_VCA * level : 0.0);

    float    f      = sh101c_filter(&v->c, (float)(R114_R * (i - v->c45)),
                                    -pin9_share() * v18 / EXPO_V + v->accentAmount * ACCENT_VCF_OCT * v->accentSweep, v->panel.res);

    return (float)(v->accentGain * sh101c_vca(&v->c, f, v->gate ? 1.0f : 0.0f));   // notes §8, §19, §25
}
