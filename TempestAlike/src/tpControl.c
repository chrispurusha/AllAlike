/*
 * TempestAlike - one voice's control: envelopes, LFOs, modulation and pitch, a step at a time.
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
// Notes: Docs/code-notes/tpControl.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "tpControl.h"

#define STRIKE_S         (0.0005)     // from the note to its envelopes
#define QUIET            (3e-5)       // -90 dB: an envelope has ended
#define TIME_REACH       (128.0)      // steps of a time or an LFO's rate a full modulation moves
#define PITCH_REACH      (64.0)       // semitones, the same
#define SAMPLE_REACH     (24.0)       // semitones a sample's pitch is moved, at most
#define ASKED_EVERY_S    (0.0125)
#define CUTOFF_S         (0.025)      // a turned knob arrives in this
#define HIGHPASS_S       (0.004)
#define PLAYED_S         (0.0064)
#define SLOP_TURN_S      (51.0)       // the walk comes round
#define CLOCKED          (163)        // from here up an LFO's rate is a part of a beat
#define PITCHED          (90)         // and from here a note

static double limit(double x, double low, double high) {
    return fmin(high, fmax(low, x));
}

// ---- The settings' laws, fitted - notes §2 ----------------------------------------------------------------------

static double softened(double x) {   // 0 to the left, x to the right
    return log1p(exp(x));
}

double tpc_decay_seconds(double v) {
    return 0.0001 + (3.6e-5 * pow(v, 1.914)) + (6.9e-5 * expm1(fmin(v, 118.0) / 11.88));
}

double tpc_attack_seconds(double v) {
    return TP_TOPPED_TAUS * tpc_decay_seconds(v);
}

double tpc_release_seconds(double v) {
    return (v >= 124.0) ? -1.0 : 0.0002 + (6.17e-5 * pow(v, 1.974)) + (5.2e-6 * expm1(v / 8.752));
}

double tpc_delay_seconds(int v) {
    return (v == 0) ? 0.0 : (0.0042 * v) + (0.32 * softened((v - 64.5) / 4.6));
}

double tpc_peak_seconds(int v) {
    return 0.001 + (0.00118 * v) + (0.371 * softened((v - 65.8) / 9.23));
}

double tpc_lfo_hz(double v, double tempo) {
    static const double kBeats[16] = {32.0, 16.0, 8.0, 6.0, 4.0, 3.0, 2.0, 1.5, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625};

    if (v >= CLOCKED) {
        return tempo / 60.0 / kBeats[(int)limit(v - CLOCKED, 0.0, 15.0)];
    }

    if (v >= PITCHED) {
        return 440.0 * exp2((v - 159.0) / 12.0);
    }
    return 0.0333 + (0.00077 * pow(v, 2.045));
}

double tpc_cutoff_octaves(double v) {   // notes §3
    double note = (0.9796 * v) - 5.7 + (2.97 * exp((fmin(v, 170.0) - 150.0) / 13.0));

    return log2(440.0) + ((note - 69.0) / 12.0);
}

static double highpass_place(double v) {   // 0..1 along the control
    return fmin(1.0, (0.00147 * v) + (0.0863 * (softened((v - 51.0) / 8.155) - 0.0019)));
}

static double highpass_at(double place) {
    return 19.0 + (15070.0 * place * place / (place + 0.0458));
}

double tpc_highpass_hz(double v) {
    return highpass_at(highpass_place(v));
}

static double hardness(int velocity) {
    double x = velocity / 127.0;

    return (x * x) + (0.5 * x * fmax(0.0, 1.0 - (x / 0.48)));   // a square, and more than that for the lightest
}

static double glide_seconds(int v) {   // for 32 semitones
    double x = v / 127.0;

    return exp(-4.767 + (x * (11.535 + (x * (-20.373 + (x * 14.061))))));
}

// ---- Things on their way ----------------------------------------------------------------------------------------

static void send(tTpMove * m, double target, double seconds) {
    m->target = target;
    m->step   = fabs(target - m->now) * TP_STEP_S / fmax(seconds, TP_STEP_S);
}

static void put(tTpMove * m, double at) {
    *m = (tTpMove){
        at, at, 0.0
    };
}

static void move(tTpMove * m) {
    if (m->now != m->target) {
        double away = m->target - m->now;

        m->now = (fabs(away) <= m->step) ? m->target : m->now + copysign(m->step, away);
    }
}

// ---- Modulation - notes §4 -------------------------------------------------------------------------------------

typedef struct {
    uint8_t first, count;
} tGroup;

static tGroup group(int where) {   // some destinations stand for all of their kind
    switch (where) {
        case eTpToAllPitch:      return (tGroup){
                eTpToPitch1, 4
            };

        case eTpToWidth2 + 1:    return (tGroup){
                eTpToWidth1, 2
            };

        case eTpToLfoRate + 2:   return (tGroup){
                eTpToLfoRate, 2
            };

        case eTpToLfoAmount + 2: return (tGroup){
                eTpToLfoAmount, 2
            };

        case eTpToEnvAmount + 5: return (tGroup){
                eTpToEnvAmount, TP_ENVELOPES
            };

        case eTpToAttack + 5:    return (tGroup){
                eTpToAttack, TP_ENVELOPES
            };

        case eTpToDecay + 5:     return (tGroup){
                eTpToDecay, TP_ENVELOPES
            };

        case eTpToRelease + 5:   return (tGroup){
                eTpToRelease, TP_ENVELOPES
            };

        default:                 return (tGroup){
                (uint8_t)where, ((where > 0) && (where < TP_SUMS)) ? 1 : 0
            };
    }
}

static void to(tTpControl * c, int where, double amount) {
    tGroup g = group(where);

    for (int i = 0; i < g.count; i++) {
        c->next[g.first + i] += amount;
    }
}

static bool pitched(int where) {   // fast sources reach pitch more gently
    return (where >= eTpToPitch1) && (where <= eTpToAllPitch);
}

static double draw(tTpControl * c) {   // -1..1, xorshift
    c->random ^= c->random << 13;
    c->random ^= c->random >> 17;
    c->random ^= c->random << 5;
    return (int32_t)c->random * (1.0 / 2147483648.0);
}

enum {                                 // where a slot takes it from
    eFromEnvelope = 1,
    eFromLfo      = 6,
    eFromVelocity = 8,
    eFromNote,
    eFromNoise,
    eFromRandom,
    eFromPlayed
};

static double source(tTpControl * c, int from, int where) {
    if (from >= eFromPlayed) {
        return (from < eFromPlayed + eTpPlayed) ? c->played[from - eFromPlayed].now : 0.0;
    }

    if (from >= eFromVelocity) {
        switch (from) {
            case eFromVelocity: return c->hardness;

            case eFromNote:     return c->note / 128.0;

            case eFromNoise:    return pitched(where) ? draw(c) / 8.0 : draw(c);

            default:            return c->struckRandom;
        }
    }
    return (from >= eFromLfo) ? c->lfo[from - eFromLfo].out : c->envelope[from - eFromEnvelope].level;
}

static void run_slots(tTpControl * c) {
    for (int i = 0; i < TP_SLOTS; i++) {
        const uint8_t * v = &c->value[eTpSlots + (3 * i)];

        if ((v[0] > 0) && (v[1] > 0) && (v[2] > 0)) {
            to(c, v[2], source(c, v[0], v[2]) * (((v[1] - 127) / 128.0) + c->sum[eTpToSlot + i]));
        }
    }
}

static void run_touch(tTpControl * c) {   // notes §8
    for (int i = 0; i < TP_FX; i++) {
        if (c->touch.fx[i] != 0) {
            to(c, c->fxTo[i], (c->touch.fx[i] / 64.0) * ((c->fxAmount[i] - 127) / 128.0));
        }
    }
}

// ---- The LFOs ---------------------------------------------------------------------------------------------------

static const int kLfo[2] = {eTpLfo1, eTpLfo2};

static double lfo_shape(const tTpLfo * l, int shape) {
    switch (shape) {
        case 0:  return 0.5 - fabs((2.0 * l->phase) - 1.0);

        case 1:  return 1.0 - l->phase;

        case 2:  return l->phase;

        case 3:  return (l->phase >= 0.5) ? 1.0 : 0.0;

        default: return l->held;
    }
}

static void run_lfo(tTpControl * c, int i) {
    tTpLfo *        l    = &c->lfo[i];
    const uint8_t * v    = &c->value[kLfo[i]];
    double          rate = v[0];

    if (rate < CLOCKED) {
        rate = limit(rate + (c->sum[eTpToLfoRate + i] * TIME_REACH), 0.0, CLOCKED - 1.0);
    }
    l->phase  += tpc_lfo_hz(rate, c->tempo) * TP_STEP_S;

    if (l->restart || (l->phase >= 1.0)) {
        l->phase = l->restart ? 0.0 : l->phase - floor(l->phase);
        l->held  = draw(c);
    }
    l->restart = false;
    l->out     = lfo_shape(l, v[1]);
    to(c, v[3], l->out * ((v[2] / 128.0) + c->sum[eTpToLfoAmount + i]) * (pitched(v[3]) ? 0.25 : 1.0));
}

// ---- The envelopes - notes §6 -----------------------------------------------------------------------------------

enum {
    eDelay,
    eAttack,
    eDecay,
    eSustain,
    eRelease
};

static int setting(const tTpControl * c, int i, int which) {
    static const uint8_t kFirst[TP_ENVELOPES] = {eTpPitchEnv, eTpFilterEnv, eTpAmpEnv, eTpAux1Env, eTpAux2Env};

    if (c->touch.reverse && ((which == eAttack) || (which == eDecay))) {   // notes §8
        which = eAttack + eDecay - which;
    }
    return c->value[kFirst[i] + which];
}

static double moved_time(const tTpControl * c, int i, int which, int sums) {
    return limit(setting(c, i, which) - (c->sum[sums + i] * TIME_REACH), 0.0, 127.0);
}

static void approach(tTpEnvelope * e, double target, double tau) {   // the share of the way is kept while the time stands
    if (tau != e->tau) {
        e->tau  = tau;
        e->fall = exp(-TP_STEP_S / tau);
    }
    e->level = target + ((e->level - target) * e->fall);
}

static bool sustains(const tTpControl * c) {
    return c->value[eTpEnvMode] > 0;
}

static void rise(tTpControl * c, int i) {
    tTpEnvelope * e = &c->envelope[i];

    if (setting(c, i, eAttack) > 0) {
        e->stage = eTpRising;
    } else {
        e->level = 1.0;
        e->stage = eTpHolding;
        e->left  = tpc_peak_seconds(c->value[eTpPeaks + i]);
    }
}

static void begin(tTpControl * c, int i) {   // from wherever it is
    tTpEnvelope * e = &c->envelope[i];

    e->left = tpc_delay_seconds(setting(c, i, eDelay));

    if (e->left > 0.0) {
        e->stage = eTpWaiting;
    } else {
        rise(c, i);
    }
}

static void run_envelope(tTpControl * c, int i) {
    tTpEnvelope * e = &c->envelope[i];

    if (c->silence > 0.0) {
        e->level = fmax(0.0, e->level - (c->silence * TP_STEP_S / TP_STEAL_S));
        e->stage = (e->level > 0.0) ? eTpLetGo : eTpResting;
        return;
    }

    switch (e->stage) {
        case eTpResting: break;

        case eTpWaiting:
            e->left -= TP_STEP_S;

            if (e->left <= 0.0) {
                rise(c, i);
            }
            break;

        case eTpRising:
            approach(e, TP_TOPPED, tpc_decay_seconds(moved_time(c, i, eAttack, eTpToAttack)));

            if (e->level >= 1.0) {
                e->level = 1.0;
                e->stage = eTpHolding;
                e->left  = tpc_peak_seconds(c->value[eTpPeaks + i]);
            }
            break;

        case eTpHolding:
            e->left -= TP_STEP_S;
            e->stage = (e->left <= 0.0) ? eTpFalling : eTpHolding;
            break;

        case eTpFalling:   // and stays at the sustain, wherever that goes
        {
            double floor = sustains(c) ? setting(c, i, eSustain) / 128.0 : 0.0;

            approach(e, floor, tpc_decay_seconds(moved_time(c, i, eDecay, eTpToDecay)));

            if (!sustains(c) && (e->level < QUIET)) {
                e->level = 0.0;
                e->stage = eTpResting;
            }
            break;
        }

        case eTpLetGo:
        {
            double tau = tpc_release_seconds(moved_time(c, i, eRelease, eTpToRelease));

            if (tau > 0.0) {
                approach(e, 0.0, tau);
            }

            if (e->level < QUIET) {
                e->level = 0.0;
                e->stage = eTpResting;
            }
            break;
        }
    }
}

static void run_envelopes(tTpControl * c) {
    bool sounding = false;

    for (int i = 0; i < TP_ENVELOPES; i++) {
        run_envelope(c, i);
        sounding = sounding || (c->envelope[i].stage != eTpResting);
    }

    if (!sustains(c) && !sounding) {   // a hit is over by itself
        c->gate = false;
    }
}

static double sent(const tTpControl * c, int i, double amount, int velocityAmount) {   // an envelope at its destination
    return c->envelope[i].level * (amount + c->sum[eTpToEnvAmount + i] + (c->hardness * velocityAmount / 128.0));
}

static double both_ways(int v) {
    return (v - 127) / 128.0;
}

static void send_envelopes(tTpControl * c) {   // the filter's and the amplifier's have places of their own
    static const uint8_t kSent[3][2] = {{0, eTpPitchDest}, {3, eTpAux1Dest}, {4, eTpAux2Dest}};

    for (int i = 0; i < 3; i++) {
        const uint8_t * v = &c->value[kSent[i][1]];

        to(c, v[0], sent(c, kSent[i][0], both_ways(v[1]), v[2]));
    }
}

// ---- Pitch - notes §5 --------------------------------------------------------------------------------------------

static double slop(int setting, double at) {   // semitones: a walk of our own, three waves that close after a turn
    double turn = at * 2.0 * M_PI / SLOP_TURN_S;

    return setting * ((0.55 * sin((2.0 * turn) + setting)) + (0.45 * sin((5.0 * turn) + (2.4 * setting))) + (0.25 * sin((9.0 * turn) + (4.1 * setting)))) / 256.0;
}

static double tuned_by(const tTpControl * c, int fine) {   // the fine tuning and the bend, semitones
    return ((fine - 50) / 100.0) + (c->played[eTpBend].now * c->value[eTpBendRange]);
}

static void run_pitch(tTpControl * c, int i) {
    const uint8_t * v    = &c->value[(i == 0) ? eTpFreq1 : eTpFreq2];
    double          note = v[eTpFreq1];

    if (v[eTpKey1] > 0) {
        note += c->glide[i].now - 36.0;
        note += (note < 0.0) ? 12.0 * ceil(-note / 12.0) : 0.0;   // too low to play: the same note, octaves up
    }
    note          = fmin(note, 120.0) + tuned_by(c, v[eTpFine1]) + slop(c->value[eTpSlop], c->slopAt[i]) + (c->sum[eTpToPitch1 + i] * PITCH_REACH);
    c->out.hz[i]  = 440.0 * exp2((limit(note, 0.0, 120.0) - 69.0) / 12.0);
    c->slopAt[i] += TP_STEP_S;
}

static void run_sample(tTpControl * c, int i) {
    const uint8_t * v = &c->value[(i == 0) ? eTpFreq3 : eTpFreq4];

    c->ask[i]      -= TP_STEP_S;

    if (c->ask[i] <= 0.0) {
        c->ask[i]     += ASKED_EVERY_S;
        c->asked[i][0] = c->sum[eTpToPitch3 + i] * PITCH_REACH;
        c->asked[i][1] = c->sum[eTpToLevel3 + i];
    }
    c->out.pitch[i] = ((v[eTpKey3 - eTpFreq3] > 0) ? c->glide[2 + i].now : 60.0) + v[0] - 64.0 + limit(tuned_by(c, v[1]) + c->asked[i][0], -SAMPLE_REACH, SAMPLE_REACH);
    c->out.level[i] = limit((c->value[eTpLevel3 + i] / 127.0) + c->asked[i][1], 0.0, 1.0);
}

// ---- What the analogue parts are told - notes §7 -----------------------------------------------------------------

static double width(int shape, double by) {   // the last of the pulse's hundred steps shuts it
    double step = fmax(0.0, shape - 4.0);

    return limit((step / 100.0) + (fmax(0.0, step - 89.0) / 1000.0) + by, 0.0, 1.0);
}

static double level(const tTpControl * c, int id, int sum) {
    return limit((c->value[id] / 128.0) + c->sum[sum], 0.0, 1.0);
}

static void hand_over(tTpControl * c) {
    const uint8_t * v    = c->value;
    double          open = c->cutoff.now + (TP_CUTOFFS * (c->sum[eTpToCutoff] + sent(c, 1, both_ways(v[eTpFilterAmount]), v[eTpFilterVelocity])));

    c->out.cutoff    = tpc_cutoff_octaves(limit(open, -52.0, 185.0));
    c->out.highpass  = highpass_at(limit(c->highpass.now + c->sum[eTpToHighpass], 0.0, 1.0));
    c->out.vca       = limit((v[eTpVcaLevel] / 128.0) + sent(c, 2, v[eTpAmpAmount] / 128.0, v[eTpAmpVelocity]) + c->sum[eTpToVca], 0.0, 1.0) * (v[eTpVolume] + 1) / 128.0;
    c->out.mix       = limit((v[eTpMix] == 0) ? 1.0 - c->sum[eTpToMix] : ((127 - v[eTpMix]) / 128.0) - c->sum[eTpToMix], 0.0, 1.0);
    c->out.sub       = level(c, eTpSub, eTpToSub);
    c->out.resonance = level(c, eTpResonance, eTpToResonance);
    c->out.feedback  = level(c, eTpFeedback, eTpToFeedback);
    c->out.audioMod  = level(c, eTpAudioMod, eTpToAudioMod);
    c->out.pan       = limit(2.0 * c->sum[eTpToPan], -1.0, 1.0);

    for (int i = 0; i < 2; i++) {
        c->out.width[i] = width(v[(i == 0) ? eTpShape1 : eTpShape2], c->sum[eTpToWidth1 + i]);
        run_pitch(c, i);
        run_sample(c, i);
    }
}

static void start(tTpControl * c) {
    c->gate       = true;
    c->started    = true;
    c->silence    = 0.0;
    c->restart[0] = c->value[eTpReset1] > 0;
    c->restart[1] = c->value[eTpReset2] > 0;

    for (int i = 0; i < TP_ENVELOPES; i++) {
        begin(c, i);
    }
}

void tpc_step(tTpControl * c) {   // sources first, then all they move
    move(&c->cutoff);
    move(&c->highpass);

    for (int i = 0; i < eTpPlayed; i++) {
        move(&c->played[i]);
    }

    for (int i = 0; i < 4; i++) {
        move(&c->glide[i]);
    }

    memset(c->next, 0, sizeof(c->next));
    run_envelopes(c);
    run_lfo(c, 0);
    run_lfo(c, 1);
    run_touch(c);
    run_slots(c);
    send_envelopes(c);

    for (int i = 0; i < TP_SUMS; i++) {
        c->sum[i] = limit(c->next[i], -1.0, 1.0);
    }

    hand_over(c);

    if (c->strike > 0.0) {
        c->strike -= TP_STEP_S;

        if (c->strike < 0.5 * TP_STEP_S) {
            c->strike = 0.0;
            start(c);   // last, so the oscillators are back at their start before anything opens
        }
    }
}

// ---- What is played ----------------------------------------------------------------------------------------------

static double keyed_cutoff(const tTpControl * c) {
    return limit(c->value[eTpCutoff] + (c->value[eTpKeyCutoff] * c->note / 64.0), 0.0, 164.0);
}

static double keyed_highpass(const tTpControl * c) {   // a higher key is a lower highpass
    return highpass_place(limit(c->value[eTpHighpass] - (c->value[eTpKeyHighpass] * c->note / 64.0), 0.0, 127.0));
}

void tpc_init(tTpControl * c, uint32_t seed) {
    memset(c, 0, sizeof(*c));
    c->pan               = 64;
    memset(c->fxAmount, 127, sizeof(c->fxAmount));
    c->random            = 0x9E3779B9u ^ (seed * 7919u);
    c->tempo             = 120.0;
    c->note              = 60;
    c->value[eTpVolume]  = 127;
    c->value[eTpEnvMode] = 1;
    put(&c->cutoff, keyed_cutoff(c));
    put(&c->highpass, keyed_highpass(c));

    for (int i = 0; i < 2; i++) {   // no two voices alike
        c->slopAt[i] = SLOP_TURN_S * fmod((0.618 * seed) + (0.41 * i), 1.0);
        c->ask[i]    = ASKED_EVERY_S * fmod((0.35 * seed) + (0.5 * i), 1.0);
    }

    for (int i = 0; i < 4; i++) {
        put(&c->glide[i], 60.0);
    }

    hand_over(c);
}

void tpc_set(tTpControl * c, int id, int value) {
    if ((id < 0) || (id >= TP_VALUES) || (c->value[id] == value)) {
        return;
    }
    c->value[id] = (uint8_t)value;

    switch (id) {
        case eTpCutoff:
        case eTpKeyCutoff:
            send(&c->cutoff, keyed_cutoff(c), CUTOFF_S);
            break;

        case eTpHighpass:
        case eTpKeyHighpass:
            send(&c->highpass, keyed_highpass(c), HIGHPASS_S);
            break;

        case eTpEnvMode:
            memset(c->envelope, 0, sizeof(c->envelope));
            c->gate = false;
            break;

        default: break;
    }
}

void tpc_play(tTpControl * c, int which, int value) {
    double to = (which == eTpBend) ? value / 8192.0 : value / 128.0;

    if (to != c->played[which].target) {
        send(&c->played[which], to, PLAYED_S);
    }
}

static void glide_to(tTpControl * c, int i, int amount) { // notes §5
    tTpMove * g    = &c->glide[i];
    int       mode = c->value[eTpGlideMode];              // odd: only legato; 2 and 3: the same time however far

    if ((amount == 0) || ((mode & 1) && !c->legato)) {
        put(g, c->note);
    } else {
        send(g, c->note, glide_seconds(amount) * ((mode < 2) ? fabs(c->note - g->now) / 32.0 : 1.0));
    }
}

void tpc_on(tTpControl * c, int note, int velocity) {
    static const uint8_t kGlide[4] = {eTpGlide1, eTpGlide2, eTpGlide3, eTpGlide4};

    c->note = note;
    put(&c->cutoff, keyed_cutoff(c));
    send(&c->highpass, keyed_highpass(c), HIGHPASS_S);

    for (int i = 0; i < 4; i++) {
        glide_to(c, i, c->value[kGlide[i]]);
    }

    if (velocity > 0) {
        c->velocity     = velocity;
        c->hardness     = hardness(velocity);
        c->struckRandom = draw(c);
        c->strike       = STRIKE_S;
    }
}

void tpc_touch(tTpControl * c, const tTpTouch * t) {
    c->touch = *t;
}

static void let_go(tTpControl * c) {
    c->gate = false;

    for (int i = 0; i < TP_ENVELOPES; i++) {
        c->envelope[i].stage = (c->envelope[i].level > 0.0) ? eTpLetGo : eTpResting;
    }
}

void tpc_off(tTpControl * c) {
    if (sustains(c)) {   // else it runs its course
        c->strike = 0.0;
        let_go(c);
    }
}

void tpc_steal(tTpControl * c) {
    let_go(c);
    c->strike  = 0.0;
    c->silence = 1.0;
}

void tpc_restart_lfo(tTpControl * c, int which) {
    c->lfo[which].restart = true;
}

void tpc_skip(tTpControl * c, double seconds) {
    for (int i = 0; i < 2; i++) {
        double turns = c->lfo[i].phase + (tpc_lfo_hz(c->value[kLfo[i]], c->tempo) * seconds);

        c->lfo[i].phase = turns - floor(turns);
        c->slopAt[i]    = fmod(c->slopAt[i] + seconds, SLOP_TURN_S);
        c->ask[i]       = ASKED_EVERY_S - fmod((ASKED_EVERY_S - c->ask[i]) + seconds, ASKED_EVERY_S);
    }
}

bool tpc_idle(const tTpControl * c) {
    return !c->gate && (c->strike <= 0.0) && (c->envelope[2].level <= 0.0);
}
