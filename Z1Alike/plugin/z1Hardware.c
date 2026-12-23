/*
 * Z1Alike - the link to a Korg Z1: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/z1Hardware.md - "// notes §k" refers there.

#include <string.h>

#include "z1Hardware.h"

#define CHANNEL_AT      (2)           // notes §2: 0x30 | the Z1's global channel
#define MODEL           (0x46)
#define DUMP_REQUEST    (0x1C)        // notes §3
#define PROGRAM_DUMP    (0x4C)

// notes §2: the whole program as the current-program dump, which the Z1 takes into its edit buffer
static uint32_t sound_message(const uint8_t * single, int part, uint8_t device, uint8_t * out) {
    (void)part;
    memcpy(out, single, Z1_SINGLE_LENGTH);
    out[CHANNEL_AT] = (uint8_t)(0x30 | (device & 0x0F));
    return Z1_SINGLE_LENGTH;
}

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[9] = {0xF0, 0x42, (uint8_t)(0x30 | (device & 0x0F)), MODEL, DUMP_REQUEST, (uint8_t)(index / Z1_BANK_SIZE), (uint8_t)(index % Z1_BANK_SIZE), 0x00, 0xF7};

    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

// notes §3: only the programs are kept
static tHardwareMessage judge(const uint8_t * m, size_t length) {
    return ((length > 8) && (m[1] == 0x42) && (m[4] == PROGRAM_DUMP)) ? eHardwareMessageSound : eHardwareMessageDrop;
}

static const tHardwareLinkDesc kLink = {
    .client         = "Z1Alike",
    .presetsPath    = z1_presets_path,
    .defaultPort    = "",
    .soundMessage   = sound_message,
    .soundLength    = Z1_SINGLE_LENGTH,
    .soundMessages  =                1,
    .settle         =              0.2,
    .interval       =              0.5,
    .request        = request,
    .judge          = judge,
    .sounds         = 2 * Z1_BANK_SIZE,    // banks A and B
    .firstWait      =              5.0,
    .quiet          =              3.0,
    .identity       = {0x42,           MODEL}, // notes §4
    .identityLength =                2,
};

void z1_hardware_init(void) {
    hardware_link_init(&kLink);
}
