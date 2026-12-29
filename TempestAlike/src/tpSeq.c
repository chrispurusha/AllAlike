/*
 * TempestAlike - the beat: one sound's part, in steps as the instrument keeps them.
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
// Notes: Docs/code-notes/tpSeq.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tpSeq.h"

#define CELL     (TSQ_TICKS / 12)   // ticks
#define CLOSE    (0.02)             // quarters: the host's place is where ours was
#define NEAR     (1e-9)
#define BASE     (60)               // the key the sound's own pitch is on

static const int    kTicks[eTsqQuantizes] = {96, 48, 32, 24, 16, 12, 8, 0};
static const double kAt[eTsqAts]          = {0.0, 0.0, 2.0, 1.0, 0.5, 0.25};   // quarters; the first two are the beat's own

// ---- A beat - notes §1 -----------------------------------------------------------------------------------------

void tsq_clear(tTsqBeat * b) {
    memset(b->hit, 0, sizeof(b->hit));
}

void tsq_put(tTsqHit * h, bool half) {
    *h = (tTsqHit){
        .velocity = TSQ_VELOCITY, .length = TSQ_LENGTH, .half = half
    };
}

int tsq_columns(int quantize) {
    int ticks = kTicks[quantize];

    return (4 * TSQ_TICKS) / ((ticks > 0) ? ticks : 24);
}

int tsq_column_tick(int quantize, int column) {
    return column * ((4 * TSQ_TICKS) / tsq_columns(quantize));
}

static int halved(int cell) {   // which way a half step lies: they are the 32nds
    return (cell % 6 == 1) ? CELL / 2 : (cell % 6 == 5) ? -CELL / 2 : 0;
}

int tsq_cell(int tick, bool * half, int * shift) {
    int cell = (int)floor((tick / (double)CELL) + 0.5), off = tick - (cell * CELL);

    *half  = false;
    *shift = 0;

    if (abs(off) == CELL / 2) {
        for (int c = cell - 1; c <= cell + 1; c++) {
            if ((halved((c + 6) % 6) != 0) && ((c * CELL) + halved((c + 6) % 6) == tick)) {
                *half = true;
                return c;
            }
        }
    }
    *shift = (off > TSQ_SHIFT) ? TSQ_SHIFT : (off < -TSQ_SHIFT) ? -TSQ_SHIFT : off;
    return cell;
}

int tsq_tick(const tTsqHit * h, int cell, int swing) {   // notes §1
    int tick = (cell * CELL) + h->shift + (h->half ? halved(cell) : 0);

    return tick + (((cell * CELL) % 48 >= 24) ? swing : 0);
}

int tsq_bar_cells(const tTsqBeat * b) {
    return (b->top * TSQ_CELLS) / b->unit;
}

int tsq_length_cells(const tTsqBeat * b) {
    return b->bars * tsq_bar_cells(b);
}

int tsq_bars_max(int top, int unit) {
    int most = (TSQ_ALL * unit) / (top * TSQ_CELLS);

    return (most > TSQ_BARS) ? TSQ_BARS : most;
}

void tsq_set_signature(tTsqBeat * b, int top, int unit, int bars) {
    tTsqBeat was = *b;
    int      wasIn = tsq_bar_cells(&was), most = tsq_bars_max(top, unit);

    if (most < 1) {
        return;
    }
    b->top  = top;
    b->unit = unit;
    b->bars = (bars > most) ? most : ((bars < 1) ? 1 : bars);
    tsq_clear(b);

    for (int c = 0, in = tsq_bar_cells(b); c < tsq_length_cells(b); c++) {
        if (c % in < wasIn) {
            b->hit[c] = was.hit[(((c / in) % was.bars) * wasIn) + (c % in)];
        }
    }
}

// ---- A play list - notes §5 ------------------------------------------------------------------------------------

static double step_length(const tTsqSong * song, const tTsqList * l, int i) {   // quarters
    return (l->bars[i] * tsq_bar_cells(&song->beats[l->beat[i]])) / 12.0;
}

bool tsq_list_at(const tTsqSong * song, int list, double place, int * step, double * from, double * to) {
    const tTsqList * l = &song->lists[list];
    double           all = 0.0, before = 0.0, at = 0.0, turns = 0.0;

    for (int i = 0; i < l->count; i++) {
        before = (i == l->loop) ? all : before;
        all   += step_length(song, l, i);
    }

    if (place >= all - NEAR) {
        if ((l->loop < 0) || (l->loop >= l->count) || (all - before < NEAR)) {
            return false;
        }
        turns = floor(((place - before) / (all - before)) + NEAR) * (all - before);
    }

    for (int i = (turns > 0.0) ? l->loop : 0; i < l->count; i++) {
        at    = (i == l->loop) ? before : at;
        *step = i;
        *from = at + turns;
        *to   = at + turns + step_length(song, l, i);

        if (place < *to - NEAR) {
            return true;
        }
        at   += step_length(song, l, i);
    }

    return false;
}

// ---- The lock - notes §3 ---------------------------------------------------------------------------------------

static void empty(tTsqSong * song) {
    memset(song, 0, sizeof(*song));

    for (int i = 0; i < TSQ_BEATS; i++) {
        song->beats[i].bars = 1;
        song->beats[i].top  = 4;
        song->beats[i].unit = 4;
    }
}

void tsq_init(tTpSeq * s) {
    memset(s, 0, sizeof(*s));
    pthread_mutex_init(&s->lock, NULL);
    empty(&s->song);
    empty(&s->mine);
    s->keptBeat = -1;
    s->skip     = -1;
    s->step     = -1;
    s->listing  = -1;
    atomic_store(&s->shownCell, -1);
    atomic_store(&s->shownStep, -1);
}

void tsq_free(tTpSeq * s) {
    pthread_mutex_destroy(&s->lock);
}

tTsqSong * tsq_lock_song(tTpSeq * s) {
    pthread_mutex_lock(&s->lock);
    return &s->song;
}

tTsqBeat * tsq_lock(tTpSeq * s, int beat) {
    return &tsq_lock_song(s)->beats[beat];
}

void tsq_unlock(tTpSeq * s, bool changed) {
    if (changed) {
        atomic_fetch_add(&s->changes, 1);
    }
    pthread_mutex_unlock(&s->lock);
}

void tsq_keep(tTpSeq * s, int beat) {
    s->kept     = s->song.beats[beat];
    s->keptBeat = beat;
}

void tsq_undo(tTpSeq * s) {
    pthread_mutex_lock(&s->lock);

    if (s->keptBeat >= 0) {
        tTsqBeat was = s->song.beats[s->keptBeat];

        s->song.beats[s->keptBeat] = s->kept;
        s->kept                    = was;
    }
    tsq_unlock(s, true);
}

// ---- Saved - notes §4 ------------------------------------------------------------------------------------------

typedef struct {
    char * out;
    size_t len, at;
} tText;

static void add(tText * t, const char * line, int n) {
    if ((t->out != NULL) && (t->at + (size_t)n <= t->len)) {
        memcpy(t->out + t->at, line, (size_t)n);
    }
    t->at += (size_t)n;
}

size_t tsq_save(tTpSeq * s, char * out, size_t len) {
    char       line[96];
    tText      t    = {out, len, 0};
    tTsqSong * song = malloc(sizeof(*song));

    if (song == NULL) {
        return 0;
    }
    *song = *tsq_lock_song(s);   // written out with the lock let go
    tsq_unlock(s, false);

    for (int i = 0; i < TSQ_BEATS; i++) {
        const tTsqBeat * b = &song->beats[i];

        add(&t, line, snprintf(line, sizeof(line), "B %d %d %d %d\n", i, b->bars, b->top, b->unit));

        for (int c = 0; c < TSQ_ALL; c++) {
            const tTsqHit * h = &b->hit[c];

            if (h->velocity > 0) {
                add(&t, line, snprintf(line, sizeof(line), "H %d %d %d %d %d %d %d %d %d %d %d\n", c, h->velocity, h->length, h->tune, h->shift, h->half,
                                       h->touch.fx[0], h->touch.fx[1], h->touch.fx[2], h->touch.fx[3], h->touch.reverse));
            }
        }
    }

    for (int i = 0; i < TSQ_LISTS; i++) {
        const tTsqList * l = &song->lists[i];

        if (l->count > 0) {
            add(&t, line, snprintf(line, sizeof(line), "L %d %d\n", i, l->loop));
        }

        for (int k = 0; k < l->count; k++) {
            add(&t, line, snprintf(line, sizeof(line), "S %d %d\n", l->beat[k], l->bars[k]));
        }
    }

    free(song);
    return t.at;
}

static bool within(int x, int low, int high) {
    return (x >= low) && (x <= high);
}

static void read_hit(tTsqBeat * b, const char * line) {   // a line may be anything
    int  v[11];

    if (sscanf(line, "H %d %d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10]) != 11) {
        return;
    }
    bool good = within(v[0], 0, TSQ_ALL - 1) && within(v[1], 1, 127) && within(v[2], 1, 255) && within(v[3], -TSQ_TUNE, TSQ_TUNE) && within(v[4], -TSQ_SHIFT, TSQ_SHIFT);

    for (int i = 0; i < TP_FX; i++) {
        good = good && within(v[6 + i], -64, 63);
    }

    if (good) {
        b->hit[v[0]] = (tTsqHit){
            (uint8_t)v[1], (uint8_t)v[2], (int8_t)v[3], (int8_t)v[4], v[5] != 0, {{
                                                                                      (int8_t)v[6], (int8_t)v[7], (int8_t)v[8], (int8_t)v[9]
                                                                                  }, v[10] != 0}
        };
    }
}

static void read_beat(tTsqBeat * b, int bars, int top, int unit) {
    if (within(top, 2, 64) && ((unit == 4) || (unit == 8) || (unit == 16)) && (tsq_bars_max(top, unit) > 0)) {
        b->top  = top;
        b->unit = unit;
    }

    if (within(bars, 1, tsq_bars_max(b->top, b->unit))) {
        b->bars = bars;
    }
}

static void read_song(tTsqSong * song, const char * text) {
    int beat = -1, list = -1;

    while ((text != NULL) && (*text != 0)) {
        int a, b, top = 4, unit = 4;

        if (sscanf(text, "B %d %d %d %d", &a, &b, &top, &unit) >= 2) {
            beat = within(a, 0, TSQ_BEATS - 1) ? a : -1;

            if (beat >= 0) {
                read_beat(&song->beats[beat], b, top, unit);
            }
        } else if (sscanf(text, "L %d %d", &a, &b) == 2) {
            list = within(a, 0, TSQ_LISTS - 1) ? a : -1;

            if (list >= 0) {
                song->lists[list].count = 0;
                song->lists[list].loop  = within(b, -1, TSQ_STEPS - 1) ? b : -1;
            }
        } else if ((list >= 0) && (sscanf(text, "S %d %d", &a, &b) == 2)) {
            tTsqList * l = &song->lists[list];

            if ((l->count < TSQ_STEPS) && within(a, 0, TSQ_BEATS - 1) && within(b, 1, TSQ_STEP_BARS)) {
                l->beat[l->count]   = (uint8_t)a;
                l->bars[l->count++] = (uint8_t)b;
            }
        } else if (beat >= 0) {
            read_hit(&song->beats[beat], text);
        }
        text = strchr(text, '\n');
        text = (text == NULL) ? NULL : text + 1;
    }
}

void tsq_load(tTpSeq * s, const char * text) {
    tTsqSong * song = malloc(sizeof(*song));

    if (song == NULL) {
        return;
    }
    empty(song);
    read_song(song, text);
    *tsq_lock_song(s) = *song;
    s->keptBeat       = -1;
    tsq_unlock(s, true);
    free(song);
}

// ---- What sounds -----------------------------------------------------------------------------------------------

static int held_in(double offset, int frames) {
    return (int)fmin(fmax(offset, 0.0), frames - 1);
}

static void put(tTpSeq * s, double offset, int frames, int note, int velocity, const tTpTouch * touch) {
    static const tTpTouch kPlain = {{0}, false};

    if (s->count < TSQ_EVENTS) {
        s->event[s->count++] = (tTsqEvent){
            held_in(offset, frames), (note < 0) ? 0 : ((note > 127) ? 127 : note), velocity, (touch != NULL) ? *touch : kPlain, false, 0, false
        };
    }
}

static void drop_off(tTpSeq * s, int i) {
    s->off[i] = s->off[--s->offs];
}

static void strike(tTpSeq * s, double offset, int frames, int note, int velocity, double length, const tTpTouch * touch) {   // and lets go by itself
    if (s->count > TSQ_EVENTS - (2 * TSQ_KEYS) - 2) {   // room is kept for what must be let go
        return;
    }

    for (int i = s->offs - 1; i >= 0; i--) {
        if (s->off[i].note == note) {   // struck again before its end
            if (s->off[i].left < offset) {
                put(s, s->off[i].left, frames, note, 0, NULL);
            }
            drop_off(s, i);
        }
    }

    if (s->offs == TSQ_KEYS) {
        put(s, offset, frames, s->off[0].note, 0, NULL);
        drop_off(s, 0);
    }
    put(s, offset, frames, note, velocity, touch);
    s->off[s->offs].note   = note;
    s->off[s->offs++].left = offset + length;
}

static void run_offs(tTpSeq * s, int frames) {
    for (int i = s->offs - 1; i >= 0; i--) {
        if (s->off[i].left < frames) {
            put(s, s->off[i].left, frames, s->off[i].note, 0, NULL);
            drop_off(s, i);
        } else {
            s->off[i].left -= frames;
        }
    }
}

void tsq_quiet(tTpSeq * s) {
    s->offs  = 0;
    s->keys  = 0;
    s->count = 0;
}

void tsq_choke(tTpSeq * s, int offset) {   // what is to be let go later still is: a hit may follow in this block
    s->keys = 0;

    if (s->count < TSQ_EVENTS) {
        s->event[s->count++] = (tTsqEvent){
            .offset = offset, .choke = true
        };
    }
}

static int rank(const tTsqEvent * e) {   // at one place: what is let go, a choke, then what is struck
    return e->choke ? 1 : (((e->velocity > 0) || (e->click > 0)) ? 2 : 0);
}

static int order(const void * a, const void * b) {
    const tTsqEvent * x = a, * y = b;

    return (x->offset != y->offset) ? x->offset - y->offset : rank(x) - rank(y);
}

void tsq_end(tTpSeq * s, int frames) {
    run_offs(s, frames);
    qsort(s->event, (size_t)s->count, sizeof(s->event[0]), order);
}

// ---- The pattern - notes §2 ------------------------------------------------------------------------------------

static void write_late(tTpSeq * s) {   // with the lock held
    if (!s->anyLate) {
        return;
    }

    for (int b = 0; b < TSQ_BEATS; b++) {
        for (int c = 0; c < TSQ_ALL; c++) {
            if (s->late[b][c]) {
                s->song.beats[b].hit[c] = s->mine.beats[b].hit[c];
            }
        }
    }

    for (int l = 0; l < TSQ_LISTS; l++) {
        if (s->lateList[l]) {
            s->song.lists[l] = s->mine.lists[l];
        }
    }

    memset(s->late, 0, sizeof(s->late));
    memset(s->lateList, 0, sizeof(s->lateList));
    s->anyLate = false;
}

static void take_changes(tTpSeq * s) {   // never waits for the editor
    if ((s->anyLate || (atomic_load(&s->changes) != s->seen)) && (pthread_mutex_trylock(&s->lock) == 0)) {
        write_late(s);

        if (atomic_load(&s->changes) != s->seen) {
            s->mine = s->song;
            s->seen = atomic_load(&s->changes);
        }
        pthread_mutex_unlock(&s->lock);
    }
}

static tTsqBeat * now(tTpSeq * s) {
    return &s->mine.beats[s->beat];
}

static double length_of(const tTsqBeat * b) {   // quarters
    return tsq_length_cells(b) / 12.0;
}

static void change(tTpSeq * s, int cell, const tTsqHit * h) {   // recorded or erased: ours at once, the shown one when it is free
    now(s)->hit[cell]      = *h;
    s->late[s->beat][cell] = s->anyLate = true;
}

static void run_span(tTpSeq * s, const tTsqBlock * b, const tTpTouch * live, double from, double to, double first, double step, int frames) {   // from, to: quarters
    double length = length_of(now(s));

    for (int c = 0; c < tsq_length_cells(now(s)); c++) {
        tTsqHit h  = now(s)->hit[c];

        if (h.velocity == 0) {
            continue;
        }
        double  at = s->origin + (tsq_tick(&h, c, b->swing) / (double)TSQ_TICKS);

        at += ceil((from - NEAR - at) / length) * length;

        if (at >= to - NEAR) {
            continue;
        }

        if (atomic_load(&s->erase)) {
            change(s, c, &(tTsqHit){0});
            continue;
        }

        if ((s->skip == c) && (at < s->skipTo)) {
            s->skip = -1;
            continue;
        }

        if (b->playback) {   // the sliders as they stand, and kept if it is recording
            bool moved = false;

            for (int i = 0; i < TP_FX; i++) {
                moved         = moved || ((live->fx[i] != 0) && (live->fx[i] != h.touch.fx[i]));
                h.touch.fx[i] = (live->fx[i] != 0) ? live->fx[i] : h.touch.fx[i];
            }

            if (moved && atomic_load(&s->record)) {
                change(s, c, &h);
            }
        }

        if (!b->mute) {
            strike(s, first + ((at - from) / step), frames, BASE + h.tune, h.velocity, h.length / 24.0 / step, &h.touch);
        }
    }
}

static void run_rolled(tTpSeq * s, const tTsqBlock * b, const tTpTouch * live, double from, double to, double first, double step, int frames) {   // notes §6
    double size = kTicks[(b->beatRollSize < eTsqOff) ? b->beatRollSize : eTsq32T] / (double)TSQ_TICKS;

    if (!b->beatRoll) {
        s->beatRolling = false;
        run_span(s, b, live, from, to, first, step, frames);
        return;
    }

    if (!s->beatRolling || (from < s->beatRollFrom)) {
        s->beatRolling  = true;
        s->beatRollFrom = s->origin + (floor(((from - s->origin) / size) + NEAR) * size);
    }

    for (double at = from; at < to - NEAR;) {
        double turns = floor(((at - s->beatRollFrom) / size) + NEAR) * size;
        double end   = fmin(to, s->beatRollFrom + turns + size);

        run_span(s, b, live, at - turns, end - turns, first + ((at - from) / step), step, frames);
        at = end;
    }
}

static void run_clicks(tTpSeq * s, const tTsqBlock * b, double from, double to, double first, double step, int frames) {
    double every = 4.0 / now(s)->unit;

    if (!b->click && !s->counting) {
        return;
    }

    for (double n = ceil((from - NEAR - s->origin) / every); s->origin + (n * every) < to - NEAR; n += 1.0) {
        if (s->count < TSQ_EVENTS) {
            s->event[s->count++] = (tTsqEvent){
                .offset = held_in(first + ((s->origin + (n * every) - from) / step), frames), .click = (fmod(n, now(s)->top) == 0.0) ? 2 : 1
            };
        }
    }
}

static void run_roll(tTpSeq * s, const tTsqBlock * b, double from, double to, double first, double step, int frames) {
    int    ticks = kTicks[b->quantize];

    if (!b->roll || (ticks == 0) || (s->keys == 0)) {
        return;
    }
    double every = ticks / (double)TSQ_TICKS;

    for (double at = ceil((from - NEAR) / every) * every; at < to - NEAR; at += every) {
        for (int i = 0; i < s->keys; i++) {
            tTsqKey k = s->key[i];

            if (fabs(at - k.from) < every * 0.25) {   // it has just been struck itself
                continue;
            }
            tsq_key(s, b, held_in(first + ((at - from) / step), frames), k.note, -((b->pressure > 0) ? b->pressure : k.velocity), &k.touch);
        }
    }
}

// ---- Which beat - notes §2, §5 ---------------------------------------------------------------------------------

static void go_to(tTpSeq * s, int beat, double origin) {
    if (beat != s->beat) {
        s->skip = -1;
    }
    s->beat   = beat;
    s->origin = origin;
}

static double next_change(const tTpSeq * s, const tTsqBlock * b, double from) {   // where another beat may come in, at or after from
    const tTsqBeat * n     = &s->mine.beats[s->beat];
    double           every = (b->beatAt == eTsqAtEnd) ? length_of(n) : (((b->beatAt == eTsqAtBar) || (s->listing >= 0)) ? tsq_bar_cells(n) / 12.0 : kAt[b->beatAt]);

    return s->origin + (ceil(((from - s->origin) / every) - NEAR) * every);
}

static void list_changed(tTpSeq * s, int list) {
    s->lateList[list] = s->anyLate = true;
}

static void end_list_step(tTpSeq * s, int list, double at) {   // notes §5: how long the last one played
    tTsqList * l = &s->mine.lists[list];

    if (l->count > 0) {
        double bars = ceil(((at - s->stepFrom) / (tsq_bar_cells(&s->mine.beats[l->beat[l->count - 1]]) / 12.0)) - 1e-3);

        l->bars[l->count - 1] = (uint8_t)fmin(TSQ_STEP_BARS, fmax(1.0, bars));
        list_changed(s, list);
    }
}

static void add_list_step(tTpSeq * s, int list, double at, bool first) {
    tTsqList * l = &s->mine.lists[list];

    if (first) {
        l->count = 0;
        l->loop  = 0;
    }

    if (l->count < TSQ_STEPS) {
        l->beat[l->count]   = (uint8_t)s->beat;
        l->bars[l->count++] = 1;
        s->stepFrom         = at;
        list_changed(s, list);
    }
}

static double choose(tTpSeq * s, const tTsqBlock * b, double from, double to) {   // sets the beat at from; how far it lasts, or from: nothing plays
    bool   records = s->listing >= 0;
    double begins, ends;

    if ((b->list >= 0) && !records && (s->mine.lists[b->list].count > 0) && (from >= -NEAR)) {
        if (!tsq_list_at(&s->mine, b->list, fmax(from, 0.0), &s->step, &begins, &ends)) {
            s->step = -1;
            return from;
        }
        go_to(s, s->mine.lists[b->list].beat[s->step], begins);
        return fmin(to, ends);
    }
    s->step = -1;

    if ((s->origin != 0.0) && !records) {   // out of a list: the song's own bars again
        s->origin = 0.0;
    }

    if (b->beat == s->beat) {
        return to;
    }
    double at      = next_change(s, b, from);

    if (at > from + NEAR) {
        return fmin(at, to);
    }

    if (records) {
        end_list_step(s, s->listing, from);
        go_to(s, b->beat, from);
        add_list_step(s, s->listing, from, false);
    } else {
        go_to(s, b->beat, 0.0);
    }
    return to;
}

static void run(tTpSeq * s, const tTsqBlock * b, const tTpTouch * live, double from, double to, double first, double step, int frames) {
    for (double at = from; at < to - NEAR;) {
        double end = choose(s, b, at, to), off = first + ((at - from) / step);

        if (end <= at) {
            break;
        }

        if ((at < -NEAR) && (end > 0.0)) {   // the count is over
            end = 0.0;
        }
        s->counting = at < -NEAR;
        run_clicks(s, b, at, end, off, step, frames);

        if (!s->counting) {
            run_rolled(s, b, live, at, end, off, step, frames);
        }
        at          = end;
    }

    run_roll(s, b, from, to, first, step, frames);
}

// ---- Playing and not -------------------------------------------------------------------------------------------

static void stop(tTpSeq * s, const tTsqBlock * b) {
    s->playing = s->counting = s->beatRolling = false;
    s->step    = -1;
    s->origin  = 0.0;
    s->beat    = b->beat;
    atomic_store(&s->record, false);
    atomic_store(&s->erase, false);
    atomic_store(&s->listRecord, false);

    for (int i = 0; i < s->offs; i++) {   // all let go at the next block's start
        s->off[i].left = 0.0;
    }
}

static void start(tTpSeq * s, const tTsqBlock * b) {
    s->beat   = b->beat;
    s->origin = 0.0;
}

static void follow_list_record(tTpSeq * s, const tTsqBlock * b, double at) {   // begun or ended, playing or not
    int list = (s->playing && atomic_load(&s->listRecord)) ? b->list : -1;

    if (list == s->listing) {
        return;
    }

    if (s->listing >= 0) {
        end_list_step(s, s->listing, at);
    }
    s->listing = list;

    if (list >= 0) {
        double bar = tsq_bar_cells(now(s)) / 12.0;

        add_list_step(s, list, s->origin + (floor(((fmax(at, 0.0) - s->origin) / bar) + NEAR) * bar), true);
    }
}

static void transport(tTpSeq * s, const tTsqBlock * b) {
    int  ask = atomic_exchange(&s->play, 0);
    bool was = s->playing, host = b->hostPlays && b->hostKnows;

    if (host) {
        if (!s->hostWas) {
            s->playing = s->playing || b->sync;
        }
        s->playing = (ask == 1) || (s->playing && (ask != 2));

        if (ask == 2) {
            stop(s, b);
        } else if (s->playing && !was) {
            start(s, b);
        }
    } else {
        if (s->hostWas && b->sync) {
            stop(s, b);
        }

        if (ask == 1) {
            bool counts = (b->countIn == eTsqCountOn) || ((b->countIn == eTsqCountRecord) && atomic_load(&s->record));

            s->playing = true;
            start(s, b);
            s->place   = counts ? -tsq_bar_cells(now(s)) / 12.0 : 0.0;
        } else if (ask == 2) {
            stop(s, b);
        }
    }
    s->hostWas = host;
}

static void show(tTpSeq * s, double place) {
    double around = fmod(place - s->origin, length_of(now(s)));

    atomic_store(&s->running, s->playing);
    atomic_store(&s->shownBeat, s->beat);
    atomic_store(&s->shownStep, s->step);
    atomic_store(&s->shownCell, (!s->playing || s->counting) ? -1 : (int)(((around < 0.0) ? around + length_of(now(s)) : around) * 12.0));
}

void tsq_block(tTpSeq * s, const tTsqBlock * b, const tTpTouch * live, int frames) {
    double step = b->tempo / 60.0 / b->rate, long_ = frames * step;

    s->count = 0;
    take_changes(s);
    transport(s, b);
    follow_list_record(s, b, (s->hostWas && s->playing) ? b->at : s->place);
    double from = s->place, first = 0.0;

    if (s->hostWas) {
        if (fabs(b->at - s->place) > CLOSE) {      // it has moved
            from           = b->at - (0.5 * step); // a hit just where it starts is not to be lost to rounding
            s->skip        = -1;
            s->beatRolling = false;
        }
        first = (from - b->at) / step;
    }
    s->began = !s->playing ? s->rollAt : (s->hostWas ? b->at : from);
    double end = s->hostWas ? b->at + long_ : from + long_;

    if (!s->playing) {
        run_roll(s, b, s->rollAt, s->rollAt + long_, 0.0, step, frames);
        s->rollAt += long_;
        s->place   = s->hostWas ? end : 0.0;
        s->beat    = b->beat;
        show(s, 0.0);
        return;
    }

    if (s->hostWas && (b->loopTo > b->loopFrom) && (from < b->loopTo) && (end > b->loopTo)) {   // the host goes round inside the block
        double turn = (b->loopTo - from) / step;

        run(s, b, live, from, b->loopTo, first, step, frames);
        end            = b->loopFrom + (end - b->loopTo);
        from           = b->loopFrom;
        first         += turn;
        s->skip        = -1;
        s->beatRolling = false;
    }
    run(s, b, live, from, end, first, step, frames);
    s->place = fmax(from, end);

    if (!s->hostWas && (b->list >= 0) && (s->step < 0) && (s->listing < 0) && (s->mine.lists[b->list].count > 0) && (s->place > 0.0)) {
        stop(s, b);   // the list has ended
    }
    show(s, s->place);
}

// ---- What is played --------------------------------------------------------------------------------------------

static int record(tTpSeq * s, const tTsqBlock * b, double at, int note, int velocity, int length, const tTpTouch * touch) {
    int     ticks = kTicks[b->quantize], all = (tsq_length_cells(now(s)) * TSQ_TICKS) / 12;
    double  tick = fmax(0.0, at - s->origin) * TSQ_TICKS;
    bool    half;
    int     shift;
    int     to   = (int)lround((ticks > 0) ? floor((tick / ticks) + 0.5) * ticks : tick);
    int     cell = tsq_cell(to % all, &half, &shift) % tsq_length_cells(now(s));
    int     tune = note - BASE;
    tTsqHit h    = {
        (uint8_t)velocity, (uint8_t)length, (int8_t)((tune < -TSQ_TUNE) ? -TSQ_TUNE : (tune > TSQ_TUNE) ? TSQ_TUNE : tune), (int8_t)shift, half, *touch
    };

    change(s, cell, &h);

    if (to >= tick) {   // still to come this time round
        s->skip   = cell;
        s->skipTo = at + (ticks / (double)TSQ_TICKS) + 0.5;
    }
    return cell;
}

static void key_up(tTpSeq * s, double at, int note) {
    for (int i = s->keys - 1; i >= 0; i--) {
        tTsqKey * k = &s->key[i];

        if (k->note != note) {
            continue;
        }

        if ((k->cell >= 0) && (k->beat == s->beat) && s->playing && (at > k->from) && (now(s)->hit[k->cell].velocity > 0)) {
            tTsqHit h = now(s)->hit[k->cell];

            h.length = (uint8_t)fmin(255.0, fmax(1.0, lround((at - k->from) * 24.0)));
            change(s, k->cell, &h);
        }
        *k = s->key[--s->keys];
    }
}

static void end_roll(tTpSeq * s, int offset, int note) {   // what it had ready for the rest of the block
    int to = 0;

    for (int i = 0; i < s->count; i++) {
        if (!s->event[i].rolled || (s->event[i].note != note) || (s->event[i].offset < offset)) {
            s->event[to++] = s->event[i];
        }
    }

    s->count = to;

    for (int i = s->offs - 1; i >= 0; i--) {
        if (s->off[i].note == note) {
            drop_off(s, i);
        }
    }
}

void tsq_key(tTpSeq * s, const tTsqBlock * b, int offset, int note, int velocity, const tTpTouch * touch) {   // velocity below 0: the roll's
    bool   rolled = velocity < 0, taken = s->playing && !s->counting && atomic_load(&s->record);
    int    hard = abs(velocity), cell = -1;
    double step = b->tempo / 60.0 / b->rate;
    double at   = s->began + (offset * step);

    if (velocity == 0) {
        key_up(s, at, note);
        end_roll(s, offset, note);
        put(s, offset, offset + 1, note, 0, NULL);
        return;
    }

    if (taken) {
        cell = record(s, b, at, note, hard, rolled ? kTicks[b->quantize] / 8 : TSQ_LENGTH, touch);
    }

    if (rolled) {
        strike(s, offset, offset + 1, note, hard, kTicks[b->quantize] / (double)TSQ_TICKS / 2.0 / step, touch);
        s->event[(s->count > 0) ? s->count - 1 : 0].rolled = true;
        return;
    }
    key_up(s, at, note);

    if (s->keys < TSQ_KEYS) {
        s->key[s->keys++] = (tTsqKey){
            note, hard, cell, s->beat, at, *touch
        };
    }
    put(s, offset, offset + 1, note, hard, touch);
}
