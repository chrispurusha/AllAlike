/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaEosEnv.md - "// notes §k" refers there.

#include <math.h>
#include <stddef.h>

#include "uaEosEnv.h"

#define SPAN_DB(depth)    (96.0 - (3.0 * (double)(depth)))   // notes §2
#define LEVEL_FLOOR_G     (0.958)
#define LEVEL_SLOPE_G     (0.00984)
#define LEVEL_TOP_G       (0.0072)
#define ATTACK_DB         (34.0)                             // notes §4
#define ATTACK_DEPTH_K    (0.2)
#define EXB_RATE_SCALE    (254.0)                            // notes §5

const tUaEosEnvelope gUaEosDefaultEnvelope = {
    .rate  = {  0,   0,   0,   0, 30, 0},
    .level = {100, 100, 100, 100,  0, 0},
};

// notes §3: dB a second at depth 16 at these rates, straight between them in log
static const double  kKnotRate[]           = {0, 10, 30, 60, 90, 127};
static const double  kKnotDbS[]            = {3670.0, 680.0, 135.0, 23.5, 4.37, 0.39};

double ua_eos_level_gain(double percent, int depth) {
    if (percent <= 0.0) {
        return 0.0;
    }
    double g = fmax(LEVEL_FLOOR_G - (LEVEL_SLOPE_G * percent), LEVEL_TOP_G * (100.0 - percent));   // notes §2: the line below 90%, the gentler top above

    return pow(10.0, -SPAN_DB(depth) * fmax(0.0, g) / 20.0);
}

static double speed16(double rate) {
    int    k = 0;

    rate = fmin(127.0, fmax(0.0, rate));

    while ((k < 4) && (rate > kKnotRate[k + 1])) {
        k++;
    }
    double f = (rate - kKnotRate[k]) / (kKnotRate[k + 1] - kKnotRate[k]);

    return kKnotDbS[k] * pow(kKnotDbS[k + 1] / kKnotDbS[k], f);
}

double ua_eos_speed_db(int rate, int depth) {
    return speed16(rate) * SPAN_DB(depth) / SPAN_DB(16);
}

// notes §4: the fast attacks, measured - silence to full, in seconds, at depth 16
static const double kFastRate[] = {0, 4, 8, 12, 16, 20, 24, 28};
static const double kFastTime[] = {0.003, 0.0427, 0.0595, 0.0926, 0.1034, 0.1375, 0.1791, 0.219};
#define FAST_KNOTS    (8)

static double attack16(int rate) {
    double top = kFastRate[FAST_KNOTS - 1];

    if (rate >= top) {   // the decay speed's shape, joined to the last measured attack
        return (ATTACK_DB / speed16(rate)) * kFastTime[FAST_KNOTS - 1] / (ATTACK_DB / speed16(top));
    }
    int    k   = 0;

    while (rate > kFastRate[k + 1]) {
        k++;
    }
    double f   = (rate - kFastRate[k]) / (kFastRate[k + 1] - kFastRate[k]);

    return exp(log(kFastTime[k]) + (f * (log(kFastTime[k + 1]) - log(kFastTime[k]))));
}

double ua_eos_attack_time(int rate, int depth) {
    return attack16(rate < 0 ? 0 : rate) * (1.0 + (ATTACK_DEPTH_K * (16.0 - (double)depth) / 16.0));
}

// notes §13: the rate whose attack takes closest to this long, at the measured depth
static uint8_t attack_rate(double seconds) {
    int    best  = 0;
    double error = INFINITY;

    for (int r = 0; r <= 127; r++) {
        double e = fabs(log(fmax(1e-4, ua_eos_attack_time(r, 16)) / fmax(1e-4, seconds)));

        if (e < error) {
            error = e;
            best  = r;
        }
    }

    return (uint8_t)best;
}

// notes §13: the rate that falls this many dB in this long
static uint8_t fall_rate(double db, double seconds) {
    int    best  = 0;
    double error = INFINITY;
    double want  = db / fmax(1e-4, seconds);

    for (int r = 0; r <= 127; r++) {
        double e = fabs(log(fmax(1e-6, ua_eos_speed_db(r, 16)) / want));

        if (e < error) {
            error = e;
            best  = r;
        }
    }

    return (uint8_t)best;
}

// notes §13: an SFZ's envelope in seconds, set as an E5000's would be to sound alike
// notes §13: the EOS level whose gain is this fraction of full - an SFZ's sustain is linear amplitude
static double eos_level_for(double fraction) {
    int    best  = 100;
    double error = INFINITY;

    for (int p = 0; p <= 100; p++) {
        double e = fabs(ua_eos_level_gain(p, 16) - (fraction * ua_eos_level_gain(100.0, 16)));

        if (e < error) {
            error = e;
            best  = p;
        }
    }

    return best;
}

static void from_seconds(const tEmuEnvelope * stored, tUaEosEnvelope * out) {
    double fraction = fmax(0.0, fmin(100.0, stored->level[2])) / 100.0;
    double sustain  = eos_level_for(fraction);
    double drop     = (fraction > 0.0) ? (-20.0 * log10(fraction)) : 60.0;

    *out = (tUaEosEnvelope){
        .rate  = {attack_rate(stored->time[0]), 0, (drop > 0.05) ? fall_rate(drop, stored->time[2]) : 0, 0, fall_rate(60.0, stored->time[4]), 0},
        .level = {100, 100, (uint8_t)lround(sustain), (uint8_t)lround(sustain), 0, 0},
    };
}

// notes §5: an Emulator X bank stores each stage's rate as a fraction, 0.5 for rate 127
void ua_eos_from_bank(const tEmuEnvelope * stored, tUaEosEnvelope * out) {
    if ((stored == NULL) || !stored->present) {
        *out = gUaEosDefaultEnvelope;
        return;
    }

    if (stored->seconds) {
        from_seconds(stored, out);
        return;
    }

    for (int s = 0; s < UA_EOS_STAGES; s++) {
        out->rate[s]  = (uint8_t)lround(fmin(127.0, fmax(0.0, stored->time[s] * EXB_RATE_SCALE)));
        out->level[s] = (uint8_t)lround(fmin(100.0, fmax(0.0, stored->level[s])));
    }
}

void ua_eos_env_start(tUaEosEnvState * s, double fromGain) {
    s->stage = 0;
    s->gain  = fromGain;
}

void ua_eos_env_release(tUaEosEnvState * s) {
    if (s->stage < 5) {
        s->stage = 5;
    }
}

bool ua_eos_env_done(const tUaEosEnvState * s) {
    return s->stage >= 7;
}

static double to_db(double gain, int depth) {
    return (gain > 0.0) ? 20.0 * log10(gain) : -SPAN_DB(depth);
}

// notes §6: each stage moves toward its level at its rate - attacks straight in gain, the rest straight in dB - and
// the next starts when it arrives; Decay 2's level is held until the note off; done after Release 2
double ua_eos_env_step(tUaEosEnvState * s, const tUaEosEnvelope * e, int depth, double dt) {
    while ((s->stage < 7) && (s->stage != 4)) {
        int    k      = (s->stage < 4) ? s->stage : (s->stage - 1);
        double target = ua_eos_level_gain(e->level[k], depth);
        int    rate   = e->rate[k];

        if (rate > 0) {
            if (k < 2) {
                double step = dt / ua_eos_attack_time(rate, depth);

                s->gain = (s->gain < target) ? fmin(target, s->gain + step) : fmax(target, s->gain - step);
            } else {
                double now = to_db(s->gain, depth), want = to_db(target, depth), step = ua_eos_speed_db(rate, depth) * dt;
                double next = (now < want) ? fmin(want, now + step) : fmax(want, now - step);

                s->gain = ((target <= 0.0) && (next <= -SPAN_DB(depth))) ? 0.0 : pow(10.0, next / 20.0);
            }

            if (s->gain != target) {
                break;
            }
        }
        s->gain = target;
        s->stage++;
    }
    return s->gain;
}

double ua_eos_env_percent(const tUaEosEnvState * s, int depth) {
    double g = (s->gain > 0.0) ? (-20.0 * log10(s->gain) / SPAN_DB(depth)) : 1.0;

    return fmin(100.0, fmax(0.0, (LEVEL_FLOOR_G - g) / LEVEL_SLOPE_G));
}
