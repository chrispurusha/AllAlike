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
// Notes: Docs/code-notes/uaModEnv.md - "// notes §k" refers there.

#ifndef __UA_MOD_ENV_H__
#define __UA_MOD_ENV_H__

#include <stdbool.h>
#include <stdint.h>

#include "emuBank.h"

#define UA_MOD_ENV_STAGES    (6)      // Attack 1, Attack 2, Decay 1, Decay 2 (held), Release 1, Release 2
#define UA_MOD_ENV_TICK_S    (0.01)   // notes §1: it moves once every 10 ms

// notes §2: the filter envelope as the E5000 stores it, a rate 0-127 and a signed level byte a stage
typedef struct {
    uint8_t rate[UA_MOD_ENV_STAGES];
    int8_t  level[UA_MOD_ENV_STAGES];
} tUaModEnvelope;

typedef struct {
    int32_t value;     // notes §3: level << 9
    int32_t target;
    int     stage;
    bool    running;
} tUaModEnvState;

void ua_mod_env_from_bank(const tEmuEnvelope * stored, tUaModEnvelope * out);  // notes §2
void ua_mod_env_start(tUaModEnvState * s, const tUaModEnvelope * e);
void ua_mod_env_retrigger(tUaModEnvState * s, const tUaModEnvelope * e);       // notes §5: from its start again, from where it is
void ua_mod_env_release(tUaModEnvState * s, const tUaModEnvelope * e);
void ua_mod_env_tick(tUaModEnvState * s, const tUaModEnvelope * e);            // notes §3
int ua_mod_env_step(int rate);                                                 // notes §3: how far a rate moves in a tick
int ua_mod_env_output(const tUaModEnvState * s);                               // notes §4: -4064..4064

#endif // __UA_MOD_ENV_H__
