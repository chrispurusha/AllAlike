/*
 * Pulse2Alike - the envelope generator (both envelopes).
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/p2Env.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>

#include "p2Env.h"

// notes §1: the generator steps once a millisecond
#define TICK_S              (0.001)
#define ATTACK_CUBE         (268.0)
#define ATTACK_LINE_FROM    (57.0)
#define FULL_SCALE          (65535.0)
#define TAU_SCALE_MS        (1.91285)
#define TAU_RATE            (0.0873388)
#define TAU_LESS_MS         (0.50664)
#define TAU_LINE_FROM       (85.0)
#define TAU_FAST_BELOW      (10.0)

static const double kSustainDb[17] = {
    -999.0, -46.2, -40.6, -35.0, -29.8, -24.8, -20.5, -16.7, -13.4,
    -10.7,   -8.5,  -6.5,  -4.8,  -3.4,  -2.1,  -0.9, 0.0
};

// notes §2: the envelope levels at which the VCA curve reaches −1 dB and −40 dB, which turn the times measured
// at the output into the generator's own
#define E_AT_MINUS_1_DB     (0.916)
#define E_AT_MINUS_40_DB    (0.138)
#define DECAY_CREEP         (1000.0 / FULL_SCALE)  // notes §5: the least a decay or release moves, per second

// Value 0..127 to a position in the tables: points every 8 steps, the last one at 127.
static double table_position(double value, int * i) {
    double v = fmin(127.0, fmax(0.0, value));

    if (v >= 120.0) {
        *i = 15;
        return (v - 120.0) / 7.0;
    }
    *i = (int)(v / 8.0);
    return (v - (*i * 8.0)) / 8.0;
}

// notes §1: an attack's milliseconds from nothing to full
static double attack_ms(double value) {
    double v = floor(fmin(127.0, fmax(0.0, value)));

    return (v < ATTACK_LINE_FROM) ? fmax(1.0, pow(v + 6.0, 3.0) / ATTACK_CUBE) : (FULL_SCALE / (128.0 - v));
}

// notes §1: the share of the way still to go that a decay or release covers in a millisecond
static double decay_share(double value) {
    double v = floor(fmin(127.0, fmax(0.0, value)));

    if (v < TAU_FAST_BELOW) {
        return (v < 1.0) ? 1.0 : exp((0.00374453 * v * v) - (0.15792251 * v) - 0.17506188);
    }

    if (v < TAU_LINE_FROM) {
        return 1.0 / ((TAU_SCALE_MS * exp(TAU_RATE * v)) - TAU_LESS_MS);
    }
    return fmax(1.0, 264.74 - (2.0876 * v)) / 262144.0;
}

double p2_env_attack_seconds(double value) {
    return TICK_S * E_AT_MINUS_1_DB * attack_ms(value);
}

double p2_env_decay_seconds(double value) {
    return TICK_S * -log(E_AT_MINUS_40_DB) / decay_share(value);
}

double p2_env_sustain_level(double value) {
    return fmin(1.0, fmax(0.0, value / 127.0));
}

// notes §4: the VCA's curve, of envelope × volume (0..1): the measured volume law, dB relative to full (2026-12-07)
#define VCA_KNEE               (0.0029)
#define VCA_FLOOR              (6.1e-4)   // -64.3 dB
#define VCA_LEAK_BELOW_KNEE    (1.53e-4)  // -76.3 dB

static const double kVcaDb[17] = {
    -999.0, -50.46, -34.35, -24.03, -18.01, -14.08, -11.25, -9.05, -7.27,
    -5.77,   -4.49,  -3.37,  -2.39,  -1.62,  -0.99,  -0.43, 0.0
};

// notes §4a: the VCA never closes further than a floor while its control is above a knee, and below the knee
// leaks a little until the envelope ends
double p2_vca_gain(double x) {
    int    i;
    double v  = fmin(127.0, fmax(0.0, x * 127.0));
    double t  = table_position(v, &i);

    if (x <= 0.0) {
        return 0.0;
    }

    if (x <= VCA_KNEE) {
        return VCA_LEAK_BELOW_KNEE;
    }
    double lo = (i == 0) ? -80.0 : kVcaDb[i];

    return fmax(VCA_FLOOR, pow(10.0, (lo + (t * (kVcaDb[i + 1] - lo))) / 20.0));
}

// notes §2: the VCA's response to the envelope - the sustain table, read as a curve of the envelope's level
double p2_env_vca_gain(double e) {
    int    i;
    double v  = fmin(127.0, fmax(0.0, e * 127.0));
    double t  = table_position(v, &i);

    if (v < 0.5) {
        return 0.0;
    }
    double lo = (i == 0) ? -60.0 : kSustainDb[i];   // value 0 is silence; from −60 dB below 8

    return pow(10.0, (lo + (t * (kSustainDb[i + 1] - lo))) / 20.0);
}

void p2_env_reset(tP2Env * e) {
    e->stage = eP2EnvIdle;
    e->level = 0.0;
}

void p2_env_gate_on(tP2Env * e) {
    e->rising = false;
    e->stage  = eP2EnvAttack;
}

void p2_env_gate_off(tP2Env * e) {
    if (e->stage != eP2EnvIdle) {
        e->stage = eP2EnvRelease;
    }
}

// notes §1a: the level a decay settles at - Sustain 0 is not quite nothing
static double sustain_target(double value) {
    return fmin(1.0, ((fmin(127.0, fmax(0.0, value)) * 256.0) + 255.0) / 32767.0);
}

// notes §5: one step from the level towards a target - the exponential's share, rounded up to whole
// units of the creep.// True once it is there
static bool approach(tP2Env * e, double target, double value, double dt) {
    double gap  = e->level - target;
    double step = fmax((fabs(gap) * (1.0 - pow(1.0 - decay_share(value), dt / TICK_S))) + (DECAY_CREEP * dt / 2.0), DECAY_CREEP * dt);

    if (fabs(gap) <= step) {
        e->level = target;
        return true;
    }
    e->level -= copysign(step, gap);
    return false;
}

// notes §3
double p2_env_step(tP2Env * e, double dt, double attack, double decay, double sustain, double release, tP2EnvLoop loop) {
    switch (e->stage) {
        case eP2EnvAttack:
        {
            e->level += dt / (TICK_S * attack_ms(attack));

            if (e->level >= 1.0) {
                e->level = 1.0;
                e->stage = eP2EnvDecay;
            }
            break;
        }

        case eP2EnvDecay:
        {
            if (approach(e, e->rising ? 1.0 : sustain_target(sustain), decay, dt)) {
                if (loop == eP2LoopAttackDecay) {
                    e->stage = eP2EnvAttack;
                } else if (loop == eP2LoopDecayDecay) {
                    e->rising = !e->rising;
                }
            }
            break;
        }

        case eP2EnvRelease:
        {
            if (approach(e, 0.0, release, dt)) {
                e->stage = eP2EnvIdle;
            }
            break;
        }

        case eP2EnvIdle:
        default:
            break;
    }
    return e->level;
}
