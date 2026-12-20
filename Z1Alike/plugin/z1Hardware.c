/*
 * Z1Alike - the link to a Z1: the sound into its edit buffer, its programs read back, over CoreMIDI.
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

#include <fcntl.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <time.h>
#include <unistd.h>

#include <CoreMIDI/CoreMIDI.h>

#include "z1Hardware.h"

#define CHANNEL_AT      (2)           // notes §2: 0x30 | the Z1's global channel
#define DUMP_REQUEST    (0x1C)        // notes §3
#define PROGRAM_DUMP    (0x4C)
#define PROGRAMS        (256)         // banks A and B

static MIDIClientRef gClient = 0;
static MIDIPortRef   gPort   = 0;

static bool endpoint_name(MIDIEndpointRef endpoint, char * out, size_t len) {
    CFStringRef name = NULL;

    if ((MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) != noErr) || (name == NULL)) {
        return false;
    }
    bool        ok   = CFStringGetCString(name, out, (CFIndex)len, kCFStringEncodingUTF8);

    CFRelease(name);
    return ok;
}

static MIDIEndpointRef find_endpoint(const char * port, bool output) {
    ItemCount n = output ? MIDIGetNumberOfDestinations() : MIDIGetNumberOfSources();

    for (ItemCount i = 0; (port != NULL) && (port[0] != '\0') && (i < n); i++) {
        MIDIEndpointRef e = output ? MIDIGetDestination(i) : MIDIGetSource(i);
        char            text[256];

        if (endpoint_name(e, text, sizeof(text)) && (strcmp(text, port) == 0)) {
            return e;
        }
    }

    return 0;
}

int z1_hardware_port_count(void) {
    ItemCount n = MIDIGetNumberOfDestinations();

    return (n > Z1_HARDWARE_MAX_PORTS) ? Z1_HARDWARE_MAX_PORTS : (int)n;
}

bool z1_hardware_port_name(int index, char * out, size_t len) {
    return endpoint_name(MIDIGetDestination((ItemCount)index), out, len);
}

// notes §1
bool z1_hardware_claim(int * lock) {
    char path[1100];

    if (*lock >= 0) {
        return true;
    }
    snprintf(path, sizeof(path), "%s", z1_presets_path());
    snprintf(strrchr(path, '/') + 1, 32, "hardware.lock");
    *lock = open(path, O_RDWR | O_CREAT, 0644);

    if ((*lock >= 0) && (flock(*lock, LOCK_EX | LOCK_NB) == 0)) {
        return true;
    }

    if (*lock >= 0) {
        close(*lock);
    }
    *lock = -1;
    return false;
}

void z1_hardware_release(int * lock) {
    if (*lock >= 0) {
        close(*lock);
        *lock = -1;
    }
}

static bool client_ready(void) {
    if ((gClient == 0) && (MIDIClientCreate(CFSTR("Z1Alike"), NULL, NULL, &gClient) != noErr)) {
        gClient = 0;
        return false;
    }

    if ((gPort == 0) && (MIDIOutputPortCreate(gClient, CFSTR("Out"), &gPort) != noErr)) {
        gPort = 0;
        return false;
    }
    return true;
}

static tZ1HardwareResult send_bytes(const char * port, const uint8_t * data, uint32_t length) {
    if (!client_ready()) {
        return eZ1HardwareNoMidi;
    }
    MIDIEndpointRef  dest   = find_endpoint(port, true);

    if (dest == 0) {
        return eZ1HardwareNotFound;
    }
    Byte             buffer[1024];
    MIDIPacketList * list   = (MIDIPacketList *)buffer;
    MIDIPacket *     packet = MIDIPacketListInit(list);

    packet = MIDIPacketListAdd(list, sizeof(buffer), packet, 0, length, data);
    return ((packet != NULL) && (MIDISend(gPort, dest, list) == noErr)) ? eZ1HardwareSent : eZ1HardwareNoMidi;
}

// notes §2: the whole program as the current-program dump, which the Z1 takes into its edit buffer
tZ1HardwareResult z1_hardware_send_main(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device) {
    uint8_t m[Z1_SINGLE_LENGTH];

    memcpy(m, single, Z1_SINGLE_LENGTH);
    m[CHANNEL_AT] = (uint8_t)(0x30 | (device & 0x0F));
    return send_bytes(port, m, Z1_SINGLE_LENGTH);
}

tZ1HardwareResult z1_hardware_send_extension(const uint8_t single[Z1_SINGLE_LENGTH], const char * port, uint8_t device) {
    (void)single;   // notes §2: a Z1 program is one message
    (void)port;
    (void)device;
    return eZ1HardwareSent;
}

// ---- reading the programs - notes §3 --------------------------------------------------------------------------

#define READ_LIMIT      (PROGRAMS * 700)
#define READ_WAIT_S     (5.0)      // for the first program
#define READ_QUIET_S    (3.0)      // for each after it

static MIDIPortRef     gReadPort   = 0;
static MIDIEndpointRef gReadSource = 0;
static uint8_t *       gRead;
static _Atomic size_t  gReadLength;
static _Atomic int     gReadPrograms;
static _Atomic bool    gReadActive;
static _Atomic double  gReadLast;
static double          gReadStarted;
static size_t          gReadMessage;
static char            gReadPortName[256];
static uint8_t         gReadChannel;

static double now_s(void) {
    return (double)clock_gettime_nsec_np(CLOCK_MONOTONIC) * 1e-9;
}

static tZ1HardwareResult request_program(int index) {
    uint8_t request[9] = {0xF0, 0x42, (uint8_t)(0x30 | gReadChannel), 0x46, DUMP_REQUEST, (uint8_t)(index / 128), (uint8_t)(index % 128), 0x00, 0xF7};

    return send_bytes(gReadPortName, request, sizeof(request));
}

static void read_byte(uint8_t b) {
    size_t at  = atomic_load(&gReadLength);

    if ((b >= 0xF8) || (at >= READ_LIMIT)) {
        return;
    }

    if (b == 0xF0) {
        gReadMessage = at;
    }
    gRead[at] = b;
    atomic_store(&gReadLength, at + 1);

    if (b != 0xF7) {
        return;
    }

    if (((at - gReadMessage) < 8) || (gRead[gReadMessage + 1] != 0x42) || (gRead[gReadMessage + 4] != PROGRAM_DUMP)) {
        atomic_store(&gReadLength, gReadMessage);   // notes §3: only the programs are kept
        return;
    }
    int    got = atomic_fetch_add(&gReadPrograms, 1) + 1;

    if (got < PROGRAMS) {
        (void)request_program(got);
    }
}

#define IDENTIFY_WAIT_S    (2.0)

static _Atomic bool gIdentifying;
static _Atomic int  gIdentified = -1;
static double       gIdentifyStarted;

// notes §4: the universal identity reply, F0 7E <channel> 06 02 then Korg's 42 and the Z1's 46
static void identify_byte(uint8_t b) {
    static uint8_t m[7];
    static int     n = 7;

    if (b == 0xF0) {
        n = 0;
    }

    if (n >= 7) {
        return;
    }
    m[n++] = b;

    if ((n == 7) && (m[1] == 0x7E) && (m[3] == 0x06) && (m[4] == 0x02) && (m[5] == 0x42) && (m[6] == 0x46)) {
        atomic_store(&gIdentified, (int)(m[2] & 0x0F));
        atomic_store(&gIdentifying, false);
    }
}

static void read_input(const MIDIPacketList * list, void * port, void * source) {
    const MIDIPacket * packet = &list->packet[0];

    (void)port;
    (void)source;

    for (UInt32 i = 0; i < list->numPackets; i++) {
        for (UInt16 k = 0; k < packet->length; k++) {
            if (atomic_load(&gIdentifying)) {
                identify_byte(packet->data[k]);
            } else if (atomic_load(&gReadActive)) {
                read_byte(packet->data[k]);
            }
        }

        packet = MIDIPacketNext(packet);
    }

    atomic_store(&gReadLast, now_s());
}

static bool listen_to(const char * port) {
    if (!client_ready()) {
        return false;
    }

    if ((gReadPort == 0) && (MIDIInputPortCreate(gClient, CFSTR("In"), read_input, NULL, &gReadPort) != noErr)) {
        gReadPort = 0;
        return false;
    }
    gReadSource = find_endpoint(port, false);

    if ((gReadSource == 0) || (MIDIPortConnectSource(gReadPort, gReadSource, NULL) != noErr)) {
        gReadSource = 0;
        return false;
    }
    return true;
}

tZ1HardwareResult z1_hardware_read_start(const char * port, uint8_t device) {
    z1_hardware_read_stop();

    if ((gRead == NULL) && ((gRead = (uint8_t *)malloc(READ_LIMIT)) == NULL)) {
        return eZ1HardwareNoMidi;
    }
    atomic_store(&gReadLength, 0);
    atomic_store(&gReadPrograms, 0);
    atomic_store(&gReadLast, 0.0);
    gReadMessage = 0;
    gReadChannel = device & 0x0F;
    snprintf(gReadPortName, sizeof(gReadPortName), "%s", (port != NULL) ? port : "");

    if (!listen_to(port)) {
        return eZ1HardwareNotFound;
    }
    gReadStarted = now_s();
    atomic_store(&gReadActive, true);
    return request_program(0);
}

tZ1HardwareResult z1_hardware_identify_start(const char * port) {
    static const uint8_t request[6] = {0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7};   // identity request, to every device

    if (atomic_load(&gReadActive) || (port == NULL) || (port[0] == '\0')) {
        return eZ1HardwareNotFound;   // a read is listening already
    }

    if (!listen_to(port)) {
        return eZ1HardwareNotFound;
    }
    atomic_store(&gIdentified, -1);
    gIdentifyStarted = now_s();
    atomic_store(&gIdentifying, true);
    return send_bytes(port, request, sizeof(request));
}

int z1_hardware_identified(void) {
    int id = atomic_exchange(&gIdentified, -1);

    if ((id >= 0) || (atomic_load(&gIdentifying) && ((now_s() - gIdentifyStarted) > IDENTIFY_WAIT_S))) {
        atomic_store(&gIdentifying, false);

        if (!atomic_load(&gReadActive) && (gReadPort != 0) && (gReadSource != 0)) {
            MIDIPortDisconnectSource(gReadPort, gReadSource);
            gReadSource = 0;
        }
    }
    return id;
}

tZ1ReadState z1_hardware_read_state(void) {
    if (!atomic_load(&gReadActive)) {
        return eZ1ReadIdle;
    }

    if (atomic_load(&gReadPrograms) >= PROGRAMS) {
        return eZ1ReadDone;
    }

    if (atomic_load(&gReadPrograms) == 0) {
        return ((now_s() - gReadStarted) > READ_WAIT_S) ? eZ1ReadTimedOut : eZ1ReadWaiting;
    }
    return ((now_s() - atomic_load(&gReadLast)) > READ_QUIET_S) ? eZ1ReadDone : eZ1ReadReceiving;
}

int z1_hardware_read_programs(void) {
    return atomic_load(&gReadPrograms);
}

bool z1_hardware_read_save(const char * path) {
    FILE * f = fopen(path, "wb");
    size_t n = atomic_load(&gReadLength);
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(gRead, 1, n, f) == n;
    return (fclose(f) == 0) && ok;
}

void z1_hardware_read_stop(void) {
    atomic_store(&gReadActive, false);

    if ((gReadPort != 0) && (gReadSource != 0)) {
        MIDIPortDisconnectSource(gReadPort, gReadSource);
    }
    gReadSource = 0;
}

void z1_hardware_short(const char * port, uint8_t status, uint8_t data1, uint8_t data2) {
    uint8_t m[3] = {status, data1, data2};

    (void)send_bytes(port, m, sizeof(m));
}
