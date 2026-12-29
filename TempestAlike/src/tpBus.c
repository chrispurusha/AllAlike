/*
 * TempestAlike - the main output's distortion and compressor.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tpBus.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "tpBus.h"
#include "tpControl.h"

#define BUS_IN    (1.57)   // a voice's own scale to the one the laws were measured on

#define EAR_AT    (1047.0) // the tone its law was measured with, Hz
#define STEP      (16)     // samples between two looks at the envelope

enum {
    eRest,
    eRise,
    eTop,
    eFall
};

#ifndef BUS_LAW
#define BUS_LAW    const double
#endif

// notes §1, §2: fitted to the instrument's main outputs
BUS_LAW tpbLaw[18] = {
    409.3,   // 0 the distortion's bass cut, Hz
    26.0,    // 1 the coupling after it, Hz
    2587.0,  // 2 its treble cut, Hz
    1.063,   // 3 its gain at rest
    0.0595,  // 4 what a step of the knob adds, of that
    0.0522,  // 5 where it bends
    2.257,   // 6 its level
    0.01,    // 7 its lean
    0.80,    // 8 the compressor: what it takes off a dB over
    5.5,     // 9 its knee, dB
    0.00005, // 10 attack, s
    0.018,   // 11 release, s
    0.0353,  // 12 what it hears, averaged over this, s
    4659.0,  // 13 the treble cut before the bend, Hz
    0.548,   // 14 its resonance
    229.0,   // 15 what it hears down to, Hz
    897.0,   // 16 and up to, two poles
    0.868    // 17 its resonance
};

static double part(double hz, double rate) {
    return 1.0 - exp(-2.0 * M_PI * hz / rate);
}

static void two_poles(tTpBusCut * c, double hz, double resonance, double rate) {
    c->g = tan(M_PI * fmin(hz, 0.45 * rate) / rate);
    c->k = 1.0 / resonance;
}

static double cut(tTpBusCut * c, int side, double x) {
    double * s    = c->s[side];
    double   high = (x - ((c->g + c->k) * s[0]) - s[1]) / (1.0 + (c->g * (c->g + c->k)));
    double   band = (c->g * high) + s[0];
    double   low  = (c->g * band) + s[1];

    s[0] = (c->g * high) + band;
    s[1] = (c->g * band) + low;
    return low;
}

void tpb_set_rate(tTpBus * b, double rate) {
    b->rate     = rate;
    b->lowBy    = part(tpbLaw[0], rate);
    b->liftBy   = part(tpbLaw[1], rate);
    b->topBy    = part(tpbLaw[2], rate);
    two_poles(&b->tame, tpbLaw[13], tpbLaw[14], rate);
    b->underBy  = part(tpbLaw[15], rate);
    two_poles(&b->ear, tpbLaw[16], tpbLaw[17], rate);

    double at = EAR_AT / tpbLaw[16];

    b->earLevel = (1.0 + pow(tpbLaw[15] / EAR_AT, 2.0)) * (pow(1.0 - (at * at), 2.0) + pow(at / tpbLaw[17], 2.0));   // as loud as it is at that tone
    b->rise     = 1.0 - exp(-1.0 / (tpbLaw[10] * rate));
    b->fall     = 1.0 - exp(-1.0 / (tpbLaw[11] * rate));
    b->levelBy  = 1.0 - exp(-1.0 / (tpbLaw[12] * rate));
    b->glide    = 1.0 - exp(-1.0 / (0.003 * rate));
    b->pullBy   = 1.0 - exp(-1.0 / (0.0004 * rate));
}

void tpb_init(tTpBus * b, double rate) {
    memset(b, 0, sizeof(*b));
    tpb_set_rate(b, rate);
}

static void aim(tTpBus * b, double compress) { // notes §2
    double c      = fmin(compress, 127.0);     // measured to 127; past it the same way on
    double beyond = 0.206 * (compress - c);

    b->fromTo   = -7.0 - (0.318 * c) + (0.001415 * c * c) - (5.114e-6 * c * c * c) - beyond;
    b->makeUpTo = 0.8 + (0.0336 * c) + (0.000427 * c * c) + (tpbLaw[8] * beyond);
}

void tpb_set(tTpBus * b, int distort, int compress) {
    b->blendTo = (distort < 4) ? 0.0 : 1.0;    // the instrument's own switch
    b->drive   = tpbLaw[3] * (1.0 + (tpbLaw[4] * ((distort < 4) ? 0 : distort - 6)));
    aim(b, compress);

    if (!b->set) {
        b->from   = b->fromTo;
        b->makeUp = b->makeUpTo;
        b->set    = true;
    }
}

// ---- The compressor's envelope - notes §3 ----------------------------------------------------------------------

#define ENVELOPE_DB     (19.1)     // what full amount takes off, measured
#define ENVELOPE_END    (2.1e-5)

void tpb_set_envelope(tTpBus * b, int attack, int hold, int decay, int amount) {
    b->attack = attack;
    b->hold   = hold;
    b->decay  = decay;
    b->amount = amount;
}

void tpb_strike(tTpBus * b) {
    if (b->stage == eRest) {
        b->stage = eRise;
    } else {
        b->again = true;   // waits for the end of this one
    }
}

static void at_top(tTpBus * b) {
    b->envelope = 1.0;
    b->left     = tpc_peak_seconds(b->hold);
    b->stage    = eTop;
}

static void run_envelope(tTpBus * b, double seconds) {
    if (b->stage == eRest) {
        return;
    }

    if (b->stage == eRise) {
        b->envelope += (TP_TOPPED - b->envelope) * (1.0 - exp(-seconds * TP_TOPPED_TAUS / tpc_attack_seconds(b->attack)));

        if ((b->attack == 0) || (b->envelope >= 1.0)) {
            at_top(b);
        }
    } else if (b->stage == eTop) {
        b->left -= seconds;
        b->stage = (b->left <= 0.0) ? eFall : eTop;
    } else {
        b->envelope *= exp(-seconds / tpc_decay_seconds(b->decay));

        if (b->envelope < ENVELOPE_END) {
            b->envelope = 0.0;
            b->stage    = b->again ? eRise : eRest;
            b->again    = false;
        }
    }
}

static double bend(double x) {   // notes §1
    double c = tpbLaw[5];

    return c * asinh(x / c);
}

static double distorted(tTpBus * b, int side, double x) {
    x              = cut(&b->tame, side, x);
    b->low[side]  += b->lowBy * (x - b->low[side]);
    double y = bend((b->drive * (x - b->low[side])) + tpbLaw[7]);

    b->top[side]  += b->topBy * (y - b->top[side]);
    b->lift[side] += b->liftBy * (b->top[side] - b->lift[side]);
    return tpbLaw[6] * (b->top[side] - b->lift[side]);
}

static double heard(tTpBus * b, int side, double x) {   // notes §2: neither deep bass nor treble
    double y = cut(&b->ear, side, x);

    b->under[side] += b->underBy * (y - b->under[side]);
    return y - b->under[side];
}

static double gain(tTpBus * b, double left, double right) {   // notes §2: dB
    double l = heard(b, 0, left), r = heard(b, 1, right), knee = tpbLaw[9];
    double power = 0.5 * ((l * l) + (r * r)) * b->earLevel;

    b->level += b->levelBy * (power - b->level);
    double over  = ((10.0 * log10(b->level + 1e-12)) - b->from) / knee;
    double taken = tpbLaw[8] * knee * ((over > 30.0) ? over : log1p(exp(over)));

    b->taken += ((taken > b->taken) ? b->rise : b->fall) * (taken - b->taken);
    return b->makeUp - b->taken;
}

void tpb_render(tTpBus * b, double * left, double * right, int count) {
    for (int i = 0; i < count; i++) {
        if (i % STEP == 0) {
            run_envelope(b, fmin(STEP, count - i) / b->rate);
        }
        b->from   += b->glide * (b->fromTo - b->from);
        b->makeUp += b->glide * (b->makeUpTo - b->makeUp);

        double l = BUS_IN * left[i], r = BUS_IN * right[i];

        b->blend  += b->glide * (b->blendTo - b->blend);

        if ((b->blendTo > 0.0) || (b->blend > 1e-6)) {
            l += b->blend * (distorted(b, 0, l) - l);
            r += b->blend * (distorted(b, 1, r) - r);
        }
        b->pull   += b->pullBy * ((-ENVELOPE_DB * b->envelope * b->amount / 127.0) - b->pull);
        double by = pow(10.0, (gain(b, l, r) + b->pull) / 20.0);

        l         *= by;
        r         *= by;
        left[i]    = l / BUS_IN;
        right[i]   = r / BUS_IN;
    }
}
