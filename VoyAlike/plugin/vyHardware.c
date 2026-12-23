/*
 * VoyAlike - the link to a Voyager: its panel dump asked for and sent, over SynthLib's hardwareLink.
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
// Notes: Docs/code-notes/vyHardware.md - "// notes §k" refers there.

#include <pthread.h>
#include <string.h>

#include "vyHardware.h"
#include "vyVoyager.h"

static const tHardwareLinkDesc kLink      = {
    .client      = "VoyAlike",
    .presetsPath = vy_presets_path,
    .defaultPort = "Voyager",    // notes §1: until one is chosen in Voyager > MIDI Port
    .partOfName  = true,
};

void vy_hardware_init(void) {
    hardware_link_init(&kLink);
}

// ---- the Voyager's panel - notes §5 ----------------------------------------------------------------------------

static pthread_mutex_t         gReplyLock = PTHREAD_MUTEX_INITIALIZER;
static uint8_t                 gPanel[VY_VOYAGER_PANEL_LENGTH];
static bool                    gPanelReady;

// A Panel Dump arrived whole: it answers vy_hardware_panel_request()
static void take_message(const uint8_t * m, size_t length) {
    if (vy_voyager_is_panel(m, length)) {
        pthread_mutex_lock(&gReplyLock);
        memcpy(gPanel, m, VY_VOYAGER_PANEL_LENGTH);
        gPanelReady = true;
        pthread_mutex_unlock(&gReplyLock);
    }
}

tHardwareResult vy_hardware_panel_request(void) {
    static const uint8_t kRequest[6] = {0xF0, 0x04, 0x01, 0x00, 0x05, 0xF7};
    tHardwareResult      result      = (hardware_link_port_index() >= 0) ? hardware_link_listen(take_message) : eHardwareNotFound;

    if (result == eHardwareSent) {
        pthread_mutex_lock(&gReplyLock);
        gPanelReady = false;
        pthread_mutex_unlock(&gReplyLock);
        result      = hardware_link_send(kRequest, sizeof(kRequest));
    }
    return result;
}

bool vy_hardware_panel_poll(uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    bool ready;

    pthread_mutex_lock(&gReplyLock);
    ready       = gPanelReady;

    if (ready) {
        memcpy(panel, gPanel, VY_VOYAGER_PANEL_LENGTH);
    }
    gPanelReady = false;
    pthread_mutex_unlock(&gReplyLock);
    return ready;
}

tHardwareResult vy_hardware_send_panel(const uint8_t panel[VY_VOYAGER_PANEL_LENGTH]) {
    return hardware_link_send(panel, VY_VOYAGER_PANEL_LENGTH);
}
