/*
 * VoyAlike - the instrument's sound dumps (.syx) read into parameter values.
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
// Notes: Docs/code-notes/vyPatch.md - "// notes §k" refers there.

#include <dirent.h>
#include <sys/stat.h>
#include <math.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "vyPatch.h"
#include "soundFiles.h"
#include "synthlibPluginFiles.h"
#include "vyVoyager.h"

// notes §1
#define VALUE_MAX    (2097151.0)   // 21 bits
#define INIT_NAME    "INIT"

static const uint8_t kHeader[5] = {0xF0, 0x7D, 0x56, 0x59, 0x01};

bool vy_patch_carries(uint32_t id) {
    return (id != kVyParamVoices) && (id != kVyParamSameNote) && (id != kVyParamOversample) && (id != kVyParamAnomalies) && (id != kVyParamHiss) && (id != kVyParamThump) && (id != kVyParamHeadroom) && (id != kVyParamAftertouch) && (id != kVyParamHwLink) && (id != kVyParamHwEngine) && (id != kVyParamHwNotes)
           && (id != kVyParamHwChannel) && (id != kVyParamMaster) && (id != kVyParamMasterTune) && (id != kVyParamTranspose)
           && (id != kVyParamControlX) && (id != kVyParamControlXIn) && ((id < kVyParamReceiveCc) || (id > kVyParamCcInLast)) && ((id < kVyParamTouchX) || (id > kVyParamTouchA))
           && (id != kVyParamTouchGate) && (id != kVyParamOutput) && (id != kVyParamProgram) && (id != kVyParamBank) && ((id < kVyParamPitchBend) || (id > kVyParamSustain));
}

static long value_at(const uint8_t * dump, uint32_t id) {
    const uint8_t * b = dump + VY_DUMP_VALUES + (3 * id);

    return ((long)b[0] << 14) | ((long)b[1] << 7) | (long)b[2];
}

// A parameter the sound is older than keeps its default
bool vy_patch_from_syx(const uint8_t * data, size_t len, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    if ((len < VY_DUMP_LENGTH) || (memcmp(data, kHeader, sizeof(kHeader)) != 0) || (data[VY_DUMP_LENGTH - 1] != 0xF7)) {
        return false;
    }
    uint32_t count = ((uint32_t)data[VY_DUMP_COUNT] << 7) | data[VY_DUMP_COUNT + 1];

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (vy_patch_carries(id)) {
            normalized[id] = (id < count) ? ((double)value_at(data, id) / VALUE_MAX) : gVyParams[id].defaultNormalized;
        }
    }

    for (int i = 0; i < VY_SOUND_NAME_LENGTH; i++) {
        uint8_t c = data[VY_DUMP_NAME + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    name[VY_SOUND_NAME_LENGTH] = '\0';

    for (int i = VY_SOUND_NAME_LENGTH - 1; (i >= 0) && (name[i] == ' '); i--) {
        name[i] = '\0';
    }

    return true;
}

bool vy_patch_same_sound(const uint8_t a[VY_DUMP_LENGTH], const uint8_t b[VY_DUMP_LENGTH]) {
    if (memcmp(a + VY_DUMP_CATEGORY, b + VY_DUMP_CATEGORY, VY_DUMP_VALUES - VY_DUMP_CATEGORY) != 0) {
        return false;
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (labs(value_at(a, id) - value_at(b, id)) > 2) {
            return false;
        }
    }

    return true;
}

// A sound of its own or the Voyager's, with its category
static bool sound_from(const uint8_t * d, size_t n, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1], uint8_t * category) {
    if (vy_patch_from_syx(d, n, normalized, name)) {
        *category = d[VY_DUMP_CATEGORY];
        return true;
    }
    *category = (uint8_t)vy_voyager_category(d, n);
    return vy_voyager_from_single(d, n, normalized, name) || vy_voyager_from_panel(d, n, normalized, name);
}

static bool file_sound(const char * path, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1], uint8_t * category) {
    uint8_t buffer[VY_DUMP_LENGTH + 16];
    FILE *  f   = fopen(path, "rb");

    if (f == NULL) {
        return false;
    }
    size_t  len = fread(buffer, 1, sizeof(buffer), f);

    fclose(f);
    return sound_from(buffer, len, normalized, name, category);
}

bool vy_patch_load_file(const char * path, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    uint8_t category;

    return file_sound(path, normalized, name, &category);
}

static void init_values(double values[kVyParamCount]) {
    for (uint32_t i = 0; i < kVyParamCount; i++) {
        values[i] = gVyParams[i].defaultNormalized;
    }
}

bool vy_patch_read_dump(const char * path, uint8_t dump[VY_DUMP_LENGTH]) {
    double  values[kVyParamCount];
    char    name[VY_SOUND_NAME_LENGTH + 1];
    uint8_t category;

    init_values(values);

    if (!file_sound(path, values, name, &category)) {
        return false;
    }
    vy_patch_to_syx(values, NULL, name, dump);
    dump[VY_DUMP_CATEGORY] = category;
    vy_patch_address(dump, 1);
    return true;
}

int vy_patch_param_byte(uint32_t paramId, double normalized) {
    for (int b = 0; b < VY_SOUND_BYTES; b++) {
        if (gVySoundBytes[b].paramId == paramId) {
            long raw = lround(normalized * fmin(127.0, gVyParams[paramId].plainMax - gVyParams[paramId].plainMin)) + gVySoundBytes[b].rawLow;

            return (raw < 0) ? 0 : ((raw > 127) ? 127 : (int)raw);
        }
    }

    return -1;
}

// notes §4: the inverse of vy_patch_from_syx; the category from the dump the sound came from
void vy_patch_to_syx(const double normalized[kVyParamCount], const uint8_t * base, const char * name, uint8_t out[VY_DUMP_LENGTH]) {
    int length = (name != NULL) ? (int)strlen(name) : 0;

    memset(out, 0, VY_DUMP_LENGTH);
    memcpy(out, kHeader, sizeof(kHeader));
    out[VY_DUMP_CATEGORY]   = (base != NULL) ? base[VY_DUMP_CATEGORY] : 0;
    out[VY_DUMP_COUNT]      = (uint8_t)((kVyParamCount >> 7) & 0x7F);
    out[VY_DUMP_COUNT + 1]  = (uint8_t)(kVyParamCount & 0x7F);
    out[VY_DUMP_LENGTH - 1] = 0xF7;

    for (int i = 0; i < VY_SOUND_NAME_LENGTH; i++) {
        char c = (i < length) ? name[i] : ' ';

        out[VY_DUMP_NAME + i] = (uint8_t)(((c >= 32) && (c < 127)) ? c : ' ');
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        double    v = vy_patch_carries(id) ? normalized[id] : gVyParams[id].defaultNormalized;
        long      k = lround(fmin(1.0, fmax(0.0, v)) * VALUE_MAX);
        uint8_t * b = out + VY_DUMP_VALUES + (3 * id);

        b[0] = (uint8_t)((k >> 14) & 0x7F);
        b[1] = (uint8_t)((k >> 7) & 0x7F);
        b[2] = (uint8_t)(k & 0x7F);
    }

    vy_patch_address(out, (base != NULL) ? (((base[5] << 7) | base[6]) + 1) : 1);
}

bool vy_patch_save_file(const char * path, const uint8_t dump[VY_DUMP_LENGTH]) {
    return sound_file_write(path, dump, VY_DUMP_LENGTH);
}

// notes §2
#define SOUNDS_FOLDER    "Library/Mobile Documents/com~apple~CloudDocs/Patches/Voyager"  // under $HOME, used where it exists
#define PRESETS_FILE     "sounds.syx"                                                    // notes §2: presets.syx held the Pulse 2's format, which loses most of a sound
#define VOICES_FILE      "voices.txt"                                                    // beside presets.syx

// notes §10: the Voyager's own presets, read once from the sounds folder; a slot stored in the plug-in plays instead
static double      gVoyager[VY_PATCH_SLOTS][kVyParamCount];
static char        gVoyagerName[VY_PATCH_SLOTS][VY_SOUND_NAME_LENGTH + 1];
static uint8_t     gVoyagerCategory[VY_PATCH_SLOTS];
static bool        gVoyagerHave[VY_PATCH_SLOTS];

// notes §11: the banks added beside the Voyager's own, as their All Presets Dumps
#define BANKS_FOLDER    "Banks"   // in the sounds folder
static uint8_t     gBank[VY_ADDED_BANKS][VY_VOYAGER_BANK_LENGTH];
static char        gBankName[VY_ADDED_BANKS][VY_PATCH_SLOTS][VY_SOUND_NAME_LENGTH + 1];
static _Atomic int gBanks;

#define MAX_BANK_FILES    (1024)

static int syx_name(const char * name) {
    size_t n = strlen(name);

    return (name[0] != '.') && (n > 4) && (strcasecmp(name + n - 4, ".syx") == 0);
}

static int by_name(const void * a, const void * b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void banks_read(void) {
    char *          list[MAX_BANK_FILES];
    char            folder[2048];
    int             files = 0, banks = 0;
    DIR *           dir;
    struct dirent * e;

    snprintf(folder, sizeof(folder), "%s/%s", vy_patch_sounds_folder(), BANKS_FOLDER);

    if ((dir = opendir(folder)) != NULL) {   // in name order, as scandir gave it; Windows has no scandir
        while (((e = readdir(dir)) != NULL) && (files < MAX_BANK_FILES)) {
            if (syx_name(e->d_name) && ((list[files] = strdup(e->d_name)) != NULL)) {
                files++;
            }
        }
        closedir(dir);
        qsort(list, (size_t)files, sizeof(list[0]), by_name);
    }

    for (int f = 0; f < files; f++) {
        char   path[2400];
        FILE * in;
        size_t len = 0;

        snprintf(path, sizeof(path), "%s/%s", folder, list[f]);

        if ((banks < VY_ADDED_BANKS) && ((in = fopen(path, "rb")) != NULL)) {
            len  = fread(gBank[banks], 1, VY_VOYAGER_BANK_LENGTH, in);
            len += (fgetc(in) != EOF) ? 1 : 0;   // a longer file is not a bank
            fclose(in);
        }

        if ((banks < VY_ADDED_BANKS) && vy_voyager_is_bank(gBank[banks], len)) {
            for (int i = 0; i < VY_PATCH_SLOTS; i++) {
                double values[kVyParamCount];

                vy_voyager_from_bank(gBank[banks], i, values, gBankName[banks][i]);
            }

            banks++;
        }
        free(list[f]);
    }

    atomic_store_explicit(&gBanks, banks, memory_order_release);
}

// An added bank's preset: its bank's index, or -1
static int added_bank(int number, int * index) {
    int bank = ((number - 1) / VY_PATCH_SLOTS) - 1;

    *index = (number - 1) % VY_PATCH_SLOTS;
    return ((number > VY_PATCH_SLOTS) && (bank < atomic_load_explicit(&gBanks, memory_order_acquire))) ? bank : -1;
}

int vy_presets_count(void) {
    (void)vy_presets();
    return VY_PATCH_SLOTS * (1 + atomic_load(&gBanks));
}

void vy_preset_label(int number, char * out, size_t len) {
    if (number > VY_PATCH_SLOTS) {
        snprintf(out, len, "%d:%03d", ((number - 1) / VY_PATCH_SLOTS) + 1, ((number - 1) % VY_PATCH_SLOTS) + 1);
    } else {
        snprintf(out, len, "P%03d", number);
    }
}

const char * vy_patch_sounds_folder(void) {
    static char  folder[1024];
    const char * home = getenv("HOME") ? getenv("HOME") : "";
    struct stat  st;

    snprintf(folder, sizeof(folder), "%s/%s", home, SOUNDS_FOLDER);

    if ((stat(folder, &st) != 0) || !S_ISDIR(st.st_mode)) {   // notes §10
        (void)synthlib_plugin_settings_path("VoyAlike", "Voyager", folder, sizeof(folder));
    }
    return folder;
}

const char * vy_presets_path(void) {
    static char path[1024];

    return synthlib_plugin_presets_path("AllAlike Presets", "VoyAlike", PRESETS_FILE, path, sizeof(path));
}

static const char * voices_path(void) {
    static char path[1024];

    return synthlib_plugin_settings_path("VoyAlike", VOICES_FILE, path, sizeof(path));
}

// "NNN Name.syx" in any folder -> NNN, otherwise 0: the instrument's number a file stands for
int vy_patch_file_number(const char * path) {
    const char * name = strrchr(path, '/');
    int          number;

    name   = (name != NULL) ? (name + 1) : path;
    number = atoi(name);
    return ((number >= 1) && (number <= VY_PATCH_SLOTS) && (name[0] >= '0') && (name[0] <= '9')) ? number : 0;
}

// notes §6: a dump readdressed to slot n, checksum recomputed
void vy_patch_address(uint8_t dump[VY_DUMP_LENGTH], int number) {
    int sum = 0;

    dump[5]                  = (uint8_t)(((number - 1) >> 7) & 0x7F);
    dump[6]                  = (uint8_t)((number - 1) & 0x7F);

    for (int i = 1; i < VY_DUMP_LENGTH - 2; i++) {
        sum += dump[i];
    }

    dump[VY_DUMP_LENGTH - 2] = (uint8_t)(sum & 0x7F);
}

// notes §6: every parameter at its default, named INIT - what an empty slot holds, as on the instrument
void vy_patch_init_dump(int number, uint8_t dump[VY_DUMP_LENGTH]) {
    double values[kVyParamCount];

    init_values(values);
    vy_patch_to_syx(values, NULL, INIT_NAME, dump);
    vy_patch_address(dump, number);
}

// ---- the store - notes §5: SynthLib's presetBanks holds the slots ------------------------------------------

static void init_preset(uint8_t * dump) {
    vy_patch_init_dump(1, dump);
}

static void preset_name(const uint8_t * dump, char * out) {
    double values[kVyParamCount];

    if (!vy_patch_from_syx(dump, VY_DUMP_LENGTH, values, out)) {
        out[0] = '\0';
    }
}

static int add_if_sound(const uint8_t * m, size_t len, uint8_t * dumps, int count, int capacity) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    if ((count < capacity) && (len == VY_DUMP_LENGTH) && vy_patch_from_syx(m, len, values, name)) {
        memcpy(dumps + ((size_t)count * VY_DUMP_LENGTH), m, VY_DUMP_LENGTH);
        count++;
    }
    return count;
}

// notes §7: one of the Voyager's own dumps
static int from_voyager(const uint8_t * d, size_t n, uint8_t * dumps, int capacity) {
    double  values[kVyParamCount];
    char    name[VY_SOUND_NAME_LENGTH + 1];
    uint8_t category;

    init_values(values);

    if ((capacity < 1) || vy_patch_from_syx(d, n, values, name) || !sound_from(d, n, values, name, &category)) {
        return -1;
    }
    vy_patch_to_syx(values, NULL, name, dumps);
    dumps[VY_DUMP_CATEGORY] = category;
    vy_patch_address(dumps, 1);
    return 1;
}

static int read_sounds(const char * path, uint8_t * dumps, int capacity) {
    return sound_file_read(path, VY_DUMP_LENGTH, add_if_sound, from_voyager, dumps, capacity);
}

// notes §7: each to the slot it is addressed to, the first to claim it, or in turn when addressed to the edit buffer
static int arrange(const uint8_t * found, int count, uint8_t * out, int capacity, bool fromFirstBank) {
    int next = 0, used = 0;

    (void)fromFirstBank;

    for (int i = 0; i < count; i++) {
        const uint8_t * dump = found + ((size_t)i * VY_DUMP_LENGTH);
        int             slot = (dump[5] << 7) | dump[6];

        slot = ((dump[5] == 0x7F) || (slot >= capacity)) ? next : slot;

        if ((slot < capacity) && (out[(size_t)slot * VY_DUMP_LENGTH] == 0)) {
            memcpy(out + ((size_t)slot * VY_DUMP_LENGTH), dump, VY_DUMP_LENGTH);
            used = (slot + 1 > used) ? (slot + 1) : used;
        }
        next = slot + 1;
    }

    return used;
}

static tPresetBanks * gPresets;

static void create_presets(void) {
    gPresets = preset_banks_create(&(tPresetBanksDesc){
        .title         = "VoyAlike",
        .singleLength  = VY_DUMP_LENGTH,
        .nameLength    = VY_SOUND_NAME_LENGTH,
        .bankSize      = VY_PATCH_SLOTS,
        .minBanks      = 1,
        .maxBanks      = 1,
        .numberedBanks = true,
        .path          = vy_presets_path,
        .initSingle    = init_preset,
        .address       = vy_patch_address,
        .name          = preset_name,
        .readFile      = read_sounds,
        .arrange       = arrange,
        .label         = vy_preset_label,
        .fileNumber    = vy_patch_file_number,
        .placedFile    = true,
        .createMissing = true,
        .extraPath     = voices_path,
        .extraMax      = VY_PRESET_VOICES_MAX,
    });
    (void)preset_banks_refresh(gPresets);
    (void)vy_voyager_read_folder(vy_patch_sounds_folder(), gVoyager, gVoyagerName, gVoyagerCategory, gVoyagerHave);
    banks_read();
}

tPresetBanks * vy_presets(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;

    pthread_once(&once, create_presets);
    return gPresets;
}

// notes §10: an INIT is not a stored sound, whatever parameters were added since it was written
static bool is_init(const double values[kVyParamCount], const char * name) {
    if (strcmp(name, INIT_NAME) != 0) {
        return false;
    }

    for (uint32_t id = 0; id < kVyParamCount; id++) {
        if (vy_patch_carries(id) && (lround(values[id] * VALUE_MAX) != lround(gVyParams[id].defaultNormalized * VALUE_MAX))) {
            return false;
        }
    }

    return true;
}

// Any thread, no lock and no file: a slot at full resolution - the Voyager's own preset until one is stored there
static bool slot_values(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    uint8_t dump[VY_DUMP_LENGTH];
    double  values[kVyParamCount];

    if (!preset_banks_copy(vy_presets(), number, dump) || !vy_patch_from_syx(dump, VY_DUMP_LENGTH, values, name)) {
        return false;
    }

    if (gVoyagerHave[number - 1] && is_init(values, name)) {
        memcpy(normalized, gVoyager[number - 1], sizeof(gVoyager[0]));
        snprintf(name, VY_SOUND_NAME_LENGTH + 1, "%s", gVoyagerName[number - 1]);
        return true;
    }
    return vy_patch_from_syx(dump, VY_DUMP_LENGTH, normalized, name);
}

bool vy_presets_values(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    int index, bank = added_bank(number, &index);

    if (bank >= 0) {
        vy_voyager_from_bank(gBank[bank], index, normalized, name);
        return true;
    }
    return slot_values(number, normalized, name);
}

static bool plays_voyager(int number) {
    double values[kVyParamCount];
    char   name[VY_SOUND_NAME_LENGTH + 1];

    return gVoyagerHave[number - 1] && vy_patch_from_syx(preset_banks_single(gPresets, number), VY_DUMP_LENGTH, values, name) && is_init(values, name);
}

void vy_presets_dump(int number, uint8_t dump[VY_DUMP_LENGTH]) {
    tPresetBanks * pb   = vy_presets();
    int            slot = ((number >= 1) && (number <= VY_PATCH_SLOTS)) ? number : 1;
    int            index, bank = added_bank(number, &index);
    double         values[kVyParamCount];
    char           name[VY_SOUND_NAME_LENGTH + 1];

    if (bank >= 0) {
        vy_voyager_from_bank(gBank[bank], index, values, name);
        vy_patch_to_syx(values, NULL, name, dump);
        dump[VY_DUMP_CATEGORY] = (uint8_t)vy_voyager_bank_category(gBank[bank], index);
        vy_patch_address(dump, index + 1);
    } else if (plays_voyager(slot)) {   // notes §10: as a dump, for the comparisons and a save
        vy_patch_to_syx(gVoyager[slot - 1], NULL, gVoyagerName[slot - 1], dump);
        dump[VY_DUMP_CATEGORY] = gVoyagerCategory[slot - 1];
        vy_patch_address(dump, slot);
    } else {
        memcpy(dump, preset_banks_single(pb, slot), VY_DUMP_LENGTH);
    }
}

uint8_t vy_presets_category(int number) {
    int index, bank = added_bank(number, &index);

    if (bank >= 0) {
        return (uint8_t)vy_voyager_bank_category(gBank[bank], index);
    }
    (void)vy_presets();
    index = ((number >= 1) && (number <= VY_PATCH_SLOTS)) ? number : 1;
    return plays_voyager(index) ? gVoyagerCategory[index - 1] : preset_banks_single(gPresets, index)[VY_DUMP_CATEGORY];
}

const char * vy_presets_name(int number) {
    tPresetBanks * pb   = vy_presets();
    int            slot = ((number >= 1) && (number <= VY_PATCH_SLOTS)) ? number : 1;
    int            index, bank = added_bank(number, &index);

    if (bank >= 0) {
        return gBankName[bank][index];
    }
    return plays_voyager(slot) ? gVoyagerName[slot - 1] : preset_banks_name(pb, slot);
}

// notes §3, §11: as the Voyager picks a preset - program n is preset n + 1; Bank Select 1 on picks an added bank
int vy_patch_program_number(int bank, int program) {
    bank = ((bank >= 1) && (bank <= atomic_load(&gBanks))) ? bank : 0;
    return (bank * VY_PATCH_SLOTS) + ((program < 0) ? 0 : ((program > 127) ? 127 : program)) + 1;
}
