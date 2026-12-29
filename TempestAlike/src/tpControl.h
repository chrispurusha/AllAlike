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

#ifndef TP_CONTROL_H
#define TP_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#define TP_STEP_S       (0.00025)               // the control engine's step
#define TP_VALUES       (126)                   // notes §1
#define TP_SUMS         (58)
#define TP_ENVELOPES    (5)
#define TP_SLOTS        (8)
#define TP_CUTOFFS      (158.2)                 // steps of the Cutoff setting a full modulation moves

enum {                                          // the values of a sound
    eTpFreq1,
    eTpFine1,
    eTpShape1,
    eTpGlide1,
    eTpKey1,
    eTpReset1,
    eTpFreq2,
    eTpFine2,
    eTpShape2,
    eTpGlide2,
    eTpKey2,
    eTpReset2,
    eTpFreq3,
    eTpFine3,
    eTpGlide3 = 16,
    eTpKey3,
    eTpFreq4,
    eTpFine4,
    eTpGlide4 = 22,
    eTpKey4,
    eTpSync,
    eTpGlideMode,
    eTpSlop,
    eTpBendRange,
    eTpMix,
    eTpSub,
    eTpLevel3,
    eTpLevel4,
    eTpPrePost,
    eTpFeedback,
    eTpCutoff,
    eTpResonance,
    eTpKeyCutoff,
    eTpFilterAmount,
    eTpFilterVelocity,
    eTpAudioMod,
    eTpFourPole,
    eTpHighpass,
    eTpKeyHighpass,
    eTpVcaLevel,
    eTpAmpAmount,
    eTpAmpVelocity,
    eTpVolume,
    eTpLfo1,
    eTpLfo2    = 52,
    eTpEnvMode = 57,                        // an LFO's five: rate, shape, amount, destination, sync
    eTpPitchDest,
    eTpPitchAmount,
    eTpPitchVelocity,
    eTpPitchEnv,
    eTpFilterEnv = 66,
    eTpAmpEnv    = 71,
    eTpAux1Dest  = 76,
    eTpAux1Env   = 79,
    eTpAux2Dest  = 84,
    eTpAux2Env   = 87,
    eTpSlots     = 92,
    eTpPeaks     = 116,
    eTpReverse3  = 121,
    eTpReverse4,
    eTpKeyAssign,
    eTpRestart1,
    eTpRestart2
};

enum {                                          // where modulation goes
    eTpToPitch1 = 1,
    eTpToPitch2,
    eTpToPitch3,
    eTpToPitch4,
    eTpToAllPitch,
    eTpToMix,
    eTpToLevel3,
    eTpToLevel4,
    eTpToWidth1,
    eTpToWidth2,
    eTpToSub = 12,
    eTpToFeedback,
    eTpToCutoff,
    eTpToResonance,
    eTpToAudioMod,
    eTpToHighpass,
    eTpToVca,
    eTpToPan,
    eTpToLfoRate   = 20,
    eTpToLfoAmount = 23,
    eTpToEnvAmount = 26,
    eTpToAttack    = 32,
    eTpToDecay     = 38,
    eTpToRelease   = 44,
    eTpToSlot      = 50
};

enum {                                          // the players' controls, 0..127 or bend's -8192..8191
    eTpPressure,
    eTpSlider1,
    eTpSlider2,
    eTpPress1,
    eTpPress2,
    eTpPedal1,
    eTpPedal2,
    eTpBend,
    eTpWheel,
    eTpBreath,
    eTpExpression,
    eTpPlayed
};

#define TP_FX    (4)                             // a note's own effects

typedef enum {
    eTpResting,
    eTpWaiting,
    eTpRising,
    eTpHolding,
    eTpFalling,
    eTpLetGo
} tTpStage;

typedef struct {                                // notes §6
    tTpStage stage;
    double   level;                             // 0..1
    double   left;                              // seconds, of the wait or the hold
    double   tau, fall;                         // the time in use and what is left of the distance after a step of it
} tTpEnvelope;

typedef struct {
    double phase, held;                         // turns; the random shape's value
    double out;
    bool   restart;
} tTpLfo;

typedef struct {                                // something on its way in a straight line
    double now, target, step;
} tTpMove;

typedef struct {                                                        // notes §7: what the analogue parts are told
    double cutoff;                                                      // octaves over 1 Hz
    double highpass;                                                    // Hz
    double vca, mix, width[2], sub, resonance, feedback, audioMod;      // 0..1
    double pan;                                                         // -1..1
    double hz[2];                                                       // the oscillators
    double level[2];                                                    // the samples', 0..1
    double pitch[2];                                                    // the samples', in notes
} tTpOut;

typedef struct {                                 // notes §8: what a note brings with it
    int8_t fx[TP_FX];                            // -64..63
    bool   reverse;
} tTpTouch;

typedef struct {
    uint8_t     value[TP_VALUES];
    uint8_t     fxTo[TP_FX], fxAmount[TP_FX];    // 127 is none
    int         pan;                             // 0..127
    tTpTouch    touch;
    double      tempo;
    int         note, velocity;
    double      hardness;                       // the velocity by its curve, 0..1
    bool        gate, legato;
    double      strike;                         // seconds until the envelopes start, 0 none
    double      silence;                        // a stolen voice's: what is left after a step, 0 none
    tTpEnvelope envelope[TP_ENVELOPES];         // pitch, filter, amp, aux 1, aux 2
    tTpLfo      lfo[2];
    tTpMove     played[eTpPlayed], cutoff, highpass;
    tTpMove     glide[4];                       // notes
    double      sum[TP_SUMS], next[TP_SUMS];    // notes §4
    uint32_t    random;
    double      struckRandom;
    double      slopAt[2];                      // seconds into the walk
    double      ask[2], asked[2][2];            // the samples' modulation as last asked for: notes §5
    bool        restart[2], started;            // the oscillators, for the voice to clear
    tTpOut      out;
} tTpControl;

void tpc_init(tTpControl * c, uint32_t seed);
void tpc_set(tTpControl * c, int id, int value);
void tpc_play(tTpControl * c, int which, int value);
void tpc_on(tTpControl * c, int note, int velocity); // velocity 0: a new pitch under the note that sounds
void tpc_off(tTpControl * c);
void tpc_touch(tTpControl * c, const tTpTouch * t);  // before its note
void tpc_steal(tTpControl * c);                      // to silence, in TP_STEAL_S
void tpc_restart_lfo(tTpControl * c, int which);
void tpc_step(tTpControl * c);
void tpc_skip(tTpControl * c, double seconds);  // time passed with the voice silent
bool tpc_idle(const tTpControl * c);            // nothing more to hear but what the VCA Level leaves open

#define TP_STEAL_S        (0.002)
#define TP_TOPPED         (1.012)     // where an attack aims, so that it arrives
#define TP_TOPPED_TAUS    (4.43)      // and how long that takes it: log(1.012 / 0.012)

// What the panel shows, and the engine runs on - notes §2
double tpc_attack_seconds(double v);            // to the top
double tpc_decay_seconds(double v);             // its time constant
double tpc_release_seconds(double v);           // the same; negative: never ends
double tpc_delay_seconds(int v);
double tpc_peak_seconds(int v);
double tpc_lfo_hz(double v, double tempo);
double tpc_cutoff_octaves(double v);            // above 1 Hz
double tpc_highpass_hz(double v);

#endif // TP_CONTROL_H
