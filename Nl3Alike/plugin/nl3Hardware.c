/*
 * Nl3Alike - the link to a Nord Lead 3: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/nl3Hardware.md - "// notes §k" refers there.

#include <string.h>

#include "nl3Hardware.h"

#define REQUEST_FROM_MEMORY    (0x31)
#define FROM_SLOT              (0x20)

// notes §2: the program into Slot A, as one message
static uint32_t sound_message(const uint8_t * single, int part, uint8_t device, uint8_t * out) {
    (void)part;
    memcpy(out, single, NL3_SINGLE_LENGTH);
    out[2] = device;
    out[4] = FROM_SLOT;
    out[5] = 0;
    out[6] = 0;
    return NL3_SINGLE_LENGTH;
}

// notes §3: one memory location
static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[8] = {0xF0, 0x33, device, 0x09, REQUEST_FROM_MEMORY, (uint8_t)(index / NL3_BANK_SIZE), (uint8_t)(index % NL3_BANK_SIZE), 0xF7};

    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

static tHardwareMessage judge(const uint8_t * m, size_t length) {
    (void)m;
    return (length == NL3_SINGLE_LENGTH) ? eHardwareMessageSound : eHardwareMessageKeep;
}

static const tHardwareLinkDesc kLink = {
    .client        = "Nl3Alike",
    .presetsPath   = nl3_presets_path,
    .defaultPort   = "",
    .soundMessage  = sound_message,
    .soundLength   = NL3_SINGLE_LENGTH,
    .soundMessages =                 1,
    .settle        =               0.2,
    .interval      =               0.5,
    .request       = request,
    .judge         = judge,
    .sounds        = NL3_PRESETS,
    .firstWait     =              15.0,
    .skip          =               0.6,// notes §3: an empty location does not answer
};

void nl3_hardware_init(void) {
    hardware_link_init(&kLink);
}
