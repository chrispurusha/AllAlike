/*
 * Z1Alike - the E.Piano model: a struck tine and its overtone, heard through a magnetic pickup.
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

// Notes: Docs/code-notes/z1EPianoOsc.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "z1EPianoOsc.h"

#define MIDDLE_C             (261.6256)
#define SWING_C4             (1.58)   // notes §3: the tine's swing at C4, Force 61, Width 23, in pickup widths
#define SWING_OCTAVE         (-1.0)   // and its change an octave, in octaves
#define FORCE_REFERENCE      (61.0)   // notes §3: the Force both the swing and the output are in proportion to
#define FORCE_SWING          (0.86)   // notes §3: the swing goes as the Force to this power
#define FORCE_GAIN           (0.53)   // and the output as it to this
#define VELOCITY_SWING       (1.42)   // notes §3: the swing goes as the velocity to this power, with a curve
#define VELOCITY_GAIN        (0.46)   // and the output as it to this
#define WIDTH_FLOOR          (0.02)   // notes §3: the swing's factor at Width 0
#define WIDTH_RISE           (2.57)   // what Width adds at most
#define WIDTH_STEPS          (42.0)   // and how fast
#define OVERTONE_SWING       (0.15)   // notes §4: the overtone's amplitude at Level 99 against the tine's, at Width 23
#define RATIO_C4             (11.0)   // notes §4: the overtone at Freq 0 against the note, at C4
#define RATIO_OCTAVE         (-0.447) // its change an octave, in octaves
#define RATIO_FREQ           (0.057)  // what Freq adds, times 2^(Freq/10) - 1
#define OVERTONE_CEILING     (8000.0) // notes §4: hertz
#define OVERTONE_FADE_KEY    (72.0)   // notes §4: above this key the overtone fades
#define OVERTONE_FADE        (3.0)    // dB a key
#define OFFSET_FLOOR         (0.044)  // notes §5: the pickup's offset at Position 0, in pickup widths
#define OFFSET_STEP          (0.019)  // and what each Position step adds
#define TINE_FALL_70         (4.5)    // notes §7: dB a second at Decay 70
#define OVERTONE_FALL_20     (16.0)   // and the overtone's at Overtone Decay 20
#define FALL_STEPS           (10.0)   // steps that double the overtone's
#define TINE_STEPS           (9.7)    // notes §7: steps that double the tine's, less what is left at 99
#define PICKUP_GAIN          (15.0)   // notes §1: the flux's change at 48 kHz to the oscillator's word
#define CLICK_LEVEL          (2.8)    // notes §9: the noise at Click 99, Force 61, in pickup widths
#define CLICK_FORCE          (1.6)    // the noise goes as the Force to this power
#define CLICK_SWING          (0.45)   // and as the tine's swing to this
#define CLICK_MS             (35.0)   // notes §9: the burst's length at Width 0, C4
#define CLICK_WIDTH_MID      (58.0)   // the Width where it is half that
#define CLICK_WIDTH_STEPS    (12.0)   // and how fast it falls about there
#define CLICK_OCTAVE         (0.2)    // its change an octave, in octaves
#define CLICK_RISE_MS        (0.3)    // notes §9
#define CLICK_CORNER         (2500.0) // notes §9: hertz, each of three poles

static double fraction(double v) {
    return (v == 50.0) ? 0.5 : (fmin(99.0, fmax(0.0, v)) / 99.0);
}

// notes §7: dB a second to a factor a sample; 99 holds
static double fall(double dbPerSecond, double setting, double rate);

// notes §7: the tine's dB a second at a Decay or Release, at C4
static double tine_db(double setting) {
    double atTop = pow(2.0, (70.0 - 99.0) / TINE_STEPS);

    return TINE_FALL_70 * (pow(2.0, (70.0 - setting) / TINE_STEPS) - atTop) / (1.0 - atTop);
}

static double fall(double dbPerSecond, double setting, double rate) {
    return (setting >= 99.0) ? 1.0 : pow(10.0, -dbPerSecond / (20.0 * rate));
}

tZ1EPianoOscWords z1_epiano_osc_words(const tZ1EPianoOscSound * s, double increment, double rate, double velocity, bool held, int32_t pickupMod) {
    tZ1EPianoOscWords w      = {0};
    double            hz     = fabs(increment) * 0.5 * rate;
    double            octave = log2(fmax(hz, 1.0) / MIDDLE_C);
    double            strike = fmax(0.0, s->force) / FORCE_REFERENCE;   // notes §3
    double            hit    = (s->velocityCurve < 0) ? 1.0 : fmax(0.0, velocity);
    double            width  = WIDTH_FLOOR + (WIDTH_RISE * (1.0 - exp(-fmax(0.0, s->width) / WIDTH_STEPS)));
    double            ratio  = (RATIO_C4 * pow(2.0, RATIO_OCTAVE * octave)) + (RATIO_FREQ * (pow(2.0, s->overtoneFreq / 10.0) - 1.0));
    double            place  = fmin(99.0, fmax(0.0, s->pickup + (s->pickupAmount * (pickupMod / 32767.0))));

    w.inc          = hz / rate;
    w.overtoneInc  = fmin(ratio * hz, OVERTONE_CEILING) / rate;
    w.swing        = SWING_C4 * pow(2.0, SWING_OCTAVE * octave) * pow(strike, FORCE_SWING) * pow(hit, VELOCITY_SWING) * width;
    w.overtone     = OVERTONE_SWING * fraction(s->overtoneLevel) * pow(10.0, -OVERTONE_FADE * fmax(0.0, (60.0 + (12.0 * octave)) - OVERTONE_FADE_KEY) / 20.0) / width; // notes §4: rides on the tine; Width moves only the tine
    w.offset       = OFFSET_FLOOR + (OFFSET_STEP * place);
    w.tineFall     = fall(tine_db(s->decay) * pow(2.0, octave), s->decay, rate);                                                                                       // notes §7: twice as fast an octave up
    w.overtoneFall = fall(OVERTONE_FALL_20 * pow(2.0, (20.0 - s->overtoneDecay) / FALL_STEPS), s->overtoneDecay, rate);

    if (!held) {   // notes §7
        double r = fall(tine_db(s->release) * pow(2.0, octave), fmin(98.0, s->release), rate);

        w.tineFall     = fmin(w.tineFall, r);
        w.overtoneFall = fmin(w.overtoneFall, r);
    }
    w.clickAmp     = CLICK_LEVEL * fraction(s->click) * fraction(s->click) * pow(strike, CLICK_FORCE) * pow(w.swing, CLICK_SWING);   // notes §9
    w.clickLen     = CLICK_MS / (1.0 + exp((fmax(0.0, s->width) - CLICK_WIDTH_MID) / CLICK_WIDTH_STEPS)) * pow(2.0, CLICK_OCTAVE * octave) * rate / 1000.0;
    w.clickRise    = CLICK_RISE_MS * rate / 1000.0;
    w.clickPole    = exp(-2.0 * M_PI * CLICK_CORNER / rate);
    w.clickSeed    = 0x9E3779B9u ^ (uint32_t)lround(hz * 64.0);   // notes §9: the same burst every strike of a key
    w.gain         = PICKUP_GAIN * pow(strike, FORCE_GAIN) * pow(hit, VELOCITY_GAIN) * rate / 48000.0;

    if (s->lowGain != 0.0) {   // notes §6
        double g  = pow(10.0, s->lowGain / 20.0);
        double t  = tan(M_PI * fmin(50.0 * pow(2.0, fmin(49.0, fmax(0.0, s->lowFreq)) / 12.0), 0.45 * rate) / rate);
        double a0 = t + 1.0;

        w.shelfOn = true;
        w.s0      = ((t * g) + 1.0) / a0;
        w.s1      = ((t * g) - 1.0) / a0;
        w.sa      = (t - 1.0) / a0;
    }
    return w;
}

// notes §9: lowpassed noise on the tine's place for a few milliseconds after the strike
static double click_noise(tZ1EPianoOsc * o, const tZ1EPianoOscWords * w) {
    if ((o->clickAt >= w->clickLen) || (w->clickAmp <= 0.0)) {
        return 0.0;
    }

    if (o->clickAt == 0.0) {
        o->clickSeed = w->clickSeed;
    }
    o->clickSeed = (o->clickSeed * 1664525u) + 1013904223u;
    double in = (double)(int32_t)o->clickSeed / 2147483648.0;

    for (int k = 0; k < 3; k++) {
        o->clickLp[k] = (w->clickPole * o->clickLp[k]) + ((1.0 - w->clickPole) * in);
        in            = o->clickLp[k];
    }

    double n  = w->clickAmp * fmin(1.0, (o->clickAt + 1.0) / w->clickRise) * in;

    o->clickAt  += 1.0;
    return n;
}

double z1_epiano_osc_next(tZ1EPianoOsc * o, const tZ1EPianoOscWords * w) {
    double n    = click_noise(o, w);
    double x    = (w->swing * o->tine * (sin(2.0 * M_PI * o->phase) + (w->overtone * o->overtone * sin(2.0 * M_PI * o->overtonePhase)))) + w->offset + n;
    double flux = exp(-x * x);   // notes §1
    double y    = (o->struck ? (flux - o->flux) : 0.0) * w->gain;

    o->flux           = flux;
    o->struck         = true;
    o->phase         += w->inc;
    o->phase         -= floor(o->phase);
    o->overtonePhase += w->overtoneInc;
    o->overtonePhase -= floor(o->overtonePhase);
    o->tine          *= w->tineFall;
    o->overtone      *= w->overtoneFall;

    if (w->shelfOn) {
        double s = (w->s0 * y) + (w->s1 * o->shelfX) - (w->sa * o->shelfY);

        o->shelfX = y;
        o->shelfY = s;
        y         = s;
    }
    return y;
}

void z1_epiano_osc_strike(tZ1EPianoOsc * o) {
    o->tine     = 1.0;
    o->overtone = 1.0;
    o->clickAt  = 0.0;
    memset(o->clickLp, 0, sizeof(o->clickLp));
}

void z1_epiano_osc_reset(tZ1EPianoOsc * o) {
    memset(o, 0, sizeof(*o));
}
