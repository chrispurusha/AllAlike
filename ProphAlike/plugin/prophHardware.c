/*
 * ProphAlike - the link to a Korg Prophecy over MIDI, on macOS (CoreMIDI).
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

#include <fcntl.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <time.h>
#include <unistd.h>

#include <CoreMIDI/CoreMIDI.h>

#include "prophHardware.h"

#define CHANNEL_AT      (2)           // notes §2: 0x30 | the Prophecy's global channel
#define DUMP_REQUEST    (0x1C)        // notes §3
#define PROGRAM_DUMP    (0x4C)
#define PROGRAMS        (128)         // banks A and B, 64 each
#define BANK_SIZE       (64)
#define KORG_PROPHECY   (0x41)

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

int proph_hardware_port_count(void) {
    ItemCount n = MIDIGetNumberOfDestinations();

    return (n > PROPH_HARDWARE_MAX_PORTS) ? PROPH_HARDWARE_MAX_PORTS : (int)n;
}

bool proph_hardware_port_name(int index, char * out, size_t len) {
    return endpoint_name(MIDIGetDestination((ItemCount)index), out, len);
}

// notes §1
bool proph_hardware_claim(int * lock) {
    char path[1100];

    if (*lock >= 0) {
        return true;
    }
    snprintf(path, sizeof(path), "%s", proph_presets_path());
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

void proph_hardware_release(int * lock) {
    if (*lock >= 0) {
        close(*lock);
        *lock = -1;
    }
}

static bool client_ready(void) {
    if ((gClient == 0) && (MIDIClientCreate(CFSTR("ProphAlike"), NULL, NULL, &gClient) != noErr)) {
        gClient = 0;
        return false;
    }

    if ((gPort == 0) && (MIDIOutputPortCreate(gClient, CFSTR("Out"), &gPort) != noErr)) {
        gPort = 0;
        return false;
    }
    return true;
}

static tProphHardwareResult send_bytes(const char * port, const uint8_t * data, uint32_t length) {
    if (!client_ready()) {
        return eProphHardwareNoMidi;
    }
    MIDIEndpointRef  dest   = find_endpoint(port, true);

    if (dest == 0) {
        return eProphHardwareNotFound;
    }
    Byte             buffer[1024];
    MIDIPacketList * list   = (MIDIPacketList *)buffer;
    MIDIPacket *     packet = MIDIPacketListInit(list);

    packet = MIDIPacketListAdd(list, sizeof(buffer), packet, 0, length, data);
    return ((packet != NULL) && (MIDISend(gPort, dest, list) == noErr)) ? eProphHardwareSent : eProphHardwareNoMidi;
}

// notes §2: the whole program as the current-program dump, which the Prophecy takes into its edit buffer
tProphHardwareResult proph_hardware_send_main(const uint8_t single[PROPH_SINGLE_LENGTH], const char * port, uint8_t device) {
    uint8_t m[PROPH_SINGLE_LENGTH];

    memcpy(m, single, PROPH_SINGLE_LENGTH);
    m[CHANNEL_AT] = (uint8_t)(0x30 | (device & 0x0F));
    return send_bytes(port, m, PROPH_SINGLE_LENGTH);
}

tProphHardwareResult proph_hardware_send_extension(const uint8_t single[PROPH_SINGLE_LENGTH], const char * port, uint8_t device) {
    (void)single;   // notes §2: a Prophecy program is one message
    (void)port;
    (void)device;
    return eProphHardwareSent;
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

static tProphHardwareResult request_program(int index) {
    uint8_t request[9] = {0xF0, 0x42, (uint8_t)(0x30 | gReadChannel), KORG_PROPHECY, DUMP_REQUEST, (uint8_t)(index / BANK_SIZE), (uint8_t)(index % BANK_SIZE), 0x00, 0xF7};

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

// notes §4: the universal identity reply, F0 7E <channel> 06 02 then Korg's 42 and the Prophecy's 46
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

    if ((n == 7) && (m[1] == 0x7E) && (m[3] == 0x06) && (m[4] == 0x02) && (m[5] == 0x42) && (m[6] == KORG_PROPHECY)) {
        atomic_store(&gIdentified, (int)(m[2] & 0x0F));
        atomic_store(&gIdentifying, false);
    }
}

#define PARAMETER_CHANGE    (0x41)    // notes §5: what the instrument sends as its panel moves
#define CURRENT_REQUEST     (0x10)
#define CURRENT_DUMP        (0x40)
#define FOLLOW_QUIET_S      (0.15)
#define FOLLOW_WAIT_S       (1.0)

static _Atomic bool   gFollowing;
static _Atomic double gFollowEdited;   // when the last panel edit came, 0 for none since the last request
static _Atomic bool   gFollowReady;
static double         gFollowAsked;
static uint8_t        gFollowSingle[PROPH_SINGLE_LENGTH];
static char           gFollowPort[256];
static uint8_t        gFollowChannel;

// notes §5: a panel edit, or the program asked for after one
static void follow_byte(uint8_t b) {
    static uint8_t m[PROPH_SINGLE_LENGTH];
    static size_t  n    = 0;
    static bool    in   = false;

    if (b >= 0xF8) {
        return;
    }

    if (b == 0xF0) {
        n  = 0;
        in = true;
    }

    if (!in) {
        return;
    }

    if (n >= sizeof(m)) {
        in = false;   // longer than a program: not one of ours
        return;
    }
    m[n++] = b;

    if (b != 0xF7) {
        return;
    }
    in = false;

    if ((n < 6) || (m[1] != 0x42) || (m[2] != (0x30 | gFollowChannel)) || (m[3] != KORG_PROPHECY)) {
        return;
    }

    if (m[4] == PARAMETER_CHANGE) {
        atomic_store(&gFollowEdited, now_s());
    } else if ((m[4] == CURRENT_DUMP) && (n == PROPH_SINGLE_LENGTH) && !atomic_load(&gFollowReady)) {
        memcpy(gFollowSingle, m, PROPH_SINGLE_LENGTH);
        gFollowSingle[CHANNEL_AT] = 0x30;
        atomic_store(&gFollowReady, true);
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

            if (atomic_load(&gFollowing)) {
                follow_byte(packet->data[k]);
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
    MIDIEndpointRef source = find_endpoint(port, false);

    if (source == 0) {
        return false;
    }

    if (source == gReadSource) {
        return true;   // already: a read, an identify and CC In share the one connection
    }

    if (gReadSource != 0) {
        MIDIPortDisconnectSource(gReadPort, gReadSource);
    }
    gReadSource = 0;

    if (MIDIPortConnectSource(gReadPort, source, NULL) != noErr) {
        return false;
    }
    gReadSource = source;
    return true;
}

static void stop_listening_if_idle(void) {
    if (!atomic_load(&gReadActive) && !atomic_load(&gIdentifying) && !atomic_load(&gFollowing) && (gReadPort != 0) && (gReadSource != 0)) {
        MIDIPortDisconnectSource(gReadPort, gReadSource);
        gReadSource = 0;
    }
}

tProphHardwareResult proph_hardware_read_start(const char * port, uint8_t device) {
    proph_hardware_read_stop();

    if ((gRead == NULL) && ((gRead = (uint8_t *)malloc(READ_LIMIT)) == NULL)) {
        return eProphHardwareNoMidi;
    }
    atomic_store(&gReadLength, 0);
    atomic_store(&gReadPrograms, 0);
    atomic_store(&gReadLast, 0.0);
    gReadMessage = 0;
    gReadChannel = device & 0x0F;
    snprintf(gReadPortName, sizeof(gReadPortName), "%s", (port != NULL) ? port : "");

    if (!listen_to(port)) {
        return eProphHardwareNotFound;
    }
    gReadStarted = now_s();
    atomic_store(&gReadActive, true);
    return request_program(0);
}

tProphHardwareResult proph_hardware_identify_start(const char * port) {
    static const uint8_t request[6] = {0xF0, 0x7E, 0x7F, 0x06, 0x01, 0xF7};   // identity request, to every device

    if (atomic_load(&gReadActive) || (port == NULL) || (port[0] == '\0')) {
        return eProphHardwareNotFound;   // a read is listening already
    }

    if (!listen_to(port)) {
        return eProphHardwareNotFound;
    }
    atomic_store(&gIdentified, -1);
    gIdentifyStarted = now_s();
    atomic_store(&gIdentifying, true);
    return send_bytes(port, request, sizeof(request));
}

int proph_hardware_identified(void) {
    int id = atomic_exchange(&gIdentified, -1);

    if ((id >= 0) || (atomic_load(&gIdentifying) && ((now_s() - gIdentifyStarted) > IDENTIFY_WAIT_S))) {
        atomic_store(&gIdentifying, false);
        stop_listening_if_idle();
    }
    return id;
}

tProphReadState proph_hardware_read_state(void) {
    if (!atomic_load(&gReadActive)) {
        return eProphReadIdle;
    }

    if (atomic_load(&gReadPrograms) >= PROGRAMS) {
        return eProphReadDone;
    }

    if (atomic_load(&gReadPrograms) == 0) {
        return ((now_s() - gReadStarted) > READ_WAIT_S) ? eProphReadTimedOut : eProphReadWaiting;
    }
    return ((now_s() - atomic_load(&gReadLast)) > READ_QUIET_S) ? eProphReadDone : eProphReadReceiving;
}

int proph_hardware_read_programs(void) {
    return atomic_load(&gReadPrograms);
}

bool proph_hardware_read_save(const char * path) {
    FILE * f = fopen(path, "wb");
    size_t n = atomic_load(&gReadLength);
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(gRead, 1, n, f) == n;
    return (fclose(f) == 0) && ok;
}

void proph_hardware_read_stop(void) {
    atomic_store(&gReadActive, false);
    stop_listening_if_idle();
}

// notes §5: once the panel has been still a moment, ask for the program it made
bool proph_hardware_follow(const char * port, uint8_t device, bool on, uint8_t single[PROPH_SINGLE_LENGTH]) {
    double now = now_s();

    if (!on || (port == NULL) || (port[0] == '\0')) {
        if (atomic_exchange(&gFollowing, false)) {
            stop_listening_if_idle();
        }
        return false;
    }
    gFollowChannel = device & 0x0F;

    if (!atomic_load(&gFollowing) || (strcmp(port, gFollowPort) != 0)) {
        snprintf(gFollowPort, sizeof(gFollowPort), "%s", port);
        atomic_store(&gFollowEdited, 0.0);
        atomic_store(&gFollowReady, false);
        gFollowAsked = 0.0;

        if (!listen_to(port)) {
            atomic_store(&gFollowing, false);
            return false;
        }
        atomic_store(&gFollowing, true);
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

    if ((edited > 0.0) && (gFollowAsked == 0.0) && ((now - edited) >= FOLLOW_QUIET_S) && !atomic_load(&gReadActive)) {
        uint8_t request[7] = {0xF0, 0x42, (uint8_t)(0x30 | gFollowChannel), KORG_PROPHECY, CURRENT_REQUEST, 0x00, 0xF7};

        atomic_store(&gFollowEdited, 0.0);
        gFollowAsked = now;
        (void)send_bytes(port, request, sizeof(request));
    }
    return false;
}

void proph_hardware_short(const char * port, uint8_t status, uint8_t data1, uint8_t data2) {
    uint8_t m[3] = {status, data1, data2};

    (void)send_bytes(port, m, sizeof(m));
}
