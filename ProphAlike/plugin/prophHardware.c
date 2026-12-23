/*
 * ProphAlike - the link to a Korg Prophecy: its messages, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/prophHardware.md - "// notes §k" refers there.

#include <string.h>
#include <stdatomic.h>
#include <stdio.h>

#include "prophHardware.h"

#define CHANNEL_AT      (2)           // notes §2: 0x30 | the Prophecy's global channel
#define MODEL           (0x41)
#define DUMP_REQUEST    (0x1C)        // notes §3
#define PROGRAM_DUMP    (0x4C)

// notes §2: the whole program as the current-program dump, which the Prophecy takes into its edit buffer
static uint32_t sound_message(const uint8_t * single, int part, uint8_t device, uint8_t * out) {
    (void)part;
    memcpy(out, single, PROPH_SINGLE_LENGTH);
    out[CHANNEL_AT] = (uint8_t)(0x30 | (device & 0x0F));
    return PROPH_SINGLE_LENGTH;
}

static uint32_t request(int index, uint8_t device, uint8_t * out) {
    const uint8_t m[9] = {0xF0, 0x42, (uint8_t)(0x30 | (device & 0x0F)), MODEL, DUMP_REQUEST, (uint8_t)(index / PROPH_BANK_SIZE), (uint8_t)(index % PROPH_BANK_SIZE), 0x00, 0xF7};

    memcpy(out, m, sizeof(m));
    return sizeof(m);
}

// notes §3: only the programs are kept
static tHardwareMessage judge(const uint8_t * m, size_t length) {
    return ((length > 8) && (m[1] == 0x42) && (m[4] == PROGRAM_DUMP)) ? eHardwareMessageSound : eHardwareMessageDrop;
}

static const tHardwareLinkDesc kLink = {
    .client         = "ProphAlike",
    .presetsPath    = proph_presets_path,
    .defaultPort    = "",
    .soundMessage   = sound_message,
    .soundLength    = PROPH_SINGLE_LENGTH,
    .soundMessages  =                   1,
    .settle         =                 0.2,
    .interval       =                 0.5,
    .request        = request,
    .judge          = judge,
    .sounds         = 2 * PROPH_BANK_SIZE,    // banks A and B
    .firstWait      =                 5.0,
    .quiet          =                 3.0,
    .identity       = {0x42,              MODEL}, // notes §4
    .identityLength =                   2,
};

void proph_hardware_init(void) {
    hardware_link_init(&kLink);
}

// ---- CC In - notes §5 -------------------------------------------------------------------------------------------

#define PARAMETER_CHANGE    (0x41)    // what the instrument sends as its panel moves
#define CURRENT_REQUEST     (0x10)
#define CURRENT_DUMP        (0x40)
#define FOLLOW_QUIET_S      (0.15)
#define FOLLOW_WAIT_S       (1.0)

static bool                    gFollowing;
static _Atomic double          gFollowEdited; // when the last panel edit came, 0 for none since the last request
static _Atomic bool            gFollowReady;
static double                  gFollowAsked;
static uint8_t                 gFollowSingle[PROPH_SINGLE_LENGTH];
static char                    gFollowPort[256];
static _Atomic uint8_t         gFollowChannel;

// A panel edit, or the program asked for after one
static void follow_message(const uint8_t * m, size_t length) {
    if ((length < 6) || (m[1] != 0x42) || (m[CHANNEL_AT] != (0x30 | atomic_load(&gFollowChannel))) || (m[3] != MODEL)) {
        return;
    }

    if (m[4] == PARAMETER_CHANGE) {
        atomic_store(&gFollowEdited, hardware_link_seconds());
    } else if ((m[4] == CURRENT_DUMP) && (length == PROPH_SINGLE_LENGTH) && !atomic_load(&gFollowReady)) {
        memcpy(gFollowSingle, m, PROPH_SINGLE_LENGTH);
        gFollowSingle[CHANNEL_AT] = 0x30;
        atomic_store(&gFollowReady, true);
    }
}

// Once the panel has been still a moment, ask for the program it made
bool proph_hardware_follow(uint8_t device, bool on, uint8_t single[PROPH_SINGLE_LENGTH]) {
    double now = hardware_link_seconds();

    if (!on || (hardware_link_port()[0] == '\0')) {
        if (gFollowing) {
            gFollowing = false;
            (void)hardware_link_listen(NULL);
        }
        return false;
    }
    atomic_store(&gFollowChannel, device & 0x0F);

    if (!gFollowing || (strcmp(hardware_link_port(), gFollowPort) != 0)) {
        snprintf(gFollowPort, sizeof(gFollowPort), "%s", hardware_link_port());
        atomic_store(&gFollowEdited, 0.0);
        atomic_store(&gFollowReady, false);
        gFollowAsked = 0.0;
        gFollowing   = (hardware_link_listen(follow_message) == eHardwareSent);

        if (!gFollowing) {
            return false;
        }
    }

    if (atomic_load(&gFollowReady)) {
        memcpy(single, gFollowSingle, PROPH_SINGLE_LENGTH);
        atomic_store(&gFollowReady, false);
        gFollowAsked = 0.0;
        return true;
    }
    double edited = atomic_load(&gFollowEdited);

    if ((gFollowAsked > 0.0) && ((now - gFollowAsked) > FOLLOW_WAIT_S)) {
        gFollowAsked = 0.0;   // nothing came: the next edit asks again
    }

    if ((edited > 0.0) && (gFollowAsked == 0.0) && ((now - edited) >= FOLLOW_QUIET_S) && (hardware_link_read_state() == eHardwareReadIdle)) {
        const uint8_t request[7] = {0xF0, 0x42, (uint8_t)(0x30 | (device & 0x0F)), MODEL, CURRENT_REQUEST, 0x00, 0xF7};

        atomic_store(&gFollowEdited, 0.0);
        gFollowAsked = now;
        (void)hardware_link_send(request, sizeof(request));
    }
    return false;
}
