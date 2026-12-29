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
// Notes: Docs/code-notes/tpWide.md - "// notes §k" refers there.

#include "tpWide.h"

static int held(int x, int low, int high) {
    return (x < low) ? low : ((x > high) ? high : x);
}

static int part_of(uint32_t id, int * low, int * high) {   // which of the eight has this value, -1 none
    *low  = 0;
    *high = 127;

    switch (id) {
        case eTpFreq1:
        case eTpFreq2:         *high = 120;
            return eTpWidePitch;

        case eTpFreq3:
        case eTpFreq4:         *low  = 40;
            *high                    = 88;
            return eTpWidePitch;

        case eTpFeedback:      return eTpWideFeedback;

        case eTpCutoff:        *high = 164;
            return eTpWideCutoff;

        case eTpResonance:     return eTpWideResonance;

        case eTpAudioMod:      return eTpWideAudioMod;

        case eTpHighpass:      return eTpWideHighpass;

        case eTpPitchEnv + 1:
        case eTpFilterEnv + 1:
        case eTpAmpEnv + 1:
        case eTpAux1Env + 1:
        case eTpAux2Env + 1:   return eTpWideAttack;

        case eTpPitchEnv + 2:
        case eTpFilterEnv + 2:
        case eTpAmpEnv + 2:
        case eTpAux1Env + 2:
        case eTpAux2Env + 2:   return eTpWideDecay;

        default:               return -1;
    }
}

bool tpw_touches(uint32_t id) {
    int low, high;

    return part_of(id, &low, &high) >= 0;
}

static int limited(const int all[TP_ENVELOPES], int by, int value) {   // a ceiling that comes down, or a floor that goes up
    int least = all[0], most = all[0];

    for (int i = 1; i < TP_ENVELOPES; i++) {
        least = (all[i] < least) ? all[i] : least;
        most  = (all[i] > most) ? all[i] : most;
    }

    int limit = held(((by < 0) ? most : least) + by, 0, 127);

    return (by < 0) ? ((value > limit) ? limit : value) : ((value < limit) ? limit : value);
}

int tpw_value(const tTpWide * w, uint32_t id, int value) {
    int low, high, part = part_of(id, &low, &high);

    if ((part < 0) || (w->at[part] == TP_WIDE_REST)) {
        return value;
    }
    int at = w->at[part], by = at - TP_WIDE_REST;

    switch (part) {
        case eTpWidePitch:  return held(value + by, low, high);

        case eTpWideAttack: return limited(w->attack, by, value);

        case eTpWideDecay:  return limited(w->decay, by, value);

        default:            return (by > 0) ? value + ((by * (high - value)) / 128) : (value * at) / TP_WIDE_REST;
    }
}

int tpw_moved(int at, int slider, int amount) {
    return held(at + held((slider * (amount - 127)) / 127, -127, 127), 0, TP_WIDE_TOP);
}
