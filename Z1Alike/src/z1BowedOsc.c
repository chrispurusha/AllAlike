/*
 * Z1Alike - the Bowed String oscillator, in fixed point and in floating point.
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

// Notes: Docs/code-notes/z1BowedOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1BowedOsc.h"

#define LINE_MASK     (Z1_BOWED_LINE - 1)
#define Q23           (8388608.0)
#define Q24           (16777216.0)
#define Q28           (268435456.0)
#define Q30           (1073741824.0)
#define TOP23         (8388607)
#ifndef KNEE_SOFT
#define KNEE_SOFT     (0.7549)                            // notes §4: the friction curve's knee with no rosin,
#endif
#ifndef KNEE
#define KNEE          (0.7197)                            // and from Rosin KNEE_ROSIN / 99 up
#endif
#ifndef KNEE_ROSIN
#define KNEE_ROSIN    (0.5)
#endif

#ifndef SPEED_TOP
#define SPEED_TOP          (0.3)                        // notes §3: the bow's speed at full sum
#endif
#ifndef SPEED_POWER
#define SPEED_POWER        (1.562)
#endif
#ifndef PEQ_PEAK
#define PEQ_PEAK           (19.98)                       // notes §10: the added band's height at Gain 8 and 283 Hz
#endif
#ifndef PEQ_GAIN_POWER
#define PEQ_GAIN_POWER     (1.422)
#endif
#ifndef PEQ_GAIN_LOW
#define PEQ_GAIN_LOW       (0.837)                       // notes §10: the power below Gain 4
#endif
#ifndef PEQ_FREQ_POWER
#define PEQ_FREQ_POWER     (0.839)
#endif
#ifndef PEQ_Q_LOW
#define PEQ_Q_LOW          (2.232)                       // notes §10: the pole's Q at setting 0, its rise, and its power
#endif
#ifndef PEQ_Q_STEP
#define PEQ_Q_STEP         (0.382)
#endif
#ifndef PEQ_Q_POWER
#define PEQ_Q_POWER        (1.056)
#endif
#ifndef PEQ_CUT
#define PEQ_CUT            (0.395)                       // notes §10: below 0, the height and the Q scaled by these
#endif
#ifndef PEQ_CUT_Q
#define PEQ_CUT_Q          (0.369)
#endif
#ifndef PEQ_TURN
#define PEQ_TURN           (85.3)                        // notes §10: degrees from band-pass to resonator, and a turn an octave
#endif
#ifndef PEQ_TURN_OCTAVE
#define PEQ_TURN_OCTAVE    (13.7)
#endif
#ifndef DIFF_MS
#define DIFF_MS            (10.0)                       // notes §3: the differential's smoothing
#endif
#ifndef DIFF_SCALE
#define DIFF_SCALE         (0.0039)                     // notes §3: the change a second, to this power, gives the speed,
#endif
#ifndef DIFF_KNEE
#define DIFF_KNEE          (0.3)                        // notes §3: below this change a second, in proportion
#endif
#ifndef DIFF_POWER
#define DIFF_POWER         (0.3)
#endif
#ifndef DIFF_LIMIT
#define DIFF_LIMIT         (0.6)                        // up to this
#endif
#ifndef SLOPE_LOW
#define SLOPE_LOW          (1.946)                          // notes §4: the curve's slope at full pressure,
#endif
#ifndef SLOPE_HIGH
#define SLOPE_HIGH         (5.63)                         // and at none
#endif
#ifndef SLOPE_POWER
#define SLOPE_POWER        (2.057)                          // the way between them
#endif
#ifndef ROSIN_LOW
#define ROSIN_LOW          (0.482)                          // notes §4: the slope's scale with no rosin,
#endif
#ifndef ROSIN_HIGH
#define ROSIN_HIGH         (1.33)                          // and with all of it
#endif
#ifndef ROSIN_POWER
#define ROSIN_POWER        (0.53)
#endif
#ifndef ROSIN_OFFSET
#define ROSIN_OFFSET       (0.0)
#endif
#define LIMIT_LOW          (0.585)                        // notes §4: the bow's fastest speed at full rosin,
#define LIMIT_ROSIN        (0.185)                        // what no rosin adds, half of it at LIMIT_HALF,
#define LIMIT_HALF         (0.345)
#define LIMIT_BARE         (0.2)                          // and under this much rosin, up to this more
#define LIMIT_MORE         (0.12)
#define LIMIT_PRESS        (0.52)                         // what a pressure under LIMIT_FULL takes off, up to LIMIT_MOST
#define LIMIT_FULL         (0.75)
#define LIMIT_MOST         (0.3)
#define FOLLOW_MS          (20.0)                       // how soon the string's speed follows the bow's
#define CATCH              (4.161)                      // speed times slope never more than this within the limit
#define LOOSE              (40.0)                       // the slope while it slips
#define LOW_PASS_HELD      (0.85)                       // notes §5: the shares of the filters' delays the note settles at
#define ALL_PASS_HELD      (0.97)
#define POS_LEAST          (2.34)                       // notes §5: the string over the bow's share of it, at least this,
#define POS_STEP           (8.821)                      // and 1 more than Position times this
#ifndef DAMP_TOP
#define DAMP_TOP           (0.9834)                     // notes §6: the low-pass pole at Damping 99
#endif
#ifndef DAMP_POWER
#define DAMP_POWER         (0.4495)
#endif
#ifndef DAMP_LOSS
#define DAMP_LOSS          (0)                        // notes §6: the reflection lost at Damping 99
#endif
#ifndef DAMP_STOP
#define DAMP_STOP          (0.07)                       // notes §6: this near Damping 99 the string stops
#endif
#ifndef REFL_TOP
#define REFL_TOP           (0.9941)
#endif
#ifndef DAMP_TRACK
#define DAMP_TRACK         (0.5)                        // notes §6: Damping per key at full track
#endif
#ifndef REFL_FLOOR
#define REFL_FLOOR         (0.0)                        // notes §6: the ends' reflection at Reflection 0 and its law
#endif
#ifndef REFL_POWER
#define REFL_POWER         (0.002)
#endif
#ifndef DISP_TOP
#define DISP_TOP           (0.1156)                        // notes §6: the allpass coefficient at Dispersion 99
#endif
#ifndef DISP_POWER
#define DISP_POWER         (1.404)                         // and its rise to there
#endif
#ifndef ALL_PASS_BRIDGE
#define ALL_PASS_BRIDGE    (0.1058)                      // notes §5: the share of the allpasses' delay taken off the bridge half,
#endif
#ifndef LOW_PASS_BRIDGE
#define LOW_PASS_BRIDGE    (0.5786)                      // and of the low-pass's
#endif
#ifndef GLIDE_MS
#define GLIDE_MS           (10.0)                        // notes §3
#endif
#ifndef HEARD_LOW
#define HEARD_LOW          (0.08182)                        // notes §7: how far what is heard at the bridge goes to the low-passed
#endif
#ifndef HEARD_BOW
#define HEARD_BOW          (-0.06125)                        // notes §7: the share heard under the bow, the rest at the bridge
#endif
#ifndef STILL_HZ
#define STILL_HZ           (4.0)                        // notes §6: below this the ends hold the string's deflection
#endif
#ifndef STILL_KEEP
#define STILL_KEEP         (0.999)
#endif
#ifndef HP_ORDER
#define HP_ORDER           (2)                            // notes §7: one or two poles
#endif
#ifndef OUT_GAIN
#define OUT_GAIN           (3.4)                        // notes §7: to the Z1's level at the mixer
#endif
#ifndef DC_HZ
#define DC_HZ              (70.0)                       // notes §7: the output high-pass, two poles
#endif

// ---- the words - notes §2 ---------------------------------------------------------------------------------------

static double clampd(double x, double lo, double hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static double unit(int32_t m) {
    return m / 32767.0;
}

static int32_t q(double x, double scale) {
    return (int32_t)clampd(round(x * scale), -2147483647.0, 2147483647.0);
}

static double dial(double base, double amount, int32_t mod) {   // a 0..99 dial and its modulator, as 0..1
    return clampd((base + (amount * unit(mod))) / 99.0, 0.0, 1.0);
}

// notes §6: one first-order allpass's phase delay at w radians a sample
static double allpass_delay(double c, double w) {
    double phase = -w + (2.0 * atan2(c * sin(w), 1.0 + (c * cos(w))));

    return -phase / w;
}

// notes §4: the fastest speed, 0 to 1, at which the bow still catches the string
static double bow_limit(double pressure, double rosin) {
    double grip = LIMIT_LOW + (LIMIT_ROSIN / (1.0 + pow(rosin / LIMIT_HALF, 4.0)));
    double bare = fmax(0.0, 1.0 - (rosin / LIMIT_BARE));
    double lack = clampd(LIMIT_PRESS * (LIMIT_FULL - pressure), 0.0, LIMIT_MOST);

    return grip + (LIMIT_MORE * bare * bare) - (lack * pow(fmin(1.0, 2.0 * rosin), 6.0));
}

tZ1BowedOscWords z1_bowed_osc_words(tZ1BowedOsc * o, const tZ1BowedOscSound * s, double increment, double rate, int note, const tZ1BowedOscMods * m,
                                    uint32_t frames) {
    tZ1BowedOscWords w;
    double           inc      = clampd(increment, 1e-6, 0.5);
    double           period   = 2.0 / inc;                               // samples a cycle
    double           omega    = M_PI * inc;
    double           sum      = clampd((s->speedEgAmount / 99.0 * unit(m->speedEg)) + (s->speedAmount[0] / 99.0 * unit(m->speed[0])) +
                                       (s->speedAmount[1] / 99.0 * unit(m->speed[1])), -1.0, 1.0);

    memset(&w, 0, sizeof(w));

    if (s->differential) {   // notes §3
        double change = o->started ? (sum - o->lastSum) * rate / fmax(1.0, (double)frames) : 0.0;

        o->rateOfSum += (change - o->rateOfSum) * (1.0 - exp(-(double)frames * 1000.0 / (DIFF_MS * rate)));
        sum           = copysign(fmin(DIFF_LIMIT, pow(fabs(o->rateOfSum * DIFF_SCALE), DIFF_POWER) * fmin(1.0, fabs(o->rateOfSum) / DIFF_KNEE)), o->rateOfSum);
    }
    o->lastSum  = clampd((s->speedEgAmount / 99.0 * unit(m->speedEg)) + (s->speedAmount[0] / 99.0 * unit(m->speed[0])) +
                         (s->speedAmount[1] / 99.0 * unit(m->speed[1])), -1.0, 1.0);
    o->started  = true;
    w.target    = copysign(SPEED_TOP * pow(fabs(sum), SPEED_POWER), sum);

    double           pressure = clampd((s->pressureEgAmount / 99.0 * unit(m->pressureEg)) + (s->pressureAmount / 99.0 * unit(m->pressure)), 0.0, 1.0);
    double           rosin    = clampd(s->rosin / 99.0, 0.0, 1.0);

    w.slope     = (SLOPE_LOW + ((SLOPE_HIGH - SLOPE_LOW) * pow(1.0 - pressure, SLOPE_POWER))) * (ROSIN_LOW + ((ROSIN_HIGH - ROSIN_LOW) * pow(rosin, ROSIN_POWER))); // notes §4
    w.slope     = fmin(w.slope, CATCH / fmax(1e-3, fabs(w.target)));

    double           limit    = bow_limit(pressure, rosin);

    if (fabs(sum - o->follow) > limit) {
        o->slipping = true;
    } else if (fabs(sum) <= limit) {
        o->slipping = false;
    }
    o->follow  += (sum - o->follow) * (1.0 - exp(-(double)frames * 1000.0 / (FOLLOW_MS * rate)));
    w.slope     = o->slipping ? LOOSE : w.slope;
    w.offset    = ROSIN_OFFSET * rosin;
    w.knee      = KNEE_SOFT + ((KNEE - KNEE_SOFT) * fmin(1.0, rosin / KNEE_ROSIN));

    double           beta     = 1.0 / fmax(POS_LEAST, 1.0 + (POS_STEP * dial(s->position, s->positionAmount, m->position))); // notes §5

    double           keyed    = (note < s->dampingKey) ? (s->dampingLow * (s->dampingKey - note)) : (s->dampingHigh * (note - s->dampingKey));
    double           damp     = clampd(dial(s->damping, s->dampingAmount, m->damping) + (DAMP_TRACK * keyed / (99.0 * 12.0)), 0.0, 1.0);
    double           refl     = dial(s->reflection, s->reflectionAmount, m->reflection);

    w.lossPole  = DAMP_TOP * pow(damp, DAMP_POWER);                                                         // notes §6
    w.lossGain  = (REFL_FLOOR + ((REFL_TOP - REFL_FLOOR) * pow(refl, REFL_POWER))) * (1.0 - (DAMP_LOSS * damp));
    w.lossGain *= clampd((1.0 - damp) / DAMP_STOP, 0.0, 1.0);
    w.nutGain   = REFL_FLOOR + ((REFL_TOP - REFL_FLOOR) * pow(refl, REFL_POWER));

    double           disp     = dial(s->dispersion, s->dispersionAmount, m->dispersion);

    w.dispersed = disp > 0.0;

    if (s->peqGain != 0.0) {   // notes §10: the input plus a band, part band-pass and part resonator
        double f0    = fmin(50.0 * pow(2.0, fmin(49.0, fmax(0.0, s->peqFreq)) / 6.0), 0.45 * rate);
        double th    = 2.0 * M_PI * f0 / rate;
        bool   up    = s->peqGain > 0.0;
        double pq    = (PEQ_Q_LOW + (PEQ_Q_STEP * pow(fmin(29.0, fmax(0.0, s->peqQ)), PEQ_Q_POWER))) * (up ? 1.0 : PEQ_CUT_Q);
        double r     = exp(-th / (2.0 * pq));
        double a1    = -2.0 * r * cos(th);
        double a2    = r * r;
        double peak  = PEQ_PEAK * pow(fmax(4.0, fabs(s->peqGain)) / 8.0, PEQ_GAIN_POWER) * pow(fmin(4.0, fabs(s->peqGain)) / 4.0, PEQ_GAIN_LOW) * pow(283.0 / f0, PEQ_FREQ_POWER) * (up ? 1.0 : -PEQ_CUT);
        double turn  = (PEQ_TURN + (PEQ_TURN_OCTAVE * log2(f0 / 283.0))) * M_PI / 180.0;
        double ar    = 1.0 + (a1 * cos(th)) + (a2 * cos(2.0 * th));   // A(z) at the centre
        double ai    = -(a1 * sin(th)) - (a2 * sin(2.0 * th));
        double am    = hypot(ar, ai);
        double band  = peak * cos(turn) * am / hypot(1.0 - cos(2.0 * th), sin(2.0 * th));
        double reson = peak * sin(turn) * am;

        w.peqOn = true;
        w.pb0   = 1.0 + band - reson;
        w.pb1   = a1;
        w.pb2   = a2 - band;
        w.pa1   = a1;
        w.pa2   = a2;
        w.pb0Q  = q(clampd(w.pb0, -7.99, 7.99), Q28);
        w.pb1Q  = q(clampd(w.pb1, -7.99, 7.99), Q28);
        w.pb2Q  = q(clampd(w.pb2, -7.99, 7.99), Q28);
        w.pa1Q  = q(clampd(w.pa1, -7.99, 7.99), Q28);
        w.pa2Q  = q(clampd(w.pa2, -7.99, 7.99), Q28);
    }
    w.allpass   = -DISP_TOP * pow(disp, DISP_POWER);

    // notes §5: the loop is the period; the filters' delays come off both halves
    double a       = w.lossPole;
    double lpDelay = LOW_PASS_HELD * ((a > 0.0) ? (atan2(a * sin(omega), 1.0 - (a * cos(omega))) / omega) : 0.0);
    double apDelay = ALL_PASS_HELD * (w.dispersed ? (Z1_BOWED_ALLPASSES * allpass_delay(w.allpass, omega)) : 0.0);
    double bridge  = (beta * period) - (LOW_PASS_BRIDGE * lpDelay) - (ALL_PASS_BRIDGE * apDelay);
    double len[2]  = {fmax(1.0, bridge), ((1.0 - beta) * period) + fmin(0.0, bridge - 1.0) - ((1.0 - LOW_PASS_BRIDGE) * lpDelay) - ((1.0 - ALL_PASS_BRIDGE) * apDelay)};   // what the short half has no room for, the long one gives up

    for (int h = 0; h < 2; h++) {
        double l     = clampd(len[h] - 1.0, 0.0, Z1_BOWED_LINE - 2.0);   // a sample is read before the line moves
        double whole = floor(l);

        w.whole[h]    = (int32_t)whole;
        w.fraction[h] = q(l - whole, Q30);
    }

    w.glide     = 1.0 - exp(-1000.0 / (GLIDE_MS * rate));
    w.still     = 1.0 - exp(-2.0 * M_PI * STILL_HZ / rate);
    w.keep      = STILL_KEEP;
    w.dcPole    = exp(-2.0 * M_PI * DC_HZ / rate);

    w.targetQ   = q(clampd(w.target, -0.99, 0.99), Q23);   // notes §8
    w.slopeQ    = q(w.slope, Q24);
    w.offsetQ   = q(w.offset, Q23);
    w.kneeQ     = q(w.knee, Q23);
    w.lossGainQ = q(w.lossGain, Q30);
    w.lossPoleQ = q(w.lossPole, Q30);
    w.nutGainQ  = q(w.nutGain, Q30);
    w.allpassQ  = q(w.allpass, Q30);
    w.glideQ    = q(w.glide, Q30);
    w.dcPoleQ   = q(w.dcPole, Q30);
    w.stillQ    = q(w.still, Q30);
    w.keepQ     = q(w.keep, Q30);
    return w;
}

// ---- fixed point - notes §8 ---------------------------------------------------------------------------------------

static int32_t sat(int64_t x) {
    return (x > TOP23) ? TOP23 : ((x < -TOP23) ? -TOP23 : (int32_t)x);
}

static int32_t mul30(int32_t x, int32_t c) {   // a Q23 sample times a Q30 coefficient
    return sat(((int64_t)x * c) >> 30);
}

static int32_t read_line(const int32_t * line, uint32_t at, int32_t whole, int32_t fraction) {
    int32_t a = line[(at + (uint32_t)whole) & LINE_MASK];
    int32_t b = line[(at + (uint32_t)whole + 1u) & LINE_MASK];

    return sat(a + (((int64_t)(b - a) * fraction) >> 30));
}

static int32_t friction(int32_t dv, int32_t slope, const tZ1BowedOscWords * w) {   // notes §4: the bow's reflection, Q30
    int64_t x  = (((int64_t)dv * slope) >> 24) + w->offsetQ;
    int64_t y  = ((x < 0) ? -x : x) + w->kneeQ;

    if (y <= (int64_t)Q23) {
        return (int32_t)Q30;
    }
    int64_t u  = ((int64_t)1 << 53) / y;  // 1/y, Q30
    int64_t u2 = (u * u) >> 30;

    return (int32_t)((u2 * u2) >> 30);
}

double z1_bowed_osc_fixed(tZ1BowedOsc * o, const tZ1BowedOscWords * w) {
    int32_t fromBridge = read_line(o->bridge, o->at, w->whole[0], w->fraction[0]);
    int32_t fromNut    = read_line(o->nut, o->at, w->whole[1], w->fraction[1]);

    o->low                    = sat(o->low + (((int64_t)(fromBridge - o->low) * ((int32_t)Q30 - w->lossPoleQ)) >> 30)); // notes §6
    int32_t back       = o->low;

    if (w->dispersed) {
        for (int k = 0; k < Z1_BOWED_ALLPASSES; k++) {
            int32_t y = sat((int64_t)mul30(fromNut, w->allpassQ) + o->apX[k] - mul30(o->apY[k], w->allpassQ));

            o->apX[k] = fromNut;
            o->apY[k] = y;
            fromNut   = y;
        }
    }
    o->held[0]                = sat(o->held[0] + (((int64_t)(back - o->held[0]) * w->stillQ) >> 30)); // notes §6
    o->held[1]                = sat(o->held[1] + (((int64_t)(fromNut - o->held[1]) * w->stillQ) >> 30));

    int32_t bridgeBack = -sat((int64_t)mul30(back - o->held[0], w->lossGainQ) + mul30(o->held[0], w->keepQ));
    int32_t nutBack    = -sat((int64_t)mul30(fromNut - o->held[1], w->nutGainQ) + mul30(o->held[1], w->keepQ));

    o->bow                    = (o->grip == 0) ? w->targetQ : sat(o->bow + (((int64_t)(w->targetQ - o->bow) * w->glideQ) >> 30));       // notes §3

    o->grip                   = (o->grip == 0) ? w->slopeQ : (int32_t)(o->grip + (((int64_t)(w->slopeQ - o->grip) * w->glideQ) >> 30)); // notes §4

    int32_t dv         = sat((int64_t)o->bow - bridgeBack - nutBack);
    int32_t pushed     = sat(((int64_t)dv * friction(dv, o->grip, w)) >> 30);

    o->at                     = (o->at - 1u) & LINE_MASK;
    o->nut[o->at & LINE_MASK] = sat((int64_t)bridgeBack + pushed);
    o->bridge[o->at]          = sat((int64_t)nutBack + pushed);

    int32_t heard      = sat((int64_t)mul30(sat((int64_t)bridgeBack + nutBack + pushed), (int32_t)(HEARD_BOW * Q30)) + mul30(fromBridge, (int32_t)((1.0 - HEARD_BOW) * (1.0 - HEARD_LOW) * Q30)) + mul30(o->low, (int32_t)((1.0 - HEARD_BOW) * HEARD_LOW * Q30)));
    int32_t out        = sat((int64_t)heard - o->dcX + mul30(o->dcY, w->dcPoleQ));   // notes §7

    o->dcX                    = heard;
    o->dcY                    = out;

    if (HP_ORDER > 1) {
        int32_t y = sat((int64_t)out - o->dc2X + mul30(o->dc2Y, w->dcPoleQ));

        o->dc2X = out;
        o->dc2Y = y;
        out     = y;
    }

    if (w->peqOn) {   // notes §10
        int32_t y = sat(((int64_t)w->pb0Q * out + (int64_t)w->pb1Q * o->px[0] + (int64_t)w->pb2Q * o->px[1] - (int64_t)w->pa1Q * o->py[0] - (int64_t)w->pa2Q * o->py[1]) >> 28);

        o->px[1] = o->px[0];
        o->px[0] = out;
        o->py[1] = o->py[0];
        o->py[0] = y;
        out      = y;
    }
    return OUT_GAIN * out / Q23;
}

// ---- floating point - notes §9 ------------------------------------------------------------------------------------

static double read_fline(const float * line, uint32_t at, int32_t whole, int32_t fraction) {
    double a = line[(at + (uint32_t)whole) & LINE_MASK];

    return a + ((fraction / Q30) * (line[(at + (uint32_t)whole + 1u) & LINE_MASK] - a));
}

static double ffriction(double dv, double slope, const tZ1BowedOscWords * w) {
    double y = fabs((dv * slope) + w->offset) + w->knee;

    return (y <= 1.0) ? 1.0 : pow(y, -4.0);
}

double z1_bowed_osc_float(tZ1BowedOsc * o, const tZ1BowedOscWords * w) {
    double fromBridge = read_fline(o->fbridge, o->at, w->whole[0], w->fraction[0]);
    double fromNut    = read_fline(o->fnut, o->at, w->whole[1], w->fraction[1]);

    o->flow          += (1.0 - w->lossPole) * (fromBridge - o->flow);
    double back       = o->flow;

    if (w->dispersed) {
        for (int k = 0; k < Z1_BOWED_ALLPASSES; k++) {
            double y = (w->allpass * fromNut) + o->fapX[k] - (w->allpass * o->fapY[k]);

            o->fapX[k] = fromNut;
            o->fapY[k] = y;
            fromNut    = y;
        }
    }
    o->fheld[0]      += w->still * (back - o->fheld[0]);
    o->fheld[1]      += w->still * (fromNut - o->fheld[1]);

    double bridgeBack = -((w->lossGain * (back - o->fheld[0])) + (w->keep * o->fheld[0]));
    double nutBack    = -((w->nutGain * (fromNut - o->fheld[1])) + (w->keep * o->fheld[1]));

    o->fbow           = (o->fgrip == 0.0) ? w->target : (o->fbow + ((w->target - o->fbow) * w->glide));   // notes §3: a note starts at the bow's speed

    o->fgrip          = (o->fgrip == 0.0) ? w->slope : (o->fgrip + ((w->slope - o->fgrip) * w->glide));

    double dv         = o->fbow - bridgeBack - nutBack;
    double pushed     = dv * ffriction(dv, o->fgrip, w);

    o->at             = (o->at - 1u) & LINE_MASK;
    o->fnut[o->at]    = (float)(bridgeBack + pushed);
    o->fbridge[o->at] = (float)(nutBack + pushed);

    double heard      = (HEARD_BOW * (bridgeBack + nutBack + pushed)) + ((1.0 - HEARD_BOW) * (fromBridge + (HEARD_LOW * (o->flow - fromBridge))));
    double out        = heard - o->fdcX + (w->dcPole * o->fdcY);

    o->fdcX           = heard;
    o->fdcY           = out;

    if (HP_ORDER > 1) {
        double y = out - o->fdc2X + (w->dcPole * o->fdc2Y);

        o->fdc2X = out;
        o->fdc2Y = y;
        out      = y;
    }

    if (w->peqOn) {
        double y = (w->pb0 * out) + (w->pb1 * o->fpx[0]) + (w->pb2 * o->fpx[1]) - (w->pa1 * o->fpy[0]) - (w->pa2 * o->fpy[1]);

        o->fpx[1] = o->fpx[0];
        o->fpx[0] = out;
        o->fpy[1] = o->fpy[0];
        o->fpy[0] = y;
        out       = y;
    }
    return OUT_GAIN * out;
}

void z1_bowed_osc_reset(tZ1BowedOsc * o) {
    memset(o, 0, sizeof(*o));
}
