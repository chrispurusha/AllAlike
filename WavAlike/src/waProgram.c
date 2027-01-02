/*
 * WavAlike - the reader for program files.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waProgram.md - "// notes §k" refers there.

#include <stdlib.h>
#include <string.h>

#include "waProgram.h"

#define HEADER          (24)
#define HEADER_LATER    (44)            // with a checksum
#define BODY_LEAST      (324)
#define SHAPED_FROM     (8)             // the version that gave saws and triangles a shape
#define VIBRATO_FROM    (7)
#define VIBRATO_RATE    (40)
#define SEMI_MOST       (48)
#define M               (0)             // a dial: three morphs of 8 bits, then 7 bits

typedef struct {
    const uint8_t * bytes;
    size_t          size, at;           // in bits
} tReader;

static const uint8_t kBits[eWaValues] = {
    [eWaOctave]   = 3, [eWaMono]       = 2, [eWaGlide]      = 7, [eWaVibrato] = 3, [eWaLfo1Wave]  = 3, [eWaLfo1Dest]       = 4, [eWaLfo1Poly] = 1,
    [eWaLfo2Wave] = 3, [eWaLfo2Dest]   = 4, [eWaLfo2Single] = 1, [eWaModDest] = 4, [eWaModStay]   = 1, [eWaOsc1Wave]       = 3, [eWaOsc1Fm]   = 7,
    [eWaOsc1Misc] = 7, [eWaOsc1Table]  = 7, [eWaOsc2Wave]   = 7, [eWaOsc2Fm]  = 7, [eWaOsc2Swave] = 7, [eWaOsc2Inst]       = 7, [eWaOsc2Skip] = 1,
    [eWaOsc1Sync] = 1, [eWaOscModType] = 2, [eWaFilterType] = 3, [eWaTrack]   = 2, [eWaSlope]     = 1, [eWaFilterVelocity] = 1, [eWaTreble]   = 7,
    [eWaBass]     = 7, [eWaChorus]     = 4,
};                                      // the rest are dials

static uint32_t take(tReader * r, int count) {
    uint32_t v = 0;

    for (int i = 0; i < count; i++, r->at++) {
        uint32_t byte = ((r->at >> 3) < r->size) ? r->bytes[r->at >> 3] : 0u;

        v = (v << 1) | ((byte >> (7 - (r->at & 7))) & 1u);
    }

    return v;
}

static int take_dial(tReader * r, int8_t morph[WA_MORPH_KINDS]) {
    for (int i = 0; i < WA_MORPH_KINDS; i++) {
        morph[i] = (int8_t)take(r, 8);
    }

    return (int)take(r, 7);
}

static void still(tWaSound * s, tWaValue which, int at) {
    s->value[which] = (int16_t)at;
    memset(s->morph[which], 0, WA_MORPH_KINDS);
}

static bool shapeless(int wave) {
    return (wave == eWaOscTriangle) || (wave == eWaOscSaw);
}

static void modernise(tWaSound * s) {   // notes §2
    bool first  = shapeless(s->value[eWaOsc1Wave]) && !s->value[eWaOsc1Sync];
    bool second = shapeless(s->value[eWaOsc2Wave]);
    int  to     = s->value[eWaLfo1Dest];     // 1: shape 1, 2: both, 3: shape 2

    if (first) {
        still(s, eWaOsc1Shape, 0);
    }

    if (second) {
        still(s, eWaOsc2Shape, 0);
    }

    if ((first && (to == 1)) || (first && second && (to == 2))) {
        still(s, eWaLfo1Amount, 0);
    } else if ((to == 2) && (first || second)) {
        s->value[eWaLfo1Dest] = first ? 3 : 1;
    }

    if ((first && (s->value[eWaLfo2Dest] == 1)) || (second && (to == 3))) {
        still(s, eWaLfo2Amount, 0);
    }

    if (second && (s->value[eWaModDest] == 1)) {
        still(s, eWaModAmount, 64);
    }
}

static void take_sound(tReader * r, tWaSound * s) {
    for (int i = 0; i < eWaValues; i++) {
        s->value[i] = (int16_t)((kBits[i] == M) ? take_dial(r, s->morph[i]) : (int)take(r, kBits[i]));
    }

    for (int i = 0; i < WA_MORPH_KINDS; i++) {
        if (abs(s->morph[eWaOsc2Semi][i]) > SEMI_MOST) {
            s->morph[eWaOsc2Semi][i] = 0;
        }
    }
}

bool wa_program_read(tWaProgram * p, const uint8_t * file, size_t size) {   // notes §1
    size_t  header = ((size > 4) && (file[4] == 1)) ? HEADER_LATER : HEADER;
    tReader r;
    int8_t  morph[WA_MORPH_KINDS];
    bool    both;
    int     version;

    memset(p, 0, sizeof(*p));

    if ((size < header + BODY_LEAST) || (memcmp(file, "CBIN", 4) != 0) || (memcmp(file + 8, "nwp", 3) != 0)) {
        return false;
    }
    r                   = (tReader){
        file + header, size - header, 0
    };
    version             = (int)take(&r, 8);

    if ((version < 6) || (version > 8)) {
        return false;
    }
    p->focus            = (uint8_t)take(&r, 1);
    both                = take(&r, 1) != 0;
    p->plays[0]         = both || (p->focus == 0);
    p->plays[1]         = both || (p->focus == 1);
    p->chordOn          = take(&r, 1) != 0;

    for (int i = 0; i < 48; i += 12) {
        p->chord |= (uint64_t)take(&r, 12) << i;
    }

    p->vibratoRate      = (uint8_t)take(&r, 7);
    r.at               += 98;                                        // not used
    take_sound(&r, &p->sound[0]);
    r.at               += 197;
    take_sound(&r, &p->sound[1]);
    r.at               += 197;
    p->fx.ampOn         = (uint8_t)take(&r, 1);
    p->fx.drive         = (uint8_t)take(&r, 7);
    p->fx.delayTempo    = (uint16_t)take(&r, 16);
    p->fx.delayFeedback = (uint8_t)take(&r, 2);
    p->fx.delayStereo   = (uint8_t)take(&r, 1);
    p->fx.delayAmount   = (uint8_t)take_dial(&r, morph);
    p->fx.delayMorph    = morph[eWaWheel];
    p->fx.delayOn       = (uint8_t)take(&r, 1);
    p->fx.reverbType    = (uint8_t)take(&r, 3);
    p->fx.reverbMix     = (uint8_t)take(&r, 7);
    p->fx.reverbOn      = (uint8_t)take(&r, 1);

    for (int i = 0; (version < SHAPED_FROM) && (i < 2); i++) {
        modernise(&p->sound[i]);
    }

    if (version < VIBRATO_FROM) {
        p->vibratoRate = VIBRATO_RATE;
    }
    return true;
}
