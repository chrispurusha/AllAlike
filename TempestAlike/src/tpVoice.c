/*
 * TempestAlike - one voice: the oscillators, both filters and the amplifier the control engine drives.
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
// Notes: Docs/code-notes/tpVoice.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <string.h>

#include "tpVoice.h"

// ---- Fitted to measurements - notes §3 ----------------------------------------------

// Measured, a saw's peak as 1 - notes §7
#define TRI_LEVEL         (1.045)     // beside a saw
#define TRI_EVEN          (0.035)     // the triangle's own curve - notes §1
#define TRI_SOFT          (0.049)
#define TRI_SAW           (0.027)     // and what is left in it of the saw it is folded from
#define TURN              (0.69)      // the saw-triangle's corner
#define WIDTH_FROM        (0.0065)    // where the ramp starts, as the pulse's width sees it - notes §1
#define WIDTH_LOW         (0.010)     // and how much further it goes at 33 Hz, none from 130
#define PULSE_LEVEL       (0.707)
#define SUB_LEVEL         (0.724)
#define SAMPLE_BEFORE     (1.68)      // a sample at full scale into the filters
#define SAMPLE_AFTER      (2.69)      // and past them
#define OPENS_FROM        (0.040)     // the one curve of every level: nothing below, near straight above
#define OPENS_KNEE        (0.007)
#define OPENS_CURVE       (1.15)
#define THUMP             (0.00457)   // an octave of the cutoff, leaking into the filter - notes §10
#define THUMP_FROM        (2.56)      // log2 Hz
#define SLEW_S            (0.0003)    // how fast the controls of both filters and the amplifier get there
#define DRUM_TOP          (84.0)      // a drum sample goes no higher than two octaves over its own pitch
#define DRUMS             (366)
#define HIGHPASS_LEAK     (0.003)
#define SAMPLES_LATE      (6)         // steps: 1.5 ms after the envelopes
#define LEVEL_S           (0.0044)    // the sound chip's glide to a new level
#define SAMPLE_BASS       (26.0)      // Hz, the roll-off of samples past the filters, notes 5
#define RESONANCE_GAIN    (0.267)     // what of the loss it gives back
#define GIVEN_INSIDE      (0.5)       // the share given back ahead of the clip - notes §3
#define RESONANCE_ROOM    (3.55)      // where its path clips, after the gain
#define VCA_ROOM          (11.0)
#define VCA_EVEN          (-0.02)
#define OUT_LEVEL         (0.276)
#ifndef DRIVE
#define DRIVE             (0.12)      // the filter's stages
#endif
#ifndef AUDIO_MOD
#define AUDIO_MOD         (-1.44)     // octaves either way at the top - notes §9
#endif
#define AUDIO_MOD_ROOM    (1.2)       // where that gives out
#define SILENT_REST       (-1.0)      // where an oscillator switched off stays
#ifndef FEEDBACK
#define FEEDBACK          (7.75)
#endif
#ifndef FEEDBACK_ROOM
#define FEEDBACK_ROOM     (2.52)
#endif
#define FEEDBACK_LEAN     (-0.126)    // gives out sooner one way than the other
#define FEEDBACK_BASS     (3.7)       // Hz, what it does not pass round
#define MIX_ROOM          (13.6)      // where the filter's input gives out, and its lean
#define MIX_LEAN          (-0.107)
#define NOISE             (3e-4)      // the filter's own, which starts it sounding by itself - notes §8
#define TWO_POLE_LOW      (0.13)      // octaves: two poles sit under where four do - notes §3
#define VCA_REST          (0.0055)    // the amplifier's own rest, let through as it opens - notes §12
#define PAN_PAIR          (8.68)      // how hard modulation tips the pair of amplifiers that pans - notes §13
#define COUPLING          (6.5)       // Hz, the way out
#define SELF_LEVEL        (1.00)      // and where that settles
#define DRONE_S           (0.02)

static double power(double x, int n) {
    double y = 1.0;

    if (x <= 0.0) {
        return 0.0;
    }

    while (n-- > 0) {
        y *= x;
    }
    return y;
}

static void event(double waiting[4], double ago, double step, double slope) {   // samples since; the slope is a sample's
    static const double c[4] = {1.0, -4.0, 6.0, -4.0};

    for (int j = 0; j < 4; j++) {
        double d = ago + j - 2;
        double s = 0.0, r = 0.0;

        for (int k = 0; k < 4; k++) {
            s += c[k] * power(d + 2 - k, 4) / 24.0;
            r += c[k] * power(d + 2 - k, 5) / 120.0;
        }

        waiting[j] += (step * (s - ((d >= 0.0) ? 1.0 : 0.0))) + (slope * (r - fmax(d, 0.0)));
    }
}

static double hand_on(double waiting[4], double out[2], double now) {
    double x = out[0] + waiting[0];

    out[0]     = out[1] + waiting[1];
    out[1]     = now + waiting[2];
    waiting[0] = 0.0;
    waiting[1] = 0.0;
    waiting[2] = waiting[3];
    waiting[3] = 0.0;
    return x;
}

// ---- The oscillators - notes §1 ----------------------------------------------------------------------------------

static double level(const tTpOsc * o, double at) {
    double tri = 1.0 - (4.0 * fabs(at - 0.5));

    switch (o->shape) {
        case 0:  return 0.0;

        case 1:  return (2.0 * at) - 1.0;

        case 2:  return TRI_LEVEL * ((tri * (1.0 + (tri * (TRI_EVEN - (TRI_SOFT * tri))))) + (TRI_SAW * ((2.0 * at) - 1.0)));

        case 3:  return (at < TURN) ? (3.0 * at) - 1.15 : 0.92 - (3.0 * (at - TURN));

        default: return o->high ? PULSE_LEVEL : -PULSE_LEVEL;
    }
}

static double slope(const tTpOsc * o, double at) {
    double y   = 1.0 - (4.0 * fabs(at - 0.5));
    double tri = TRI_LEVEL * ((((at < 0.5) ? 4.0 : -4.0) * (1.0 + (y * ((2.0 * TRI_EVEN) - (3.0 * TRI_SOFT * y))))) + (2.0 * TRI_SAW));

    return (o->shape == 1) ? 2.0 : (o->shape == 2) ? tri : (o->shape == 3) ? ((at < TURN) ? 3.0 : -3.0) : 0.0;
}

static void jump(tTpOsc * o, double to, double ago, double width, double inc) {   // to another place on its ramp
    double was = level(o, o->at), slopeWas = slope(o, o->at);

    o->at   = to;
    o->high = to < width;
    event(o->waiting, ago, level(o, to) - was, (slope(o, to) - slopeWas) * inc);
}

static void turn_sub(tTpVoice * v, double ago) {
    v->subSign = -v->subSign;
    event(v->subWaiting, ago, 2.0 * v->subSign, 0.0);
}

// syncAgo and what is returned: how long before the sample's end, in samples; -1 not at all
static double oscillate(tTpVoice * v, int which, double inc, double width, double syncAgo) {
    tTpOsc * o = &v->osc[which];
    double   left = 1.0, fired = -1.0;

    if (o->high != (o->at < width)) {   // the width moved past it
        jump(o, o->at, 1.0, width, inc);
    }

    for (int guard = 0; guard < 8; guard++) {
        double turn  = (o->shape == 3) ? TURN : (o->shape < 4) ? 0.5 : width;
        double end   = ((o->shape != 1) && (o->at < turn)) ? turn : 1.0;
        double until = (end - o->at) / inc;

        if ((syncAgo >= 0.0) && ((left - syncAgo) <= until)) {
            o->at  += (left - syncAgo) * inc;
            left    = syncAgo;
            syncAgo = -1.0;
            jump(o, 0.0, left, width, inc);
            turn_sub(v, left);
        } else if (until <= left) {
            left -= until;

            if (end < 1.0) {   // half way, or the pulse's edge
                double slopeWas = slope(o, o->at), was = (o->shape < 4) ? 0.0 : level(o, o->at);

                o->at   = end;
                o->high = false;
                event(o->waiting, left, (o->shape < 4) ? 0.0 : level(o, end) - was, (slope(o, end) - slopeWas) * inc);
            } else {
                o->at = 1.0;
                jump(o, 0.0, left, width, inc);
                fired = left;

                if (which == 0) {
                    turn_sub(v, left);
                }
            }
        } else {
            break;
        }
    }

    o->at = fmin(o->at + (left * inc), 0.999999999);
    return fired;
}

// ---- The samples - notes §2 --------------------------------------------------------------------------------------

#define PLACES    (256)
static double         gKernel[PLACES + 1][TP_TAPS];
static pthread_once_t gKernelOnce = PTHREAD_ONCE_INIT;

static double bessel(double x) {
    double sum = 1.0, term = 1.0;

    for (int k = 1; k < 30; k++) {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum  += term;
    }

    return sum;
}

static void make_kernel(void) {   // the converter's filter: flat to 20 kHz, gone at 24
    for (int place = 0; place <= PLACES; place++) {
        double sum = 0.0;

        for (int t = 0; t < TP_TAPS; t++) {
            double x = t - ((TP_TAPS / 2) - 1) - ((double)place / PLACES), edge = x / (TP_TAPS / 2);
            double sinc = (fabs(x) < 1e-9) ? 1.0 : sin(M_PI * x) / (M_PI * x);

            gKernel[place][t] = sinc * bessel(5.65 * sqrt(fmax(0.0, 1.0 - (edge * edge)))) / bessel(5.65);
            sum              += gKernel[place][t];
        }

        for (int t = 0; t < TP_TAPS; t++) {
            gKernel[place][t] /= sum;
        }
    }
}

static double between(const double * point, double part) {   // `part` of the way from the middle point to the one after
    double         at = part * PLACES, sum = 0.0;
    int            i = (at >= PLACES) ? PLACES - 1 : (int)at;
    const double * a = gKernel[i], * b = gKernel[i + 1];

    at -= i;

    for (int t = 0; t < TP_TAPS; t++) {
        sum += point[t] * (a[t] + (at * (b[t] - a[t])));
    }

    return sum;
}

static double point_at(const tTpPlayer * p, int64_t i) {   // `i` may lie outside
    const tTpSample * s = p->sample;

    if (s->looped) {
        i %= s->frames;
        i += (i < 0) ? s->frames : 0;
    } else if ((i < 0) || (i >= s->frames)) {
        return 0.0;
    }
    return s->data[p->reverse ? s->frames - 1 - i : i];
}

static void move(tTpPlayer * p, double step) {
    p->at += step;

    if (p->at >= p->sample->frames) {
        p->at      = p->sample->looped ? fmod(p->at, (double)p->sample->frames) : 0.0;
        p->reading = p->sample->looped;
    }
}

static double line(tTpPlayer * p, double step) {   // a straight line between two points - notes §4
    if (!p->reading) {
        return 0.0;
    }
    int64_t i = (int64_t)p->at;
    double  part = p->at - (double)i, a = point_at(p, i), b = point_at(p, i + 1);

    move(p, step);
    return a + (part * (b - a));
}

static void next_output(tTpPlayer * p, double step) {   // the instrument's sound chip, one sample of its own
    double x = line(p, step);

    p->past[p->newest] = p->past[p->newest + TP_TAPS] = x;
    p->newest          = (p->newest + 1) % TP_TAPS;
    p->left            = p->reading ? TP_TAPS : p->left - 1;
}

static double play(tTpPlayer * p, double pitch, bool clean) {   // notes §4
    if (clean) {
        double step = p->step * pitch, x;

        if (p->sample->looped && (p->sample->frames <= TP_WAVE)) {
            x = line(p, step);
        } else {
            int64_t i = (int64_t)p->at;
            double  point[TP_TAPS];

            for (int t = 0; t < TP_TAPS; t++) {
                point[t] = (!p->sample->looped && (i + t < (TP_TAPS / 2) - 1)) ? 0.0 : point_at(p, i + t - ((TP_TAPS / 2) - 1));
            }

            x = between(point, p->at - (double)i);
            move(p, step);
        }
        p->on = p->reading;
        return x;
    }
    double step = p->chipStep * pitch;

    if (p->left < 0) {   // starting: far enough ahead that nothing comes late
        p->left = TP_TAPS;

        for (int t = 0; t <= TP_TAPS / 2; t++) {
            next_output(p, step);
        }
    }
    double x    = between(&p->past[p->newest], p->clock);

    p->clock += p->toClock;

    while (p->clock >= 1.0) {
        p->clock -= 1.0;
        next_output(p, step);
    }
    p->on     = p->left > 0;
    return x;
}

static void start_samples(tTpVoice * v) {
    for (int i = 0; i < 2; i++) {
        tTpPlayer * p = &v->player[i];

        p->sample   = tps_sample(v->sample[i]);
        p->on       = (p->sample != NULL) && (p->sample->frames > 0);
        p->at       = 0.0;
        p->step     = p->on ? p->sample->rate / v->rate : 0.0;
        p->chipStep = p->on ? p->sample->rate / TP_CHIP_RATE : 0.0;
        p->toClock  = TP_CHIP_RATE / v->rate;
        p->clock    = 0.0;
        p->reading  = p->on;
        p->newest   = 0;
        p->left     = -1;
        memset(p->past, 0, sizeof(p->past));
        p->reverse  = (v->control.value[eTpReverse3 + i] > 0) != v->control.touch.reverse;
    }
}

// ---- The control engine's word, a step at a time - notes §4 --------------------------------------------------------

static double warp(double octaves, double rate) {   // tan(pi f / rate)
    return tan(M_PI * fmin(exp2(octaves) / rate, 0.24));
}

static double open_by(double x) {
    double y = OPENS_KNEE * log1p(exp((x - OPENS_FROM) / OPENS_KNEE));

    return (x <= 0.0) ? 0.0 : pow(y / (1.0 - OPENS_FROM), OPENS_CURVE);
}

static double second(double x) {   // osc 2's side of the mix is not osc 1's turned round - notes §3
    static const double kAt[11][2] = {
        {0.0, 0.0}, {0.063, 0.070}, {0.126, 0.141}, {0.252, 0.291}, {0.378, 0.447}, {0.504, 0.595}, {0.630, 0.749}, {0.756, 0.900}, {0.882, 1.022}, {0.992, 1.070}, {1.0, 1.070}
    };
    int                 i          = 0;

    while ((i < 9) && (x >= kAt[i + 1][0])) {
        i++;
    }
    return kAt[i][1] + ((fmin(x, 1.0) - kAt[i][0]) * (kAt[i + 1][1] - kAt[i][1]) / (kAt[i + 1][0] - kAt[i][0]));
}

static double across(const tTpOut * o, int i) {   // the pulse's width, of a ramp - notes §1
    double octaves = log2(o->hz[i] / 440.0);
    double end     = 1.0 + (WIDTH_LOW * fmin(1.0, fmax(0.0, -0.875 - (0.5 * octaves))));

    return fmax(0.0, (o->width[i] - WIDTH_FROM) / (end - WIDTH_FROM));
}

static double squared(double x) {
    return x * x;
}

static double resonance(double x) {   // the loop's gain; past 4 it sounds by itself
    static const double kAt[13][2] = {
        {  0.0,  0.0}, {  8.0, 0.03}, { 16.0,  0.3}, {32.0, 1.42}, {48.0, 2.4}, {64.0, 3.0}, {80.0, 3.5}, {96.0, 3.97}, {98.0, 4.03}, {100.0, 4.22},
        {104.0, 4.38}, {112.0, 4.52}, {128.0, 4.67}
    };
    int                 i          = 0;

    x *= 128.0;

    while ((i < 11) && (x >= kAt[i + 1][0])) {
        i++;
    }
    return kAt[i][1] + ((x - kAt[i][0]) * (kAt[i + 1][1] - kAt[i][1]) / (kAt[i + 1][0] - kAt[i][0]));
}

static double thump(double cutoff) {   // notes §10
    static const double kMore[6][2] = {{11.5, 0.0}, {12.97, 0.0054}, {14.1, 0.0082}, {16.67, 0.0127}, {18.8, 0.140}, {30.0, 0.140}};
    double              more        = 0.0;

    for (int i = 0; i < 5; i++) {
        if (cutoff >= kMore[i][0]) {
            double part = fmin(1.0, (cutoff - kMore[i][0]) / (kMore[i + 1][0] - kMore[i][0]));

            more = kMore[i][1] + (part * (kMore[i + 1][1] - kMore[i][1]));
        }
    }

    return (THUMP * (cutoff - THUMP_FROM)) + more;
}

static double pan_tilt(int pan) {   // where the pair must stand for the setting, which is linear, to come out so - notes §13
    double left = fmin(1.998, fmax(0.002, 1.0 - ((pan - 64) / 64.0)));

    return log((2.0 / left) - 1.0);
}

static void aim(tTpVoice * v, bool now) {
    const tTpOut * o     = &v->control.out;
    double         steps = v->rate * TP_STEP_S;
    double         tilt  = pan_tilt(v->control.pan) + (PAN_PAIR * o->pan);
    double         to[eTpRamps];

    to[eTpRampCutoff]    = o->cutoff - ((v->control.value[eTpFourPole] > 0) ? 0.0 : TWO_POLE_LOW);
    to[eTpRampHighpass]  = warp(log2(o->highpass), v->rate);
    to[eTpRampVca]       = open_by(o->vca);
    to[eTpRampMix]       = open_by(o->mix);
    to[eTpRampMix2]      = second(1.0 - (o->mix));
    to[eTpRampSub]       = (v->control.value[eTpShape1] > 0) ? SUB_LEVEL * open_by(o->sub) : 0.0;   // it is osc 1's, halved
    to[eTpRampFeedback]  = FEEDBACK * open_by(o->feedback);
    to[eTpRampAudioMod]  = AUDIO_MOD * open_by(o->audioMod);
    to[eTpRampResonance] = resonance(o->resonance);
    to[eTpRampLeft]      = 2.0 / (1.0 + exp(tilt));
    to[eTpRampRight]     = 2.0 / (1.0 + exp(-tilt));
    to[eTpRampPost]      = v->control.value[eTpPrePost] / 127.0;
    to[eTpRampLevel3]    = squared(o->level[0]);
    to[eTpRampLevel4]    = squared(o->level[1]);
    to[eTpRampWidth1]    = across(o, 0);
    to[eTpRampWidth2]    = across(o, 1);

    for (int i = 0; i < eTpRamps; i++) {
        if (now) {
            v->ramp[i].now = to[i];
        }
        v->ramp[i].step = (to[i] - v->ramp[i].now) / steps;
    }
}

static void step_control(tTpVoice * v) {
    tTpControl * c = &v->control;

    if ((v->wait > 0) && (--v->wait == 0)) {
        tpv_on(v, v->nextNote, v->nextVelocity, false, &v->nextTouch);
    }
    tpc_step(c);

    if (c->started) {
        c->started = false;
        v->late    = SAMPLES_LATE;

        if (v->waking) {
            v->player[0].on = v->player[1].on = false;
        }

        for (int i = 0; i < 2; i++) {
            if (c->restart[i]) {
                jump(&v->osc[i], 0.0, 1.0, v->ramp[eTpRampWidth1 + i].now, 0.0);
                c->restart[i] = false;
            }
        }
    }

    if ((v->late > 0) && (--v->late == 0)) {   // notes §2
        start_samples(v);
    }

    for (int i = 0; i < 2; i++) {
        int shape = c->value[(i == 0) ? eTpShape1 : eTpShape2];

        if ((shape != v->osc[i].shape) && !((shape > 3) && (v->osc[i].shape > 3))) {
            double was = level(&v->osc[i], v->osc[i].at);

            v->osc[i].shape = shape;
            event(v->osc[i].waiting, 1.0, level(&v->osc[i], v->osc[i].at) - was, 0.0);
        }
    }

    aim(v, v->waking);

    if (v->waking) {   // it all settled long ago - notes §10
        v->waking   = false;
        v->cutoff   = v->ramp[eTpRampCutoff].now;
        v->vca      = v->ramp[eTpRampVca].now;
        v->highpass = v->ramp[eTpRampHighpass].now;
        v->gain[0]  = v->ramp[eTpRampLevel3].now;
        v->gain[1]  = v->ramp[eTpRampLevel4].now;

        double k    = v->ramp[eTpRampResonance].now;
        double rest = -thump(v->cutoff) * (1.0 + (RESONANCE_GAIN * k)) / (1.0 + k);

        for (int i = 0; i < 4; i++) {
            v->stage[i] += rest;
        }

        v->high[1]  = rest;
        v->away     = v->vca * VCA_REST;
    }

    if (!tpc_idle(c) || (v->wait > 0)) {
        v->fadeStep = 0.0;
        v->fade     = 1.0;
    } else if (v->fadeStep == 0.0) {
        v->fadeStep = 1.0 / (DRONE_S * v->rate);
    }
}

// ---- The filters - notes §3, §5 ------------------------------------------------------------------------------------

static double give(double x) {   // tanh(x) / x
    return (fabs(x) < 1e-4) ? 1.0 : tanh(x) / x;
}

static double held(double x) {   // the same for a corner nearly as sharp as a clip's
    double part = x / RESONANCE_ROOM, two = part * part;

    return 1.0 / cbrt(sqrt(1.0 + (two * two * two)));
}

static double lowpass(tTpVoice * v, double in, double g, double k, bool four) {   // notes §3
    double by[4], from[4];
    double gain = 1.0, sum = 0.0;
    double back   = k * v->held;
    int    last   = four ? 4 : 2;

    for (int i = 0; i < 4; i++) {   // each stage a straight line for this sample, by how hard it was driven at the last
        double a = g * v->bend[i];

        by[i]   = a / (1.0 + a);
        from[i] = v->stage[i] / (1.0 + a);
    }

    for (int i = 0; i < last; i++) {
        gain *= by[i];
        sum   = (by[i] * sum) + from[i];
    }

    double entry  = in;                // what the resonance path compares the end with

    in     *= 1.0 + (RESONANCE_GAIN * ((GIVEN_INSIDE * back) + ((1.0 - GIVEN_INSIDE) * k)));
    double before = in - (back * ((gain * in) + sum) / (1.0 + (back * gain)));
    double out    = 0.0;

    for (int i = 0; i < 4; i++) {
        double x = (by[i] * before) + from[i];

        v->bend[i]  = give(DRIVE * (before - x));
        v->stage[i] = (2.0 * x) - v->stage[i];
        before      = x;
        out         = (i == last - 1) ? x : out;
    }

    v->held = held(k * (out - (RESONANCE_GAIN * GIVEN_INSIDE * entry)));
    return out;
}

static double highpass(tTpVoice * v, double in, double g) {   // two poles in the same place
    double h = (in - ((2.0 + g) * v->high[0]) - v->high[1]) / (1.0 + (g * (g + 2.0)));
    double b = (g * h) + v->high[0];
    double l = (g * b) + v->high[1];

    v->high[0] = (g * h) + b;
    v->high[1] = (g * b) + l;
    return h - (HIGHPASS_LEAK * in);
}

// ---- Rendering -----------------------------------------------------------------------------------------------------

static bool tuned(int sample) {
    return (sample > TP_NOISES) || (sample == 4) || (sample == 6) || (sample == 8);
}

static double sample_pitch(const tTpVoice * v, int i) {   // times its own
    double pitch = v->control.out.pitch[i];

    if (!tuned(v->sample[i])) {
        return 1.0;
    }
    return v->tune * exp2((((v->sample[i] <= DRUMS) ? fmin(pitch, DRUM_TOP) : pitch) - 60.0) / 12.0);
}

static double noise(tTpVoice * v) {   // -1..1
    v->noise = (v->noise * 1664525u) + 1013904223u;
    return (int32_t)v->noise * (1.0 / 2147483648.0);
}

static void keep_sounding(tTpVoice * v) {   // notes §8: at rest too the filter sounds by itself
    double phase = M_PI * noise(v), by = SELF_LEVEL;

    for (int i = 3; i >= 0; i--) {   // each stage an eighth of a turn behind the one before, and 3 dB down
        v->stage[i] = by * sin(phase + ((3 - i) * M_PI / 4.0));
        by         *= M_SQRT2;
    }
}

static void wake(tTpVoice * v) {
    if (v->awake) {
        return;
    }
    tpc_skip(&v->control, v->asleep / v->rate);

    for (int i = 0; i < 2; i++) {      // they ran on
        double part = (v->osc[i].at + (v->asleep * v->control.out.hz[i] / v->rate));

        v->osc[i].at     = part - floor(part);
        v->osc[i].high   = v->osc[i].at < v->ramp[eTpRampWidth1 + i].now;
        memset(v->osc[i].waiting, 0, sizeof(v->osc[i].waiting));
        v->osc[i].out[0] = v->osc[i].out[1] = level(&v->osc[i], v->osc[i].at);
    }

    if ((v->control.value[eTpFourPole] > 0) && (resonance(v->control.value[eTpResonance] / 128.0) > 4.0)) {
        keep_sounding(v);
    }
    v->asleep = 0.0;
    v->awake  = true;
    v->waking = true;
    v->toStep = 0.0;
    v->fade   = 1.0;
}

static void sleep_now(tTpVoice * v) {
    v->awake        = false;
    v->fadeStep     = 0.0;
    v->left         = 0.0;
    v->round        = 0.0;
    memset(v->stage, 0, sizeof(v->stage));
    memset(v->high, 0, sizeof(v->high));
    v->bass         = 0.0;
    v->away         = 0.0;
    v->player[0].on = v->player[1].on = false;
}

void tpv_render(tTpVoice * v, double * left, double * right, int count) {
    tTpControl * c       = &v->control;
    double       perStep = v->rate * TP_STEP_S;
    double       top     = 0.24 * v->rate;
    double       round = 2.0 * M_PI * FEEDBACK_BASS / v->rate, lean = tanh(FEEDBACK_LEAN);
    double       slew = 1.0 - exp(-1.0 / (SLEW_S * v->rate)), couple = 2.0 * M_PI * COUPLING / v->rate;
    double       soften  = 1.0 - exp(-1.0 / (LEVEL_S * v->rate));
    double       mixLean = tanh(MIX_LEAN), mixRoom = MIX_ROOM / (1.0 - (mixLean * mixLean));

    for (int n = 0; n < count; n++) {
        if (!v->awake) {
            v->asleep += count - n;
            return;
        }

        if (v->toStep <= 0.0) {
            v->toStep += perStep;
            step_control(v);
        }
        v->toStep         -= 1.0;

        double r[eTpRamps];

        for (int i = 0; i < eTpRamps; i++) {
            v->ramp[i].now += v->ramp[i].step;
            r[i]            = v->ramp[i].now;
        }

        v->cutoff         += (r[eTpRampCutoff] - v->cutoff) * slew;
        v->vca            += (r[eTpRampVca] - v->vca) * slew;
        v->highpass       += (r[eTpRampHighpass] - v->highpass) * slew;
        r[eTpRampHighpass] = v->highpass;
        r[eTpRampCutoff]   = v->cutoff;
        r[eTpRampVca]      = v->vca;

        double inc1    = v->tune * c->out.hz[0] / v->rate;
        double inc2    = v->tune * c->out.hz[1] / v->rate;
        double fired   = oscillate(v, 1, inc2, (r[eTpRampWidth2] >= 0.9999) ? 1.0 : r[eTpRampWidth2], -1.0);

        oscillate(v, 0, inc1, (r[eTpRampWidth1] >= 0.9999) ? 1.0 : r[eTpRampWidth1], (c->value[eTpSync] > 0) ? fired : -1.0);

        double one     = hand_on(v->osc[0].waiting, v->osc[0].out, level(&v->osc[0], v->osc[0].at));
        double two     = hand_on(v->osc[1].waiting, v->osc[1].out, level(&v->osc[1], v->osc[1].at));
        double sub     = hand_on(v->subWaiting, v->subOut, v->subSign);
        double samples = 0.0;

        for (int i = 0; i < 2; i++) {
            v->gain[i] += (r[eTpRampLevel3 + i] - v->gain[i]) * soften;

            if (v->player[i].on) {
                samples += v->gain[i] * play(&v->player[i], sample_pitch(v, i), v->clean);
            }
        }

        double x       = -(r[eTpRampMix] * one) - (r[eTpRampMix2] * two) + (r[eTpRampSub] * sub) + (SAMPLE_BEFORE * (1.0 - r[eTpRampPost]) * samples);

        v->round += (v->left - v->round) * round;
        x        += FEEDBACK_ROOM * (tanh((r[eTpRampFeedback] * (v->left - v->round) / FEEDBACK_ROOM) + FEEDBACK_LEAN) - lean);
        x         = mixRoom * (tanh((x / MIX_ROOM) + MIX_LEAN) - mixLean);
        double swing   = r[eTpRampAudioMod] * ((v->osc[0].shape == 0) ? SILENT_REST : one);
        double hz      = fmin(exp2(r[eTpRampCutoff] + (AUDIO_MOD_ROOM * tanh(swing / AUDIO_MOD_ROOM))), top);
        double w = M_PI * hz / v->rate, ww = w * w;
        double g       = w * (15.0 - ww) / (15.0 - (6.0 * ww)); // tan(w)

        x         = lowpass(v, x - thump(r[eTpRampCutoff]) + (NOISE * noise(v)), g, r[eTpRampResonance], c->value[eTpFourPole] > 0);
        samples  -= v->bass;
        v->bass  += samples * (2.0 * M_PI * SAMPLE_BASS / v->rate);
        x         = highpass(v, x, r[eTpRampHighpass]) + (SAMPLE_AFTER * r[eTpRampPost] * samples);
        x         = VCA_ROOM * tanh(x / VCA_ROOM);
        x         = r[eTpRampVca] * (x + (VCA_EVEN * x * x) + VCA_REST);
        x        -= v->away;
        v->away  += x * couple;

        if (v->fadeStep > 0.0) {
            v->fade -= v->fadeStep;
            x       *= fmax(0.0, v->fade);
        }
        v->left   = x * r[eTpRampLeft];
        left[n]  += OUT_LEVEL * v->left;
        right[n] += OUT_LEVEL * x * r[eTpRampRight];

        if (v->fade <= 0.0) {
            sleep_now(v);
        }
    }
}

// ---- Notes -----------------------------------------------------------------------------------------------------------

void tpv_init(tTpVoice * v, double rate, uint32_t seed) {
    pthread_once(&gKernelOnce, make_kernel);
    memset(v, 0, sizeof(*v));
    tpc_init(&v->control, seed);
    v->rate      = rate;
    v->subSign   = 1.0;
    v->fade      = 1.0;
    v->osc[0].at = fmod(0.31 * (seed + 1), 1.0);
    v->osc[1].at = fmod(0.73 * (seed + 1), 1.0);

    for (int i = 0; i < 4; i++) {
        v->bend[i] = 1.0;
    }

    aim(v, true);
}

void tpv_set_rate(tTpVoice * v, double rate) {
    v->rate = rate;
    v->tune = 1.0;
    v->held = 1.0;
    aim(v, true);
}

void tpv_on(tTpVoice * v, int note, int velocity, bool legato, const tTpTouch * touch) {
    bool fresh = !v->awake;

    if (touch != NULL) {
        tpc_touch(&v->control, touch);
    }
    wake(v);
    v->wait           = 0;
    v->control.legato = legato;

    if (velocity > 0) {
        for (int i = 0; i < 2; i++) {
            if (v->control.value[eTpRestart1 + i] == 1) {
                tpc_restart_lfo(&v->control, i);
            }
        }
    }
    tpc_on(&v->control, note, velocity);

    if (fresh) {
        v->ramp[eTpRampCutoff].now = v->cutoff = tpc_cutoff_octaves(v->control.cutoff.now);
    }
}

void tpv_steal(tTpVoice * v, int note, int velocity, const tTpTouch * touch) {
    if (v->wait == 0) {
        tpc_steal(&v->control);
        v->wait = 9;
    }
    v->nextNote     = note;
    v->nextVelocity = velocity;
    v->nextTouch    = *touch;
}

void tpv_off(tTpVoice * v) {
    v->wait = 0;
    tpc_off(&v->control);
}
