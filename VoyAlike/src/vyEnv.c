/*
 * VoyAlike - the envelope generator (both envelopes).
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
// Notes: Docs/code-notes/vyEnv.md - "// notes §k" refers there.

#include <math.h>
#include <stdlib.h>

#include "vyEnv.h"

// notes §1: measured every 8 steps (findings 2026-10-17), the last column at 127
static const double kAttackToMinus1Db[17] = {
    0.0015, 0.009, 0.036, 0.092, 0.189, 0.334, 0.537, 0.771, 0.938,
    1.072,  1.254, 1.500, 1.874, 2.504, 3.749, 7.499, 56.0
};
static const double kDecayToMinus40Db[17] = {
    0.001, 0.005, 0.013, 0.029, 0.061, 0.125, 0.252, 0.504, 1.010,
    2.008, 3.973, 6.039, 7.478, 9.792, 14.04, 27.77, 79.6
};
#define VCA_LAW_POWER         (0.97) // notes §7
#define DECAY_BELOW_TARGET    (0.04) // notes §7: a decay heads this far below its sustain, and stops there
#define ATTACK_AIM            (3.7)  // notes §8: the attack heads for this, and is cut at 1

// notes §2, §7: the envelope levels at which the VCA reaches -1 dB and -40 dB, which turn the times measured at the
// output into the generator's own
#define E_AT_MINUS_1_DB     (pow(10.0, -1.0 / (20.0 * VCA_LAW_POWER)))
#define E_AT_MINUS_40_DB    (pow(0.01, 1.0 / VCA_LAW_POWER))
#define IDLE_BELOW          (1e-4)
#define DECAY_CREEP         (1000.0 / 65536.0) // notes §5: the least a decay moves, per second (one step per 1 ms tick)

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

// Between table points the times are interpolated on a log scale - they grow by ratios, not differences.
static double log_lookup(const double * table, double value) {
    int    i;
    double t = table_position(value, &i);

    return exp(log(table[i]) + (t * (log(table[i + 1]) - log(table[i]))));
}

double vy_env_attack_seconds(double value) {
    return log_lookup(kAttackToMinus1Db, value);
}

double vy_env_decay_seconds(double value) {
    return log_lookup(kDecayToMinus40Db, value);
}

double vy_env_decay_value(double seconds) {
    if (seconds <= kDecayToMinus40Db[0]) {
        return 0.0;
    }

    for (int i = 0; i < 16; i++) {
        if (seconds <= kDecayToMinus40Db[i + 1]) {
            double t = log(seconds / kDecayToMinus40Db[i]) / log(kDecayToMinus40Db[i + 1] / kDecayToMinus40Db[i]);

            return (i == 15) ? (120.0 + (7.0 * t)) : (8.0 * (i + t));
        }
    }

    return 127.0;
}

// notes §7
double vy_env_sustain_level(double value) {
    return fmin(1.0, fmax(0.0, value / 127.0));
}

// notes §7: the Voyager's VCA, a power of the envelope's level, with no floor
double vy_vca_gain(double x) {
    return (x <= 0.0) ? 0.0 : pow(fmin(1.0, x), VCA_LAW_POWER);
}

// notes §7: a decay's time to -40 dB at the output, to sustain 0, for its time constant
double vy_env_decay_seconds_for_tau(double tau) {
    return tau * log((1.0 + DECAY_BELOW_TARGET) / (E_AT_MINUS_40_DB + DECAY_BELOW_TARGET));
}

void vy_env_reset(tVyEnv * e) {
    e->timeScale  = (e->timeScale > 0.0) ? e->timeScale : 1.0;
    e->stage      = eVyEnvIdle;
    e->level      = 0.0;
    e->phase      = 0.0;
    e->attackFrom = 0.0;
}

void vy_env_gate_on(tVyEnv * e) {
    e->rising     = false;
    e->stage      = eVyEnvAttack;
    e->attackFrom = e->level;
    e->phase      = 0.0;
}

void vy_env_gate_off(tVyEnv * e) {
    if (e->stage != eVyEnvIdle) {
        e->stage = eVyEnvRelease;
    }
}

// notes §3
double vy_env_step(tVyEnv * e, double dt, double attack, double decay, double sustain, double release, tVyEnvLoop loop) {
    switch (e->stage) {
        case eVyEnvAttack:
        {
            // notes §8: an exponential from 0 towards ATTACK_AIM, reaching -1 dB at the output in the table's time
            double tau = vy_env_attack_seconds(attack) / log(ATTACK_AIM / (ATTACK_AIM - E_AT_MINUS_1_DB));

            e->level += (ATTACK_AIM - e->level) * (1.0 - exp(-dt / tau));

            if (e->level >= 1.0) {
                e->level = 1.0;
                e->stage = eVyEnvDecay;
            }
            break;
        }

        case eVyEnvDecay:
        {
            double s      = vy_env_sustain_level(sustain);
            double target = e->rising ? 1.0 : s;
            double tau    = e->timeScale * vy_env_decay_seconds(decay) / vy_env_decay_seconds_for_tau(1.0);

            double gap    = e->level - target;
            // notes §7: falling, it heads below its target; notes §5: each step is the exponential's or the creep's,
            // whichever is larger, so it gets there
            double aim    = (gap > 0.0) ? (gap + DECAY_BELOW_TARGET) : fabs(gap);
            double step   = fmax(aim * (1.0 - exp(-dt / tau)), DECAY_CREEP * dt);
            bool   there  = fabs(gap) <= step;

            e->level = there ? target : (e->level - copysign(step, gap));

            // notes §5
            if (there) {
                if (loop == eVyLoopAttackDecay) {
                    e->stage = eVyEnvAttack;
                } else if (loop == eVyLoopDecayDecay) {
                    e->rising = !e->rising;
                }
            }
            break;
        }

        case eVyEnvRelease:
        {
            double tau = e->timeScale * vy_env_decay_seconds(release) / -log(E_AT_MINUS_40_DB);

            e->level *= exp(-dt / tau);

            if (e->level < IDLE_BELOW) {
                e->level = 0.0;
                e->stage = eVyEnvIdle;
            }
            break;
        }

        case eVyEnvIdle:
        default:
            break;
    }
    return e->level;
}
