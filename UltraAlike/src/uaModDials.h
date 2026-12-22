/*
 * UltraAlike - a sampler (a placeholder on a sample player's engine), as a VST3 and Audio Unit instrument.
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
// Notes: Docs/code-notes/uaModDials.md - "// notes §k" refers there.

#ifndef __UA_MOD_DIALS_H__
#define __UA_MOD_DIALS_H__

#include <stdbool.h>

#include "emuBank.h"

#define UA_MOD_ENVS    (2)   // the filter envelope, then the auxiliary

// notes §1: a bank voice's modulation as the panel shows it - lists as indices into the names below
typedef struct {
    bool set;                                   // notes §1: false until a preset's values are on the dials - the voices then play the bank as stored
    int  filterType, freq, q;
    int  envRate[UA_MOD_ENVS][EMU_ENV_STAGES];  // 0..127
    int  envLevel[UA_MOD_ENVS][EMU_ENV_STAGES]; // -100..100
    int  lfoRate[2], lfoShape[2], lfoDelay[2], lfoVariation[2], lfoSync[2];
    int  lag[2];
    int  morph[EMU_MORPHS];                                                 // notes §5: the morphing filter types' own settings, 0..127
    int  chorus, chorusWidth, chorusDelay;                                  // notes §5: 0..127, 0..128 (the widest), -32..32
    int  startOffset, glide;                                                // 0..127
    int  cordSource[EMU_CORDS], cordDest[EMU_CORDS], cordAmount[EMU_CORDS]; // amount -100..100
} tUaModDials;

// notes §2: the lists, each ending in "Other" - a bank's value the list does not hold
int ua_filter_type_of_step(int step);   // the bank's number, 0x7F for Other
extern const char *const gUaFilterTypeNames[];
extern const char *const gUaLfoShapeNames[];
extern const char *const gUaLfoSyncNames[];
extern const char *const gUaCordSourceNames[];
extern const char *const gUaCordDestNames[];
#define UA_FILTER_TYPES    (23)
#define UA_LFO_SHAPES      (18)
#define UA_CORD_SOURCES    (58)
#define UA_CORD_DESTS      (58)

uint8_t ua_mod_dials_filter_type(const tUaModDials * dials);   // notes §4: the type a dial names, 0xFF for Other
bool ua_mod_dials_equal(const tUaModDials * a, const tUaModDials * b);
void ua_mod_dials_from_zone(const tEmuZone * zone, tUaModDials * out);
// notes §3: a zone with every dial's movement from the reference added - numbers step for step, a list replaced
void ua_mod_dials_apply(tEmuZone * zone, const tUaModDials * dials, const tUaModDials * ref);

#endif
