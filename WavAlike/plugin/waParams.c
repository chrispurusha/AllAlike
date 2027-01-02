/*
 * WavAlike - the parameter table, and values as they read.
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
// Notes: Docs/code-notes/waParams.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "waEffects.h"
#include "waEngine.h"
#include "waLibrary.h"
#include "waParams.h"
#include "waSound.h"

typedef struct {
    const char * title;
    int          low, top, at;
} tRow;

#define ROW(id, title, low, top, at)       [id]                              = {title, low, top, at},
static const tRow        kRows[kSlotStride]                              = {WA_MORPHED(ROW) WA_SLOT(ROW)};
#define SHARED(id, title, low, top, at)    [(id) - (WA_SLOTS * kSlotStride)] = {title, low, top, at},
static const tRow        kShared[kParamCount - (WA_SLOTS * kSlotStride)] = {WA_SHARED(SHARED)};

tSynthLibParam           gWaParams[kParamCount];
static char              gTitles[kParamCount][40];

// ---- The lists ------------------------------------------------------------------------------------------------

static const char *const kOnOff[]                                        = {"Off", "On"};
static const char *const kWave1[]                                        = {"Pulse", "Saw", "Triangle", "Wavetable", "FM", "Misc"};
static const char *const kWave2[]                                        = {"Pulse", "Saw", "Triangle", "Sample", "FM", "Sampled Wave"};
static const char *const kFm[]                                           = {
    "1-OP +FB",
    "2-OP 1:1",      "2-OP 2:1",        "2-OP 3:1",       "2-OP 4:1",       "2-OP 5:1",       "2-OP 6:1",     "2-OP 7:1",     "2-OP 8:1",     "2-OP 9:1",
    "2-OP 1:1 +FB",  "2-OP 2:1 +FB",    "2-OP 3:1 +FB",   "2-OP 4:1 +FB",   "2-OP 5:1 +FB",   "2-OP 6:1 +FB", "2-OP 7:1 +FB", "2-OP 8:1 +FB", "2-OP 9:1 +FB",
    "3-OP 1:1:1",    "3-OP 2:1:1",      "3-OP 3:1:1",     "3-OP 5:1:1",     "3-OP 9:1:1",     "3-OP 2:2:1",   "3-OP 4:2:1",   "3-OP 8:2:1",
    "3-OP 1:1:1 +FB","3-OP 1:2:1 +FB",  "3-OP 1:3:1 +FB", "3-OP 1:5:1 +FB", "3-OP 1:9:1 +FB",
    "3-OP 1:1:2 +FB","3-OP 2:1:2 +FB",  "3-OP 3:1:2 +FB", "3-OP 5:1:2 +FB", "3-OP 9:1:2 +FB",
};
static const char *const kMisc[]                                         = {"Noise 1", "Noise 2", "Noise 3", "Sine Odd", "Sine All", "Sine Sync", "Pulse Fixed"};
static const char *const kModType[]                                      = {"Off", "FM", "PM"};
static const char *const kLfoWave1[]                                     = {"Triangle", "Saw Up", "Square", "Random", "Random Smooth"};
static const char *const kLfoWave2[]                                     = {"Triangle", "Saw Down", "Square", "Random", "Random Smooth"};
static const char *const kDest1[]                                        = {"Filter", "Pan", "Osc Mod", "Shape 1", "Shape 2", "Osc 2", "Shape 1+2"};
static const char *const kDest2[]                                        = {"Filter", "Res", "Osc Mod", "Shape 1", "Osc 1", "Osc 2", "Osc 1+2"};
static const char *const kDestEnv[]                                      = {"Filter", "Osc Mix", "Osc Mod", "Shape 2", "Osc 1", "Osc 2", "Osc 1+2"};
static const char *const kTypes[]                                        = {"LP", "HP", "BP", "Comb", "Multi", "Vocal"};
static const char *const kSlopes[]                                       = {"24 dB", "12 dB"};
static const char *const kTracks[]                                       = {"Off", "1/3", "2/3", "1"};
static const char *const kMonos[]                                        = {"Poly", "Legato", "Mono"};
static const char *const kVibratos[]                                     = {"Off", "Delay 1", "Aftertouch", "Delay 2", "Wheel", "Delay 3"};
static const char *const kOctaves[]                                      = {"-2", "-1", "0", "+1", "+2"};
static const char *const kChoruses[]                                     = {"Off", "1", "2", "3"};
static const char *const kReverbs[]                                      = {"Room", "Stage Soft", "Stage", "Hall Soft", "Hall"};
static const char *const kHeads[]                                        = {"-30 dB", "-24 dB", "-18 dB", "-12 dB", "-9 dB", "-6 dB", "-3 dB", "0 dB"};

static uint32_t local(uint32_t id) {
    return (id < (WA_SLOTS * kSlotStride)) ? (id % kSlotStride) : id;
}

const char * const * wa_names(uint32_t id) {
    switch (local(id)) {
        case kOsc1Wave:      return kWave1;

        case kOsc2Wave:      return kWave2;

        case kOsc1Fm:
        case kOsc2Fm:        return kFm;

        case kOsc1Table:     return wa_lib_names(eWaLibTable);

        case kOsc2Inst:      return wa_lib_names(eWaLibSample);

        case kOsc2Swave:     return wa_lib_names(eWaLibSwave);

        case kOsc1Misc:      return kMisc;

        case kOscModType:    return kModType;

        case kLfo1Wave:      return kLfoWave1;

        case kLfo2Wave:      return kLfoWave2;

        case kLfo1Dest:      return kDest1;

        case kLfo2Dest:      return kDest2;

        case kModDest:       return kDestEnv;

        case kFiltType:      return kTypes;

        case kFiltSlope:     return kSlopes;

        case kFiltTrack:     return kTracks;

        case kMono:          return kMonos;

        case kVibrato:       return kVibratos;

        case kOctave:        return kOctaves;

        case kChorus:        return kChoruses;

        case kReverbType:    return kReverbs;

        case kHeadroom:      return kHeads;

        case kOsc1Sync:
        case kOsc2Skip:
        case kLfo1Poly:
        case kLfo2Single:
        case kModAr:
        case kFiltVel:
        case kChord:
        case kSlotOn:
        case kDelayOn:
        case kDelayStereo:
        case kAmpOn:
        case kReverbOn:
        case kSustain:
        case kAntiAlias:
        case kTails:         return kOnOff;

        default:             return NULL;
    }
}

int wa_step(const double * values, uint32_t id) {
    return (int)lround(values[id] * gWaParams[id].stepCount);
}

static void seconds_text(double s, char * out, size_t len) {
    snprintf(out, len, (s < 0.01) ? "%.1f ms" : ((s < 1.0) ? "%.0f ms" : "%.2f s"), (s < 1.0) ? s * 1000.0 : s);
}

static void hertz_text(double hz, char * out, size_t len) {
    snprintf(out, len, (hz < 1000.0) ? "%.0f Hz" : "%.1f kHz", (hz < 1000.0) ? hz : hz / 1000.0);
}

bool wa_text(uint32_t id, const double * values, char * out, size_t len) {
    uint32_t            in    = local(id);
    int                 step  = wa_step(values, id);
    double              plain = gWaParams[id].plainMin + step;
    const char *const * names = wa_names(id);

    if (names != NULL) {
        snprintf(out, len, "%s", names[step]);
    } else if ((id < (WA_SLOTS * kSlotStride)) && (in >= kMorphFirst)) {
        snprintf(out, len, (step == 127) ? "Off" : "%+.0f", plain);
    } else {
        switch (in) {   // notes §1
            case kModAmount:    snprintf(out, len, "%+.1f", plain * 10.0 / ((plain < 0.0) ? 64.0 : 63.0));
                break;

            case kTreble:
            case kBass:         snprintf(out, len, "%+.1f dB", plain * 15.0 / ((plain < 0.0) ? 64.0 : 63.0));
                break;

            case kOsc2Semi:
            case kTranspose:    snprintf(out, len, "%+.0f st", plain);
                break;

            case kBendRange:    snprintf(out, len, "%.0f st", plain);
                break;

            case kOsc2Fine:     snprintf(out, len, "%+.0f ct", plain * 100.0 / 128.0);
                break;

            case kTune:         snprintf(out, len, "%+.0f ct", plain);
                break;

            case kVibratoRate:  snprintf(out, len, "%.1f Hz", 4.0 + (step * 0.04));
                break;

            case kDelayFeedback:
            case kVoices:       snprintf(out, len, "%.0f", plain);
                break;

            case kLfo1Rate:
            case kLfo2Rate:     snprintf(out, len, "%.2f Hz", wa_lfo_hertz(step));
                break;

            case kFreq:         hertz_text(13.75 * exp2(step / 12.0), out, len);
                break;

            case kModAttack:
            case kAmpAttack:
            case kFiltAttack:   seconds_text(wa_attack_seconds(step), out, len);
                break;

            case kModDecay:
            case kAmpDecay:
            case kAmpRelease:
            case kFiltDecay:
            case kFiltRelease:  seconds_text(3.0 * wa_decay_seconds(step), out, len);
                break;

            case kDelayTempo:   seconds_text(wa_delay_time(step / 65536.0), out, len);
                break;

            case kChord1:
            case kChord2:
            case kChord3:
            case kChord4:       snprintf(out, len, "%03X", (unsigned)step);
                break;

            case kProgram:      snprintf(out, len, "%d", step + 1);
                break;

            case kOscMix:       snprintf(out, len, "%.0f:%.0f", 100.0 - (step * 100.0 / 127.0), step * 100.0 / 127.0);
                break;

            default:            snprintf(out, len, "%.1f", step * 10.0 / gWaParams[id].stepCount);
                break;
        }
    }
    return true;
}

// ---- The table ------------------------------------------------------------------------------------------------

static void add(uint32_t id, const tRow * row, const char * before) {
    tSynthLibParam * p    = &gWaParams[id];
    int              span = row->top - row->low;

    snprintf(gTitles[id], sizeof(gTitles[id]), "%s%s", before, row->title);
    *p = (tSynthLibParam){
        id, gTitles[id], gTitles[id], (wa_names(id) != NULL) ? eSynthLibUnitIndexed : eSynthLibUnitGeneric, row->low, row->top,
        (double)(row->at - row->low) / span, span, SYNTHLIB_MIDI_NONE, (wa_names(id) != NULL) ? SYNTHLIB_PARAM_LIST : 0
    };
}

void wa_params_init(void) {
    static const char *const kMorphOf[WA_MORPHS] = {"Vel ", "Whl ", "Kbd "};
    char                     before[16];

    for (uint32_t s = 0; s < WA_SLOTS; s++) {
        for (uint32_t i = 0; i < kMorphFirst; i++) {
            snprintf(before, sizeof(before), "%c ", 'A' + (int)s);
            add((s * kSlotStride) + i, &kRows[i], before);
        }

        for (uint32_t i = 0; i < (WA_MORPHS * kMorphed); i++) {
            tRow row = {kRows[i % kMorphed].title, -127, 127, 0};

            snprintf(before, sizeof(before), "%c %s", 'A' + (int)s, kMorphOf[i / kMorphed]);
            add((s * kSlotStride) + kMorphFirst + i, &row, before);
        }
    }

    for (uint32_t i = WA_SLOTS * kSlotStride; i < kParamCount; i++) {
        add(i, &kShared[i - (WA_SLOTS * kSlotStride)], "");
    }

    gWaParams[kSlotOn].defaultNormalized = 1.0;   // slot A alone
    gWaParams[kWheel].midiControl        = SYNTHLIB_MIDI_MOD_WHEEL;
    gWaParams[kBend].midiControl         = SYNTHLIB_MIDI_PITCH_BEND;
    gWaParams[kPressure].midiControl     = SYNTHLIB_MIDI_AFTERTOUCH;
    gWaParams[kSustain].midiControl      = SYNTHLIB_MIDI_SUSTAIN;
    gWaParams[kWheel].flags             |= SYNTHLIB_PARAM_PICKUP;
    gWaParams[kProgram].flags           |= SYNTHLIB_PARAM_PROGRAM | SYNTHLIB_PARAM_NO_SAVE;
}
