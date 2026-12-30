/*
 * 909Alike - the hi-hats, crash and ride: the sample memories' clocks, counters, D/As and the analogue stages after
 * them, from the TR-909's service notes.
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
// Notes: Docs/code-notes/tr909Metal.md - "// notes §k" refers there.
#include <math.h>
#include <string.h>

#include "tr909Metal.h"

#define VDD_V          (5.0)
#define VT_V           (0.025852)
#define OPAMP_SAT_V    (13.5)       // an M5218's swing on +-15 V
#define GATE_TOP       (36.5)       // notes §6: the gate at full velocity, the DAC's top code
#define DAC_R          (2.69e3)     // notes §6: the accent DAC's source resistance
#define TRIG_S         (2e-3)       // one panel scan
#define A_TAPER        (1.507)      // an "A" pot, 15 % at half travel
#define QUIET_V        (3e-5)       // notes §8: asleep once the jack stays under this, volts
#define QUIET_S        (0.05)

#define OSC_C          (470e-12)    // notes §2: C160, C131, C130
#define OSC_DIODE_V    (0.6)        // the gate's input clamp
#define OSC_DRIVE_A    (1.7e-3)     // notes §2: a 4011UB's output near half supply
#define HAT_OSC_R      (12e3)       // R492
#define HAT_OSC_RS     (33e3)       // R493
#define CYM_OSC_R      (6.8e3)      // R443, R441
#define CYM_TUNE_R     (10e3)       // VR25, VR27 10k (B)
#define CYM_OSC_RS     (10e3)       // R442, R440 (33k before SN 392600)

#define DA_R           (5e3)        // notes §4: RA9-RA13, RM0621: R .. 32R
#define LATCH_OUT_R    (450.0)      // notes §4: a 4174's output at 5 V
#define COUPLE_F       (10e-6)      // C157, C127, C128
#define NODE_R         (22.0)       // R482, R431, R438
#define BETA_F         (350.0)      // 2SC2603
#define BETA_R         (6.5)        // its selected (S) grade
#define IV_R           (47e3)       // R483, R425, R424

#define C135_F         (1e-6)       // notes §5
#define R451_R         (10e3)
#define VR21_R         (100e3)      // CH DECAY (B)
#define R452_R         (100e3)
#define VR23_R         (1e6)        // OH DECAY (A)
#define R453_R         (220e3)

#define SK_R           (5.6e3)      // notes §7
#define LEVEL_R        (50e3)       // VR22, VR24, VR26 at full
#define HP_R           (22e3)       // R444, R445, R446
#define JACK_R         (1e3)        // R521, R524, R527
#define JACK_F         (0.01e-6)    // C508, C509, C510

typedef struct {
    double envR;        // notes §5: the cymbals' envelope resistor
    double baseHi;      // notes §6: the anti-log pair's input-side base: to +5 V
    double baseAcc;     // from the accent DAC
    double baseRun;     // from RUN
    double hpF;         // notes §7: C134, C132, C133
    double jackLoad;    // the mix resistors in parallel
} tMetalParts;

static const tMetalParts kParts[4] = {
    {  0.0, 150.0, 4.7e3, 2.2e3, 0.01e-6, 15e3 * 8.2e3 / 23.2e3}, // hats: R489, R481, R488; C134; R522, R523
    {  0.0, 150.0, 4.7e3, 2.2e3, 0.01e-6, 15e3 * 8.2e3 / 23.2e3},
    {270e3, 220.0, 4.7e3, 2.2e3,   10e-6,    12e3 * 10e3 / 22e3}, // crash: R432; R428, R426, R427; C132; R525, R526
    {470e3, 220.0, 4.7e3, 2.2e3,   10e-6, 8.2e3 * 15e3 / 23.2e3}, // ride: R439; R433, R435, R437; C133; R528, R529
};

static const double      kOut[4]   = {0.1461, 0.1461, 0.2545, 0.3427}; // notes §8

static double a_taper(double p) {
    return (pow(10.0, A_TAPER * p) - 1.0) / (pow(10.0, A_TAPER) - 1.0);
}

// ---- The clock - notes §2 ---------------------------------------------------------------------------------------

static double astable_period(double r, double rs) {   // notes §2: R from A to x, rs from x to the gate, OSC_C from B
    double vth = VDD_V / 2.0;
    double top = VDD_V + OSC_DIODE_V;
    double vt  = top * r / (r + rs);                   // while the input clamps: x toward this through r || rs
    double req = r * rs / (r + rs);
    double h   = req * OSC_C * log((vth + VDD_V - vt) / (top - vt)) + r * OSC_C * log(top / vth);

    return 2.0 * h + 2.0 * OSC_C * VDD_V / OSC_DRIVE_A;
}

static void clock_update(tTr909Metal * m) {
    double period = (m->which == TR909METAL_HATS)
                    ? astable_period(HAT_OSC_R, HAT_OSC_RS)
                    : astable_period(CYM_OSC_R + CYM_TUNE_R * (1.0 - m->knob[0]), CYM_OSC_RS);

    m->clockHz = m->clockRatio * 0.5 / period;
}

// ---- Filters - notes §7 -----------------------------------------------------------------------------------------

static double prewarp(double w, double dt) {   // the bilinear transform's K, exact at w
    return w / tan(w * dt / 2.0);
}

static void pole_lowpass(tTcMetalPole * p, double gain, double tau, double dt) {
    double k = prewarp(1.0 / tau, dt) * tau;

    p->b0 = p->b1 = gain / (1.0 + k);
    p->a1 = (1.0 - k) / (1.0 + k);
}

static void pole_highpass(tTcMetalPole * p, double gain, double tau, double dt) {
    double k = prewarp(1.0 / tau, dt) * tau;

    p->b0 = gain * k / (1.0 + k);
    p->b1 = -p->b0;
    p->a1 = (1.0 - k) / (1.0 + k);
}

static double pole_step(tTcMetalPole * p, double x) {
    double y = p->b0 * x + p->b1 * p->x1 - p->a1 * p->y1;

    p->x1 = x;
    p->y1 = y;
    return y;
}

static void sallen_key(tTcMetalBiquad * q, double cFeedback, double cGround, double dt) {   // unity gain, two SK_R
    double a1 = cGround * 2.0 * SK_R;
    double a2 = SK_R * SK_R * cFeedback * cGround;
    double k  = prewarp(1.0 / sqrt(a2), dt);
    double d  = 1.0 + a1 * k + a2 * k * k;

    q->b0 = q->b2 = 1.0 / d;
    q->b1 = 2.0 / d;
    q->a1 = (2.0 - 2.0 * a2 * k * k) / d;
    q->a2 = (1.0 - a1 * k + a2 * k * k) / d;
}

static double biquad_step(tTcMetalBiquad * q, double x) {
    double y = q->b0 * x + q->s1;

    q->s1 = q->b1 * x - q->a1 * y + q->s2;
    q->s2 = q->b2 * x - q->a2 * y;
    return y;
}

// ---- The envelope and the accent - notes §5, §6 -----------------------------------------------------------------

static void decay_update(tTr909Metal * m) {   // notes §5: what charges C135
    double g = 1.0 / (R452_R + VR23_R * a_taper(m->knob[1])) + 1.0 / R453_R;

    if (m->closed) {
        g += 1.0 / (R451_R + VR21_R * m->knob[0]);
    }
    m->envK = exp(-m->dt * g / C135_F);
}

static double network_volts(const tMetalParts * p, bool running) {   // notes §6: a base network's own Thevenin volts
    double gHi = 1.0 / p->baseHi, gRun = 1.0 / p->baseRun;

    return (VDD_V * gHi + (running ? VDD_V : 0.0) * gRun) / (gHi + gRun);
}

static double accent_gain(const tTr909Metal * m) {   // notes §6: the anti-log pair's output current over its input current
    const tMetalParts * p     = &kParts[m->which];
    double              rPar  = 1.0 / (1.0 / p->baseHi + 1.0 / p->baseRun);
    double              vNet  = network_volts(p, m->running);
    double              gNet  = 1.0 / (p->baseAcc + rPar);
    double              num   = m->acc / DAC_R + vNet * gNet;
    double              den   = 1.0 / DAC_R + gNet;

    if (m->which != TR909METAL_HATS) {   // notes §6: the other cymbal's network on the same node
        bool other = (m->partner != NULL) && m->partner->running;

        num += network_volts(p, other) * gNet;
        den += gNet;
    }
    double              vAcc  = num / den;
    double              vBase = vNet + (vAcc - vNet) * rPar / (p->baseAcc + rPar);

    return exp((vBase - VDD_V) / VT_V);
}

// ---- The D/A and the VCA - notes §4 -----------------------------------------------------------------------------

static void da_build(tTr909Metal * m) {
    double g[6], sum = 0.0;

    for (int k = 0; k < 6; k++) {
        g[k] = 1.0 / (DA_R * (double)(1 << (5 - k)) + LATCH_OUT_R);
        sum += g[k];
    }

    for (int c = 0; c < 64; c++) {
        double on = 0.0;

        for (int k = 0; k < 6; k++) {
            on += ((c >> k) & 1) ? g[k] : 0.0;
        }

        m->daV[c] = VDD_V * on / sum;
    }

    m->daR = 1.0 / sum;
}

// notes §4: the 22 ohm node with the saturated transistor across it; returns its emitter current, sets *in
static double vca_solve(tTr909Metal * m, int code, double * in) {
    double vs = m->daV[code] - m->couple;
    double v  = m->vn;
    double ie = 0.0;

    if (m->iB < 1e-13) {
        v = vs * NODE_R / (m->daR + NODE_R);
    } else {
        for (int it = 0; it < 4; it++) {
            double e  = exp(-v / VT_V);
            double d  = 1.0 / BETA_F + e / BETA_R;
            double a  = m->iB / d;
            double da = m->iB * e / (BETA_R * VT_V * d * d);
            double f  = (vs - v) / m->daR - v / NODE_R - (a * (1.0 + 1.0 / BETA_F - e) - m->iB);
            double fd = -1.0 / m->daR - 1.0 / NODE_R - (da * (1.0 + 1.0 / BETA_F - e) + a * e / VT_V);
            double dv = f / fd;

            v -= dv;

            if (fabs(dv) < 1e-8) {
                break;
            }
        }

        double e = exp(-v / VT_V);

        ie = m->iB * (1.0 + 1.0 / BETA_F - e) / (1.0 / BETA_F + e / BETA_R);
    }
    m->vn = v;
    *in   = (vs - v) / m->daR;
    return ie;
}

static int envelope_code(const tTr909Metal * m) {   // notes §5, §11: the address's top six bits, or as far on as Decay says
    if (m->decay == 1.0) {
        return (m->count >> 9) & 63;
    }
    double e    = m->count / (512.0 * m->decay);
    double fade = (m->decay > 1.0) ? 63.0 * (m->count - 0.875 * m->end) / (0.125 * m->end) : 0.0;

    return (int)fmin(63.0, fmax(e, fade));
}

void tr909metal_decay(tTr909Metal * m, double factor) {
    m->decay = (factor > 0.0) ? factor : 1.0;
}

// ---- The counter - notes §3 -------------------------------------------------------------------------------------

static int rom_code(const tTr909Metal * m) {
    int a = (m->which == TR909METAL_HATS && m->closed) ? (0x6000 | m->count) : m->count;

    return ((m->rom != NULL) && (a < m->romLength)) ? (m->rom[a] & 63) : 32;
}

// ---- The API ----------------------------------------------------------------------------------------------------

void tr909metal_init(tTr909Metal * m, int which, double rate) {
    memset(m, 0, sizeof(*m));
    m->which      = (which == 1) ? TR909METAL_HATS : which;
    m->rate       = rate;
    m->dt         = 1.0 / rate;
    m->clockRatio = 1.0;
    m->decay      = 1.0;
    m->knob[0]    = m->knob[1] = 0.5;
    m->code       = 32;   // notes §3: at rest the latch holds a region's last code
    m->vC135      = VDD_V;
    m->envR       = kParts[m->which].envR;
    m->count      = m->end = (m->which == TR909METAL_HATS) ? 0x2000 : 0x8000;
    m->closed     = (m->which == TR909METAL_HATS);
    m->out        = kOut[m->which];
    da_build(m);
    m->couple     = m->daV[32];
    clock_update(m);
    decay_update(m);
    sallen_key(&m->sk[0], 1200e-12, 1000e-12, m->dt);   // notes §7: C148/C149, C136/C137, C144/C145
    sallen_key(&m->sk[1], 2700e-12, 390e-12, m->dt);    // C150/C151, C138/C139, C146/C147
    pole_highpass(&m->hp, -LEVEL_R / HP_R, HP_R * kParts[m->which].hpF, m->dt);
    double load = kParts[m->which].jackLoad;

    pole_lowpass(&m->jack, load / (JACK_R + load), JACK_F * JACK_R * load / (JACK_R + load), m->dt);
}

void tr909metal_rom(tTr909Metal * m, const uint8_t * codes, int length) {   // notes §3
    m->rom       = codes;
    m->romLength = (codes != NULL) ? length : 0;
}

void tr909metal_knobs(tTr909Metal * m, double first, double second) {
    m->knob[0] = fmin(fmax(first, 0.0), 1.0);
    m->knob[1] = fmin(fmax(second, 0.0), 1.0);
    clock_update(m);
    decay_update(m);
}

void tr909metal_clock(tTr909Metal * m, double ratio) {   // notes §2
    m->clockRatio = fmax(ratio, 0.01);
    clock_update(m);
}

void tr909metal_pair(tTr909Metal * crash, tTr909Metal * ride) {   // notes §6
    crash->partner = ride;
    ride->partner  = crash;
}

void tr909metal_hit(tTr909Metal * m, double gate, bool closed) {   // notes §3, §6
    double code = fmin(fmax(gate, 0.0), GATE_TOP) * 63.0 / GATE_TOP;

    m->acc     = VDD_V * code / 63.0;

    if (m->partner != NULL) {
        m->partner->acc = m->acc;   // notes §6: one accent latch for both cymbals
    }

    if (m->which == TR909METAL_HATS) {
        m->closed   = closed;
        m->end      = closed ? 0x2000 : 0x6000;
        m->trigLeft = TRIG_S;
        decay_update(m);
    }

    if (!m->running) {
        m->phase = -0.5;   // notes §3: the first latch one and a half periods after the trigger
    } else if (m->phase > 0.5) {
        m->phase -= 1.0;
    }
    m->count   = 0;
    m->running = true;
    m->awake   = true;
    m->quiet   = 0.0;
}

double tr909metal_step(tTr909Metal * m) {
    if (!m->awake) {
        return 0.0;
    }
    double iEnv;

    if (m->which == TR909METAL_HATS) {   // notes §5
        if (m->trigLeft > 0.0) {
            m->vC135     = 0.0;
            m->trigLeft -= m->dt;
        } else {
            m->vC135 = VDD_V - (VDD_V - m->vC135) * m->envK;
        }
        iEnv = (VDD_V - m->vC135) / R453_R;
    } else {
        int e = m->running ? envelope_code(m) : 0;

        iEnv = (VDD_V - m->daV[e]) / (m->envR + m->daR);
    }
    m->iB      = iEnv * accent_gain(m);

    // notes §4: the latch's codes across this sample, each through the VCA, weighted by a two-sample triangle
    double ie = m->carry, next = 0.0, in = 0.0, from = 0.0, part, s;
    double adv = m->running ? m->clockHz * m->dt : 0.0;
    double ph  = m->phase;

    m->phase  += adv;

    while (m->running && (m->phase >= 1.0)) {
        double at = (1.0 - ph) / adv;

        s         = vca_solve(m, m->code, &part);
        ie       += s * ((at - from) - (at * at - from * from) / 2.0);
        next     += s * (at * at - from * from) / 2.0;
        in       += (at - from) * part;
        from      = at;
        m->code   = rom_code(m);
        m->count++;
        m->phase -= 1.0;
        ph       -= 1.0;

        if (m->count >= m->end) {
            m->running = false;   // notes §3: RUN falls; the VCA shuts from the next sample
        }
    }
    s          = vca_solve(m, m->code, &part);
    ie        += s * ((1.0 - from) - (1.0 - from * from) / 2.0);
    m->carry   = next + s * (1.0 - from * from) / 2.0;
    in        += (1.0 - from) * part;
    m->couple += in * m->dt / COUPLE_F;

    double v = fmin(fmax(-IV_R * ie, -OPAMP_SAT_V), OPAMP_SAT_V);   // notes §7

    v          = biquad_step(&m->sk[0], v);
    v          = biquad_step(&m->sk[1], v);
    v          = pole_step(&m->hp, v);
    v          = pole_step(&m->jack, v);

    m->quiet   = (fabs(v) < QUIET_V) ? m->quiet + m->dt : 0.0;

    if (!m->running && (m->quiet > QUIET_S)) {   // notes §8
        m->awake = false;
    }
    return m->out * v;
}

void tr909metal_stop(tTr909Metal * m) {   // notes §10
    m->running = false;
    m->awake   = false;
    m->carry   = 0.0;

    for (int i = 0; i < 2; i++) {   // nothing left in the filters for the next hit
        m->sk[i].s1 = m->sk[i].s2 = 0.0;
    }

    m->hp.x1   = m->hp.y1 = m->jack.x1 = m->jack.y1 = 0.0;
}

bool tr909metal_awake(const tTr909Metal * m) {
    return m->awake;
}

bool tr909metal_closed(const tTr909Metal * m) {
    return m->closed;
}
