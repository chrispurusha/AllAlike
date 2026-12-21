/*
 * 101Alike - the arpeggio: the keys held, played in turn on the host's beat.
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
// Notes: Docs/code-notes/a101Arp.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "a101Arp.h"

#define SAMPLE_SLOP      (1e-6)  // notes §3: a step this close to a sample's start is on that sample
#define DEFAULT_TEMPO    (120.0)

const char *const   kArpModeNames[eArpModes] = {"Off", "Up", "Up&Down", "Down"};
const char *const   kArpRateNames[eArpRates] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
const char *const   kScatterNames[eScatters] = {"Off", "Rests", "Octaves", "Ratchet", "Accents", "Long"};

static const int    kScatterOrder[8]         = {6, 2, 7, 3, 5, 1, 4, 0};   // notes §5: the steps of eight it takes first

static const double kRateBeats[eArpRates]    = {1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125};

void arp_init(tArp * a) {
    memset(a, 0, sizeof(*a));
    a->startEv  = -1;
    a->tempo    = DEFAULT_TEMPO;
    a->beats    = 0.25;
    a->retrigAt = INFINITY;
    a->octaves  = 1;
}

void arp_shape(tArp * a, int octaves, int scatter, double depth) {
    a->octaves      = (octaves == 2) ? 2 : 1;
    a->scatter      = ((scatter < 0) || (scatter >= eScatters)) ? eScatterOff : scatter;
    a->scatterSteps = (int)lround(fmin(fmax(depth, 0.0), 1.0) * 8.0);
}

static bool scattered(const tArp * a, int step) {   // notes §5
    for (int r = 0; r < a->scatterSteps; r++) {
        if (kScatterOrder[r] == step % 8) {
            return a->scatter != eScatterOff;
        }
    }

    return false;
}

static void emit(tArp * a, uint32_t at, uint8_t note, uint8_t velocity, bool on) {
    if (a->evCount < ARP_EVENTS) {
        a->ev[a->evCount++] = (tArpEvent){
            at, note, velocity, on
        };
    }
}

static void remove_key(tArp * a, int i) {
    memmove(&a->key[i], &a->key[i + 1], (size_t)(a->keyCount - i - 1));
    memmove(&a->vel[i], &a->vel[i + 1], (size_t)(a->keyCount - i - 1));
    memmove(&a->down[i], &a->down[i + 1], (size_t)(a->keyCount - i - 1) * sizeof(bool));
    a->keyCount--;
}

static int ordered(const tArp * a, int step, uint8_t * note) {   // notes §1: the key index the step plays, and its note
    int     n = a->keyCount, pos, nth, lower = 0;
    uint8_t sorted[ARP_KEYS];

    for (int i = 0; i < n; i++) {   // the keys low to high
        int j = i;

        while ((j > 0) && (sorted[j - 1] > a->key[i])) {
            sorted[j] = sorted[j - 1];
            j--;
        }
        sorted[j] = a->key[i];
    }

    int     keys = n;

    n *= a->octaves;   // notes §1: two octaves, the keys and then the keys an octave up

    switch (a->mode) {
        case eArpDown:
            nth = n - 1 - (step % n);
            break;

        case eArpUpDown:
            pos = (n < 2) ? 0 : step % (2 * n - 2);
            nth = (pos < n) ? pos : 2 * n - 2 - pos;
            break;

        default:
            nth = step % n;
            break;
    }

    for (int i = 0; i < keys; i++) {
        if (a->key[i] == sorted[nth % keys]) {
            lower = i;
        }
    }

    *note = (uint8_t)((sorted[nth % keys] + 12 * (nth / keys) > 127) ? sorted[nth % keys] : sorted[nth % keys] + 12 * (nth / keys));
    return lower;
}

static void play_step(tArp * a, uint32_t at, double ppq) {
    uint8_t note;
    bool    sc  = scattered(a, a->step);
    int     k   = ordered(a, a->step++, &note);
    uint8_t vel = (sc && (a->scatter == eScatterAccents)) ? 127 : a->vel[k];

    if (a->sounding) {
        emit(a, at, a->note, 0, false);
        a->sounding = false;
    }
    a->nextAt   = ppq + a->beats;
    a->retrigAt = INFINITY;

    if (sc && (a->scatter == eScatterRests)) {   // notes §5: the order moves on, nothing sounds
        return;
    }
    a->note     = (sc && (a->scatter == eScatterOctaves) && (note <= 115)) ? note + 12 : note;
    a->sounding = true;
    emit(a, at, a->note, vel, true);
    a->offAt    = ppq + a->beats / 2.0;   // notes §2: half the step

    if (sc && (a->scatter == eScatterRatchet)) {   // notes §5: twice in the step
        a->offAt     = ppq + a->beats / 4.0;
        a->retrigAt  = ppq + a->beats / 2.0;
        a->retrigVel = vel;
    } else if (sc && (a->scatter == eScatterLong)) {
        a->offAt = ppq + a->beats * 0.95;
    }
}

static double ppq_at(const tArp * a, uint32_t sample) {
    int i = (a->segCount > 1) && (sample >= a->segFrom[1]) ? 1 : 0;

    return a->segPpq[i] + (sample - a->segFrom[i]) * a->bps;
}

static void align(tArp * a, double ppq, double was) {   // notes §3: the clock jumped from was to ppq
    a->nextAt   = ceil(ppq / a->beats - SAMPLE_SLOP) * a->beats;
    a->retrigAt = INFINITY;

    if (a->sounding) {
        a->offAt = ppq + fmax(0.0, a->offAt - was);
    }
}

static void span(tArp * a, uint32_t from, uint32_t to, double p) {
    if (a->bps <= 0.0) {
        return;
    }

    for ( ; ;) {   // notes §5: the next of a step, a note's end and a ratchet's second note
        bool     keys = (a->keyCount > 0) && (a->mode != eArpOff);
        double   tStep = keys ? a->nextAt : INFINITY, tOff = a->sounding ? a->offAt : INFINITY;
        double   tRe  = (keys && !a->sounding) ? a->retrigAt : INFINITY;
        double   t    = fmin(tStep, fmin(tOff, tRe));

        if (isinf(t)) {
            return;
        }
        double   n    = ceil((t - p) / a->bps - SAMPLE_SLOP);
        uint32_t s    = (n <= 0.0) ? from : from + (uint32_t)n;

        if (s >= to) {
            return;
        }

        if ((tStep <= tOff) && (tStep <= tRe)) {
            play_step(a, s, t);
        } else if (tOff <= tRe) {
            emit(a, s, a->note, 0, false);
            a->sounding = false;
        } else {
            a->sounding = true;
            a->retrigAt = INFINITY;
            a->offAt    = t + a->beats / 4.0;
            emit(a, s, a->note, a->retrigVel, true);
        }
    }
}

static void run_to(tArp * a, uint32_t sample) {
    while (a->cursor < sample) {
        bool     second = (a->segCount > 1) && (a->cursor >= a->segFrom[1]);
        uint32_t end    = (!second && (a->segCount > 1) && (a->segFrom[1] < sample)) ? a->segFrom[1] : sample;

        if (second && (a->cursor == a->segFrom[1])) {   // the host's loop wraps here
            align(a, a->segPpq[1], a->segPpq[0] + (a->segFrom[1] - a->segFrom[0]) * a->bps);
        }
        span(a, a->cursor, end, ppq_at(a, a->cursor));
        a->cursor = end;
    }
}

static void start(tArp * a, uint32_t sample, bool host) {   // notes §2: the first note at once
    double p = ppq_at(a, sample);

    a->step    = 0;
    play_step(a, sample, p);
    a->startAt = sample;
    a->startEv = a->evCount - 1;

    if (host) {   // the rest on the host's grid
        a->nextAt = (floor(p / a->beats + SAMPLE_SLOP) + 1.0) * a->beats;
        a->offAt  = fmin(a->offAt, a->nextAt);
    }
}

void arp_begin(tArp * a, int mode, int rate, bool hold, const tSynthLibTransport * tr, double sampleRate, uint32_t frames) {
    bool   host   = (tr != NULL) && tr->valid && tr->playing && tr->musicTimeValid;
    double beats  = kRateBeats[((rate < 0) || (rate >= eArpRates)) ? eArpRate16 : rate];
    bool   wasOff = (a->mode == eArpOff);

    if ((tr != NULL) && tr->valid && tr->tempoValid && (tr->tempo > 0.0)) {
        a->tempo = tr->tempo;
    }
    a->bps        = a->tempo / 60.0 / ((sampleRate > 0.0) ? sampleRate : 48000.0);
    a->evCount    = 0;
    a->cursor     = 0;
    a->startEv    = -1;
    a->segCount   = 1;
    a->segFrom[0] = 0;
    a->mode       = mode;

    if (a->hold && !hold) {   // the keys let go while it held them go now
        for (int i = a->keyCount - 1; i >= 0; i--) {
            if (!a->down[i]) {
                remove_key(a, i);
            }
        }
    }
    a->hold       = hold;

    if (host) {
        double p0   = tr->projectTimeMusic;
        bool   jump = !a->hostWas || (fabs(p0 - a->expect) > 1.5 * a->bps) || (beats != a->beats);

        a->beats     = beats;
        a->segPpq[0] = p0;

        if (jump) {
            align(a, p0, a->expect);
        }

        if (  tr->cycleActive && tr->cycleValid && (tr->cycleEndMusic > tr->cycleStartMusic) && (p0 < tr->cycleEndMusic)
           && (p0 + frames * a->bps > tr->cycleEndMusic)) {
            double n = ceil((tr->cycleEndMusic - p0) / a->bps - SAMPLE_SLOP);

            if ((n > 0.0) && (n < frames)) {
                a->segFrom[1] = (uint32_t)n;
                a->segPpq[1]  = tr->cycleStartMusic + (p0 + n * a->bps - tr->cycleEndMusic);
                a->segCount   = 2;
            }
        }
    } else {   // its own clock, on from where it was
        a->segPpq[0] = a->expect;

        if (beats != a->beats) {
            a->nextAt = a->expect + fmin(beats, fmax(0.0, a->nextAt - a->expect));
            a->beats  = beats;
        }
    }
    a->hostWas = host;
    a->expect  = a->segPpq[a->segCount - 1] + (frames - a->segFrom[a->segCount - 1]) * a->bps;

    if ((mode == eArpOff) || (a->keyCount == 0)) {
        if (a->sounding) {
            emit(a, 0, a->note, 0, false);
            a->sounding = false;
        }
    } else if (wasOff && !a->sounding) {
        start(a, 0, host);
    }
}

void arp_key(tArp * a, uint8_t note, uint8_t velocity, bool on, uint32_t sample) {
    run_to(a, sample);

    if (on) {
        bool anyDown = false;

        for (int i = 0; i < a->keyCount; i++) {
            anyDown = anyDown || a->down[i];
        }

        if (a->hold && !anyDown) {   // notes §4: a new chord after letting go replaces the held one
            a->keyCount = 0;
        }

        for (int i = 0; i < a->keyCount; i++) {
            if (a->key[i] == note) {
                remove_key(a, i);
                break;
            }
        }

        if (a->keyCount == ARP_KEYS) {
            remove_key(a, 0);
        }
        a->key[a->keyCount]  = note;
        a->vel[a->keyCount]  = velocity;
        a->down[a->keyCount] = true;
        a->keyCount++;

        if ((a->mode != eArpOff) && (a->keyCount == 1)) {
            start(a, sample, a->hostWas);
        } else if ((a->startEv >= 0) && (a->startAt == sample) && a->ev[a->startEv].on) {   // notes §2: a chord's keys on one sample
            uint8_t note;
            int     k = ordered(a, 0, &note);

            a->ev[a->startEv].note     = note;
            a->ev[a->startEv].velocity = a->vel[k];
            a->note                    = note;
        }
        return;
    }

    for (int i = 0; i < a->keyCount; i++) {
        if (a->key[i] == note) {
            if (a->hold) {
                a->down[i] = false;
            } else {
                remove_key(a, i);
            }
            break;
        }
    }

    if ((a->keyCount == 0) && a->sounding) {
        emit(a, sample, a->note, 0, false);
        a->sounding = false;
    }
}

void arp_end(tArp * a, uint32_t frames) {
    run_to(a, frames);
}

void arp_reset(tArp * a) {
    a->retrigAt = INFINITY;
    a->keyCount = 0;
    a->sounding = false;
    a->evCount  = 0;
}
