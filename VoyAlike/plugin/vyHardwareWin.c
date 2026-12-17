/*
 * VoyAlike - the link to the instrument on Windows: not yet. Every send reports no MIDI.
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

// The Windows build compiles this in place of vyHardware.c, whose CoreMIDI has no Windows counterpart yet.
// The claim always succeeds: with nothing sent, two instances cannot fight over the instrument.

#include <stdio.h>
#include <string.h>

#include "vyHardware.h"

bool vy_hardware_claim(int * lock) {
    *lock = 0;
    return true;
}

void vy_hardware_release(int * lock) {
    *lock = -1;
}

tVyHardwareResult vy_hardware_send(const uint8_t * data, uint32_t length) {
    (void)data;
    (void)length;
    return eVyHardwareNoMidi;
}

tVyHardwareResult vy_hardware_send_to_edit_buffer(uint8_t dump[VY_DUMP_LENGTH]) {
    (void)dump;
    return eVyHardwareNoMidi;
}

tVyHardwareResult vy_hardware_store_to_slot(uint8_t dump[VY_DUMP_LENGTH], int number) {
    (void)dump;
    (void)number;
    return eVyHardwareNoMidi;
}

tVyHardwareResult vy_hardware_backup_start(void) {
    return eVyHardwareNoMidi;
}

bool vy_hardware_backup_poll(int * asked, int * found) {
    *asked = 0;
    *found = 0;
    return true;
}

void vy_hardware_backup_cancel(void) {
}

int vy_hardware_backup_take(uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]) {
    (void)dumps;
    return 0;
}

const char * vy_hardware_port_name(void) {
    return "";
}

void vy_hardware_set_port_name(const char * name) {
    (void)name;
}

int vy_hardware_ports(char names[][VY_HARDWARE_PORT_NAME], int max) {
    (void)names;
    (void)max;
    return 0;
}

tVyHardwareResult vy_hardware_panel_request(void) {
    return eVyHardwareNoMidi;
}

bool vy_hardware_panel_poll(uint8_t panel[149]) {
    (void)panel;
    return false;
}

tVyHardwareResult vy_hardware_send_panel(const uint8_t panel[149]) {
    (void)panel;
    return eVyHardwareNoMidi;
}
