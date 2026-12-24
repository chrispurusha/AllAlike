/*
 * VoyAlike - the Voyager's own preset dumps read into parameter values.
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
// Notes: Docs/code-notes/vyVoyager.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "vyEnv.h"
#include "vyPatch.h"
#include "vyVoyager.h"

#define SINGLE_LENGTH       (VY_VOYAGER_SINGLE_LENGTH)
#define PANEL_LENGTH        (149)
#define BANK_LENGTH         (VY_VOYAGER_BANK_LENGTH)
#define BANK_SHIFT_BITS     (17)       // notes §3: preset 1's fields in the bank, past the same field in a single
#define BANK_PRESET_BITS    (1024)
#define NAME_OFFSET         (101)      // notes §1: 24 eight-bit characters, two lines of 12
#define NAME_CHARACTERS     (24)
#define NAME_LINE           (12)
#define TRIGGER_MULTI       (2.0)          // notes §17: RET1
#define FULL                (16383.0)
#define VOYAGER_STEPS       (FULL / 127.0) // a 14-bit field onto the engine's 0-127 dials

// notes §1: a field as the editor's model gives it - byte, first bit, width, stored inverted
typedef struct {
    int  offset, bit, width;
    bool inverted;
} tField;

static const tField kOsc1Octave = {94, 3, 3, true}, kOsc1Wave = {39, 4, 14, false}, kOsc1Level = {51, 0, 14, false}, kOsc1On = {96, 4, 1, true};
static const tField kOsc2Freq = {35, 0, 14, false}, kOsc2Octave = {94, 6, 3, true}, kOsc2Wave = {41, 6, 14, false}, kOsc2Level = {53, 2, 14, false};
static const tField kOsc2On = {96, 5, 1, true}, kOsc3Freq = {37, 2, 14, false}, kOsc3Octave = {95, 2, 3, true}, kOsc3Wave = {44, 1, 14, false};
static const tField kOsc3Kb = {96, 0, 1, false}, kOsc3Range = {96, 1, 1, false};
static const tField kOscSync = {95, 5, 1, true}, kOscFm = {95, 6, 1, true};   // vyPlugin notes §101
static const tField kTouch[3][4]   = { // vyPlugin notes §88: Dest, Ctrl, Dir, Amount for X, Y and A
    {{129, 4, 5, false}, {130, 5, 6, false}, {130, 4, 1, false}, {130, 2, 2, false}},
    {{131, 6, 5, false}, {133, 0, 7, false}, {132, 6, 1, false}, {132, 4, 2, false}},
    {{134, 1, 5, false}, {135, 2, 7, false}, {135, 1, 1, false}, {134, 6, 2, false}},
};
static const tField kTsGateSwitch = {136, 3, 4, false}, kTsGateCtrl = {137, 4, 8, false}, kTsGatePolarity = {137, 3, 1, false};   // vyPlugin notes §107
static const tField kTsGateLfo = {22, 4, 1, false}, kTsMemModBus = {129, 1, 1, false}, kTsMemory = {129, 2, 1, false};
static const tField kOsc3Level = {55, 4, 14, false}, kOsc3On = {96, 6, 1, true}, kNoiseLevel = {57, 6, 14, false}, kNoiseOn = {97, 0, 1, true};
static const tField kExtLevel = {48, 5, 14, false}, kExtOn = {96, 3, 1, true};
static const tField kCutoff = {60, 1, 14, false}, kResonance = {62, 3, 14, false}, kFilterMode = {97, 1, 1, true}, kKeyAmount = {67, 0, 14, false};
static const tField kEnvAmount = {64, 5, 14, false}, kFAttack = {71, 4, 14, false}, kFDecay = {73, 6, 14, false}, kFSustain = {76, 1, 14, false};
static const tField kFRelease = {78, 3, 14, false}, kAAttack = {80, 5, 14, false}, kADecay = {83, 0, 14, false}, kASustain = {85, 2, 14, false};
static const tField kARelease = {87, 4, 14, false}, kReleaseOn = {97, 4, 1, true}, kGlideOn = {97, 5, 1, true}, kGlideRate = {28, 1, 14, false};
static const tField kGlideMode = {17, 1, 3, false}, kVolume = {89, 6, 14, false}, kLfoRate = {25, 6, 14, false};
// notes §6: the busses and the left-hand controls
static const tField kMwSource = {92, 1, 3, true}, kMwDest = {92, 4, 3, true}, kMwShaping = {93, 0, 2, true}, kMwAmount = {30, 3, 14, false};
static const tField kPedSource = {93, 2, 3, true}, kPedDest = {93, 5, 3, true}, kPedShaping = {94, 1, 2, true}, kPedAmount = {32, 5, 14, false};
static const tField kPgmMwSrc = {98, 1, 3, false}, kPgmMwDest = {98, 4, 3, false}, kPgmPedSrc = {99, 0, 3, false}, kPgmPedDest = {99, 3, 3, false};
static const tField kPgmShape1Src = {141, 0, 6, false}, kPgmShape1Value = {142, 0, 17, false};
static const tField kPgmShape2Src = {144, 3, 6, false}, kPgmShape2Value = {145, 3, 17, false};
static const tField kCategory      = {16, 3, 5, false};  // notes §16
static const tField kTriggerMode   = {129, 0, 1, false}; // notes §17
static const tField kKbMode = {128, 3, 2, false}, kLfoSync = {91, 6, 2, true};
// notes §9: the pole switches, raw 0-3 = 1, 3, 2, 4 poles; Filter B's two bits are apart
static const tField kAPoles = {100, 3, 2, false}, kBPoles0 = {100, 5, 1, false}, kBPoles1 = {96, 2, 1, false};
static const int    kPolesOfRaw[4] = {0, 2, 1, 3};
// notes §7: the Pot Maps - source, destination, direction, amount - for maps 1 to 4
static const tField kPotMap[4][4]  = {
    {{ 5, 0, 6, false}, { 6, 1, 6, false}, { 6, 0, 1, false}, { 7, 0, 2, false}},
    {{ 7, 2, 6, false}, { 8, 3, 6, false}, { 8, 2, 1, false}, { 9, 2, 2, false}},
    {{ 9, 4, 6, false}, {10, 5, 6, false}, {10, 4, 1, false}, {11, 4, 2, false}},
    {{11, 6, 6, false}, {13, 0, 6, false}, {12, 6, 1, false}, {13, 6, 2, false}},
};
static const tField kBendUp = {17, 4, 4, false}, kBendDown = {18, 1, 4, false}, kSpacing = {46, 3, 14, false};

// The fields below are the payload's bits (the bytes after F0), seven to a byte, low bit first
static int bits(const uint8_t * payload, size_t len, long at, int width) {
    int v = 0;

    for (int k = 0; k < width; k++) {
        long b = at + k;

        if ((size_t)(b / 7) < len) {
            v |= ((payload[b / 7] >> (b % 7)) & 1) << k;
        }
    }

    return v;
}

static int field(const uint8_t * payload, size_t len, long base, tField f) {
    int v = bits(payload, len, base + ((long)f.offset * 7) + f.bit, f.width);

    return f.inverted ? (((1 << f.width) - 1) - v) : v;
}

static void set_plain(double normalized[kVyParamCount], uint32_t id, double plain) {
    double span = gVyParams[id].plainMax - gVyParams[id].plainMin;

    normalized[id] = (span > 0.0) ? fmin(1.0, fmax(0.0, (plain - gVyParams[id].plainMin) / span)) : 0.0;
}

// notes §4: the engine's dial whose time is the one wanted
static double dial_for_seconds(double ( *law )(double), double seconds) {
    double lo = 0.0, hi = 127.0;

    for (int i = 0; i < 40; i++) {
        double mid = 0.5 * (lo + hi);

        if (law(mid) < seconds) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    return 0.5 * (lo + hi);
}

// notes §4: the Voyager's times, measured (design §9), as the engine's tables count them
static double attack_dial(int v) {
    return dial_for_seconds(vy_env_attack_seconds, 0.0896 * pow(3.3, (v - 8192.0) / 2048.0));   // notes §10
}

static double decay_dial(int v) {
    return dial_for_seconds(vy_env_decay_seconds, vy_env_decay_seconds_for_tau(0.104 * pow(3.3, (v - 8192.0) / 2048.0)));
}

#define RELEASE_SECONDS_8192    ((40.0 / 6.0) * 0.068) // to -40 dB, the switch on
#define RELEASE_PER_2048        (3.2)
#define RELEASE_OFF_TAU_8192    (0.0141)               // notes §10: the switch off
#define RELEASE_OFF_PER_2048    (1.61)

static double release_dial(int v) {
    return dial_for_seconds(vy_env_decay_seconds, RELEASE_SECONDS_8192 * fmax(0.0015 / 0.068, pow(RELEASE_PER_2048, (v - 8192.0) / 2048.0)));
}

// notes §10
double vy_voyager_release_off(double dial) {
    double x = log(vy_env_decay_seconds(dial) / RELEASE_SECONDS_8192) / log(RELEASE_PER_2048);

    return vy_env_decay_value(log(100.0) * RELEASE_OFF_TAU_8192 * pow(RELEASE_OFF_PER_2048, x));
}

// notes §5: octave switch and Frequency (+-7 semitones) as whole semitones and the detune's 1/128 semitone steps
#define OSC2_FREQ_SEMITONES       (7.26)  // vyPlugin notes §113: Freq's swing either side of its middle
#define OSC3_FREQ_SEMITONES       (28.7)  // vyPlugin notes §87: with KB Track off
#define OSC3_FREQ_SEMITONES_KB    (7.26)  // vyPlugin notes §113: with it on
#define FREQ_MIDDLE_SEMITONES     (0.065) // vyPlugin notes §113: the knob's middle, above osc 1

static double osc3_span(bool keytrack) {
    return keytrack ? OSC3_FREQ_SEMITONES_KB : OSC3_FREQ_SEMITONES;
}

// a Freq knob's position as semitones, and back
static double freq_semitones(double freq, double span) {
    return FREQ_MIDDLE_SEMITONES + (span * (freq - 8192.0) / 8192.0);
}

static double freq_knob(double semitones, double span) {
    return 8192.0 + ((semitones - FREQ_MIDDLE_SEMITONES) * 8192.0 / span);
}
#define OCTAVE_8FT    (3)             // notes §8: the octave switch's position, as dump and controller give it, at 0 semitones

static void set_pitch(double normalized[kVyParamCount], uint32_t semiId, uint32_t detuneId, int octave, int freq, double span) {
    double total = (12.0 * (octave - 3)) + ((freq < 0) ? 0.0 : freq_semitones(freq, span));
    double semi  = round(total);

    set_plain(normalized, semiId, semi);
    set_plain(normalized, detuneId, fmin(127.0, fmax(0.0, 64.0 + ((total - semi) * 128.0))));
}

static void decode_name(const uint8_t * payload, size_t len, long base, char name[VY_SOUND_NAME_LENGTH + 1]) {
    int n = 0;

    for (int line = 0; line < 2; line++) {
        int start = n;

        if (n > 0) {
            name[n++] = ' ';
        }

        for (int i = 0; i < NAME_LINE; i++) {
            int c = bits(payload, len, base + (NAME_OFFSET * 7) + (8L * ((line * NAME_LINE) + i)), 8) & 0x7F;

            name[n++] = ((c > 32) && (c < 127)) ? (char)c : ' ';
        }

        while ((n > start) && (name[n - 1] == ' ')) {
            n--;
        }
    }

    name[n] = '\0';

    while (name[0] == ' ') {
        memmove(name, name + 1, strlen(name));
    }
}

// notes §1, §5: one preset, its fields from bit base of the payload
static void decode(const uint8_t * payload, size_t len, long base, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    static const double kBendSemitones[16] = {0, 2, 3, 4, 5, 7, 12, 19, 24, 31, 31, 31, 31, 31, 31, 31};
    static const double kOsc3Waves[3]      = {11776.0, 6144.0, 0.0};    // vyPlugin notes §76: SQR, SAW, TRI
    int                 osc3Wave           = field(payload, len, base, kOsc3Wave);
    int                 osc3Shape          = 0;

    for (uint32_t i = 0; i < kVyParamCount; i++) {
        normalized[i] = gVyParams[i].defaultNormalized;
    }

    for (int i = 1; i < 3; i++) {
        osc3Shape = (fabs(osc3Wave - kOsc3Waves[i]) < fabs(osc3Wave - kOsc3Waves[osc3Shape])) ? i : osc3Shape;
    }

    set_plain(normalized, kVyParamOsc1Shape, 1.0);
    set_plain(normalized, kVyParamOsc2Shape, 1.0);
    set_plain(normalized, kVyParamOsc3Shape, osc3Shape);
    set_plain(normalized, kVyParamOsc3Wave, osc3Wave);   // vyPlugin notes §85
    set_plain(normalized, kVyParamOsc1Width, field(payload, len, base, kOsc1Wave));
    set_plain(normalized, kVyParamOsc2Width, field(payload, len, base, kOsc2Wave));
    set_pitch(normalized, kVyParamOsc1Semitone, kVyParamOsc1Detune, field(payload, len, base, kOsc1Octave), -1, 0.0);
    set_pitch(normalized, kVyParamOsc2Semitone, kVyParamOsc2Detune, field(payload, len, base, kOsc2Octave), field(payload, len, base, kOsc2Freq), OSC2_FREQ_SEMITONES);
    set_pitch(normalized, kVyParamOsc3Semitone, kVyParamOsc3Detune, field(payload, len, base, kOsc3Octave), field(payload, len, base, kOsc3Freq),
              osc3_span(field(payload, len, base, kOsc3Kb) != 0));
    set_plain(normalized, kVyParamOsc2Octave, field(payload, len, base, kOsc2Octave));   // vyPlugin notes §108
    set_plain(normalized, kVyParamOsc3Octave, field(payload, len, base, kOsc3Octave));
    set_plain(normalized, kVyParamOsc3Keytrack, field(payload, len, base, kOsc3Kb));
    set_plain(normalized, kVyParamOsc3Range, field(payload, len, base, kOsc3Range));
    set_plain(normalized, kVyParamOscSync, field(payload, len, base, kOscSync));
    set_plain(normalized, kVyParamOscFm, field(payload, len, base, kOscFm));
    set_plain(normalized, kVyParamEnvFTrigger, (field(payload, len, base, kTriggerMode) > 0.5) ? TRIGGER_MULTI : 0.0);
    set_plain(normalized, kVyParamEnvATrigger, (field(payload, len, base, kTriggerMode) > 0.5) ? TRIGGER_MULTI : 0.0);

    for (int a = 0; a < 3; a++) {
        for (int k = 0; k < 4; k++) {
            set_plain(normalized, kVyParamTsxDest + (uint32_t)((4 * a) + k), field(payload, len, base, kTouch[a][k]));
        }
    }

    // vyPlugin notes §107: the Touch Gate; the turned-over mixer channel keeps its own level
    double         gateSwitch = fmin(13.0, field(payload, len, base, kTsGateSwitch));
    double         gateCtrl   = field(payload, len, base, kTsGateCtrl);
    const tField * gated[5]   = {&kExtLevel, &kOsc1Level, &kOsc2Level, &kOsc3Level, &kNoiseLevel};

    set_plain(normalized, kVyParamTsGateSwitch, gateSwitch);
    set_plain(normalized, kVyParamTsGateCtrl, (gateCtrl < 128.0) ? gateCtrl : 0.0);
    set_plain(normalized, kVyParamTsGatePolarity, field(payload, len, base, kTsGatePolarity));
    set_plain(normalized, kVyParamTsGateLfo, field(payload, len, base, kTsGateLfo));
    set_plain(normalized, kVyParamTsMemory, field(payload, len, base, kTsMemory));
    set_plain(normalized, kVyParamTsMemModBus, field(payload, len, base, kTsMemModBus));
    set_plain(normalized, kVyParamTsGateLevel,
              ((gateSwitch >= 7.0) && (gateSwitch <= 11.0)) ? (field(payload, len, base, *gated[(int)gateSwitch - 7]) / VOYAGER_STEPS) : 0.0);

    set_plain(normalized, kVyParamOsc1Level, field(payload, len, base, kOsc1On) ? (field(payload, len, base, kOsc1Level) / VOYAGER_STEPS) : 0.0);
    set_plain(normalized, kVyParamOsc2Level, field(payload, len, base, kOsc2On) ? (field(payload, len, base, kOsc2Level) / VOYAGER_STEPS) : 0.0);
    set_plain(normalized, kVyParamOsc3Level, field(payload, len, base, kOsc3On) ? (field(payload, len, base, kOsc3Level) / VOYAGER_STEPS) : 0.0);
    set_plain(normalized, kVyParamNoiseLevel, field(payload, len, base, kNoiseOn) ? (field(payload, len, base, kNoiseLevel) / VOYAGER_STEPS) : 0.0);
    set_plain(normalized, kVyParamExtLevel, field(payload, len, base, kExtOn) ? (field(payload, len, base, kExtLevel) / VOYAGER_STEPS) : 0.0);

    set_plain(normalized, kVyParamCutoff, field(payload, len, base, kCutoff));
    set_plain(normalized, kVyParamResonance, field(payload, len, base, kResonance));
    set_plain(normalized, kVyParamFilterType, field(payload, len, base, kFilterMode));
    set_plain(normalized, kVyParamSpacing, field(payload, len, base, kSpacing));
    set_plain(normalized, kVyParamFilterEnvAmount, field(payload, len, base, kEnvAmount) / VOYAGER_STEPS);
    set_plain(normalized, kVyParamFilterKeytrack, 64.0 + (32.0 * field(payload, len, base, kKeyAmount) / FULL));

    bool releaseOn = field(payload, len, base, kReleaseOn) != 0;

    set_plain(normalized, kVyParamEnvFAttack, attack_dial(field(payload, len, base, kFAttack)));
    set_plain(normalized, kVyParamEnvFDecay, decay_dial(field(payload, len, base, kFDecay)));
    set_plain(normalized, kVyParamEnvFSustain, 127.0 * field(payload, len, base, kFSustain) / FULL);
    set_plain(normalized, kVyParamEnvFRelease, release_dial(field(payload, len, base, kFRelease)));
    set_plain(normalized, kVyParamEnvAAttack, attack_dial(field(payload, len, base, kAAttack)));
    set_plain(normalized, kVyParamEnvADecay, decay_dial(field(payload, len, base, kADecay)));
    set_plain(normalized, kVyParamEnvASustain, 127.0 * field(payload, len, base, kASustain) / FULL);
    set_plain(normalized, kVyParamEnvARelease, release_dial(field(payload, len, base, kARelease)));

    set_plain(normalized, kVyParamReleaseOn, releaseOn ? 1.0 : 0.0);
    set_plain(normalized, kVyParamGlideOn, field(payload, len, base, kGlideOn));
    set_plain(normalized, kVyParamVoyGlideMode, field(payload, len, base, kGlideMode));
    set_plain(normalized, kVyParamKbMode, field(payload, len, base, kKbMode));
    set_plain(normalized, kVyParamFilterAPoles, kPolesOfRaw[(int)field(payload, len, base, kAPoles) & 3]);
    set_plain(normalized, kVyParamFilterBPoles,
              kPolesOfRaw[((int)field(payload, len, base, kBPoles0) | ((int)field(payload, len, base, kBPoles1) << 1)) & 3]);
    set_plain(normalized, kVyParamLfoSync, field(payload, len, base, kLfoSync));
    set_plain(normalized, kVyParamMwSource, fmin(5, field(payload, len, base, kMwSource)));
    set_plain(normalized, kVyParamMwDest, fmin(5, field(payload, len, base, kMwDest)));
    set_plain(normalized, kVyParamMwShaping, field(payload, len, base, kMwShaping));
    set_plain(normalized, kVyParamMwAmount, field(payload, len, base, kMwAmount));
    set_plain(normalized, kVyParamPedSource, fmin(5, field(payload, len, base, kPedSource)));
    set_plain(normalized, kVyParamPedDest, fmin(5, field(payload, len, base, kPedDest)));
    set_plain(normalized, kVyParamPedShaping, field(payload, len, base, kPedShaping));
    set_plain(normalized, kVyParamPedAmount, field(payload, len, base, kPedAmount));
    set_plain(normalized, kVyParamPgmMwSource, field(payload, len, base, kPgmMwSrc));
    set_plain(normalized, kVyParamPgmMwDest, field(payload, len, base, kPgmMwDest));
    set_plain(normalized, kVyParamPgmPedSource, field(payload, len, base, kPgmPedSrc));
    set_plain(normalized, kVyParamPgmPedDest, field(payload, len, base, kPgmPedDest));
    set_plain(normalized, kVyParamPgmShape1Source, field(payload, len, base, kPgmShape1Src));
    set_plain(normalized, kVyParamPgmShape1Value, field(payload, len, base, kPgmShape1Value));
    set_plain(normalized, kVyParamPgmShape2Source, field(payload, len, base, kPgmShape2Src));
    set_plain(normalized, kVyParamPgmShape2Value, field(payload, len, base, kPgmShape2Value));

    for (int m = 0; m < 4; m++) {
        for (int k = 0; k < 4; k++) {
            set_plain(normalized, kVyParamPot1Source + (uint32_t)((4 * m) + k), fmin((k < 2) ? 39 : 3, field(payload, len, base, kPotMap[m][k])));
        }
    }

    set_plain(normalized, kVyParamGlideRate, field(payload, len, base, kGlideRate) / VOYAGER_STEPS);
    set_plain(normalized, kVyParamLfo1Speed, field(payload, len, base, kLfoRate) / VOYAGER_STEPS);
    set_plain(normalized, kVyParamBendUp, kBendSemitones[field(payload, len, base, kBendUp)]);
    set_plain(normalized, kVyParamBendDown, kBendSemitones[field(payload, len, base, kBendDown)]);
    set_plain(normalized, kVyParamVolume, field(payload, len, base, kVolume) / VOYAGER_STEPS);

    decode_name(payload, len, base, name);
}

static bool is_dump(const uint8_t * data, size_t len, size_t want, uint8_t mode) {
    return (len >= want) && (data[0] == 0xF0) && (data[1] == 0x04) && (data[2] == 0x01) && (data[4] == mode) && (data[want - 1] == 0xF7);
}

// notes §15: a preset stored with Volume at 0 never had one set
static void stored_volume(double normalized[kVyParamCount]) {
    if (normalized[kVyParamVolume] <= 0.0) {
        normalized[kVyParamVolume] = gVyParams[kVyParamVolume].defaultNormalized;
    }
}

bool vy_voyager_from_single(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    if (!is_dump(data, len, SINGLE_LENGTH, 0x03)) {
        return false;
    }
    decode(data + 1, SINGLE_LENGTH - 2, 0, normalized, name);
    stored_volume(normalized);
    return true;
}

// notes §1: a Panel Dump - the same fields one packed byte earlier, no preset number
bool vy_voyager_from_panel(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    if (!is_dump(data, len, PANEL_LENGTH, 0x02)) {
        return false;
    }
    decode(data + 1, PANEL_LENGTH - 2, -7, normalized, name);
    return true;
}

bool vy_voyager_is_bank(const uint8_t * data, size_t len) {
    return (len == BANK_LENGTH) && is_dump(data, len, BANK_LENGTH, 0x01);
}

void vy_voyager_from_bank(const uint8_t * bank, int index, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    decode(bank + 1, BANK_LENGTH - 2, BANK_SHIFT_BITS + ((long)index * BANK_PRESET_BITS), normalized, name);
    stored_volume(normalized);
}

int vy_voyager_category(const uint8_t * data, size_t len) {
    return is_dump(data, len, SINGLE_LENGTH, 0x03) ? field(data + 1, SINGLE_LENGTH - 2, 0, kCategory)
           : (is_dump(data, len, PANEL_LENGTH, 0x02) ? field(data + 1, PANEL_LENGTH - 2, -7, kCategory) : 0);
}

int vy_voyager_bank_category(const uint8_t * bank, int index) {
    return field(bank + 1, BANK_LENGTH - 2, BANK_SHIFT_BITS + ((long)index * BANK_PRESET_BITS), kCategory);
}

static size_t read_file(const char * path, uint8_t * buffer, size_t size) {
    FILE * f = fopen(path, "rb");
    size_t n;

    if (f == NULL) {
        return 0;
    }
    n = fread(buffer, 1, size, f);
    fclose(f);
    return n;
}

int vy_voyager_read_folder(const char * folder, double values[VY_VOYAGER_PRESETS][kVyParamCount],
                           char names[VY_VOYAGER_PRESETS][VY_SOUND_NAME_LENGTH + 1], uint8_t categories[VY_VOYAGER_PRESETS],
                           bool have[VY_VOYAGER_PRESETS]) {
    static uint8_t  data[BANK_LENGTH + 16];
    DIR *           dir;
    struct dirent * e;
    int             count      = 0;
    char            bank[2048] = "";

    memset(have, 0, VY_VOYAGER_PRESETS * sizeof(bool));

    if ((dir = opendir(folder)) == NULL) {
        return 0;
    }

    while ((e = readdir(dir)) != NULL) {
        size_t n      = strlen(e->d_name);
        int    number = vy_patch_file_number(e->d_name);
        char   path[2048];
        size_t len;

        if ((n < 5) || (strcmp(e->d_name + n - 4, ".syx") != 0)) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s", folder, e->d_name);
        len = read_file(path, data, sizeof(data));

        if (is_dump(data, len, BANK_LENGTH, 0x01) && (len == BANK_LENGTH)) {
            snprintf(bank, sizeof(bank), "%s", path);
        } else if (  (number >= 1) && (number <= VY_VOYAGER_PRESETS) && !have[number - 1]
                  && vy_voyager_from_single(data, len, values[number - 1], names[number - 1])) {
            categories[number - 1] = (uint8_t)vy_voyager_category(data, len);
            have[number - 1]       = true;
            count++;
        }
    }
    closedir(dir);

    // notes §3: the bank for the numbers no single was found for
    if ((bank[0] != '\0') && (count < VY_VOYAGER_PRESETS) && (read_file(bank, data, sizeof(data)) == BANK_LENGTH)) {
        for (int i = 0; i < VY_VOYAGER_PRESETS; i++) {
            if (!have[i]) {
                vy_voyager_from_bank(data, i, values[i], names[i]);
                categories[i] = (uint8_t)vy_voyager_bank_category(data, i);
                have[i]       = true;
                count++;
            }
        }
    }
    return count;
}

// ---- the panel's controllers - notes §8 ---------------------------------------------------------

static const uint32_t kOscLevelId[5]  = {kVyParamOsc1Level, kVyParamOsc2Level, kVyParamOsc3Level, kVyParamNoiseLevel, kVyParamExtLevel};
static const uint32_t kOscSemiId[3]   = {kVyParamOsc1Semitone, kVyParamOsc2Semitone, kVyParamOsc3Semitone};
static const uint32_t kOscDetuneId[3] = {kVyParamOsc1Detune, kVyParamOsc2Detune, kVyParamOsc3Detune};

void vy_voyager_cc_reset(tVyVoyagerCc * s) {
    memset(s, 0, sizeof(*s));

    for (int i = 0; i < 5; i++) {
        s->level[i] = -1;
        s->on[i]    = -1;

        if (i < 3) {
            s->octave[i] = -1;
            s->freq[i]   = -1;
        }
    }
}

static double current_plain(const double current[kVyParamCount], uint32_t id) {
    return gVyParams[id].plainMin + (current[id] * (gVyParams[id].plainMax - gVyParams[id].plainMin));
}

static int put(uint32_t ids[], double normalized[], int n, uint32_t id, double plain) {
    double one[kVyParamCount];

    set_plain(one, id, plain);
    ids[n]        = id;
    normalized[n] = one[id];
    return n + 1;
}

// a selector's raw byte onto its position: the instrument spaces count positions evenly up to top
static int position(int value, int top, int count) {
    int i = (int)lround((double)value * (count - 1) / top);

    return (i < 0) ? 0 : ((i >= count) ? (count - 1) : i);
}

// notes §13: the Octave switch an oscillator's pitch is played from - the one the sound has, while Frequency reaches
// the pitch from it, otherwise the nearest
static int octave_for(const double current[kVyParamCount], int osc, double total, double span) {
    int nearest = (int)fmin(5.0, fmax(0.0, round(total / 12.0) + (double)OCTAVE_8FT));
    int have    = (osc == 0) ? nearest : (int)lround(current_plain(current, (osc == 1) ? kVyParamOsc2Octave : kVyParamOsc3Octave));

    return (fabs(total - (12.0 * (have - OCTAVE_8FT))) <= span) ? have : nearest;
}

// notes §8: switch and Frequency not yet heard are read back from the pitch the oscillator has now
// keytrack: osc 3's KB Track as it is to be, -1 for as it is
static int pitch(tVyVoyagerCc * s, const double current[kVyParamCount], int osc, int keytrack, uint32_t ids[], double normalized[]) {
    double now   = current_plain(current, kOscSemiId[osc]) + ((current_plain(current, kOscDetuneId[osc]) - 64.0) / 128.0);
    bool   kb    = (keytrack >= 0) ? (keytrack != 0) : (current_plain(current, kVyParamOsc3Keytrack) >= 0.5);
    double span  = (osc == 2) ? osc3_span(kb) : OSC2_FREQ_SEMITONES;

    if (s->octave[osc] < 0) {
        s->octave[osc] = octave_for(current, osc, now, span);
    }

    if ((s->freq[osc] < 0) && (osc > 0)) {
        s->freq[osc] = (int)fmin(FULL, fmax(0.0, freq_knob(now - (12.0 * (s->octave[osc] - OCTAVE_8FT)), span)));
    }
    double total = (12.0 * (s->octave[osc] - OCTAVE_8FT)) + ((osc > 0) ? freq_semitones(s->freq[osc], span) : 0.0);
    double semi  = round(total);
    int    n     = put(ids, normalized, 0, kOscSemiId[osc], semi);

    n = put(ids, normalized, n, kOscDetuneId[osc], fmin(127.0, fmax(0.0, 64.0 + ((total - semi) * 128.0))));
    return (osc > 0) ? put(ids, normalized, n, (osc == 1) ? kVyParamOsc2Octave : kVyParamOsc3Octave, s->octave[osc]) : n;
}

// an octave or KB Track move leaves the Frequency knob where it stood, so where that was is read first (notes §18)
static void hold_freq(tVyVoyagerCc * s, const double current[kVyParamCount], int osc) {
    if ((osc > 0) && (s->freq[osc] < 0)) {
        double span   = (osc == 2) ? osc3_span(current_plain(current, kVyParamOsc3Keytrack) >= 0.5) : OSC2_FREQ_SEMITONES;
        double now    = current_plain(current, kOscSemiId[osc]) + ((current_plain(current, kOscDetuneId[osc]) - 64.0) / 128.0);
        int    octave = (s->octave[osc] >= 0) ? s->octave[osc] : octave_for(current, osc, now, span);

        s->freq[osc] = (int)fmin(FULL, fmax(0.0, freq_knob(now - (12.0 * (octave - OCTAVE_8FT)), span)));
    }
}

static int level(tVyVoyagerCc * s, const double current[kVyParamCount], int osc, uint32_t ids[], double normalized[]) {
    if (s->level[osc] < 0) {
        s->level[osc] = (int)lround(current_plain(current, kOscLevelId[osc]) * VOYAGER_STEPS);
    }

    if (s->on[osc] < 0) {
        s->on[osc] = current[kOscLevelId[osc]] > 0.0;
    }
    return put(ids, normalized, 0, kOscLevelId[osc], s->on[osc] ? (s->level[osc] / VOYAGER_STEPS) : 0.0);
}

// notes §8: one 14-bit knob, its coarse byte on control, its fine on control + 32
static int knob(tVyVoyagerCc * s, const double current[kVyParamCount], int control, int v, uint32_t ids[], double normalized[]) {
    static const double kOsc3Waves[3] = {11776.0, 6144.0, 0.0};   // as decode()

    switch (control) {
        case 3: return put(ids, normalized, 0, kVyParamLfo1Speed, v / VOYAGER_STEPS);

        case 5: return put(ids, normalized, 0, kVyParamGlideRate, v / VOYAGER_STEPS);

        case 6: return put(ids, normalized, 0, kVyParamMwAmount, v);

        case 8: return put(ids, normalized, 0, kVyParamPedAmount, v);

        case 9: return put(ids, normalized, 0, kVyParamOsc1Width, v);

        case 10: s->freq[1]        = v;
            return pitch(s, current, 1, -1, ids, normalized);

        case 11: return put(ids, normalized, 0, kVyParamOsc2Width, v);

        case 12: s->freq[2]        = v;
            return pitch(s, current, 2, -1, ids, normalized);

        case 13:
        {
            int shape = 0;

            for (int i = 1; i < 3; i++) {
                shape = (fabs(v - kOsc3Waves[i]) < fabs(v - kOsc3Waves[shape])) ? i : shape;
            }

            return put(ids, normalized, put(ids, normalized, 0, kVyParamOsc3Shape, shape), kVyParamOsc3Wave, v);
        }
        case 15: case 16: case 17: case 18:
            s->level[control - 15] = v;
            return level(s, current, control - 15, ids, normalized);

        case 14:
            s->level[4]            = v;
            return level(s, current, 4, ids, normalized);

        case 19: return put(ids, normalized, 0, kVyParamCutoff, v);

        case 20: return put(ids, normalized, 0, kVyParamSpacing, v);

        case 21: return put(ids, normalized, 0, kVyParamResonance, v);

        case 22: return put(ids, normalized, 0, kVyParamFilterKeytrack, 64.0 + (32.0 * v / FULL));

        case 23: return put(ids, normalized, 0, kVyParamEnvFAttack, attack_dial(v));

        case 24: return put(ids, normalized, 0, kVyParamEnvFDecay, decay_dial(v));

        case 25: return put(ids, normalized, 0, kVyParamEnvFSustain, 127.0 * v / FULL);

        case 26: return put(ids, normalized, 0, kVyParamEnvFRelease, release_dial(v));

        case 27: return put(ids, normalized, 0, kVyParamFilterEnvAmount, v / VOYAGER_STEPS);

        case 28: return put(ids, normalized, 0, kVyParamEnvAAttack, attack_dial(v));

        case 29: return put(ids, normalized, 0, kVyParamEnvADecay, decay_dial(v));

        case 30: return put(ids, normalized, 0, kVyParamEnvASustain, 127.0 * v / FULL);

        case 31: return put(ids, normalized, 0, kVyParamEnvARelease, release_dial(v));

        default: return 0;
    }
}

int vy_voyager_cc(tVyVoyagerCc * s, const double current[kVyParamCount], int control, int value,
                  uint32_t ids[VY_VOYAGER_CC_MAX], double normalized[VY_VOYAGER_CC_MAX]) {
    bool on = value >= 64;

    if ((control < 0) || (control > 127) || (value < 0) || (value > 127)) {
        return 0;
    }

    if ((control >= 3) && (control <= 31)) {
        s->msb[control] = value;
        return knob(s, current, control, (value << 7) | s->lsb[control], ids, normalized);
    }

    if ((control >= 35) && (control <= 63)) {
        s->lsb[control - 32] = value;
        return knob(s, current, control - 32, (s->msb[control - 32] << 7) | value, ids, normalized);
    }

    switch (control) {
        case 77: return put(ids, normalized, 0, kVyParamOscSync, on);

        case 78: return put(ids, normalized, 0, kVyParamOscFm, on);

        case 65: return put(ids, normalized, 0, kVyParamGlideOn, on);

        case 66: return put(ids, normalized, 0, kVyParamReleaseOn, on);

        case 67: return put(ids, normalized, 0, kVyParamLfoSync, position(value, 96, 4));

        case 68: return put(ids, normalized, 0, kVyParamMwSource, position(value, 80, 6));

        case 69: return put(ids, normalized, 0, kVyParamMwDest, position(value, 80, 6));

        case 70: return put(ids, normalized, 0, kVyParamMwShaping, position(value, 96, 4));

        case 71: return put(ids, normalized, 0, kVyParamPedSource, position(value, 80, 6));

        case 72: return put(ids, normalized, 0, kVyParamPedDest, position(value, 80, 6));

        case 73: return put(ids, normalized, 0, kVyParamPedShaping, position(value, 96, 4));

        case 74: case 75: case 76:
            hold_freq(s, current, control - 74);
            s->octave[control - 74] = position(value, 80, 6);
            return pitch(s, current, control - 74, -1, ids, normalized);

        case 82: case 83: case 84: case 85:
            s->on[control - 82]     = on;
            return level(s, current, control - 82, ids, normalized);

        case 81:
            s->on[4]                = on;
            return level(s, current, 4, ids, normalized);

        case 86: return put(ids, normalized, 0, kVyParamFilterType, on);

        case 79:     // vyPlugin notes §110: the Freq knob stays where it is, and its range changes
        {
            hold_freq(s, current, 2);
            int n = pitch(s, current, 2, on, ids, normalized);

            return put(ids, normalized, n, kVyParamOsc3Keytrack, on);
        }

        case 80: return put(ids, normalized, 0, kVyParamOsc3Range, on);

        default: return 0;
    }
}

// ---- the panel's controllers, sent - notes §11 -------------------------------------------------

static int cc_out(uint8_t out[][3], int n, int channel, int control, int value) {
    out[n][0] = (uint8_t)(0xB0 | (channel & 15));
    out[n][1] = (uint8_t)control;
    out[n][2] = (uint8_t)((value < 0) ? 0 : ((value > 127) ? 127 : value));
    return n + 1;
}

static int knob_out(uint8_t out[][3], int n, int channel, int control, double value) {   // coarse, then fine on control + 32
    int v = (int)lround(fmin(FULL, fmax(0.0, value)));

    return cc_out(out, cc_out(out, n, channel, control, v >> 7), channel, control + 32, v & 127);
}

// the 14-bit value a rising dial law gives plain from
static int inverse(double ( *law )(int), double plain) {
    int lo = 0, hi = (int)FULL;

    while (lo < hi) {
        int mid = (lo + hi) / 2;

        if (law(mid) < plain) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return ((lo > 0) && (fabs(law(lo - 1) - plain) < fabs(law(lo) - plain))) ? (lo - 1) : lo;
}

static int switch_out(uint8_t out[][3], int n, int channel, int control, int position, int top, int count) {
    return cc_out(out, n, channel, control, (int)lround((double)position * top / (count - 1)));
}

// an oscillator's pitch as its Octave switch and (osc 2 and 3) its Frequency knob, as pitch() reads them back
static int pitch_out(const double current[kVyParamCount], int osc, int channel, uint8_t out[][3]) {
    double total  = current_plain(current, kOscSemiId[osc]) + ((current_plain(current, kOscDetuneId[osc]) - 64.0) / 128.0);
    double span   = (osc == 2) ? osc3_span(current_plain(current, kVyParamOsc3Keytrack) >= 0.5) : OSC2_FREQ_SEMITONES;
    int    octave = octave_for(current, osc, total, span);
    int    n      = switch_out(out, 0, channel, 74 + osc, octave, 80, 6);

    return (osc > 0) ? knob_out(out, n, channel, (osc == 1) ? 10 : 12, freq_knob(total - (12.0 * (octave - OCTAVE_8FT)), span)) : n;
}

// a mixer channel: its level when on, and its switch
static int level_out(const double current[kVyParamCount], int which, int channel, uint8_t out[][3]) {
    static const int kLevelCc[5] = {15, 16, 17, 18, 14}, kOnCc[5] = {82, 83, 84, 85, 81};
    double           level = current_plain(current, kOscLevelId[which]);
    int              n     = (level > 0.0) ? knob_out(out, 0, channel, kLevelCc[which], level * VOYAGER_STEPS) : 0;

    return cc_out(out, n, channel, kOnCc[which], (level > 0.0) ? 127 : 0);
}

int vy_voyager_cc_out(const double current[kVyParamCount], uint32_t id, int channel, uint8_t out[VY_VOYAGER_CC_OUT_MAX][3]) {
    double v = current_plain(current, id);

    for (int i = 0; i < 5; i++) {
        if (id == kOscLevelId[i]) {
            return level_out(current, i, channel, out);
        }
    }

    for (int i = 0; i < 3; i++) {
        if ((id == kOscSemiId[i]) || (id == kOscDetuneId[i])) {
            return pitch_out(current, i, channel, out);
        }
    }

    switch (id) {
        case kVyParamLfo1Speed: return knob_out(out, 0, channel, 3, v * VOYAGER_STEPS);

        case kVyParamGlideRate: return knob_out(out, 0, channel, 5, v * VOYAGER_STEPS);

        case kVyParamMwAmount: return knob_out(out, 0, channel, 6, v);

        case kVyParamPedAmount: return knob_out(out, 0, channel, 8, v);

        case kVyParamOsc1Width: return knob_out(out, 0, channel, 9, v);

        case kVyParamOsc2Width: return knob_out(out, 0, channel, 11, v);

        case kVyParamOsc3Wave: return knob_out(out, 0, channel, 13, v);

        case kVyParamCutoff: return knob_out(out, 0, channel, 19, v);

        case kVyParamSpacing: return knob_out(out, 0, channel, 20, v);

        case kVyParamResonance: return knob_out(out, 0, channel, 21, v);

        case kVyParamFilterKeytrack: return knob_out(out, 0, channel, 22, (v - 64.0) * FULL / 32.0);

        case kVyParamEnvFAttack: return knob_out(out, 0, channel, 23, inverse(attack_dial, v));

        case kVyParamEnvFDecay: return knob_out(out, 0, channel, 24, inverse(decay_dial, v));

        case kVyParamEnvFSustain: return knob_out(out, 0, channel, 25, v * FULL / 127.0);

        case kVyParamEnvFRelease: return knob_out(out, 0, channel, 26, inverse(release_dial, v));

        case kVyParamFilterEnvAmount: return knob_out(out, 0, channel, 27, v * VOYAGER_STEPS);

        case kVyParamEnvAAttack: return knob_out(out, 0, channel, 28, inverse(attack_dial, v));

        case kVyParamEnvADecay: return knob_out(out, 0, channel, 29, inverse(decay_dial, v));

        case kVyParamEnvASustain: return knob_out(out, 0, channel, 30, v * FULL / 127.0);

        case kVyParamEnvARelease: return knob_out(out, 0, channel, 31, inverse(release_dial, v));

        case kVyParamGlideOn: return cc_out(out, 0, channel, 65, (v >= 0.5) ? 127 : 0);

        case kVyParamReleaseOn: return cc_out(out, 0, channel, 66, (v >= 0.5) ? 127 : 0);

        case kVyParamLfoSync: return switch_out(out, 0, channel, 67, (int)lround(v), 96, 4);

        case kVyParamMwSource: return switch_out(out, 0, channel, 68, (int)lround(v), 80, 6);

        case kVyParamMwDest: return switch_out(out, 0, channel, 69, (int)lround(v), 80, 6);

        case kVyParamMwShaping: return switch_out(out, 0, channel, 70, (int)lround(v), 96, 4);

        case kVyParamPedSource: return switch_out(out, 0, channel, 71, (int)lround(v), 80, 6);

        case kVyParamPedDest: return switch_out(out, 0, channel, 72, (int)lround(v), 80, 6);

        case kVyParamPedShaping: return switch_out(out, 0, channel, 73, (int)lround(v), 96, 4);

        case kVyParamOscSync: return cc_out(out, 0, channel, 77, (v >= 0.5) ? 127 : 0);

        case kVyParamOscFm: return cc_out(out, 0, channel, 78, (v >= 0.5) ? 127 : 0);

        case kVyParamOsc3Keytrack:   // vyPlugin notes §110: Freq again, for the range KB Track gives it
            return cc_out(out, pitch_out(current, 2, channel, out), channel, 79, (v >= 0.5) ? 127 : 0);

        case kVyParamOsc3Range: return cc_out(out, 0, channel, 80, (v >= 0.5) ? 127 : 0);

        case kVyParamFilterType: return cc_out(out, 0, channel, 86, (v >= 0.5) ? 127 : 0);

        default: return 0;
    }
}

// ---- a Panel Dump from the parameters - notes §12 ------------------------------------------------

static void put_bits(uint8_t * payload, size_t len, long at, int width, int v) {
    for (int k = 0; k < width; k++) {
        long b = at + k;

        if ((size_t)(b / 7) < len) {
            payload[b / 7] = (uint8_t)((payload[b / 7] & ~(1 << (b % 7))) | (((v >> k) & 1) << (b % 7)));
        }
    }
}

static void put_field(uint8_t * payload, size_t len, long base, tField f, double value) {
    int top = (1 << f.width) - 1;
    int v   = (int)lround(fmin(top, fmax(0.0, value)));

    put_bits(payload, len, base + ((long)f.offset * 7) + f.bit, f.width, f.inverted ? (top - v) : v);
}

// an oscillator's pitch as the octave switch and Frequency set_pitch() reads
#define FREQ_EDGE    (64.0)

static void put_pitch(uint8_t * p, size_t len, long base, double total, tField octave, const tField * freq, double span, int want) {
    int    oct = (want >= 0) ? want : field(p, len, base, octave);   // the switch where it is, if Frequency can reach the pitch from there
    double f   = freq_knob(total - (12.0 * (oct - 3)), span);

    if ((freq == NULL) || (f < -FREQ_EDGE) || (f > (FULL + FREQ_EDGE))) {   // notes §13: a knob at its end, by rounding just past it
        oct = (int)fmin(5.0, fmax(0.0, round(total / 12.0) + 3.0));
        f   = freq_knob(total - (12.0 * (oct - 3)), span);
    }
    put_field(p, len, base, octave, oct);

    if (freq != NULL) {
        put_field(p, len, base, *freq, fmin(FULL, fmax(0.0, f)));
    }
}

static bool moved(const double n[kVyParamCount], const double was[kVyParamCount], uint32_t id) {
    return fabs(n[id] - was[id]) > 1e-9;
}

static double osc_total(const double n[kVyParamCount], uint32_t semi, uint32_t detune) {
    return current_plain(n, semi) + ((current_plain(n, detune) - 64.0) / 128.0);
}

static void put_level(uint8_t * p, size_t len, long base, double level, tField levelField, tField onField) {
    if (level > 0.0) {
        put_field(p, len, base, levelField, level * VOYAGER_STEPS);
    }
    put_field(p, len, base, onField, level > 0.0);
}

static const uint32_t kCarried[] = {
    kVyParamOsc1Width,       kVyParamOsc2Width,      kVyParamOsc3Wave,        kVyParamOsc3Shape,      kVyParamOsc1Semitone,    kVyParamOsc1Detune,
    kVyParamOsc2Semitone,    kVyParamOsc2Detune,     kVyParamOsc3Semitone,    kVyParamOsc3Detune,     kVyParamOsc3Keytrack,    kVyParamOsc3Range,
    kVyParamEnvFTrigger,     kVyParamEnvATrigger,
    kVyParamOscSync,         kVyParamOscFm,          kVyParamOsc1Level,       kVyParamOsc2Level,      kVyParamOsc3Level,       kVyParamNoiseLevel,    kVyParamExtLevel,
    kVyParamCutoff,          kVyParamResonance,      kVyParamFilterType,      kVyParamSpacing,        kVyParamFilterEnvAmount, kVyParamFilterKeytrack,
    kVyParamEnvFAttack,      kVyParamEnvFDecay,      kVyParamEnvFSustain,     kVyParamEnvFRelease,    kVyParamEnvAAttack,      kVyParamEnvADecay,
    kVyParamEnvASustain,     kVyParamEnvARelease,    kVyParamReleaseOn,       kVyParamGlideOn,        kVyParamVoyGlideMode,    kVyParamKbMode,
    kVyParamFilterAPoles,    kVyParamFilterBPoles,   kVyParamLfoSync,         kVyParamMwSource,       kVyParamMwDest,          kVyParamMwShaping,
    kVyParamMwAmount,        kVyParamPedSource,      kVyParamPedDest,         kVyParamPedShaping,     kVyParamPedAmount,       kVyParamPgmMwSource,
    kVyParamPgmMwDest,       kVyParamPgmPedSource,   kVyParamPgmPedDest,      kVyParamGlideRate,      kVyParamLfo1Speed,       kVyParamBendUp,
    kVyParamBendDown,        kVyParamVolume,         kVyParamTsGateSwitch,    kVyParamTsGateCtrl,     kVyParamTsGatePolarity,  kVyParamTsGateLfo,
    kVyParamTsMemory,        kVyParamTsMemModBus,    kVyParamTsGateLevel,     kVyParamOsc2Octave,     kVyParamOsc3Octave,
    kVyParamPgmShape1Source, kVyParamPgmShape1Value, kVyParamPgmShape2Source, kVyParamPgmShape2Value,
};

// vyPlugin notes §116: where an envelope time's knob stands, 0..1, for the dial it became
double vy_voyager_time_position(uint32_t id, double plain) {
    switch (id) {
        case kVyParamEnvFAttack: case kVyParamEnvAAttack: return inverse(attack_dial, plain) / FULL;

        case kVyParamEnvFDecay: case kVyParamEnvADecay: return inverse(decay_dial, plain) / FULL;

        case kVyParamEnvFRelease: case kVyParamEnvARelease: return inverse(release_dial, plain) / FULL;

        default: return -1.0;
    }
}

bool vy_voyager_carries(uint32_t id) {
    if (((id >= kVyParamTsxDest) && (id <= kVyParamTsaAmount)) || ((id >= kVyParamPot1Source) && (id < kVyParamPot1Source + 16))) {
        return true;
    }

    for (size_t i = 0; i < (sizeof(kCarried) / sizeof(kCarried[0])); i++) {
        if (kCarried[i] == id) {
            return true;
        }
    }

    return false;
}

bool vy_voyager_is_panel(const uint8_t * data, size_t len) {
    return (len == PANEL_LENGTH) && is_dump(data, len, PANEL_LENGTH, 0x02);
}

static void put_name(uint8_t * p, size_t len, long base, const char * name) {
    char lines[NAME_CHARACTERS];
    int  n     = (int)strlen(name);
    int  split = n;

    memset(lines, ' ', sizeof(lines));

    if (n > NAME_LINE) {            // two lines of 12: break at the last space that fits
        for (split = NAME_LINE; (split > 0) && (name[split] != ' '); split--) {
        }

        split = (split == 0) ? NAME_LINE : split;
    }

    for (int i = 0; (i < split) && (i < NAME_LINE); i++) {
        lines[i] = name[i];
    }

    for (int i = split + ((split < n) && (name[split] == ' ')), k = NAME_LINE; (i < n) && (k < NAME_CHARACTERS); i++, k++) {
        lines[k] = name[i];
    }

    for (int i = 0; i < NAME_CHARACTERS; i++) {
        int c = ((unsigned char)lines[i] >= 32) && ((unsigned char)lines[i] < 127) ? (unsigned char)lines[i] : ' ';

        put_bits(p, len, base + (NAME_OFFSET * 7) + (8L * i), 8, c);
    }
}

// notes §12: a Panel Dump's fields or, §19, a single's, over what p holds
static void encode(const double n[kVyParamCount], const char * name, uint8_t * p, size_t len, long base) {
    static const int kRawOfPoles[4]     = {0, 2, 1, 3};
    static const int kBendSemitones[10] = {0, 2, 3, 4, 5, 7, 12, 19, 24, 31};
    const tField *   gated[5]           = {&kExtLevel, &kOsc1Level, &kOsc2Level, &kOsc3Level, &kNoiseLevel};
    int              gateSwitch         = (int)lround(current_plain(n, kVyParamTsGateSwitch));
    double           was[kVyParamCount];
    char             wasName[VY_SOUND_NAME_LENGTH + 1];

    decode(p, len, base, was, wasName);   // notes §12: only what differs from the Voyager's own is written

    if (moved(n, was, kVyParamOsc1Width)) {
        put_field(p, len, base, kOsc1Wave, current_plain(n, kVyParamOsc1Width));
    }

    if (moved(n, was, kVyParamOsc2Width)) {
        put_field(p, len, base, kOsc2Wave, current_plain(n, kVyParamOsc2Width));
    }

    if (moved(n, was, kVyParamOsc3Wave)) {
        put_field(p, len, base, kOsc3Wave, current_plain(n, kVyParamOsc3Wave));
    }

    if (moved(n, was, kVyParamOsc1Semitone) || moved(n, was, kVyParamOsc1Detune)) {
        put_pitch(p, len, base, osc_total(n, kVyParamOsc1Semitone, kVyParamOsc1Detune), kOsc1Octave, NULL, 0.0, -1);
    }

    if (moved(n, was, kVyParamOsc2Semitone) || moved(n, was, kVyParamOsc2Detune) || moved(n, was, kVyParamOsc2Octave)) {
        put_pitch(p, len, base, osc_total(n, kVyParamOsc2Semitone, kVyParamOsc2Detune), kOsc2Octave, &kOsc2Freq, OSC2_FREQ_SEMITONES,
                  (int)lround(current_plain(n, kVyParamOsc2Octave)));
    }

    if (moved(n, was, kVyParamOsc3Semitone) || moved(n, was, kVyParamOsc3Detune) || moved(n, was, kVyParamOsc3Octave) || moved(n, was, kVyParamOsc3Keytrack)) {
        put_pitch(p, len, base, osc_total(n, kVyParamOsc3Semitone, kVyParamOsc3Detune), kOsc3Octave, &kOsc3Freq,
                  osc3_span(current_plain(n, kVyParamOsc3Keytrack) >= 0.5),
                  (int)lround(current_plain(n, kVyParamOsc3Octave)));
    }

    if (moved(n, was, kVyParamOsc3Keytrack)) {
        put_field(p, len, base, kOsc3Kb, current_plain(n, kVyParamOsc3Keytrack));
    }

    if (moved(n, was, kVyParamOsc3Range)) {
        put_field(p, len, base, kOsc3Range, current_plain(n, kVyParamOsc3Range));
    }

    if (moved(n, was, kVyParamOscSync)) {
        put_field(p, len, base, kOscSync, current_plain(n, kVyParamOscSync));
    }

    if (moved(n, was, kVyParamEnvATrigger)) {   // notes §17: one switch for both envelopes there
        put_field(p, len, base, kTriggerMode, (current_plain(n, kVyParamEnvATrigger) >= TRIGGER_MULTI) ? 1.0 : 0.0);
    }

    if (moved(n, was, kVyParamOscFm)) {
        put_field(p, len, base, kOscFm, current_plain(n, kVyParamOscFm));
    }

    for (int a = 0; a < 3; a++) {
        for (int k = 0; k < 4; k++) {
            uint32_t id = kVyParamTsxDest + (uint32_t)((4 * a) + k);

            if (moved(n, was, id)) {
                put_field(p, len, base, kTouch[a][k], current_plain(n, id));
            }
        }
    }

    // vyPlugin notes §107: a turned-over mixer channel that is off holds the Touch Gate's level
    if ((gateSwitch >= 7) && (gateSwitch <= 11) && (moved(n, was, kVyParamTsGateLevel) || moved(n, was, kVyParamTsGateSwitch))) {
        put_field(p, len, base, *gated[gateSwitch - 7], current_plain(n, kVyParamTsGateLevel) * VOYAGER_STEPS);
    }

    if (moved(n, was, kVyParamTsGateSwitch)) {
        put_field(p, len, base, kTsGateSwitch, gateSwitch);
    }

    if (moved(n, was, kVyParamTsGateCtrl)) {
        put_field(p, len, base, kTsGateCtrl, current_plain(n, kVyParamTsGateCtrl));
    }

    if (moved(n, was, kVyParamTsGatePolarity)) {
        put_field(p, len, base, kTsGatePolarity, current_plain(n, kVyParamTsGatePolarity));
    }

    if (moved(n, was, kVyParamTsGateLfo)) {
        put_field(p, len, base, kTsGateLfo, current_plain(n, kVyParamTsGateLfo));
    }

    if (moved(n, was, kVyParamTsMemory)) {
        put_field(p, len, base, kTsMemory, current_plain(n, kVyParamTsMemory));
    }

    if (moved(n, was, kVyParamTsMemModBus)) {
        put_field(p, len, base, kTsMemModBus, current_plain(n, kVyParamTsMemModBus));
    }
    static const uint32_t kLevelIds[5] = {kVyParamOsc1Level, kVyParamOsc2Level, kVyParamOsc3Level, kVyParamNoiseLevel, kVyParamExtLevel};
    const tField *        levels[5]    = {&kOsc1Level, &kOsc2Level, &kOsc3Level, &kNoiseLevel, &kExtLevel};
    const tField *        ons[5]       = {&kOsc1On, &kOsc2On, &kOsc3On, &kNoiseOn, &kExtOn};

    for (int i = 0; i < 5; i++) {
        if (moved(n, was, kLevelIds[i])) {
            put_level(p, len, base, current_plain(n, kLevelIds[i]), *levels[i], *ons[i]);
        }
    }

    if (moved(n, was, kVyParamCutoff)) {
        put_field(p, len, base, kCutoff, current_plain(n, kVyParamCutoff));
    }

    if (moved(n, was, kVyParamResonance)) {
        put_field(p, len, base, kResonance, current_plain(n, kVyParamResonance));
    }

    if (moved(n, was, kVyParamFilterType)) {
        put_field(p, len, base, kFilterMode, current_plain(n, kVyParamFilterType));
    }

    if (moved(n, was, kVyParamSpacing)) {
        put_field(p, len, base, kSpacing, current_plain(n, kVyParamSpacing));
    }

    if (moved(n, was, kVyParamFilterEnvAmount)) {
        put_field(p, len, base, kEnvAmount, current_plain(n, kVyParamFilterEnvAmount) * VOYAGER_STEPS);
    }

    if (moved(n, was, kVyParamFilterKeytrack)) {
        put_field(p, len, base, kKeyAmount, (current_plain(n, kVyParamFilterKeytrack) - 64.0) * FULL / 32.0);
    }

    if (moved(n, was, kVyParamEnvFAttack)) {
        put_field(p, len, base, kFAttack, inverse(attack_dial, current_plain(n, kVyParamEnvFAttack)));
    }

    if (moved(n, was, kVyParamEnvFDecay)) {
        put_field(p, len, base, kFDecay, inverse(decay_dial, current_plain(n, kVyParamEnvFDecay)));
    }

    if (moved(n, was, kVyParamEnvFSustain)) {
        put_field(p, len, base, kFSustain, current_plain(n, kVyParamEnvFSustain) * FULL / 127.0);
    }

    if (moved(n, was, kVyParamEnvFRelease)) {
        put_field(p, len, base, kFRelease, inverse(release_dial, current_plain(n, kVyParamEnvFRelease)));
    }

    if (moved(n, was, kVyParamEnvAAttack)) {
        put_field(p, len, base, kAAttack, inverse(attack_dial, current_plain(n, kVyParamEnvAAttack)));
    }

    if (moved(n, was, kVyParamEnvADecay)) {
        put_field(p, len, base, kADecay, inverse(decay_dial, current_plain(n, kVyParamEnvADecay)));
    }

    if (moved(n, was, kVyParamEnvASustain)) {
        put_field(p, len, base, kASustain, current_plain(n, kVyParamEnvASustain) * FULL / 127.0);
    }

    if (moved(n, was, kVyParamEnvARelease)) {
        put_field(p, len, base, kARelease, inverse(release_dial, current_plain(n, kVyParamEnvARelease)));
    }

    if (moved(n, was, kVyParamReleaseOn)) {
        put_field(p, len, base, kReleaseOn, current_plain(n, kVyParamReleaseOn));
    }

    if (moved(n, was, kVyParamGlideOn)) {
        put_field(p, len, base, kGlideOn, current_plain(n, kVyParamGlideOn));
    }

    if (moved(n, was, kVyParamVoyGlideMode)) {
        put_field(p, len, base, kGlideMode, current_plain(n, kVyParamVoyGlideMode));
    }

    if (moved(n, was, kVyParamKbMode)) {
        put_field(p, len, base, kKbMode, current_plain(n, kVyParamKbMode));
    }
    int a = kRawOfPoles[(int)lround(current_plain(n, kVyParamFilterAPoles)) & 3];
    int b = kRawOfPoles[(int)lround(current_plain(n, kVyParamFilterBPoles)) & 3];

    if (moved(n, was, kVyParamFilterAPoles)) {
        put_field(p, len, base, kAPoles, a);
    }

    if (moved(n, was, kVyParamFilterBPoles)) {
        put_field(p, len, base, kBPoles0, b & 1);
        put_field(p, len, base, kBPoles1, b >> 1);
    }

    if (moved(n, was, kVyParamLfoSync)) {
        put_field(p, len, base, kLfoSync, current_plain(n, kVyParamLfoSync));
    }

    if (moved(n, was, kVyParamMwSource)) {
        put_field(p, len, base, kMwSource, current_plain(n, kVyParamMwSource));
    }

    if (moved(n, was, kVyParamMwDest)) {
        put_field(p, len, base, kMwDest, current_plain(n, kVyParamMwDest));
    }

    if (moved(n, was, kVyParamMwShaping)) {
        put_field(p, len, base, kMwShaping, current_plain(n, kVyParamMwShaping));
    }

    if (moved(n, was, kVyParamMwAmount)) {
        put_field(p, len, base, kMwAmount, current_plain(n, kVyParamMwAmount));
    }

    if (moved(n, was, kVyParamPedSource)) {
        put_field(p, len, base, kPedSource, current_plain(n, kVyParamPedSource));
    }

    if (moved(n, was, kVyParamPedDest)) {
        put_field(p, len, base, kPedDest, current_plain(n, kVyParamPedDest));
    }

    if (moved(n, was, kVyParamPedShaping)) {
        put_field(p, len, base, kPedShaping, current_plain(n, kVyParamPedShaping));
    }

    if (moved(n, was, kVyParamPedAmount)) {
        put_field(p, len, base, kPedAmount, current_plain(n, kVyParamPedAmount));
    }

    if (moved(n, was, kVyParamPgmMwSource)) {
        put_field(p, len, base, kPgmMwSrc, current_plain(n, kVyParamPgmMwSource));
    }

    if (moved(n, was, kVyParamPgmMwDest)) {
        put_field(p, len, base, kPgmMwDest, current_plain(n, kVyParamPgmMwDest));
    }

    if (moved(n, was, kVyParamPgmPedSource)) {
        put_field(p, len, base, kPgmPedSrc, current_plain(n, kVyParamPgmPedSource));
    }

    if (moved(n, was, kVyParamPgmPedDest)) {
        put_field(p, len, base, kPgmPedDest, current_plain(n, kVyParamPgmPedDest));
    }

    if (moved(n, was, kVyParamPgmShape1Source)) {
        put_field(p, len, base, kPgmShape1Src, current_plain(n, kVyParamPgmShape1Source));
    }

    if (moved(n, was, kVyParamPgmShape1Value)) {
        put_field(p, len, base, kPgmShape1Value, current_plain(n, kVyParamPgmShape1Value));
    }

    if (moved(n, was, kVyParamPgmShape2Source)) {
        put_field(p, len, base, kPgmShape2Src, current_plain(n, kVyParamPgmShape2Source));
    }

    if (moved(n, was, kVyParamPgmShape2Value)) {
        put_field(p, len, base, kPgmShape2Value, current_plain(n, kVyParamPgmShape2Value));
    }

    for (int m = 0; m < 4; m++) {
        for (int k = 0; k < 4; k++) {
            uint32_t id = kVyParamPot1Source + (uint32_t)((4 * m) + k);

            if (moved(n, was, id)) {
                put_field(p, len, base, kPotMap[m][k], current_plain(n, id));
            }
        }
    }

    if (moved(n, was, kVyParamGlideRate)) {
        put_field(p, len, base, kGlideRate, current_plain(n, kVyParamGlideRate) * VOYAGER_STEPS);
    }

    if (moved(n, was, kVyParamLfo1Speed)) {
        put_field(p, len, base, kLfoRate, current_plain(n, kVyParamLfo1Speed) * VOYAGER_STEPS);
    }

    for (int which = 0; which < 2; which++) {
        double want = current_plain(n, which ? kVyParamBendDown : kVyParamBendUp);
        int    best = 0;

        if (!moved(n, was, which ? kVyParamBendDown : kVyParamBendUp)) {
            continue;
        }

        for (int i = 1; i < 10; i++) {
            best = (fabs(kBendSemitones[i] - want) < fabs(kBendSemitones[best] - want)) ? i : best;
        }

        put_field(p, len, base, which ? kBendDown : kBendUp, best);
    }

    if (moved(n, was, kVyParamVolume)) {
        put_field(p, len, base, kVolume, current_plain(n, kVyParamVolume) * VOYAGER_STEPS);
    }

    if ((name != NULL) && (strcasecmp(name, wasName) != 0)) {
        put_name(p, len, base, name);
    }
}

void vy_voyager_to_panel(const double normalized[kVyParamCount], const char * name, uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    encode(normalized, name, panel + 1, PANEL_LENGTH - 2, -7);
}

// notes §19
void vy_voyager_to_single(const double normalized[kVyParamCount], const char * name, int category, uint8_t single[VY_VOYAGER_SINGLE_LENGTH]) {
    encode(normalized, name, single + 1, SINGLE_LENGTH - 2, 0);
    put_field(single + 1, SINGLE_LENGTH - 2, 0, kCategory, category);
}

void vy_voyager_rename_single(uint8_t single[VY_VOYAGER_SINGLE_LENGTH], const char * name) {
    put_name(single + 1, SINGLE_LENGTH - 2, 0, name);
}
