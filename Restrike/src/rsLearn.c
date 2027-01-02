/*
 * Restrike - a recording taken apart into ringing modes and noise.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsLearn.md - "// notes §k" refers there.

#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "synthlibFft.h"
#include "audioFile.h"
#include "rsLearn.h"
#include "rsVoice.h"

#define RATE          (48000.0)
#define TAU           (6.283185307179586)
#define PEAK          (0.7f)         // notes §1: what every model comes out at
#define BEGINS        (0.01f)        // of the peak
#define ENDS          (0.0004f)
#define BEFORE        (24)           // frames kept before it begins
#define ROUNDS        (5)
#define A_ROUND       (20)
#define CANDIDATES    (160)
#define MOST_RING     (1.6)          // seconds the modes are fitted over
#define CYCLES        (5.0)          // a mode rings for at least so many, and so long
#define LONG_GLIDE    (1.5)          // octaves
#define RINGS         (0.020)
#define STEADY        (0.022)
#define LITTLE        (0.12)
#define CLEAR         (12.0)         // times the power beside it
#define FOLLOWED      (1500.0)       // Hz: the highest mode that is
#define RINGING       (3.0)          // dB: what it costs a way to leave everything to the noise - notes §7
#define PASSES        (7)            // notes §6
#define SEEDS         (3)
#define STEP          (32)           // frames: the envelopes' step

typedef struct {
    double hz, fall;                 // fall: nepers a second
    bool   lead;
    double steady;                   // 1: nothing but this in its band - notes §4
    double c[2], s[2];               // of the cosine and the sine, left and right
} tAtom;

typedef struct {
    float *               x[2];              // the sound, left and right, from where it begins
    float *               r[2];              // what the modes leave of it
    float *               mid;
    double *              warp;              // notes §3: the glide's phase, in frames
    float *               in;                // notes §4: how far the modes have come in, each frame
    int                   attack;            // frames
    int                   frames, ring;      // ring: those the modes are fitted over
    bool                  mono;
    double                glide, glideMs;    // octaves; ms: while it is looked for
    double                rest;              // Hz: where the glide seemed to end, 0 if there seemed to be none
    double                wide;              // ... and how wide to look about it
    tRsModel *            m;                 // its bend and its swell, and their times
    bool                  mayFollow, mayLag; // the ways that are tried: notes §7
    float                 from, upTo;        // of the watch's line, this way
    bool                  led;               // notes §3: the first atom has been followed, and the curves are its own
    float *               swell;             // the first atom's level, each frame; ones unless led
    tAtom                 atom[RS_MODES];
    int                   atoms;
    tSynthLibFft *        fft;
    const tRsLearnWatch * watch;
} tLearn;

static bool told(const tLearn * l, float done) {
    if ((l->watch != NULL) && (l->watch->done != NULL)) {
        atomic_store(l->watch->done, l->from + (done * (l->upTo - l->from)));
    }
    return (l->watch == NULL) || (l->watch->stop == NULL) || !atomic_load(l->watch->stop);
}

// ---- The glide - notes §3 ----------------------------------------------------------------------------------------

static void low_pass(float * x, int n, double hz) {          // both ways, so nothing is late
    double k = 1.0 - exp(-TAU * hz / RATE);

    for (int pass = 0; pass < 4; pass++) {
        double y = 0.0;

        for (int i = 0; i < n; i++) {
            int at = ((pass & 1) == 0) ? i : (n - 1 - i);

            y    += k * (x[at] - y);
            x[at] = (float)y;
        }
    }
}

static void guess_glide(tLearn * l, double cutoff) {
    int      n = (l->frames < (int)(0.6 * RATE)) ? l->frames : (int)(0.6 * RATE), count = 0;
    float *  low = malloc((size_t)n * sizeof(float));
    double * at = malloc(4096 * sizeof(double)), * pitch = malloc(4096 * sizeof(double)), last = -1.0, top = 0.0, all = 0.0, under = 0.0;

    for (int i = 0; (low != NULL) && (at != NULL) && (pitch != NULL) && (i < n); i++) {
        low[i] = l->mid[i];
        all   += (double)low[i] * low[i];
    }

    if ((low != NULL) && (at != NULL) && (pitch != NULL)) {
        low_pass(low, n, cutoff);

        for (int i = 0; i < n; i++) {
            under += (double)low[i] * low[i];
            top    = fmax(top, fabs(low[i]));
        }

        double most = 0.0;

        for (int i = 1; (i < n) && (count < 4096); i++) {
            most = fmax(most * 0.9995, fabs(low[i]));

            if ((low[i - 1] < 0.0f) == (low[i] < 0.0f)) {
                continue;
            }
            double here = (i - 1) + ((double)low[i - 1] / ((double)low[i - 1] - low[i]));

            if (most < (0.02 * top)) {
                break;
            }

            if (last >= 0.0) {
                at[count]      = 0.5 * (here + last) / RATE;
                pitch[count++] = log2(0.5 * RATE / fmax(here - last, 1.0));
            }
            last = here;
        }
    }
    double best = 1e30, flat = 0.0, mean = 0.0, bestMs = 0.0, bestGlide = 0.0, bestBase = 0.0;

    for (int i = 0; i < count; i++) {
        mean += pitch[i] / count;
    }

    for (int i = 0; i < count; i++) {
        flat += (pitch[i] - mean) * (pitch[i] - mean);
    }

    for (double ms = 4.0; (count >= 8) && (ms < 200.0); ms *= 1.15) {
        double se = 0.0, see = 0.0, sp = 0.0, sep = 0.0, err = 0.0;

        for (int i = 0; i < count; i++) {
            double e = exp(-at[i] * 1000.0 / ms);

            se  += e;
            see += e * e;
            sp  += pitch[i];
            sep += e * pitch[i];
        }

        double down = (count * see) - (se * se), slope = (down > 1e-9) ? (((count * sep) - (se * sp)) / down) : 0.0, base = (sp - (slope * se)) / count;

        for (int i = 0; i < count; i++) {
            double d = pitch[i] - base - (slope * exp(-at[i] * 1000.0 / ms));

            err += d * d;
        }

        if (err < best) {
            best      = err;
            bestMs    = ms;
            bestGlide = slope;
            bestBase  = base;
        }
    }

    if ((count >= 6) && (under > (0.15 * all)) && (best < (0.6 * flat)) && (fabs(bestGlide) > 0.04) && (fabs(bestGlide) < 5.5)) {
        l->glide   = bestGlide;
        l->glideMs = bestMs;
        l->rest    = exp2(bestBase);
    }
    free(low);
    free(at);
    free(pitch);
}

static void make_warp(tLearn * l) {                 // as the voice bends: held for a chunk, at its middle
    double ratio = 1.0, at = 0.0;

    if (!l->led) {
        rs_glide(l->m, (float)(12.0 * l->glide), (float)l->glideMs);
    }

    for (int i = 0; i < l->frames; i++) {
        if ((i % RS_CHUNK) == 0) {
            ratio = exp2(rs_curve_at(l->m, l->m->bend, (float)((i + (RS_CHUNK / 2)) * 1000.0 / RATE)) / 12.0);
        }
        l->warp[i] = at;
        at        += ratio;
    }
}

// ---- The modes - notes §4 ----------------------------------------------------------------------------------------

// The sound brought down by one mode's pitch and smoothed, a point every STEP frames. Returns how many
static int envelope(const tLearn * l, const float * x, double hz, double width, double * re, double * im, int most) {
    int      points = l->ring / STEP, half = (int)(RATE / (width * STEP));
    double   w = TAU * hz / RATE;

    points = (points < most) ? points : most;
    half   = (half < 1) ? 1 : ((half > 400) ? 400 : half);

    double * a = calloc((size_t)points, sizeof(double)), * b = calloc((size_t)points, sizeof(double));

    if ((a == NULL) || (b == NULL)) {
        free(a);
        free(b);
        return 0;
    }

    for (int p = 0; p < points; p++) {
        double base = w * l->warp[p * STEP], step = w * ((l->warp[(p * STEP) + STEP - 1] - l->warp[p * STEP]) / (STEP - 1));
        double c = cos(base), s = -sin(base), dc = cos(step), ds = -sin(step);

        for (int i = 0; i < STEP; i++) {
            double v = x[(p * STEP) + i], t = (c * dc) - (s * ds);

            a[p] += v * c;
            b[p] += v * s;
            s     = (c * ds) + (s * dc);
            c     = t;
        }
    }

    for (int p = 0; p < points; p++) {              // from here on, never what was before: a stroke is not heard before it lands
        double ta = 0.0, tb = 0.0, tw = 0.0;

        for (int k = 0; (k < half) && ((p + k) < points); k++) {
            double h = 0.5 + (0.5 * cos(TAU * 0.5 * k / half));

            ta += h * a[p + k];
            tb += h * b[p + k];
            tw += h;
        }

        re[p] = 2.0 * ta / (tw * STEP);
        im[p] = 2.0 * tb / (tw * STEP);
    }

    free(a);
    free(b);
    return points;
}

// notes §4: what one mode's pitch and fall are, from the envelope about a guess. False where nothing rings
static bool fit_roughly(const tLearn * l, const float * x, double hz, double width, tAtom * out) {
    static _Thread_local double re[4096], im[4096];
    int                         points = envelope(l, x, hz, width, re, im, 4096), top = 0, end;
    double                      most = 0.0, sw = 0.0, st = 0.0, stt = 0.0, sy = 0.0, sty = 0.0, sp = 0.0, stp = 0.0, last = 0.0, turn = 0.0;
    int                         soon = (int)(0.03 * RATE / STEP);

    if (points < 8) {
        return false;
    }

    for (int p = 0; (p < points) && (p <= soon); p++) {
        double e = (re[p] * re[p]) + (im[p] * im[p]);

        if (e > most) {
            most = e;
            top  = p;
        }
    }

    if (most < 1e-14) {
        return false;
    }

    for (end = top; end < points; end++) {
        double e = (re[end] * re[end]) + (im[end] * im[end]), angle;

        if (e < (most * 0.0015)) {
            break;
        }
        angle = atan2(im[end], re[end]);

        if (end > top) {
            double d = angle - last;

            turn += d - (TAU * floor((d / TAU) + 0.5));
        } else {
            turn = angle;
        }
        last  = angle;
        double t = (end - top) * STEP / RATE, y = 0.5 * log(e);

        sw   += e;
        st   += e * t;
        stt  += e * t * t;
        sy   += e * y;
        sty  += e * t * y;
        sp   += e * turn;
        stp  += e * t * turn;
    }

    double down = (sw * stt) - (st * st);

    if (((end - top) < 4) || (down <= 0.0)) {
        return false;
    }
    double slope = ((sw * sty) - (st * sy)) / down, off = ((sw * stp) - (st * sp)) / (down * TAU);

    if (fabs(off) > width) {
        return false;
    }
    double a = 0.0, b = 0.0, all = 0.0, own = 0.0;

    for (int p = top; p < end; p++) {
        double t = (p - top) * STEP / RATE, e = exp(slope * t), c = e * cos(TAU * off * t), d = e * sin(TAU * off * t);

        a   += (re[p] * c) + (im[p] * d);
        b   += (im[p] * c) - (re[p] * d);
        all += (re[p] * re[p]) + (im[p] * im[p]);
        own += e * e;
    }

    out->steady = ((a * a) + (b * b)) / fmax(all * own, 1e-30);
    out->hz     = hz + off;
    out->fall   = fmin(fmax(-slope, 0.35), 900.0);
    return true;
}

static double rings_for(const tAtom * a) {
    return 6.907755 / a->fall;
}

// The spectrum from the start, its peaks over what is round them. The glide taken out first
static int find_peaks(tLearn * l, int order, double over, double * hz, double * width) {
    int     n = 1 << order, half = n / 2, found = 0, have = (l->ring < n) ? l->ring : n;
    float * x = calloc((size_t)n, sizeof(float)), * re = malloc((size_t)half * sizeof(float)), * im = malloc((size_t)half * sizeof(float));
    float * p    = malloc((size_t)half * sizeof(float));
    double  bin = RATE / n, score[CANDIDATES];

    if ((x == NULL) || (re == NULL) || (im == NULL) || (p == NULL)) {
        have = 0;
    }
    int     from = 0;

    for (int i = 0; i < have; i++) {                // at even steps of the glide's own time
        while ((from < (l->ring - 2)) && (l->warp[from + 1] < i)) {
            from++;
        }

        if (from >= (l->ring - 2)) {
            break;
        }
        double at = (i - l->warp[from]) / (l->warp[from + 1] - l->warp[from]);

        x[i] = (float)((l->mid[from] + ((l->mid[from + 1] - l->mid[from]) * fmin(fmax(at, 0.0), 1.0))) * (0.5 + (0.5 * cos(TAU * 0.5 * i / n))));
    }

    if (have > 0) {
        synthlib_fft_forward(l->fft, order, x, re, im);

        for (int i = 0; i < half; i++) {
            p[i] = (float)((i == 0) ? 1e-20 : (((double)re[i] * re[i]) + ((double)im[i] * im[i]) + 1e-20));
        }

        for (int i = (int)(25.0 / bin) + 2; i < ((int)(17000.0 / bin) - 2); i++) {
            if ((p[i] < p[i - 1]) || (p[i] < p[i + 1]) || (p[i] < p[i - 2]) || (p[i] < p[i + 2])) {
                continue;
            }
            int    reach = (int)fmax(0.25 * i, 80.0 / bin), counted = 0;
            double sum   = 0.0;

            for (int k = -reach; k <= reach; k += 1 + (reach / 40)) {          // the middle one of those around, by their logs
                if (((i + k) > 0) && ((i + k) < half) && (abs(k) > 3)) {
                    sum += log10(p[i + k]);
                    counted++;
                }
            }

            double lift  = 10.0 * (log10(p[i]) - (sum / (counted > 0 ? counted : 1)));

            if (lift < over) {
                continue;
            }
            double a = log(p[i - 1]), b = log(p[i]), c = log(p[i + 1]), off = 0.5 * (a - c) / ((a - (2.0 * b) + c) - 1e-12), loud = p[i];
            int    place = found;

            while ((place > 0) && (score[place - 1] < loud)) {
                place--;
            }

            if (place >= CANDIDATES) {
                continue;
            }
            found        = (found < CANDIDATES) ? (found + 1) : found;

            for (int k = found - 1; k > place; k--) {
                score[k] = score[k - 1];
                hz[k]    = hz[k - 1];
                width[k] = width[k - 1];
            }

            score[place] = loud;
            hz[place]    = (i + fmin(fmax(off, -0.5), 0.5)) * bin;
            width[place] = fmax(3.0 * bin, fmin(0.05 * hz[place], 60.0));
        }
    }
    free(x);
    free(re);
    free(im);
    free(p);
    return found;
}

static void set_attack(tLearn * l, int frames) {
    l->attack = frames;

    for (int i = 0; i < l->frames; i++) {
        l->in[i] = rs_attack((uint32_t)i, (uint32_t)frames);
    }
}

// The power one mode takes out of x, and with leave, x without it
static double take_out(const tLearn * l, const tAtom * a, float * x, bool leave) {
    double cc = 0.0, ss = 0.0, cs = 0.0, xc = 0.0, xs = 0.0, e = 1.0, fall = exp(-a->fall / RATE), w = TAU * a->hz / RATE;

    for (int k = 0; (k < l->ring) && (e > 1e-4); k++) {
        double h = e * l->in[k] * (a->lead ? l->swell[k] : 1.0f), c = h * cos(w * l->warp[k]), s = h * sin(w * l->warp[k]);

        cc += c * c;
        ss += s * s;
        cs += c * s;
        xc += x[k] * c;
        xs += x[k] * s;
        e  *= fall;
    }

    double down = (cc * ss) - (cs * cs);

    if (down < 1e-12) {
        return 0.0;
    }
    double p = ((xc * ss) - (xs * cs)) / down, q = ((xs * cc) - (xc * cs)) / down;

    e = 1.0;

    for (int k = 0; leave && (k < l->ring) && (e > 1e-4); k++) {
        x[k] -= (float)(e * l->in[k] * (a->lead ? l->swell[k] : 1.0f) * ((p * cos(w * l->warp[k])) + (q * sin(w * l->warp[k]))));
        e    *= fall;
    }

    return (p * xc) + (q * xs);
}

// notes §3: through a long glide a little out at the end is cycles out at the start, so the pitch is found by what it takes
static bool fit_one(const tLearn * l, const float * x, double hz, double width, tAtom * out) {
    if (!fit_roughly(l, x, hz, width, out)) {
        return false;
    }

    if (fabs(l->glide) < LONG_GLIDE) {
        return true;
    }
    double best = take_out(l, out, (float *)x, false);

    for (double by = 0.016; by > 0.0003; by *= 0.5) {
        for (int way = -1; way <= 1; way += 2) {
            tAtom  a = *out;
            double got;

            a.hz *= 1.0 + (way * by);
            got   = take_out(l, &a, (float *)x, false);

            if (got > best) {
                best    = got;
                out->hz = a.hz;
            }
        }
    }

    return true;
}

static void set_glide(tLearn * l, double glide, double ms) {
    l->glide   = glide;
    l->glideMs = ms;
    make_warp(l);
}

// The power the loudest mode alone takes out of the sound, with this glide
static double taken_by_one(tLearn * l, double glide, double ms, tAtom * which) {
    double hz[CANDIDATES], width[CANDIDATES], most = 0.0;
    int    found;

    set_glide(l, glide, ms);
    found = find_peaks(l, 14, 9.0, hz, width);

    for (int i = 0; (i < found) && (i < 3); i++) {
        tAtom a = {0};

        if (fit_one(l, l->mid, hz[i], fmax(width[i], 12.0), &a)) {
            double took = take_out(l, &a, l->mid, false);

            if (took > most) {
                most = took;

                if (which != NULL) {
                    *which = a;
                }
            }
        }
    }

    for (double wide = 12.0; (l->rest > 0.0) && (wide < 100.0); wide *= 2.0) {  // its peak may be too broad to show
        tAtom a = {0};

        if (fit_one(l, l->mid, l->rest, wide, &a) && (fabs(log2(a.hz / l->rest)) < 0.2)) {
            double took = take_out(l, &a, l->mid, false);

            if (took > most) {
                most = took;

                if (which != NULL) {
                    *which = a;
                }
            }
        }
    }

    return most;
}

// ... and the first few of those found, one after another, each fitted again
static double taken_by_all(tLearn * l, double glide, double ms, float * x) {
    double sum = 0.0;

    set_glide(l, glide, ms);

    for (int i = 0; i < l->ring; i++) {
        x[i] = 0.5f * (l->x[0][i] + l->x[1][i]);
    }

    for (int k = 0; (k < l->atoms) && (k < 5); k++) {
        tAtom a = l->atom[k];

        if (fit_one(l, x, a.hz, fmin(fmax(1.2 * a.fall, 6.0), 60.0), &a)) {
            sum += take_out(l, &a, x, true);
        }
    }

    return sum;
}

// notes §3: a strong low mode followed: its pitch and its level as they go, from its own turning. hz: about where it ends
static void follow(tLearn * l, double hz, double fall, double whole) {
    int      points = l->ring / STEP;
    double * re = calloc((size_t)points, sizeof(double)), * im = calloc((size_t)points, sizeof(double)), * turn = calloc((size_t)points, sizeof(double));
    double * level = calloc((size_t)points, sizeof(double)), * ratio = calloc((size_t)points, sizeof(double));
    double   before, best = 0.0, top = 0.0;
    tAtom    a      = {.hz = hz, .fall = fall};
    tRsModel was    = *l->m;
    int      last   = points - 1;

    if ((re == NULL) || (im == NULL) || (turn == NULL) || (level == NULL) || (ratio == NULL) || (points < 16)) {
        goto done;
    }
    before = take_out(l, &a, l->mid, false);

    for (int p = 0; p < points; p++) {
        ratio[p] = (l->warp[(p * STEP) + STEP - 1] - l->warp[p * STEP]) / (STEP - 1);
    }

    for (int pass = 0; pass < 6; pass++) {
        double w = TAU * hz / RATE;

        for (int p = 0; p < points; p++) {
            re[p] = im[p] = 0.0;

            for (int i = p * STEP; i < ((p + 1) * STEP); i++) {
                re[p] += l->mid[i] * cos(w * l->warp[i]);
                im[p] -= l->mid[i] * sin(w * l->warp[i]);
            }
        }

        top = 0.0;

        for (int p = 0; p < points; p++) {          // smoothed over some periods of what it is at the time
            int    half = (int)(1.6 * RATE / (hz * ratio[p] * STEP)) + 1;
            double ta = 0.0, tb = 0.0, tw = 0.0;

            for (int k = -half; k <= half; k++) {
                if (((p + k) >= 0) && ((p + k) < points)) {
                    double h = 0.5 + (0.5 * cos(TAU * 0.5 * k / (half + 1)));

                    ta += h * re[p + k];
                    tb += h * im[p + k];
                    tw += h;
                }
            }

            level[p] = 2.0 * hypot(ta, tb) / (tw * STEP);
            turn[p]  = atan2(tb, ta);
            top      = fmax(top, level[p]);
        }

        last = points - 1;

        while ((last > 8) && (level[last] < (0.012 * top))) {
            last--;
        }

        for (int p = 1; p <= last; p++) {
            double d = turn[p] - turn[p - 1];

            turn[p] = turn[p - 1] + d - (TAU * floor((d / TAU) + 0.5));
        }

        for (int p = 0; p <= last; p++) {           // what is left of its turning is how far its pitch was out
            int    from = (p > 2) ? (p - 2) : 0, to = ((p + 2) < last) ? (p + 2) : last;
            double off = (turn[to] - turn[from]) / (TAU * (to - from) * STEP / RATE);

            re[p] = (level[p] > (0.02 * top)) ? fmin(fmax(off / hz, -0.5 * ratio[p]), 0.5 * ratio[p]) : 0.0;
        }

        for (int p = 0; p <= last; p++) {
            ratio[p] = fmax(ratio[p] + (0.8 * re[p]), 0.3);
        }

        double end = 0.0, count = 0.0;              // where it ends is what the bend is measured from

        for (int p = last - (last / 4); p <= last; p++) {
            end   += ratio[p] * level[p];
            count += level[p];
        }

        end                       = (count > 0.0) ? (end / count) : 1.0;
        hz                       *= end;

        for (int p = 0; p < points; p++) {
            ratio[p] = (p <= last) ? (ratio[p] / end) : 1.0;
        }

        l->led                    = true;

        for (int q = 0; q < RS_POINTS; q++) {
            double at = rs_point_ms(l->m, q) * 0.001 * RATE / STEP;
            int    p  = (int)at;

            l->m->bend[q] = (p < last) ? (float)fmin(fmax(12.0 * log2(ratio[p] + ((ratio[p + 1] - ratio[p]) * (at - p))), -60.0), 60.0) : 0.0f;
        }

        l->m->bend[RS_POINTS - 1] = 0.0f;
        make_warp(l);

        for (int p = 0; p < points; p++) {
            ratio[p] = (l->warp[(p * STEP) + STEP - 1] - l->warp[p * STEP]) / (STEP - 1);
        }
    }

    double sw = 0.0, st = 0.0, stt = 0.0, sy = 0.0, sty = 0.0;

    for (int p = 0; p <= last; p++) {               // its even fall, and how it differs
        double e = level[p] * level[p], t = p * STEP / RATE, y = log(fmax(level[p], 1e-9));

        sw  += e;
        st  += e * t;
        stt += e * t * t;
        sy  += e * y;
        sty += e * t * y;
    }

    double down = (sw * stt) - (st * st), slope = (down > 0.0) ? (((sw * sty) - (st * sy)) / down) : -fall, base = (sy - (slope * st)) / fmax(sw, 1e-30);

    a    = (tAtom){
        .hz = hz, .fall = fmin(fmax(-slope, 0.35), 900.0), .lead = true
    };
    base = fmax(base, log(fmax(top, 1e-9)) - 6.0);

    for (int q = 0; q < RS_POINTS; q++) {
        double ms = rs_point_ms(l->m, q);
        int    p  = (int)(ms * 0.001 * RATE / STEP);
        double db = (p <= last) ? (8.685890 * (log(fmax(level[p], 1e-9)) - base + (a.fall * ms * 0.001))) : 0.0;

        if (p > last) {                             // as it was, and then it goes
            db = (q > 0) ? (l->m->swell[q - 1] - 12.0) : 0.0;
        }
        l->m->swell[q] = (float)fmin(fmax(db, -90.0), 40.0);
    }

    for (int i = 0; i < l->frames; i++) {
        l->swell[i] = powf(10.0f, 0.05f * rs_curve_at(l->m, l->m->swell, (float)(i * 1000.0 / RATE)));
    }

    best = take_out(l, &a, l->mid, false);

    if (best > (before + (0.01 * whole))) {
        l->atom[l->atoms++] = a;
    } else {
        *l->m  = was;
        l->led = false;
        make_warp(l);
    }
done:
    free(re);
    free(im);
    free(turn);
    free(level);
    free(ratio);
}

typedef double (*tTaken)(tLearn * l, double glide, double ms, float * x);

static double one_taken(tLearn * l, double glide, double ms, float * x) {
    (void)x;
    return taken_by_one(l, glide, ms, NULL);
}

static double nearer(tLearn * l, tTaken taken, float * x, double best, double * glide, double * ms, double by) {
    while (by > 1.006) {
        bool better = false;

        for (int way = 0; way < 4; way++) {
            double g   = fmin(*glide * ((way == 0) ? by : ((way == 1) ? (1.0 / by) : 1.0)), 5.5);
            double t   = fmin(fmax(*ms * ((way == 2) ? by : ((way == 3) ? (1.0 / by) : 1.0)), 2.0), 250.0);
            double got = taken(l, g, t, x);

            if (got > (best * 1.00001)) {
                best   = got;
                *glide = g;
                *ms    = t;
                better = true;
            }
        }

        by = better ? by : sqrt(by);
    }
    return best;
}

static int louder_first(const void * a, const void * b);

// notes §3: once there are some modes, all of them say what the glide is better than one did
static void polish_glide(tLearn * l, double whole) {
    float * x = malloc((size_t)l->frames * sizeof(float));
    double  glide = l->glide, ms = l->glideMs, was;

    if ((x == NULL) || (l->atoms == 0) || l->led) {
        free(x);
        return;
    }
    qsort(l->atom, (size_t)l->atoms, sizeof(tAtom), louder_first);
    was = taken_by_all(l, glide, ms, x);

    if (was > (0.4 * whole)) {
        double best = was, least = 0.0;

        if (glide == 0.0) {                          // a small one may have been missed
            least = 0.002 * whole;

            for (int i = 0; i < 6; i++) {
                double g = ((i % 2) == 0) ? 0.06 : 0.15, t = 6.0 * (double)(1 << (i / 2));
                double got = taken_by_all(l, g, t, x);

                if (got > best) {
                    best  = got;
                    glide = g;
                    ms    = t;
                }
            }
        }

        if (glide > 0.0) {
            best = nearer(l, taken_by_all, x, best, &glide, &ms, 1.15);
        }

        if ((best - was) < least) {
            glide = 0.0;
        }
    }
    set_glide(l, glide, ms);

    for (int i = 0; i < l->ring; i++) {
        x[i] = 0.5f * (l->x[0][i] + l->x[1][i]);
    }

    for (int k = 0; k < l->atoms; k++) {             // all to the new glide
        tAtom a = l->atom[k];

        if (fit_one(l, x, a.hz, fmin(fmax(1.2 * a.fall, 6.0), 60.0), &a) && (fabs(a.hz - l->atom[k].hz) < (0.06 * a.hz))) {
            l->atom[k].hz   = a.hz;
            l->atom[k].fall = a.fall;
        }
        (void)take_out(l, &l->atom[k], x, true);
    }

    free(x);
}

static void find_glide(tLearn * l) {
    static const double kGlide[7] = {0.06, 0.15, 0.35, 0.7, 1.2, 1.8, 2.5}, kMs[5] = {6.0, 12.0, 24.0, 45.0, 90.0};
    double              whole = 0.0, flat = taken_by_one(l, 0.0, 20.0, NULL), best = flat, glide = 0.0, ms = 20.0;

    for (int i = 0; i < l->ring; i++) {
        whole += (double)l->mid[i] * l->mid[i];
    }

    for (int i = 0; i < 2; i++) {                      // the low part alone, then with what a long fall starts from
        l->glide = 0.0;
        guess_glide(l, (i == 0) ? 500.0 : 2500.0);

        if (l->glide != 0.0) {
            double own = l->glide, ownMs = l->glideMs, got = taken_by_one(l, own, ownMs, NULL);

            if (got > best) {
                best  = got;
                glide = own;
                ms    = ownMs;
            }
        }
    }

    for (int i = 0; (i < 35) && (flat < (0.97 * whole)); i++) {
        double got = taken_by_one(l, kGlide[i / 5], kMs[i % 5], NULL);

        if (got > best) {
            best  = got;
            glide = kGlide[i / 5];
            ms    = kMs[i % 5];
        }
    }

    if (glide != 0.0) {
        best = nearer(l, one_taken, NULL, best, &glide, &ms, 1.35);
    }
    bool   worth = ((best - flat) > (0.01 * whole)) && (best > (0.3 * whole)); // or what it found is chance

    l->rest    = worth ? l->rest : 0.0;
    l->glide   = worth ? glide : 0.0;
    l->glideMs = worth ? ms : 20.0;

    tAtom  a     = {0};
    double took  = taken_by_one(l, l->glide, l->glideMs, &a);

    l->rest    = ((l->rest > 0.0) && (took > (0.5 * whole))) ? a.hz : 0.0;
    l->wide    = fmin(fmax(1.2 * a.fall, 12.0), 60.0);

    if (l->mayFollow && (took > (0.25 * whole)) && (a.hz < FOLLOWED)) {
        follow(l, a.hz, a.fall, whole);
    }
}

// Every mode's two parts at once, left and right: the least squares, by Cholesky. What the modes take, or -1. Where
// the glide and the attack are over the sums are known - notes §4
static double solve(tLearn * l) {
    int      n = 2 * l->atoms, early = l->attack + (int)(0.012 * RATE * l->glideMs * ((l->glide != 0.0) ? 1.0 : 0.0));
    double   took  = 0.0;

    early  = l->led ? l->ring : ((early < 256) ? 256 : ((early > l->ring) ? l->ring : early));

    float *  basis = malloc((size_t)n * (size_t)early * sizeof(float));
    double * g = calloc((size_t)n * (size_t)n, sizeof(double)), * y[2] = {calloc((size_t)n, sizeof(double)), calloc((size_t)n, sizeof(double))}, * own[2];
    bool     good  = (basis != NULL) && (g != NULL) && (y[0] != NULL) && (y[1] != NULL);

    own[0] = calloc((size_t)n, sizeof(double));
    own[1] = calloc((size_t)n, sizeof(double));
    good   = good && (own[0] != NULL) && (own[1] != NULL);

    for (int k = 0; good && (k < l->atoms); k++) {
        float *        c = basis + ((size_t)(2 * k) * (size_t)early), * s = c + early;
        double complex z = 0.0, step = cexp((-l->atom[k].fall + (I * TAU * l->atom[k].hz)) / RATE);
        double         w = TAU * l->atom[k].hz / RATE, fall = exp(-l->atom[k].fall / RATE), e = 1.0;

        for (int i = 0; i < l->ring; i++) {
            double a, b;

            if (i < early) {
                double at = w * l->warp[i];

                double h  = e * l->in[i] * (l->atom[k].lead ? l->swell[i] : 1.0f);

                a    = h * cos(at);
                b    = h * sin(at);
                c[i] = (float)a;
                s[i] = (float)b;
                e   *= fall;
            } else {
                z = (i == early) ? (e * cexp(I * w * l->warp[i])) : (z * step);
                a = creal(z);
                b = cimag(z);

                if ((fabs(a) + fabs(b)) < 1e-7) {
                    break;
                }
            }

            for (int side = 0; side < 2; side++) {
                y[side][2 * k]       += a * l->x[side][i];
                y[side][(2 * k) + 1] += b * l->x[side][i];
            }
        }
    }

    for (int i = 0; good && (i < n); i++) {
        const float * a = basis + ((size_t)i * (size_t)early);

        for (int j = 0; j <= i; j++) {
            const float * b   = basis + ((size_t)j * (size_t)early);
            double        sum = 0.0;

            for (int k = 0; k < early; k += 1024) {
                float part = 0.0f;
                int   to   = ((k + 1024) < early) ? (k + 1024) : early;

#pragma clang loop vectorize(enable)

                for (int q = k; q < to; q++) {
#pragma clang fp reassociate(on)
                    part += a[q] * b[q];
                }

                sum += part;
            }

            g[((size_t)i * (size_t)n) + (size_t)j] = sum;
        }
    }

    for (int i = 0; good && (early < l->ring) && (i < l->atoms); i++) {       // the rest of it, two modes at a time
        double complex si = (-l->atom[i].fall + (I * TAU * l->atom[i].hz)) / RATE;
        double complex zi = cexp((-l->atom[i].fall * early / RATE) + (I * TAU * l->atom[i].hz * l->warp[early] / RATE));

        for (int j = 0; j <= i; j++) {
            double complex sj = (-l->atom[j].fall + (I * TAU * l->atom[j].hz)) / RATE;
            double complex zj = cexp((-l->atom[j].fall * early / RATE) + (I * TAU * l->atom[j].hz * l->warp[early] / RATE));
            double complex p  = zi * zj * (1.0 - cexp((si + sj) * (l->ring - early))) / (1.0 - cexp(si + sj));
            double complex q  = zi * conj(zj) * (1.0 - cexp((si + conj(sj)) * (l->ring - early))) / (1.0 - cexp(si + conj(sj)));
            double *       to = g + ((size_t)(2 * i) * (size_t)n) + (size_t)(2 * j);

            to[0]     += 0.5 * creal(p + q);                                   // cos cos
            to[n]     += 0.5 * (cimag(p) + cimag(q));                          // sin cos
            to[n + 1] += 0.5 * creal(q - p);                                   // sin sin

            if (i != j) {
                to[1] += 0.5 * (cimag(p) - cimag(q));                          // cos sin
            }
        }
    }

    for (int i = 0; good && (i < n); i++) {
        g[((size_t)i * (size_t)n) + (size_t)i] *= 1.0005;                      // two side by side must not grow against each other
        own[0][i]                               = y[0][i];
        own[1][i]                               = y[1][i];
    }

    for (int i = 0; good && (i < n); i++) {
        for (int j = 0; j <= i; j++) {
            double sum = g[((size_t)i * (size_t)n) + (size_t)j];

            for (int k = 0; k < j; k++) {
                sum -= g[((size_t)i * (size_t)n) + (size_t)k] * g[((size_t)j * (size_t)n) + (size_t)k];
            }

            if (i == j) {
                good = good && (sum > 1e-18);
                sum  = sqrt(fmax(sum, 1e-18));
            } else {
                sum /= g[((size_t)j * (size_t)n) + (size_t)j];
            }
            g[((size_t)i * (size_t)n) + (size_t)j] = sum;
        }
    }

    for (int side = 0; good && (side < 2); side++) {
        double * z = y[side];

        for (int i = 0; i < n; i++) {
            for (int k = 0; k < i; k++) {
                z[i] -= g[((size_t)i * (size_t)n) + (size_t)k] * z[k];
            }

            z[i] /= g[((size_t)i * (size_t)n) + (size_t)i];
        }

        for (int i = n - 1; i >= 0; i--) {
            for (int k = i + 1; k < n; k++) {
                z[i] -= g[((size_t)k * (size_t)n) + (size_t)i] * z[k];
            }

            z[i] /= g[((size_t)i * (size_t)n) + (size_t)i];
            took += z[i] * own[side][i];
        }

        for (int k = 0; k < l->atoms; k++) {
            l->atom[k].c[side] = z[2 * k];
            l->atom[k].s[side] = z[(2 * k) + 1];
        }
    }

    free(basis);
    free(g);

    for (int side = 0; side < 2; side++) {
        free(y[side]);
        free(own[side]);
    }

    return good ? took : -1.0;
}

// notes §4: the attack that lets the modes take most
static void find_attack(tLearn * l) {
    static const double kMs[10] = {0.0, 0.4, 0.8, 1.5, 2.5, 4.0, 6.0, 9.0, 14.0, 22.0};
    tAtom               kept[RS_MODES];
    int                 atoms = l->atoms, best = l->attack;
    double              most    = -1.0;

    qsort(l->atom, (size_t)l->atoms, sizeof(tAtom), louder_first);
    memcpy(kept, l->atom, sizeof(kept));
    l->atoms = (atoms < 8) ? atoms : 8;

    for (int i = 0; i < 10; i++) {
        set_attack(l, (int)(kMs[i] * 0.001 * RATE));
        double took = solve(l);

        if (took > most) {
            most = took;
            best = l->attack;
        }
    }

    l->atoms = atoms;
    memcpy(l->atom, kept, sizeof(kept));
    set_attack(l, best);
}

static void add_atom(const tLearn * l, const tAtom * a, int side, float * x, int frames, double by) {
    double w = TAU * a->hz / RATE, fall = exp(-a->fall / RATE), e = by;

    for (int i = 0; (i < frames) && (fabs(e) > 1e-9); i++) {
        double at = w * l->warp[i];

        x[i] += (float)(e * l->in[i] * (a->lead ? l->swell[i] : 1.0f) * ((a->c[side] * cos(at)) + (a->s[side] * sin(at))));
        e    *= fall;
    }
}

static void leave(tLearn * l) {                      // the residual, and its middle
    for (int side = 0; side < 2; side++) {
        memcpy(l->r[side], l->x[side], (size_t)l->frames * sizeof(float));

        for (int k = 0; k < l->atoms; k++) {
            add_atom(l, &l->atom[k], side, l->r[side], l->frames, -1.0);
        }
    }

    for (int i = 0; i < l->frames; i++) {
        l->mid[i] = 0.5f * (l->r[0][i] + l->r[1][i]);
    }
}

static double power(const tAtom * a) {
    return ((a->c[0] * a->c[0]) + (a->s[0] * a->s[0]) + (a->c[1] * a->c[1]) + (a->s[1] * a->s[1])) / (4.0 * a->fall);
}

static bool close_to_one(const tLearn * l, double hz, double fall) {
    for (int k = 0; k < l->atoms; k++) {
        double apart = fmax(0.004 * hz, 0.16 * (fall + l->atom[k].fall));       // closer, and they are one that falls in a bend

        if (fabs(l->atom[k].hz - hz) < fmax(apart, 2.0)) {
            return true;
        }
    }

    return false;
}

// Is this only the noise about it? A mode has to outlast that, or stand well clear of it - notes §4
static bool only_noise(const tLearn * l, double hz, double width, double rings) {
    static _Thread_local double re[4096], im[4096];
    double                      sum = 0.0, all = 0.0, own = 0.0;

    for (int side = -1; side <= 1; side++) {
        int points = envelope(l, l->mid, hz + (side * fmax(0.07 * hz, 2.5 * width)), width, re, im, 4096);

        for (int p = 0; p < points; p++) {
            double e = (re[p] * re[p]) + (im[p] * im[p]);

            sum += (side != 0) ? (e * p) : 0.0;
            all += (side != 0) ? e : 0.0;
            own += (side == 0) ? e : 0.0;
        }
    }

    double                      lasts = (all > 0.0) ? (6.907755 * 2.0 * (sum / all) * STEP / RATE) : 0.0; // as an even fall's would be

    return (own < (CLEAR * 0.5 * all)) && (rings < (1.8 * lasts));
}

// notes §4: where the modes together are little of the sound it is noise, and only what stands clear of it stays
static void drop_chance(tLearn * l, double whole) {
    double sum  = 0.0;
    int    kept = 0;

    for (int k = 0; k < l->atoms; k++) {
        sum += power(&l->atom[k]) * RATE;
    }

    if ((l->atoms == 0) || l->led || (sum > (LITTLE * whole))) {
        return;
    }

    for (int k = 0; k < l->atoms; k++) {
        tAtom a = l->atom[k];

        add_atom(l, &a, 0, l->mid, l->ring, 0.5);
        add_atom(l, &a, 1, l->mid, l->ring, 0.5);

        if (!only_noise(l, a.hz, fmin(fmax(1.2 * a.fall, 6.0), 60.0), 0.0)) {
            l->atom[kept++] = a;
        }
        add_atom(l, &a, 0, l->mid, l->ring, -0.5);
        add_atom(l, &a, 1, l->mid, l->ring, -0.5);
    }

    l->atoms = kept;
    leave(l);
}

static bool find_modes(tLearn * l) {
    static const int    kOrder[ROUNDS] = {16, 13, 15, 12, 16};
    static const double kOver[ROUNDS]  = {12.0, 9.0, 9.0, 9.0, 10.0};
    double              hz[CANDIDATES], width[CANDIDATES], whole = 0.0;

    for (int i = 0; i < l->ring; i++) {
        whole += ((double)l->x[0][i] * l->x[0][i]) + ((double)l->x[1][i] * l->x[1][i]);
    }

    for (int round = 0; round < ROUNDS; round++) {
        int found = find_peaks(l, kOrder[round], kOver[round], hz, width), added = 0;

        if ((round == 0) && (l->rest > 0.0) && (found < CANDIDATES)) {         // first, in the place of the strongest
            hz[found]    = hz[0];
            width[found] = width[0];
            found++;
            hz[0]        = l->rest;
            width[0]     = l->wide;
        }

        for (int i = 0; (i < found) && (added < A_ROUND) && (l->atoms < RS_MODES); i++) {
            tAtom  a      = {0};

            if (!fit_one(l, l->mid, hz[i], width[i], &a) || (a.hz < 20.0) || (a.hz > 18000.0) || close_to_one(l, a.hz, a.fall)) {
                continue;
            }
            double rings = rings_for(&a), need = fmax(RINGS, CYCLES / a.hz);

            bool   proven = a.steady > (1.0 - (STEADY * fmin(rings * width[i], 4.0)));    // the longer, the surer that noise would waver

            if ((rings < need) || (!proven && only_noise(l, a.hz, width[i], rings))) {
                continue;
            }
            l->atom[l->atoms++] = a;
            added++;
        }

        if (!told(l, 0.05f + (0.1f * (float)round))) {
            return false;
        }

        if ((added == 0) && (round < (ROUNDS - 1)) && (l->atoms == 0)) {
            continue;
        }

        if ((round == 0) || (round == 2)) {
            polish_glide(l, 0.5 * whole);

            if (l->mayLag && (l->atoms > 0)) {
                find_attack(l);
            }
        }

        for (int pass = 0; (pass < 2) && (l->atoms > 0); pass++) {             // each again, with all the others taken away
            if (solve(l) < 0.0) {
                return false;
            }
            leave(l);

            for (int k = 0; (pass == 0) && (k < l->atoms); k++) {
                tAtom * a = &l->atom[k], now = *a;

                if (a->lead) {
                    continue;
                }
                add_atom(l, a, 0, l->mid, l->ring, 0.5);
                add_atom(l, a, 1, l->mid, l->ring, 0.5);

                if (fit_one(l, l->mid, a->hz, fmin(fmax(1.2 * a->fall, 4.0), 60.0), &now) && (fabs(now.hz - a->hz) < fmax(0.01 * a->hz, 3.0))) {
                    now.fall = fmin(fmax(now.fall, 0.5 * a->fall), 2.0 * a->fall);
                }
                add_atom(l, a, 0, l->mid, l->ring, -0.5);
                add_atom(l, a, 1, l->mid, l->ring, -0.5);
                a->hz   = now.hz;
                a->fall = now.fall;
            }

            int kept = 0;

            for (int k = 0; (pass == 1) && (k < l->atoms); k++) {              // what adds next to nothing goes
                if (l->atom[k].lead || ((power(&l->atom[k]) * RATE) > (whole * 1e-7))) {
                    l->atom[kept++] = l->atom[k];
                }
            }

            if ((pass == 1) && (kept < l->atoms)) {
                l->atoms = kept;
                leave(l);
            }
        }
    }

    drop_chance(l, whole);
    return true;
}

static int louder_first(const void * a, const void * b) {
    double x = power((const tAtom *)a), y = power((const tAtom *)b);

    if (((const tAtom *)a)->lead || ((const tAtom *)b)->lead) {       // what was followed stays first
        return ((const tAtom *)a)->lead ? -1 : 1;
    }
    return (x < y) - (x > y);
}

static void write_modes(tLearn * l, tRsModel * out) {
    qsort(l->atom, (size_t)l->atoms, sizeof(tAtom), louder_first);
    out->attack = (float)(1000.0 * l->attack / RATE);
    out->modes  = l->atoms;

    for (int k = 0; k < l->atoms; k++) {
        const tAtom * a = &l->atom[k];
        double        left = hypot(a->c[0], a->s[0]), right = hypot(a->c[1], a->s[1]);
        double        c = a->c[0] + a->c[1], s = a->s[0] + a->s[1];

        out->mode[k] = (tRsMode){
            .hz    = (float)a->hz, .level = (float)sqrt(0.5 * ((left * left) + (right * right))), .ms = (float)(1000.0 * rings_for(a)),
            .phase = (float)atan2(-s, c), .start = 0.0f, .side = (float)(right / fmax(left + right, 1e-12))
        };
    }
}

// ---- The noise - notes §5, §6 ------------------------------------------------------------------------------------

typedef struct {
    double e[RS_POINTS][RS_BANDS];
} tEnergy;

static int point_frame(const tRsModel * m, int p) {
    return (int)(rs_point_ms(m, p) * 0.001 * RATE);
}

// Each band's power about each point, both sides together, through the voice's own bands
static void measure(const float * left, const float * right, int frames, const tRsModel * m, const float * even, tEnergy * out) {
    float g[RS_BANDS], a[RS_BANDS], band[RS_BANDS];

    memset(out, 0, sizeof(*out));
    rs_band_settings(RATE, 1.0f, g, a);

    for (int side = 0; side < ((right == left) ? 1 : 2); side++) {
        const float * x             = (side == 0) ? left : right;
        float         s1[RS_STAGES][RS_BANDS] = {{0.0f}}, s2[RS_STAGES][RS_BANDS] = {{0.0f}};
        int           p = 0, from = 0, last = point_frame(m, RS_POINTS - 1);
        int           to            = point_frame(m, 1) / 2;
        float         sum[RS_BANDS] = {0.0f};

        for (int i = 0; (i <= last) && (p < RS_POINTS); i++) {
            rs_band_step((i < frames) ? x[i] : 0.0f, (i < frames) ? x[i] : 0.0f, g, a, s1, s2, band);

            for (int b = 0; b < RS_BANDS; b++) {
                sum[b] += band[b] * band[b];
            }

            if ((i + 1) >= ((to > from) ? to : (from + 1))) {
                for (int b = 0; b < RS_BANDS; b++) {
                    out->e[p][b] += ((right == left) ? 1.0 : 0.5) * sum[b] * even[b] * even[b] / (i + 1 - from);
                    sum[b]        = 0.0f;
                }

                from = i + 1;
                p++;
                to   = (p < (RS_POINTS - 1)) ? ((point_frame(m, p) + point_frame(m, p + 1)) / 2) : last;
            }
        }
    }
}

static void play(const tRsEngine * ready, const tRsModel * m, float body, float noise, uint32_t seed, float * left, float * right, int frames) {
    tRsEngine * e = malloc(sizeof(tRsEngine));
    tRsHit      h = {.model = m, .velocity = 1.0f, .spread = 1.0f, .decay = 1.0f, .noiseDecay = 1.0f, .body = body, .noise = noise, .level = 1.0f};

    memset(left, 0, (size_t)frames * sizeof(float));
    memset(right, 0, (size_t)frames * sizeof(float));

    if (e != NULL) {
        *e      = *ready;
        e->seed = seed;
        rs_engine_hit(e, &h);
        (void)rs_engine_render(e, left, right, (uint32_t)frames);
        free(e);
    }
}

static bool find_noise(tLearn * l, tRsModel * out) {
    static _Thread_local tRsEngine bands;
    tEnergy *                      want = malloc(sizeof(tEnergy)), * got = malloc(sizeof(tEnergy)), * one = malloc(sizeof(tEnergy));
    float *                        x = malloc((size_t)l->frames * sizeof(float)), * y = malloc((size_t)l->frames * sizeof(float));
    double                         sl = 0.0, sr = 0.0, slr = 0.0, top = 0.0;
    bool                           good = (want != NULL) && (got != NULL) && (one != NULL) && (x != NULL) && (y != NULL);

    for (int i = 1; i < l->frames; i++) {             // of the slope, so that the lows do not decide it
        double a = l->r[0][i] - l->r[0][i - 1], b = l->r[1][i] - l->r[1][i - 1];

        sl  += a * a;
        sr  += b * b;
        slr += a * b;
    }

    double                         even = sqrt(0.5 * (sl + sr));

    out->left  = l->mono ? 1.0f : (float)(sqrt(sl) / fmax(even, 1e-12));
    out->right = l->mono ? 1.0f : (float)(sqrt(sr) / fmax(even, 1e-12));
    out->alike = l->mono ? 1.0f : (float)fmin(fmax(slr / fmax(sqrt(sl * sr), 1e-12), -1.0), 1.0);

    if (good) {
        rs_engine_init(&bands, RATE);
        measure(l->r[0], l->mono ? l->r[0] : l->r[1], l->frames, out, bands.even, want);
    }

    for (int p = 0; good && (p < RS_POINTS); p++) {
        for (int b = 0; b < RS_BANDS; b++) {
            top = fmax(top, want->e[p][b]);
        }
    }

    for (int p = 0; good && (p < RS_POINTS); p++) {
        for (int b = 0; b < RS_BANDS; b++) {
            want->e[p][b]    = fmax(want->e[p][b], 1e-14);
            out->noise[p][b] = (float)fmax(10.0 * log10(want->e[p][b]), RS_SILENT);
        }
    }

    for (int pass = 0; good && (pass < PASSES); pass++) {                       // notes §6: played, heard, put right
        memset(got, 0, sizeof(*got));

        for (uint32_t seed = 0; seed < SEEDS; seed++) {
            play(&bands, out, 0.0f, 1.0f, 0x1234567u + (seed * 7919u), x, y, l->frames);
            measure(x, l->mono ? x : y, l->frames, out, bands.even, one);

            for (int p = 0; p < RS_POINTS; p++) {
                for (int b = 0; b < RS_BANDS; b++) {
                    got->e[p][b] += one->e[p][b] / SEEDS;
                }
            }
        }

        for (int p = 0; p < RS_POINTS; p++) {
            for (int b = 0; b < RS_BANDS; b++) {
                double db = 10.0 * log10(want->e[p][b] / fmax(got->e[p][b], 1e-14));

                db              *= (want->e[p][b] > (top * 1e-9)) ? 0.7 : 0.0;
                out->noise[p][b] = (float)fmin(fmax(out->noise[p][b] + fmin(fmax(db, -12.0), 12.0), RS_SILENT), 20.0);
            }
        }

        good = told(l, 0.55f + (0.4f * (float)(pass + 1) / PASSES));
    }

    free(want);
    free(got);
    free(one);
    free(x);
    free(y);
    return good;
}

// ---- The whole ---------------------------------------------------------------------------------------------------

static void drop(tLearn * l) {
    free(l->x[0]);

    if (!l->mono) {
        free(l->x[1]);
    }
    free(l->r[0]);
    free(l->r[1]);
    free(l->mid);
    free(l->warp);
    free(l->in);
    free(l->swell);

    if (l->fft != NULL) {
        synthlib_fft_destroy(l->fft);
    }
}

// At 48 kHz, from just before it begins to where it is over, at one level - notes §1
static bool take(tLearn * l, const float * left, const float * right, uint32_t frames, double rate, char * error, size_t errorLength) {
    uint32_t most  = (uint32_t)(rate * 60.0);
    uint32_t count = 0;
    float    peak = 0.0f, held = 0.0f;
    int      begins = 0, ends = 0;
    float *  in[2] = {NULL, NULL};

    l->mono   = (right == left);
    frames    = (frames < most) ? frames : most;

    for (int side = 0; side < (l->mono ? 1 : 2); side++) {
        in[side] = audio_resample((side == 0) ? left : right, frames, rate, RATE, &count);
    }

    in[1]     = l->mono ? in[0] : in[1];

    if ((in[0] == NULL) || (in[1] == NULL)) {
        snprintf(error, errorLength, "Out of memory.");
        free(in[0]);
        return false;
    }

    for (uint32_t i = 0; i < count; i++) {
        peak = fmaxf(peak, fmaxf(fabsf(in[0][i]), fabsf(in[1][i])));
    }

    while ((begins < (int)count) && (fmaxf(fabsf(in[0][begins]), fabsf(in[1][begins])) < (BEGINS * peak))) {
        begins++;
    }
    begins    = (begins > BEFORE) ? (begins - BEFORE) : 0;

    for (int i = begins; (i < (int)count) && (i < (begins + (int)(RS_LEARN_SECONDS * RATE))); i++) {
        float now = fmaxf(fabsf(in[0][i]), fabsf(in[1][i]));

        held = (now > held) ? now : (held * 0.998f);
        ends = (held > (ENDS * peak)) ? i : ends;
    }

    l->frames = ((ends - begins) > 960) ? (ends - begins) : 960;
    l->ring   = (l->frames < (int)(MOST_RING * RATE)) ? l->frames : (int)(MOST_RING * RATE);
    l->x[0]   = calloc((size_t)l->frames, sizeof(float));
    l->x[1]   = l->mono ? l->x[0] : calloc((size_t)l->frames, sizeof(float));
    l->r[0]   = calloc((size_t)l->frames, sizeof(float));
    l->r[1]   = calloc((size_t)l->frames, sizeof(float));
    l->mid    = calloc((size_t)l->frames, sizeof(float));
    l->swell  = calloc((size_t)l->frames, sizeof(float));
    l->in     = calloc((size_t)l->frames, sizeof(float));
    l->warp   = calloc((size_t)l->frames, sizeof(double));
    l->fft    = synthlib_fft_create(10, 16);

    bool good = (l->x[0] != NULL) && (l->x[1] != NULL) && (l->r[0] != NULL) && (l->r[1] != NULL) && (l->mid != NULL) && (l->warp != NULL) && (l->in != NULL) && (l->swell != NULL) && (l->fft != NULL);

    if (!good) {
        snprintf(error, errorLength, "Out of memory.");
    } else if (!(peak > 1e-5f)) {
        snprintf(error, errorLength, "That file is silent.");
        good = false;
    }

    for (int i = 0; good && (i < l->frames) && ((begins + i) < (int)count); i++) {
        l->x[0][i] = in[0][begins + i] * PEAK / peak;
        l->x[1][i] = in[1][begins + i] * PEAK / peak;
    }

    free(in[0]);

    if (!l->mono) {
        free(in[1]);
    }
    return good;
}

// notes §8: how far the model played is from what was taken, in dB, over every band and point that can be heard
static double compare(tLearn * l, const tRsModel * m) {
    static _Thread_local tRsEngine bands;
    tEnergy *                      e     = calloc(3, sizeof(tEnergy));
    double                         sum = 0.0, top = 0.0;
    int                            cells = 0;

    if (e == NULL) {
        return 99.0;
    }
    double *                       a = e[0].e[0], * b = e[1].e[0], * one = e[2].e[0];

    rs_engine_init(&bands, RATE);
    measure(l->x[0], l->x[1], l->frames, m, bands.even, &e[0]);

    for (uint32_t seed = 0; seed < 4; seed++) {
        play(&bands, m, 1.0f, 1.0f, 99991u + (seed * 104729u), l->r[0], l->r[1], l->frames);
        measure(l->r[0], l->mono ? l->r[0] : l->r[1], l->frames, m, bands.even, &e[2]);

        for (int k = 0; k < (RS_POINTS * RS_BANDS); k++) {
            b[k] += one[k] / 4.0;
        }
    }

    for (int k = 0; k < (RS_POINTS * RS_BANDS); k++) {
        top = fmax(top, a[k]);
    }

    for (int k = 0; k < (RS_POINTS * RS_BANDS); k++) {
        if (a[k] > (top * 1e-5)) {
            sum += fabs(10.0 * log10(fmax(b[k], 1e-16) / a[k]));
            cells++;
        }
    }

    free(e);
    return (cells > 0) ? (sum / cells) : 99.0;
}

float rs_learn_compare(const float * left, const float * right, uint32_t frames, double rate, const tRsModel * m) {
    tLearn l   = {0};
    char   error[64];
    float  off = take(&l, left, right, frames, rate, error, sizeof(error)) ? (float)compare(&l, m) : 99.0f;

    drop(&l);
    return off;
}

// One way through: how far off it is, or less than nothing if it was stopped - notes §7
static double one_way(tLearn * l, tRsModel * out, int way) {
    double whole = 0.0, left = 0.0;

    l->mayFollow = (way & 1) != 0;
    l->mayLag    = (way & 2) != 0;
    l->from      = 0.25f * (float)way;
    l->upTo      = l->from + 0.25f;
    l->atoms     = 0;
    l->led       = false;
    l->glide     = 0.0;
    l->rest      = 0.0;
    l->m         = out;
    memset(out->bend, 0, sizeof(out->bend));
    memset(out->swell, 0, sizeof(out->swell));

    for (int i = 0; i < l->frames; i++) {
        l->mid[i]   = 0.5f * (l->x[0][i] + l->x[1][i]);
        l->swell[i] = 1.0f;
        whole      += l->mid[i] * l->mid[i];
    }

    set_attack(l, 0);
    find_glide(l);

    if ((l->mayFollow && !l->led) || !find_modes(l)) {
        return (l->mayFollow && !l->led) ? 99.0 : -1.0;                        // nothing to follow: the same as the way before
    }
    leave(l);
    write_modes(l, out);

    for (int i = 0; i < l->frames; i++) {
        left += l->mid[i] * l->mid[i];
    }

    if (!find_noise(l, out)) {
        return -1.0;
    }
    return rs_model_sound(out) ? (compare(l, out) + (RINGING * fmin(left / fmax(whole, 1e-30), 1.0))) : 99.0;
}

bool rs_learn(const float * left, const float * right, uint32_t frames, double rate, const char * name, const tRsLearnWatch * watch,
              tRsModel * out, float * off, char * error, size_t errorLength) {
    tLearn     l    = {.watch = watch};
    tRsModel * way  = malloc(sizeof(tRsModel));
    bool       good = take(&l, left, right, frames, rate, error, errorLength) && (way != NULL);
    double     best = 90.0;

    rs_model_clear(out, name);

    for (int i = 0; good && (i < 4); i++) {
        rs_model_clear(way, name);
        way->span = (float)fmin(fmax(((1000.0 * l.frames / RATE) - 100.0) / 1400.0, 0.02), 50.0);

        double got = one_way(&l, way, i);

        if (got < 0.0) {
            snprintf(error, errorLength, "Stopped.");
            good = false;
        } else if (got < best) {
            best = got;
            *out = *way;
        }
    }

    if (good && (best >= 90.0)) {
        snprintf(error, errorLength, "Nothing could be made of that file.");
        good = false;
    }

    if (good && (off != NULL)) {
        *off = (float)compare(&l, out);
    }
    drop(&l);
    free(way);
    return good;
}
