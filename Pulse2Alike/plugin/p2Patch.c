/*
 * Pulse2Alike - the instrument's sound dumps (.syx) read into parameter values.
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
// Notes: Docs/code-notes/p2Patch.md - "// notes §k" refers there.

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p2Patch.h"
#include "soundFiles.h"
#include "synthlibPluginFiles.h"

// notes §1
#define DATA_OFFSET    (7)

bool p2_patch_from_syx(const uint8_t * data, size_t len, double normalized[kP2ParamCount], char name[P2_SOUND_NAME_LENGTH + 1]) {
    static const uint8_t header[3] = {0xF0, 0x3E, 0x16};

    if ((len < P2_DUMP_LENGTH) || (memcmp(data, header, 3) != 0) || (data[4] != 0x10) || (data[P2_DUMP_LENGTH - 1] != 0xF7)) {
        return false;
    }
    const uint8_t *      sound     = data + DATA_OFFSET;

    for (int b = 0; b < P2_SOUND_BYTES; b++) {
        uint32_t id   = gP2SoundBytes[b].paramId;

        if (id == P2_SOUND_BYTE_UNUSED) {
            continue;
        }
        double   span = gP2Params[id].plainMax - gP2Params[id].plainMin;
        double   v    = (span > 0.0) ? ((double)(sound[b] - gP2SoundBytes[b].rawLow) / span) : 0.0;

        normalized[id] = (v < 0.0) ? 0.0 : ((v > 1.0) ? 1.0 : v);
    }

    for (int i = 0; i < P2_SOUND_NAME_LENGTH; i++) {
        uint8_t c = sound[P2_SOUND_NAME_OFFSET + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    name[P2_SOUND_NAME_LENGTH] = '\0';
    return true;
}

bool p2_patch_load_file(const char * path, double normalized[kP2ParamCount], char name[P2_SOUND_NAME_LENGTH + 1]) {
    uint8_t buffer[512];
    FILE *  f   = fopen(path, "rb");

    if (f == NULL) {
        return false;
    }
    size_t  len = fread(buffer, 1, sizeof(buffer), f);

    fclose(f);
    return p2_patch_from_syx(buffer, len, normalized, name);
}

bool p2_patch_read_dump(const char * path, uint8_t dump[P2_DUMP_LENGTH]) {
    double values[kP2ParamCount] = {0};
    char   name[P2_SOUND_NAME_LENGTH + 1];
    FILE * f                     = fopen(path, "rb");

    if (f == NULL) {
        return false;
    }
    size_t len                   = fread(dump, 1, P2_DUMP_LENGTH, f);

    fclose(f);
    return (len == P2_DUMP_LENGTH) && p2_patch_from_syx(dump, len, values, name);
}

int p2_patch_param_byte(uint32_t paramId, double normalized) {
    for (int b = 0; b < P2_SOUND_BYTES; b++) {
        if (gP2SoundBytes[b].paramId == paramId) {
            long raw = lround(normalized * (gP2Params[paramId].plainMax - gP2Params[paramId].plainMin)) + gP2SoundBytes[b].rawLow;

            return (raw < 0) ? 0 : ((raw > 127) ? 127 : (int)raw);
        }
    }

    return -1;
}

// notes §4: the inverse of p2_patch_from_syx - every byte the plug-in models from its parameter, the rest from
// the dump the sound came from (or zero), and the name
void p2_patch_to_syx(const double normalized[kP2ParamCount], const uint8_t * base, const char * name, uint8_t out[P2_DUMP_LENGTH]) {
    static const uint8_t editBuffer[DATA_OFFSET] = {0xF0, 0x3E, 0x16, 0x7F, 0x10, 0x7F, 0x00};
    uint8_t *            sound                   = out + DATA_OFFSET;
    int                  sum                     = 0;

    if (base != NULL) {
        memcpy(out, base, P2_DUMP_LENGTH);
    } else {
        memset(out, 0, P2_DUMP_LENGTH);
        memcpy(out, editBuffer, DATA_OFFSET);
    }

    for (int b = 0; b < P2_SOUND_BYTES; b++) {
        uint32_t id   = gP2SoundBytes[b].paramId;

        if (id == P2_SOUND_BYTE_UNUSED) {
            continue;
        }
        double   span = gP2Params[id].plainMax - gP2Params[id].plainMin;
        long     raw  = lround(normalized[id] * span) + gP2SoundBytes[b].rawLow;

        sound[b] = (uint8_t)((raw < 0) ? 0 : ((raw > 127) ? 127 : raw));
    }

    for (int i = 0; i < P2_SOUND_NAME_LENGTH; i++) {
        char c = ((name != NULL) && (i < (int)strlen(name))) ? name[i] : ' ';

        sound[P2_SOUND_NAME_OFFSET + i] = (uint8_t)(((c >= 32) && (c < 127)) ? c : ' ');
    }

    for (int i = 1; i < P2_DUMP_LENGTH - 2; i++) {
        sum += out[i];
    }

    out[P2_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
    out[P2_DUMP_LENGTH - 1] = 0xF7;
}

bool p2_patch_save_file(const char * path, const uint8_t dump[P2_DUMP_LENGTH]) {
    return sound_file_write(path, dump, P2_DUMP_LENGTH);
}

// notes §2
#define SOUNDS_FOLDER    "Library/Mobile Documents/com~apple~CloudDocs/Patches/Pulse2"    // under $HOME
#define PRESETS_FILE     "presets.syx"
#define VOICES_FILE      "voices.txt"                                                     // beside presets.syx

const char * p2_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

const char * p2_presets_path(void) {
    static char path[1024];

    return synthlib_plugin_presets_path("AllAlike Presets", "Pulse2Alike", PRESETS_FILE, path, sizeof(path));
}

static const char * voices_path(void) {
    static char path[1024];

    return synthlib_plugin_settings_path("Pulse2Alike", VOICES_FILE, path, sizeof(path));
}

// "NNN Name.syx" in any folder -> NNN, otherwise 0: the instrument's number a file stands for
int p2_patch_file_number(const char * path) {
    const char * name = strrchr(path, '/');
    int          number;

    name   = (name != NULL) ? (name + 1) : path;
    number = atoi(name);
    return ((number >= 1) && (number <= P2_PATCH_SLOTS) && (name[0] >= '0') && (name[0] <= '9')) ? number : 0;
}

// notes §6: a dump readdressed to slot n, checksum recomputed
void p2_patch_address(uint8_t dump[P2_DUMP_LENGTH], int number) {
    int sum = 0;

    dump[5]                  = (uint8_t)(((number - 1) >> 7) & 0x7F);
    dump[6]                  = (uint8_t)((number - 1) & 0x7F);

    for (int i = 1; i < P2_DUMP_LENGTH - 2; i++) {
        sum += dump[i];
    }

    dump[P2_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
}

// notes §6: every parameter at its default, named INIT - what an empty slot holds, as on the instrument
void p2_patch_init_dump(int number, uint8_t dump[P2_DUMP_LENGTH]) {
    double values[kP2ParamCount];

    for (uint32_t i = 0; i < kP2ParamCount; i++) {
        values[i] = gP2Params[i].defaultNormalized;
    }

    p2_patch_to_syx(values, NULL, "INIT", dump);
    dump[3] = 0x00;
    p2_patch_address(dump, number);
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

static void init_preset(uint8_t * dump) {
    p2_patch_init_dump(1, dump);
}

static void preset_name(const uint8_t * dump, char * out) {
    double values[kP2ParamCount];

    if (!p2_patch_from_syx(dump, P2_DUMP_LENGTH, values, out)) {
        out[0] = '\0';
    }

    for (size_t n = strlen(out); (n > 0) && (out[n - 1] == ' '); n--) {
        out[n - 1] = '\0';                 // the dump pads it to 14
    }
}

static int add_if_sound(const uint8_t * m, size_t len, uint8_t * dumps, int count, int capacity) {
    double values[kP2ParamCount];
    char   name[P2_SOUND_NAME_LENGTH + 1];

    if ((count < capacity) && (len == P2_DUMP_LENGTH) && p2_patch_from_syx(m, len, values, name)) {
        memcpy(dumps + ((size_t)count * P2_DUMP_LENGTH), m, P2_DUMP_LENGTH);
        count++;
    }
    return count;
}

static int read_sounds(const char * path, uint8_t * dumps, int capacity) {
    return sound_file_read(path, P2_DUMP_LENGTH, add_if_sound, NULL, dumps, capacity);
}

// notes §7: each to the slot it is addressed to, the first to claim it, or in turn when addressed to the edit buffer
static int arrange(const uint8_t * found, int count, uint8_t * out, int capacity, bool fromFirstBank) {
    int next = 0, used = 0;

    (void)fromFirstBank;

    for (int i = 0; i < count; i++) {
        const uint8_t * dump = found + ((size_t)i * P2_DUMP_LENGTH);
        int             slot = (dump[5] << 7) | dump[6];

        slot = ((dump[5] == 0x7F) || (slot >= capacity)) ? next : slot;

        if ((slot < capacity) && (out[(size_t)slot * P2_DUMP_LENGTH] == 0)) {
            memcpy(out + ((size_t)slot * P2_DUMP_LENGTH), dump, P2_DUMP_LENGTH);
            used = (slot + 1 > used) ? (slot + 1) : used;
        }
        next = slot + 1;
    }

    return used;
}

static void preset_label(int number, char * out, size_t len) {
    snprintf(out, len, "P%03d", number);
}

static tPresetBanks * gPresets;

static void create_presets(void) {
    gPresets = preset_banks_create(&(tPresetBanksDesc){
        .title         = "Pulse2Alike",
        .singleLength  = P2_DUMP_LENGTH,
        .nameLength    = P2_SOUND_NAME_LENGTH,
        .bankSize      = P2_PATCH_SLOTS,
        .minBanks      = 1,
        .maxBanks      = 1,
        .path          = p2_presets_path,
        .initSingle    = init_preset,
        .address       = p2_patch_address,
        .name          = preset_name,
        .readFile      = read_sounds,
        .arrange       = arrange,
        .label         = preset_label,
        .fileNumber    = p2_patch_file_number,
        .placedFile    = true,
        .createMissing = true,
        .extraPath     = voices_path,
        .extraMax      = P2_PRESET_VOICES_MAX,
    });
    (void)preset_banks_refresh(gPresets);
}

tPresetBanks * p2_presets(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;

    pthread_once(&once, create_presets);
    return gPresets;
}

// notes §8: the random generator's draw, as the instrument makes it. Every sound byte below 112 is drawn uniformly
// in its range (a 7-bit number, drawn again until it fits); then one more draw decides a few tidy-ups
#define P2_RANDOM_ROWS    (112)
static const uint8_t kRandomRange[P2_RANDOM_ROWS][2] = {
    { 0,   9}, { 0, 127}, {16, 112}, {0, 127}, {0,   1}, {0, 127}, { 0,   4}, {0, 127},
    {16, 112}, { 0, 127}, { 0,   1}, {0, 127}, {0,   4}, {0,   3}, {16, 112}, {0, 127},
    { 0,   1}, { 0, 127}, { 0, 127}, {0,   9}, {0, 127}, {0, 127}, { 0, 127}, {0,   4},
    { 0, 127}, { 0, 127}, { 0, 127}, {0, 127}, {0,   2}, {0,   4}, { 0, 127}, {0, 127},
    { 0, 127}, { 0, 127}, { 0,   2}, {0,   4}, {0,   2}, {0,   9}, { 0, 127}, {0,  19},
    { 0,  14}, { 0,   6}, { 0, 127}, {0, 127}, {0, 127}, {0,   3}, { 0, 127}, {0, 127},
    { 0, 127}, { 0,   3}, { 0, 127}, {0, 127}, {0, 127}, {0, 127}, { 0,  24}, {0, 127},
    { 0,  31}, { 0,  24}, { 0, 127}, {0,  31}, {0,  24}, {0, 127}, { 0,  31}, {0,  24},
    { 0, 127}, { 0,  31}, { 0,  24}, {0, 127}, {0,  31}, {0,  24}, { 0, 127}, {0,  31},
    { 0,  24}, { 0, 127}, { 0,  31}, {0,  24}, {0, 127}, {0,  31}, { 0, 127}, {0, 127},
    { 0, 127}, { 0,   5}, { 0,   5}, {0, 127}, {0, 127}, {0,  36}, { 0,  36}, {0,  14},
    {14, 114}, {14, 114}, { 0, 127}, {0, 127}, {0, 127}, {0, 127}, { 0, 127}, {0, 127},
    { 0, 127}, { 0, 127}, { 0, 127}, {0, 127}, {0, 127}, {0, 127}, { 0, 127}, {0, 127},
    { 0, 127}, { 0, 127}, { 0,  15}, {0,  24}, {0,  15}, {0,   1}, { 0, 127}, {0,   9},
};

// The instrument's generator: seed x 1103515245 + 12345, the top half as a signed 16-bit number
static int32_t random_next(uint32_t * seed) {
    *seed = (*seed * 1103515245u) + 12345u;
    return (int32_t)(int16_t)(*seed >> 16);
}

void p2_random_sound(uint32_t * seed, uint8_t dump[P2_DUMP_LENGTH]) {
    static const char kName[] = "RANDOM";
    uint8_t *         s       = dump + DATA_OFFSET;
    int32_t           r       = 0;
    int               b       = 0;
    int               sum     = 0;

    memset(dump, 0, P2_DUMP_LENGTH);
    dump[0]                  = 0xF0;
    dump[1]                  = 0x3E;
    dump[2]                  = 0x16;
    dump[4]                  = 0x10;
    dump[5]                  = 0x7F; // the edit buffer: a save never writes slot 500 by accident
    dump[P2_DUMP_LENGTH - 1] = 0xF7;

    for (b = 0; b < P2_RANDOM_ROWS; b++) {
        do {
            r = random_next(seed) & 0x7F;
        } while ((r < kRandomRange[b][0]) || (r > kRandomRange[b][1]));

        s[b] = (uint8_t)r;
    }

    s[112]                   = 1;
    memcpy(s + P2_SOUND_NAME_OFFSET, kName, sizeof(kName) - 1);
    r                        = random_next(seed);

    s[52]                   |= 0x40; // Volume, Amp Velocity, Filter Keytrack, Filter Velocity: into their upper halves
    s[53]                   |= 0x40;
    s[46]                   |= 0x40;
    s[47]                   |= 0x40;

    if (s[49] > 2) {
        s[49] = 0;       // Drive Curve FX: NONE
    }

    if (r & 0x01) {      // the noise's level onto osc 2's, the noise off, Arp Swing straight
        s[11] |= s[51];
        s[51]  = 0;
        s[88]  = 64;
    }

    if (r & 0x02) {      // no glide, Arp Swing straight
        s[22] = 0;
        s[88] = 64;
    }

    if (r & 0x04) {      // osc 1 at the key or an octave up
        s[2] = (r & 0x80) ? 76 : 64;
    }

    if (r & 0x08) {
        s[8] = 64;
    }

    if (r & 0x10) {
        s[14] = 64;
    }
    s[5]                    |= 0x20; // osc 1 Level 32 up, Drive 64 up
    s[48]                   |= 0x40;

    if (s[36] != 0) {    // the arpeggiator on: Amp Attack under 64
        s[30] &= 0x3F;
    }

    for (b = 1; b < (P2_DUMP_LENGTH - 2); b++) {
        sum += dump[b];
    }

    dump[P2_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
}

// notes §3: as the instrument picks a sound - 100 to a bank (bank select mod 5), programs above 99 clamped
int p2_patch_program_number(int bank, int program) {
    return (100 * (bank % 5)) + ((program > 99) ? 99 : program) + 1;
}
