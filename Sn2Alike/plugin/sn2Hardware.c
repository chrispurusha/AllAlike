/*
 * Sn2Alike - the link to a Supernova II: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/sn2Hardware.md - "// notes §k" refers there.

#include <string.h>

#include "sn2Hardware.h"

#define MAIN_LENGTH       (297)
#define MAIN_DATA         (286)
#define EXT_DATA          (88)
#define SOURCE_DATA_AT    (10)
#define COMMAND_AT        (7)
#define EDIT_MAIN         (0x00)
#define EDIT_EXT          (0x1E)
#define FORMAT            (0x09)
#define ALL_PROGRAMS      (0x04)    // notes §3
#define PROGRAM_EXT       (0x1F)
#define PERFORMANCE       (0x07)

static const uint8_t kHeader[6] = {0xF0, 0x00, 0x20, 0x29, 0x01, 0x24};

// notes §2: header, device, command, format, the program's data, end - the main message, then the extension
static uint32_t sound_message(const uint8_t * single, int part, uint8_t device, uint8_t * out) {
    uint32_t length = (part == 0) ? MAIN_DATA : EXT_DATA;

    memcpy(out, kHeader, sizeof(kHeader));
    out[6]          = device;
    out[7]          = (part == 0) ? EDIT_MAIN : EDIT_EXT;
    out[8]          = FORMAT;
    memcpy(&out[9], &single[SOURCE_DATA_AT + ((part == 0) ? 0 : MAIN_LENGTH)], length);
    out[9 + length] = 0xF7;
    return 10 + length;
}

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    (void)index;
    memcpy(out, kHeader, sizeof(kHeader));
    out[6] = device;
    out[7] = ALL_PROGRAMS;
    out[8] = 0xF7;
    return 9;
}

// The programs come first; the first performance means they have all passed
static tHardwareMessage judge(const uint8_t * m, size_t length) {
    uint8_t command = (length > (COMMAND_AT + 1)) ? m[COMMAND_AT] : 0;

    return (command == PERFORMANCE) ? eHardwareMessageEnd : ((command == PROGRAM_EXT) ? eHardwareMessageSound : eHardwareMessageKeep);
}

static const tHardwareLinkDesc kLink = {
    .client         = "Sn2Alike",
    .presetsPath    = sn2_presets_path,
    .defaultPort    = "",
    .soundMessage   = sound_message,
    .soundLength    = SN2_SINGLE_LENGTH,
    .soundMessages  =                 2,
    .settle         =               0.2,
    .interval       =               0.5,
    .request        = request,
    .judge          = judge,
    .firstWait      =              15.0,
    .quiet          =               4.0,
    .identity       = {0x00, 0x20, 0x29},    // notes §4
    .identityLength =                 3,
};

void sn2_hardware_init(void) {
    hardware_link_init(&kLink);
}
