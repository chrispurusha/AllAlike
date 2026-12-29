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

// Offline checks: do-test builds and runs them. "laws", "abuse <seed>", "threads <seconds>".

#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "synthlibPlugin.h"
#include "tpSamples.h"
#include "tpSynth.h"

#define RATE    (48000)

extern const tSynthLibPluginSet * synthlib_plugin_variants(void);

static int                         gBad;
static const tSynthLibPluginDesc * gDesc;

#define CHECK(x, ...)    do {if (!(x)) {gBad++; printf("FAIL %d %s: ", __LINE__, # x); printf(__VA_ARGS__); printf("\n");}} while (0)

static void on_edit(void * inst, uint32_t id, double value) {
    (void)inst;
    (void)id;
    (void)value;
}

static double on_value(void * inst, uint32_t id) {
    (void)inst;
    (void)id;
    return 0.0;
}

static void on_latency(void * inst) {
    (void)inst;
}

// ---- The sequencer ---------------------------------------------------------------------------------------------

typedef struct {
    double at;
    int    note, velocity, click;
    bool   choke;
} tHeard;

static tTpSeq         gSeq;
static tHeard         gHeard[100000];
static int            gCount;
static double         gTime;
static const tTpTouch kNone;

static tTsqBlock plain(void) {
    return (tTsqBlock){
        .tempo = 120.0, .rate = RATE, .sync = true, .quantize = eTsq16, .list = -1, .beatAt = eTsqAtBar, .beatRollSize = eTsq8
    };
}

static void fresh(void) {
    tsq_init(&gSeq);
    gCount = 0;
    gTime  = 0.0;
}

static void block(const tTsqBlock * b, const tTpTouch * live, int frames, int key, int velocity) {   // key -1 none
    tsq_block(&gSeq, b, live, frames);

    if (key >= 0) {
        tsq_key(&gSeq, b, 0, key, velocity, live);
    }
    tsq_end(&gSeq, frames);

    for (int i = 0; i < gSeq.count; i++) {
        const tTsqEvent * e = &gSeq.event[i];

        CHECK((i == 0) || (e->offset >= gSeq.event[i - 1].offset), "out of order");
        CHECK((e->offset >= 0) && (e->offset < frames), "outside the block");
        gHeard[gCount++] = (tHeard){
            gTime + e->offset, e->note, e->velocity, e->click, e->choke
        };
    }

    gTime += frames;
}

static void play_for(const tTsqBlock * b, double seconds) {
    double end = gTime + (seconds * RATE);

    while (gTime < end) {
        block(b, &kNone, 1 + (rand() % 700), -1, 0);
    }
}

static int hits(double from, double to, int note) {   // samples; note -1 any
    int n = 0;

    for (int i = 0; i < gCount; i++) {
        n += (gHeard[i].velocity > 0) && (gHeard[i].at >= from) && (gHeard[i].at < to) && ((note < 0) || (gHeard[i].note == note));
    }

    return n;
}

static void put_hits(int beat, int every, int tune, int from, int to) {
    tTsqBeat * b = tsq_lock(&gSeq, beat);

    for (int c = from; c < to; c += every) {
        tsq_put(&b->hit[c], false);
        b->hit[c].tune = (int8_t)tune;
    }

    tsq_unlock(&gSeq, true);
}

static void test_grid(void) {
    bool      half;
    int       shift;

    for (int q = 0; q < eTsqQuantizes; q++) {
        for (int c = 0; c < tsq_columns(q); c++) {
            int     tick = tsq_column_tick(q, c), cell = tsq_cell(tick, &half, &shift);
            tTsqHit h = {.half = half, .shift = (int8_t)shift};

            CHECK((tsq_tick(&h, cell, 0) == tick) && (shift == 0), "quantize %d column %d", q, c);
        }
    }

    fresh();
    tTsqBlock b = plain();

    put_hits(0, 3, 0, 0, TSQ_CELLS);
    atomic_store(&gSeq.play, 1);
    play_for(&b, 20.0);

    for (int i = 0, k = 0; i < gCount; i++) {
        if (gHeard[i].velocity > 0) {
            CHECK(fabs(gHeard[i].at - (k * 6000.0)) <= 1.0, "hit %d at %f", k, gHeard[i].at);
            k++;
        }
    }

    CHECK(abs(hits(0, 20 * RATE, -1) - 160) <= 1, "%d", hits(0, 20 * RATE, -1));
}

static void test_host(void) {
    fresh();
    tTsqBlock b  = plain();
    double    at = 4.0;

    put_hits(0, 3, 0, 0, TSQ_CELLS);
    b.hostPlays = b.hostKnows = true;
    b.swing     = 12;
    b.loopFrom  = 4.0;
    b.loopTo    = 8.0;

    while (gTime < 20 * RATE) {
        b.at = at + (((rand() % 3) - 1) * 1e-6);
        block(&b, &kNone, 512, -1, 0);
        at  += 512 / 24000.0;
        at  -= (at >= 8.0) ? 4.0 : 0.0;
    }

    for (int i = 0, k = 0; i < gCount; i++) {
        if (gHeard[i].velocity > 0) {
            CHECK(fabs(gHeard[i].at - ((k * 6000.0) + ((k % 2) * 3000.0))) <= 2.0, "hit %d at %f", k, gHeard[i].at);
            k++;
        }
    }

    b.hostPlays = false;
    block(&b, &kNone, 64, -1, 0);
    CHECK((gSeq.offs == 0) && !atomic_load(&gSeq.running), "still going");
}

static void test_record(void) {
    fresh();
    tTsqBlock b = plain();

    atomic_store(&gSeq.play, 1);
    atomic_store(&gSeq.record, true);

    while (gTime < 4 * RATE) {
        long t = (long)gTime;

        block(&b, &kNone, 480, (t == 5760) || (t == 10560) ? 67 : -1, (t == 5760) ? 90 : 0);
    }
    tTsqHit   h = tsq_lock(&gSeq, 0)->hit[3];

    tsq_unlock(&gSeq, false);
    CHECK((h.velocity == 90) && (h.tune == 7) && (h.length == 5), "%d %d %d", h.velocity, h.tune, h.length);
    CHECK(hits(0, 4 * RATE, 67) == 2, "%d", hits(0, 4 * RATE, 67));   // heard once as played, then from the beat
}

static void test_signature(void) {
    fresh();
    tTsqBlock  b    = plain();
    tTsqBeat * beat = tsq_lock(&gSeq, 0);

    tsq_put(&beat->hit[0], false);
    tsq_put(&beat->hit[45], false);
    tsq_set_signature(beat, 7, 8, 2);
    CHECK((tsq_bar_cells(beat) == 42) && (beat->bars == 2) && (beat->hit[42].velocity > 0) && (beat->hit[45].velocity == 0), "7/8");
    tsq_set_signature(beat, 9, 8, 2);
    CHECK((beat->hit[42].velocity == 0) && (beat->hit[54].velocity > 0), "9/8");
    tsq_set_signature(beat, 7, 8, 2);
    tsq_unlock(&gSeq, true);
    atomic_store(&gSeq.play, 1);
    play_for(&b, 14.0);   // eight bars of 3.5 quarters
    CHECK(hits(0, (14 * RATE) - 10, -1) == 8, "%d", hits(0, (14 * RATE) - 10, -1));

    for (int top = 2; top <= 64; top++) {
        for (int unit = 4; unit <= 16; unit *= 2) {
            tTsqBeat x = {.bars = 4, .top = 4, .unit = 4};

            tsq_set_signature(&x, top, unit, 4);
            CHECK((x.bars >= 1) && (tsq_length_cells(&x) <= TSQ_ALL), "%d/%d", top, unit);
        }
    }
}

static void test_change(void) {                                           // another beat, at each of the places it may come in
    static const double kFirst[eTsqAts] = {8.0, 4.0, 2.0, 1.0, 1.0, 1.0}; // quarters, asked for just after 0.6

    for (int at = 0; at < eTsqAts; at++) {
        fresh();
        tTsqBlock b = plain();

        put_hits(0, 6, 0, 0, 2 * TSQ_CELLS);
        put_hits(1, 6, 12, 0, 2 * TSQ_CELLS);
        tsq_lock(&gSeq, 0)->bars = 2;
        tsq_unlock(&gSeq, true);
        atomic_store(&gSeq.play, 1);
        b.beatAt                 = at;

        while (gTime < 6 * RATE) {
            b.beat = (gTime >= 0.6 * RATE / 2.0) ? 1 : 0;
            block(&b, &kNone, 240, -1, 0);
        }

        for (int i = 0; i < gCount; i++) {
            if ((gHeard[i].velocity > 0) && (gHeard[i].note == 72)) {
                CHECK(fabs((gHeard[i].at / 24000.0) - kFirst[at]) < 0.51, "at %d: %f", at, gHeard[i].at / 24000.0);
                break;
            }
        }

        CHECK(hits(0, 6 * RATE, 72) > 0, "never came");
    }
}

static void test_list(void) {
    fresh();
    tTsqBlock  b    = plain();
    int        step;
    double     from, to;

    for (int i = 0; i < 3; i++) {
        put_hits(i, 12, i, 0, TSQ_CELLS);
    }

    tTsqSong * song = tsq_lock_song(&gSeq);

    song->lists[2]                      = (tTsqList){
        .beat = {0, 1, 2}, .bars = {1, 2, 1}, .count = 3, .loop = 1
    };
    CHECK(tsq_list_at(song, 2, 0.0, &step, &from, &to) && (step == 0) && (to == 4.0), "start");
    CHECK(tsq_list_at(song, 2, 17.0, &step, &from, &to) && (step == 1) && (from == 16.0) && (to == 24.0), "round: %d %f %f", step, from, to);
    CHECK(tsq_list_at(song, 2, 400.5, &step, &from, &to) && (from <= 400.5) && (to > 400.5), "far on");
    tsq_unlock(&gSeq, true);
    b.list                              = 2;
    atomic_store(&gSeq.play, 1);
    play_for(&b, 14.0);                                  // 28 quarters: 1, 2 2, 3, 2 2, 3
    CHECK(hits(0, (2 * RATE) - 10, 60) == 4, "first");
    CHECK(hits((2 * RATE) - 10, (6 * RATE) - 10, 61) == 8, "second");
    CHECK(hits((6 * RATE) - 10, (8 * RATE) - 10, 62) == 4, "third");
    CHECK(hits((8 * RATE) - 10, (12 * RATE) - 10, 61) == 8, "again");
    tsq_lock_song(&gSeq)->lists[2].loop = -1;
    tsq_unlock(&gSeq, true);
    play_for(&b, 0.1);
    CHECK(!atomic_load(&gSeq.running), "goes on past its end");

    atomic_store(&gSeq.play, 1);                         // recorded: beat 1 for a bar, 3 for two
    b.list                              = 0;
    atomic_store(&gSeq.listRecord, true);
    gTime                               = 0.0;

    while (gTime < 5.9 * RATE) {
        b.beat = (gTime > RATE) ? 2 : 0;
        block(&b, &kNone, 480, -1, 0);
    }
    atomic_store(&gSeq.play, 2);
    block(&b, &kNone, 480, -1, 0);
    block(&b, &kNone, 480, -1, 0);
    tTsqList l = tsq_lock_song(&gSeq)->lists[0];

    tsq_unlock(&gSeq, false);
    CHECK((l.count == 2) && (l.beat[0] == 0) && (l.bars[0] == 1) && (l.beat[1] == 2) && (l.bars[1] == 2), "%d: %d x%d, %d x%d", l.count, l.beat[0], l.bars[0], l.beat[1], l.bars[1]);
}

static void test_players(void) {   // mute, the click, the count, the beat's roll, a choke, the sliders
    fresh();
    tTsqBlock b = plain();
    int       clicks = 0, bars = 0;

    put_hits(0, 12, 0, 0, TSQ_CELLS);
    b.countIn      = eTsqCountOn;
    b.click        = true;
    b.mute         = true;
    atomic_store(&gSeq.play, 1);
    play_for(&b, 5.99);
    CHECK(hits(0, 6 * RATE, -1) == 0, "not muted");

    for (int i = 0; i < gCount; i++) {
        clicks += gHeard[i].click > 0;
        bars   += gHeard[i].click == 2;
    }

    CHECK((clicks == 12) && (bars == 3), "%d clicks, %d bars", clicks, bars);
    fresh();
    put_hits(0, 12, 0, 0, TSQ_CELLS);
    b              = plain();
    b.countIn      = eTsqCountOn;
    atomic_store(&gSeq.play, 1);
    play_for(&b, 4.0);
    CHECK((hits(0, (2 * RATE) - 10, -1) == 0) && (hits((2 * RATE) - 10, (4 * RATE) - 10, -1) == 4), "count in");

    fresh();
    put_hits(0, 12, 0, 0, TSQ_CELLS);
    b              = plain();
    b.beatRoll     = true;
    b.beatRollSize = eTsq8;
    atomic_store(&gSeq.play, 1);
    play_for(&b, 4.0);
    CHECK(abs(hits(0, 4 * RATE, -1) - 16) <= 1, "%d in the roll", hits(0, 4 * RATE, -1));
    b.beatRoll     = false;
    double     back = gTime;

    play_for(&b, 4.0);
    CHECK(abs(hits(back, back + (4 * RATE), -1) - 8) <= 1, "%d after it", hits(back, back + (4 * RATE), -1));

    tTpTouch   live = {{20, 0, 0, 0}, false};

    b.playback     = true;
    atomic_store(&gSeq.record, true);
    block(&b, &live, 480 * 50, -1, 0);
    block(&b, &kNone, 480, -1, 0);
    int        kept = 0;
    tTsqBeat * beat = tsq_lock(&gSeq, 0);

    for (int c = 0; c < TSQ_CELLS; c++) {
        kept += beat->hit[c].touch.fx[0] == 20;
    }

    tsq_unlock(&gSeq, false);
    CHECK(kept == 1, "%d hits took the slider", kept);
    tsq_block(&gSeq, &b, &kNone, 64);
    tsq_choke(&gSeq, 10);
    tsq_end(&gSeq, 64);
    CHECK(gSeq.event[gSeq.count - 1].choke, "no choke");
}

static void test_saved(void) {
    fresh();
    put_hits(3, 7, 5, 0, TSQ_ALL);
    tTsqSong *      song = tsq_lock_song(&gSeq);

    tsq_set_signature(&song->beats[3], 5, 8, 4);
    song->lists[1] = (tTsqList){
        .beat = {3, 1}, .bars = {9, 99}, .count = 2, .loop = -1
    };
    static tTsqSong was;

    was            = *song;
    tsq_unlock(&gSeq, true);
    size_t          n    = tsq_save(&gSeq, NULL, 0);
    char *          text = calloc(1, n + 1);

    CHECK(tsq_save(&gSeq, text, n) == n, "size");
    fresh();
    tsq_load(&gSeq, text);
    CHECK(memcmp(&was, &gSeq.song, sizeof(was)) == 0, "not the same");
    tsq_load(&gSeq, "B 2 3\nH 0 100 6 0 0 0 0 0 0 0 0\n");   // as saved before there were signatures
    CHECK((gSeq.song.beats[2].bars == 3) && (gSeq.song.beats[2].top == 4) && (gSeq.song.beats[2].hit[0].velocity == 100), "old text");
    tsq_load(&gSeq, "B 99 3\nH 1 2\nB 0 9 3 7\nH 500 1 1 0 0 0 0 0 0 0 0\nL 9 9\nS 1 1\nL 0 200\nS 40 2\nS 2 200\nrubbish");
    CHECK((gSeq.song.beats[0].bars == 1) && (gSeq.song.lists[0].count == 0) && (gSeq.song.lists[0].loop == -1), "rubbish taken");
    free(text);
}

// ---- The beat-wide laws ----------------------------------------------------------------------------------------

static void test_wide(void) {
    tTpWide w = {.attack = {0, 10, 20, 30, 40}, .decay = {60, 60, 60, 60, 100}};

    for (int i = 0; i < eTpWides; i++) {
        w.at[i] = TP_WIDE_REST;
    }

    for (uint32_t id = 0; id < TP_VALUES; id++) {
        CHECK(tpw_value(&w, id, 33) == 33, "%u moved at rest", id);
    }

    w.at[eTpWideCutoff] = 0;
    CHECK(tpw_value(&w, eTpCutoff, 164) == 0, "down");
    w.at[eTpWideCutoff] = 254;
    CHECK((tpw_value(&w, eTpCutoff, 100) == 163) && (tpw_value(&w, eTpCutoff, 164) == 164), "up");
    w.at[eTpWidePitch]  = TP_WIDE_REST + 7;
    CHECK((tpw_value(&w, eTpFreq1, 36) == 43) && (tpw_value(&w, eTpFreq3, 86) == 88), "pitch");
    w.at[eTpWideAttack] = TP_WIDE_REST - 15;   // a ceiling of 25
    CHECK((tpw_value(&w, eTpAux2Env + 1, 40) == 25) && (tpw_value(&w, eTpFilterEnv + 1, 10) == 10), "ceiling");
    w.at[eTpWideDecay]  = TP_WIDE_REST + 20;   // a floor of 80
    CHECK((tpw_value(&w, eTpAmpEnv + 2, 60) == 80) && (tpw_value(&w, eTpAux2Env + 2, 100) == 100), "floor");
    CHECK((tpw_moved(127, 127, 254) == 254) && (tpw_moved(127, -128, 254) == 0) && (tpw_moved(200, 0, 254) == 200), "slider");
}

// ---- The control engine ----------------------------------------------------------------------------------------

static double seconds_until(tTpControl * c, bool above, double level) {   // the amplifier's envelope
    double t = 0.0;

    while ((t < 20.0) && (above ? (c->envelope[2].level < level) : (c->envelope[2].level > level))) {
        tpc_step(c);
        t += TP_STEP_S;
    }
    return t;
}

static void test_control(void) {
    static tTpControl c;

    for (int v = 1; v < 128; v++) {
        CHECK((tpc_decay_seconds(v) >= tpc_decay_seconds(v - 1)) && (tpc_delay_seconds(v) > tpc_delay_seconds(v - 1)) && (tpc_peak_seconds(v) > tpc_peak_seconds(v - 1)), "times at %d", v);
        CHECK((tpc_highpass_hz(v) > tpc_highpass_hz(v - 1)) && (tpc_cutoff_octaves(v) > tpc_cutoff_octaves(v - 1)), "filters at %d", v);
        CHECK((v >= 90) || (tpc_lfo_hz(v, 120.0) > tpc_lfo_hz(v - 1, 120.0)), "LFO at %d", v);
    }

    CHECK((fabs(tpc_highpass_hz(0) - 19.0) < 0.1) && (tpc_release_seconds(127) < 0.0), "ends");
    CHECK((fabs(tpc_lfo_hz(171, 120.0) - 2.0) < 1e-9) && (fabs(tpc_lfo_hz(159, 120.0) - 440.0) < 1e-6), "a beat, and an A");

    for (int v = 20; v <= 100; v += 20) {
        tpc_init(&c, 1);
        tpc_set(&c, eTpAmpEnv + 1, v);
        tpc_set(&c, eTpAmpEnv + 2, v);
        tpc_set(&c, eTpAmpEnv + 4, v);
        tpc_set(&c, eTpEnvMode, 1);
        tpc_on(&c, 60, 100);
        double up   = seconds_until(&c, true, 1.0);

        CHECK(fabs((up / tpc_attack_seconds(v)) - 1.0) < 0.05, "attack %d: %f s", v, up);
        double down = seconds_until(&c, false, 0.5) - tpc_peak_seconds(0);

        CHECK(fabs((down / (0.6931 * tpc_decay_seconds(v))) - 1.0) < 0.1, "decay %d: %f s", v, down);
        tpc_off(&c);
        down = seconds_until(&c, false, 0.25);
        CHECK(fabs((down / (0.6931 * tpc_release_seconds(v))) - 1.0) < 0.1, "release %d: %f s", v, down);
    }

    tpc_init(&c, 1);   // a hit is over by itself, a stolen voice at once, a glide arrives
    tpc_set(&c, eTpEnvMode, 0);
    tpc_on(&c, 60, 100);
    seconds_until(&c, true, 1.0);
    tpc_off(&c);
    tpc_step(&c);
    CHECK(c.gate, "let go of too soon");
    seconds_until(&c, false, 0.0);
    tpc_step(&c);
    CHECK(tpc_idle(&c), "never over");
    tpc_on(&c, 60, 100);
    seconds_until(&c, true, 1.0);
    tpc_steal(&c);
    CHECK(seconds_until(&c, false, 0.0) < 1.5 * TP_STEAL_S, "slow to go");
    tpc_set(&c, eTpKey1, 1);
    tpc_set(&c, eTpFreq1, 36);
    tpc_set(&c, eTpFine1, 50);
    tpc_set(&c, eTpGlide1, 60);
    tpc_on(&c, 69, 100);
    tpc_step(&c);
    CHECK((c.out.hz[0] > 261.0) && (c.out.hz[0] < 300.0), "no glide: %f", c.out.hz[0]);

    for (int i = 0; i < 4000; i++) {
        tpc_step(&c);
    }

    CHECK(fabs(c.out.hz[0] - 440.0) < 0.01, "arrives at %f", c.out.hz[0]);
}

// ---- The whole plug-in -----------------------------------------------------------------------------------------

typedef struct {
    void * inst;
    double place;
    float  left[1024], right[1024];
} tRig;

static double run_plugin(tRig * r, int frames, int host, double tempo) {   // 0 stands, 1 plays, 2 loops four quarters
    float *            out[2] = {r->left, r->right};
    tSynthLibTransport t      = {0};
    double             peak   = 0.0;

    memset(r->left, 0, sizeof(r->left));
    memset(r->right, 0, sizeof(r->right));
    t.valid            = t.tempoValid = true;
    t.playing          = t.musicTimeValid = host > 0;
    t.tempo            = tempo;
    t.projectTimeMusic = r->place;
    t.cycleActive      = t.cycleValid = host == 2;
    t.cycleEndMusic    = 4.0;
    gDesc->cb.process(r->inst, NULL, 0, out, 2, (uint32_t)frames, &t);
    r->place          += frames * tempo / 60.0 / RATE;
    r->place          -= ((host == 2) && (r->place >= 4.0)) ? 4.0 : 0.0;

    for (int i = 0; i < frames; i++) {
        CHECK(isfinite(r->left[i]) && isfinite(r->right[i]), "not a number");
        peak = fmax(peak, fmax(fabs(r->left[i]), fabs(r->right[i])));
    }

    return peak;
}

static void set_step(void * inst, uint32_t id, int step) {
    gDesc->cb.setParam(inst, id, step / (double)gDesc->params[id].stepCount);
}

static double strike(tRig * r, int blocks) {   // one note, its power
    double sum = 0.0;

    gDesc->cb.reset(r->inst);

    for (int k = 0; k < 4; k++) {   // what was left of the last one
        run_plugin(r, 512, 0, 120.0);
    }

    gDesc->cb.noteOn(r->inst, 0, 60, 0.8f, 0);

    for (int k = 0; k < blocks; k++) {
        run_plugin(r, 512, 0, 120.0);

        for (int i = 0; i < 512; i++) {
            sum += r->left[i] * r->left[i];
        }
    }

    return sum;
}

static void test_pull(void) {   // tpBus notes 3: how deep, whatever Compress; and a strike while it runs waits
    for (int compress = 0; compress < 256; compress += 85) {
        tTpBus b;
        double level[3] = {0.0}, starts = 0.0, was = 0.0;

        tpb_init(&b, RATE);
        tpb_set(&b, 0, compress);
        tpb_set_envelope(&b, 0, 60, 40, 127);

        for (int k = 0; k < 400; k++) {
            double l[256], r[256], sum = 0.0;

            for (int i = 0; i < 256; i++) {
                l[i] = r[i] = 0.3 * sin(((k * 256) + i) * 0.1);
            }

            if ((k == 100) || (k == 110) || (k == 115)) {
                tpb_strike(&b);
            }
            tpb_render(&b, l, r, 256);

            for (int i = 0; i < 256; i++) {
                sum += l[i] * l[i];
            }

            level[(k == 95) ? 0 : (k == 105) ? 1 : 2] = sum;
            starts                                   += ((was < 0.5) && (b.envelope >= 0.5)) ? 1.0 : 0.0;
            was                                       = b.envelope;
        }

        CHECK(fabs((10.0 * log10(level[1] / level[0])) + 19.1) < 0.1, "compress %d: %f dB", compress, 10.0 * log10(level[1] / level[0]));
        CHECK(fabs(10.0 * log10(level[2] / level[0])) < 0.1, "compress %d: does not come back", compress);
        CHECK(starts == 2.0, "%f starts", starts);
        tpb_set_envelope(&b, 0, 60, 40, -64);
        tpb_strike(&b);
        double l[256], r[256], sum = 0.0;

        for (int k = 0; k < 6; k++) {
            sum = 0.0;

            for (int i = 0; i < 256; i++) {
                l[i] = r[i] = 0.3 * sin(((k * 256) + i) * 0.1);
            }

            tpb_render(&b, l, r, 256);

            for (int i = 0; i < 256; i++) {
                sum += l[i] * l[i];
            }
        }

        CHECK(fabs((10.0 * log10(sum / level[2])) - 9.67) < 0.2, "lift at %d: %f dB", compress, 10.0 * log10(sum / level[2]));
    }
}

static void test_plugin(void) {
    tRig     r       = {.inst = gDesc->cb.create(gDesc)};

    gDesc->cb.setSampleRate(r.inst, RATE);
    double   at_rest = strike(&r, 40);

    CHECK(at_rest > 0.0, "silent");
    set_step(r.inst, kChokeNote, 38);          // key 37
    CHECK(strike(&r, 4) > 0.0, "silent");
    gDesc->cb.noteOn(r.inst, 0, 37, 0.8f, 0);
    run_plugin(&r, 1024, 0, 120.0);
    run_plugin(&r, 1024, 0, 120.0);
    CHECK(run_plugin(&r, 512, 0, 120.0) < 1e-4, "not choked");
    set_step(r.inst, kOutput, 0);
    set_step(r.inst, kCompress, 0);
    double   open    = strike(&r, 40);

    set_step(r.inst, kCompAmount, 254);
    set_step(r.inst, kCompHold, 100);
    double   pressed = strike(&r, 40);

    CHECK(fabs((10.0 * log10(pressed / open)) + 19.1) < 0.6, "the compressor's envelope: %f dB", 10.0 * log10(pressed / open));
    printf("  envelope full: %+.1f dB\n", 10.0 * log10(pressed / open));
    set_step(r.inst, kCompAmount, 127);
    CHECK(fabs((strike(&r, 40) / open) - 1.0) < 0.2, "and does not go away");
    gDesc->cb.setSampleRate(r.inst, 96000);
    uint32_t wide    = gDesc->cb.latencySamples(r.inst);

    run_plugin(&r, 512, 0, 120.0);
    CHECK(gDesc->cb.latencySamples(r.inst) == wide, "latency changed by a block");
    gDesc->cb.destroy(r.inst);
}

static double gAskedTempo;

static void on_tempo(double bpm) {
    gAskedTempo = bpm;
}

static void test_played(void) {   // how hard, solo, mute, sliders 3 and 4, the tempo's owner
    tRig   a = {.inst = gDesc->cb.create(gDesc)}, b = {.inst = gDesc->cb.create(gDesc)};

    CHECK((tp_curved(0, 64) == 64) && (tp_curved(1, 64) < tp_curved(2, 64)) && (tp_curved(2, 64) < 64) && (tp_curved(3, 64) > 64) && (tp_curved(4, 64) > tp_curved(3, 64)) && (tp_curved(1, 127) == 127) && (tp_curved(4, 127) == 127), "curves");

    for (int c = 0; c <= TP_CURVES; c++) {
        for (int v = 1; v < 128; v++) {
            CHECK((tp_curved(c, v) >= 1) && (tp_curved(c, v) <= 127) && (tp_curved(c, v) >= tp_curved(c, v - 1)), "curve %d at %d", c, v);
        }
    }

    double open  = strike(&a, 20);

    set_step(a.inst, kFixedLevel, 1);
    set_step(a.inst, kFixedVelocity, 19);
    double soft  = strike(&a, 20);

    CHECK(soft < 0.7 * open, "fixed level: %f of %f", soft, open);
    set_step(a.inst, kFixedLevel, 0);
    CHECK(strike(&b, 4) > 0.0, "silent");
    set_step(a.inst, kSolo, 1);
    CHECK((strike(&b, 4) < 1e-6 * open) && tp_silenced(b.inst) && (strike(&a, 4) > 0.0), "solo");
    set_step(b.inst, kMuteWhat, 1);
    CHECK(strike(&b, 4) > 0.0, "beat only");
    set_step(b.inst, kMuteWhat, 0);
    set_step(b.inst, kSolo, 1);
    CHECK((strike(&b, 4) > 0.0) && (strike(&a, 4) > 0.0), "two soloed");
    set_step(b.inst, kSolo, 0);
    CHECK(strike(&b, 4) < 1e-6 * open, "not let go");
    gDesc->cb.destroy(a.inst);
    CHECK((strike(&b, 4) > 0.0) && !tp_silenced(b.inst), "a solo outlived its instance");
    set_step(b.inst, kMuteBeat, 1);
    CHECK(strike(&b, 4) < 1e-6 * open, "mute");
    set_step(b.inst, kMuteBeat, 0);

    double plain = strike(&b, 20);

    set_step(b.inst, kBeatFx1From, 7);     // 3 Pos +
    set_step(b.inst, kBeatFx1To, 3);       // the lowpass
    set_step(b.inst, kBeatFx1Amount, 0);
    CHECK(fabs((strike(&b, 20) / plain) - 1.0) < 0.05, "slider 3 at rest");
    set_step(b.inst, kSlider3, 127);
    CHECK(strike(&b, 20) < 0.5 * plain, "slider 3 does nothing");
    run_plugin(&b, 64, 0, 97.5);
    CHECK(tp_tempo(b.inst) == 97.5, "%f", tp_tempo(b.inst));
    CHECK(!synthlib_plugin_owns_tempo() && !synthlib_plugin_set_tempo(130.0), "the host's");
    synthlib_plugin_set_tempo_owner(on_tempo);
    CHECK(synthlib_plugin_set_tempo(130.0) && (gAskedTempo == 130.0) && !synthlib_plugin_set_tempo(0.0), "ours");
    synthlib_plugin_set_tempo_owner(NULL);
    gDesc->cb.destroy(b.inst);
}

static void edit_something(void * inst) {
    tTpSeq * s = tp_seq(inst);

    switch (rand() % 12) {
        case 0:  atomic_store(&s->play, 1 + (rand() % 2));
            break;

        case 1:  atomic_store(&s->record, rand() % 2);
            break;

        case 2:  atomic_store(&s->erase, (rand() % 6) == 0);
            break;

        case 3:  atomic_store(&s->listRecord, rand() % 2);
            break;

        case 4:  tsq_undo(s);
            break;

        case 5:
        {
            int        n = rand() % TSQ_BEATS;
            tTsqBeat * b = tsq_lock(s, n);

            tsq_keep(s, n);
            tsq_set_signature(b, 2 + (rand() % 63), 4 << (rand() % 3), 1 + (rand() % 4));
            tsq_unlock(s, true);
            break;
        }

        case 6:
        {
            tTsqList * l = &tsq_lock_song(s)->lists[rand() % TSQ_LISTS];

            l->count = rand() % (TSQ_STEPS + 1);
            l->loop  = (l->count > 0) ? (rand() % (l->count + 1)) - 1 : -1;

            for (int i = 0; i < l->count; i++) {
                l->beat[i] = (uint8_t)(rand() % TSQ_BEATS);
                l->bars[i] = (uint8_t)(1 + (rand() % 3));
            }

            tsq_unlock(s, true);
            break;
        }

        case 7:  tp_play_key(inst, rand() % 128, (rand() % 2) * 0.7);
            break;

        default:
        {
            tTsqBeat * b = tsq_lock(s, rand() % TSQ_BEATS);

            tsq_put(&b->hit[rand() % TSQ_ALL], rand() % 2);
            tsq_unlock(s, true);
            break;
        }
    }
}

static void turn_something(void * inst) {
    uint32_t id = (rand() % 2) ? kPan + (uint32_t)(rand() % (kParamCount - kPan)) : (uint32_t)(rand() % kParamCount);

    if ((id != kOversample) || (rand() % 20 == 0)) {
        gDesc->cb.setParam(inst, id, rand() / (double)RAND_MAX);
    }
}

static void save_and_load(void * from, void * to) {
    size_t n = gDesc->cb.getState(from, NULL, 0);
    char * d = malloc(n + 1);
    size_t m = gDesc->cb.getState(from, d, n);

    m = (m < n) ? m : n;

    if (rand() % 3 == 0) {
        m = (size_t)rand() % (m + 1);

        for (int i = 0; (i < 4) && (m > 0); i++) {
            d[(size_t)rand() % m] = (char)rand();
        }
    }
    gDesc->cb.setState(to, d, m);
    free(d);
}

static void abuse(unsigned seed) {
    tRig   r     = {.inst = gDesc->cb.create(gDesc)};
    void * other = gDesc->cb.create(gDesc);
    double peak  = 0.0;

    srand(seed);

    for (int k = 0; k < 3000; k++) {
        turn_something(r.inst);
        edit_something(r.inst);

        if (rand() % 4 == 0) {
            gDesc->cb.noteOn(r.inst, 0, (uint8_t)(rand() % 128), 0.8f, (uint32_t)(rand() % 64));
        }

        if (rand() % 3 == 0) {
            gDesc->cb.noteOff(r.inst, 0, (uint8_t)(rand() % 128), 0.0f, (uint32_t)(rand() % 64));
        }

        if (rand() % 100 == 0) {
            save_and_load(r.inst, (rand() % 2) ? r.inst : other);
        }

        if (rand() % 400 == 0) {
            gDesc->cb.setSampleRate(r.inst, (double[]){44100.0, 48000.0, 96000.0, 192000.0}
                                    [rand() % 4]);
        }

        if (rand() % 60 == 0) {
            r.place = (rand() % 64) - 4.0;
        }
        peak = fmax(peak, run_plugin(&r, 1 + (rand() % 1000), (rand() % 50) ? 1 : rand() % 3, 20 + (rand() % 280)));
    }

    printf("  seed %u: peak %.2f\n", seed, peak);
    gDesc->cb.destroy(other);
    gDesc->cb.destroy(r.inst);
}

// ---- Every thread at once --------------------------------------------------------------------------------------

static atomic_bool gStop;

static void * audio_thread(void * at) {
    tRig * r = at;

    for (int k = 0; !atomic_load(&gStop); k++) {
        if (k % 7 == 0) {
            gDesc->cb.noteOn(r->inst, 0, (uint8_t)(48 + (k % 24)), 0.8f, 3);
        }

        if (k % 7 == 3) {
            gDesc->cb.noteOff(r->inst, 0, (uint8_t)(48 + ((k - 3) % 24)), 0.0f, 5);
        }
        run_plugin(r, 256, (k / 200) % 3, 100 + ((k / 50) % 60));
        usleep(200);
    }

    return NULL;
}

static void * editor_thread(void * at) {
    void * inst = ((tRig *)at)->inst;
    float  text[1];
    char   name[64];

    (void)text;

    while (!atomic_load(&gStop)) {
        edit_something(inst);
        turn_something(inst);
        (void)atomic_load(&tp_seq(inst)->shownCell);
        (void)tp_silenced(inst);
        (void)tp_tempo(inst);
        (void)gDesc->cb.paramText(gDesc, inst, kChokeNote, 0.5, name, sizeof(name));
        (void)tp_preset_slot(inst, tp_presets(0));
        tp_set_preset_slot(inst, tp_presets(0), 1 + (rand() % 8));
        (void)tp_write_clip(inst, "/tmp/tpTest.mid", "Test");
        usleep(300);
    }
    return NULL;
}

static void * host_thread(void * at) {
    void * inst = ((tRig *)at)->inst;

    for (int k = 0; !atomic_load(&gStop); k++) {
        save_and_load(inst, inst);
        gDesc->cb.setParam(inst, kProgram, (k % 8) / 127.0);
        (void)gDesc->cb.latencySamples(inst);

        if (k % 40 == 0) {
            gDesc->cb.setSampleRate(inst, (k % 80) ? 44100.0 : 48000.0);
        }

        if (k % 23 == 0) {
            gDesc->cb.reset(inst);
        }
        usleep(5000);
    }

    return NULL;
}

static void threads(int seconds) {
    static tRig rig[2];
    pthread_t   thread[6];

    for (int i = 0; i < 2; i++) {
        rig[i].inst = gDesc->cb.create(gDesc);
        pthread_create(&thread[i * 3], NULL, audio_thread, &rig[i]);
        pthread_create(&thread[(i * 3) + 1], NULL, editor_thread, &rig[i]);
        pthread_create(&thread[(i * 3) + 2], NULL, host_thread, &rig[i]);
    }

    sleep((unsigned)seconds);
    atomic_store(&gStop, true);

    for (int i = 0; i < 6; i++) {
        pthread_join(thread[i], NULL);
    }

    gDesc->cb.destroy(rig[0].inst);
    gDesc->cb.destroy(rig[1].inst);
}

static void test_stand_ins(void) {   // run with an empty samples folder
    char name[32];
    int  ours = 0;

    tps_open();
    tps_wait();

    for (int i = 1; i < TP_SAMPLES; i++) {
        const tTpSample * s = tps_sample(i);

        tps_name(i, name, sizeof(name));
        CHECK((s != NULL) == (strstr(name, "(stand-in)") != NULL), "%d is called %s", i, name);

        if (s != NULL) {
            float peak = 0.0f;

            for (int64_t k = 0; k < s->frames; k++) {
                peak = fmaxf(peak, fabsf(s->data[k]));
            }

            CHECK(s->ours && (s->frames > 0) && (peak > 0.01f) && (peak < 5.0f), "%d: %lld frames, peak %f", i, (long long)s->frames, peak);
            ours++;
        }
    }

    CHECK((ours > 0) && (ours == tps_ours()) && (tps_found() == 0), "%d stand-ins, %d files", ours, tps_found());
}

static void write_tone(const char * path, int frames) {
    uint32_t head[11] = {0x46464952u, 36u + (2u * (uint32_t)frames), 0x45564157u, 0x20746d66u, 16u, 0x00010001u, 44100u, 88200u, 0x00100002u, 0x61746164u, 2u * (uint32_t)frames};
    FILE *   f        = fopen(path, "wb");

    fwrite(head, 4, 11, f);

    for (int i = 0; i < frames; i++) {
        int16_t v = (int16_t)(8000.0 * sin(i * 0.1));

        fwrite(&v, 2, 1, f);
    }

    fclose(f);
}

static void test_own_file(void) {   // one put in, replaced by another, taken out
    char folder[1024], one[1100], two[1100], name[32], why[512] = "";

    tps_folder(folder, sizeof(folder));
    snprintf(one, sizeof(one), "%s/../my tone.wav", folder);
    snprintf(two, sizeof(two), "%s/../77 other loop.wav", folder);
    write_tone(one, 500);
    write_tone(two, 700);
    int  ours = tps_ours();

    CHECK(tps_use(35, one, why, sizeof(why)) && tps_mine(35), "a file was refused: %s", why);
    tps_name(35, name, sizeof(name));
    CHECK((strcmp(name, "my tone") == 0) && (tps_sample(35)->frames == 500) && !tps_sample(35)->looped, "35 is %s, %lld frames", name, (long long)tps_sample(35)->frames);
    CHECK((tps_found() == 1) && (tps_ours() == ours - 1), "%d files, %d stand-ins", tps_found(), tps_ours());
    CHECK(tps_use(35, two, why, sizeof(why)), "a second file was refused: %s", why);
    tps_name(35, name, sizeof(name));
    CHECK((strcmp(name, "other") == 0) && (tps_sample(35)->frames == 700) && tps_sample(35)->looped && (tps_found() == 1), "35 is %s", name);
    CHECK(!tps_use(35, "/nowhere.wav", why, sizeof(why)) && tps_mine(35), "a file that is not there was taken");
    CHECK(tps_take_out(35, why, sizeof(why)) && !tps_mine(35) && tps_sample(35)->ours && (tps_found() == 0), "not taken out: %s", why);
    snprintf(one, sizeof(one), "%s/Replaced/035 my tone.wav", folder);
    snprintf(two, sizeof(two), "%s/Replaced/035 other loop.wav", folder);
    CHECK((access(one, F_OK) == 0) && (access(two, F_OK) == 0), "the files were not kept");
    unlink(one);
    unlink(two);
}

static void test_other_folder(void) {   // its files play where the own folder has none, and are never touched
    char folder[1024], other[1100], file[1200], name[32], why[512] = "";
    int  ours = tps_ours();

    tps_folder(folder, sizeof(folder));
    snprintf(other, sizeof(other), "%s/../Other", folder);
    mkdir(other, 0755);
    snprintf(file, sizeof(file), "%s/035 theirs.wav", other);
    write_tone(file, 900);
    tps_set_other(other);
    tps_open();
    tps_wait();
    tps_name(35, name, sizeof(name));
    CHECK((strcmp(name, "theirs") == 0) && !tps_mine(35) && (tps_found() == 1) && (tps_ours() == ours - 1), "35 is %s, %d files", name, tps_found());
    CHECK(!tps_take_out(35, why, sizeof(why)) && (access(file, F_OK) == 0), "the other folder was touched");
    CHECK(tps_use(35, file, why, sizeof(why)) && tps_mine(35) && (tps_found() == 1), "its file was refused: %s", why);
    CHECK(tps_take_out(35, why, sizeof(why)) && (tps_sample(35)->frames == 900) && !tps_mine(35) && (tps_found() == 1), "it did not come back: %s", why);
    tps_set_other("");
    tps_open();
    tps_wait();
    CHECK(tps_sample(35)->ours && (tps_found() == 0) && (tps_ours() == ours), "%d files are left", tps_found());
    CHECK(access(file, F_OK) == 0, "its file is gone");
    unlink(file);
    rmdir(other);
    snprintf(file, sizeof(file), "%s/Replaced/035 theirs.wav", folder);
    unlink(file);
}

int main(int argc, char ** argv) {
    static const tSynthLibPluginFormat kFormat = {.paramEdited = on_edit, .paramValue = on_value, .latencyChanged = on_latency};
    const char *                       what    = (argc > 1) ? argv[1] : "laws";
    int                                number  = (argc > 2) ? atoi(argv[2]) : 1;

    synthlib_plugin_set_format(&kFormat);
    gDesc = synthlib_plugin_variants()->variants;

    for (uint32_t i = 0; i < gDesc->numParams; i++) {
        CHECK(gDesc->params[i].id == i, "parameter %u is %u: %s", i, gDesc->params[i].id, gDesc->params[i].title);
    }

    if (strcmp(what, "abuse") == 0) {
        abuse((unsigned)number);
    } else if (strcmp(what, "threads") == 0) {
        threads(number);
    } else {
        test_grid();
        test_stand_ins();
        test_own_file();
        test_other_folder();
        test_host();
        test_record();
        test_signature();
        test_change();
        test_list();
        test_players();
        test_saved();
        test_wide();
        test_control();
        test_pull();
        test_plugin();
        test_played();
    }
    tps_wait();
    printf("%s: %d failures\n", what, gBad);
    return gBad != 0;
}
