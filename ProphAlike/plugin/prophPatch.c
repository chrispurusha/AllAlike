/*
 * ProphAlike - Singles: reading them out of .syx and .mid files, and writing one back.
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
// Notes: Docs/code-notes/prophPatch.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "prophPatch.h"
#include "presetBanks.h"

#include <sys/stat.h>

#define SOUNDS_FOLDER       "Library/Application Support/ProphAlike/Patches"    // under $HOME
#define PRESETS_FOLDER      "Library/Application Support/ProphAlike"            // beside prefs.txt
#if defined (__linux__) && !defined (SYNTHLIB_NO_EDITOR)   // a Linux desktop, not the MPC: beside prefs.txt there
#undef SOUNDS_FOLDER
#define SOUNDS_FOLDER       ".config/ProphAlike/Patches"
#undef PRESETS_FOLDER
#define PRESETS_FOLDER      ".config/ProphAlike"
#endif
#define PRESETS_FILE        "Presets.syx"

// notes §1: a program is the instrument's current-program dump, 535 bytes packed seven to eight
#define PROGRAM_BYTES       (535)
#define PACKED_AT           (6)
#define PACKED_BYTES        (PROPH_SINGLE_LENGTH - PACKED_AT - 1)
#define PROGRAM_DUMP        (0x40)
#define BANK_DUMP           (0x4C)
#define NAME_AT             (0)
#define OSC_SET_AT          (138)   // notes §3: the Standard oscillator's bytes are its only with OSC Sets 1-4
#define STANDARD_SETS       (4)
#define LARGEST_MESSAGE     (64 * 1024)

#define MAX_FILE_BYTES      (16 * 1024 * 1024)
#define MAX_FOLDER_FILES    (4096)

static const uint8_t kHeader[6] = {0xF0, 0x42, 0x30, 0x41, PROGRAM_DUMP, 0x01};

// notes §3: where a parameter sits in the program, and the byte at its lowest step (negative: a signed byte)
static const struct {
    uint32_t paramId;
    uint16_t at;
    int16_t  low;
    bool     standard;   // a Standard oscillator byte
}                    kCarried[] = {
    {kProphParamVolume,         432,   0, false},
    {kProphParamOsc1Octave,     158,   0, false},
    {kProphParamOsc1Semitone,   159, -12, false},
    {kProphParamOsc1Fine,       160, -64, false},
    {kProphParamOsc2Octave,     206,   0, false},
    {kProphParamOsc2Semitone,   207, -12, false},
    {kProphParamOsc2Fine,       208, -64, false},
    {kProphParamStdWave,        172,   0, true },
    {kProphParamStdEdge,        173,   0, true },
    {kProphParamStdWaveLevel,   174,   0, true },
    {kProphParamStdRampLevel,   175,   0, true },
    {kProphParamStdWaveForm,    176, -99, true },
    {kProphParamOsc1Mix,        285,   0, false},
    {kProphParamFilterType,     316,   0, false},
    {kProphParamFilterTrim,     317,   0, false},
    {kProphParamCutoff,         318,   0, false},
    {kProphParamResonance,      329,   0, false},
    {kProphParamAmpStart,       366,   0, false},
    {kProphParamAmpAttack,      367,   0, false},
    {kProphParamAmpAttackLevel, 368,   0, false},
    {kProphParamAmpDecay,       369,   0, false},
    {kProphParamAmpBreak,       370,   0, false},
    {kProphParamAmpSlope,       371,   0, false},
    {kProphParamAmpSustain,     372,   0, false},
    {kProphParamAmpRelease,     373,   0, false},
};

// notes §1: each group of up to seven bytes follows a byte holding their top bits
static size_t unpack(const uint8_t * in, size_t n, uint8_t * out, size_t room) {
    size_t made = 0;

    for (size_t i = 0; i < n;) {
        uint8_t high = in[i++];

        for (int k = 0; (k < 7) && (i < n) && (made < room); k++) {
            out[made++] = (uint8_t)((in[i++] & 0x7F) | (((high >> k) & 1) << 7));
        }
    }

    return made;
}

static void pack(const uint8_t * in, uint8_t * out) {
    for (size_t g = 0, o = 0; g < PROGRAM_BYTES; g += 7) {
        uint8_t * high = &out[o++];

        *high = 0;

        for (size_t k = 0; (k < 7) && (g + k < PROGRAM_BYTES); k++) {
            *high   |= (uint8_t)(((in[g + k] >> 7) & 1) << k);
            out[o++] = in[g + k] & 0x7F;
        }
    }
}

static void program_of(const uint8_t single[PROPH_SINGLE_LENGTH], uint8_t program[PROGRAM_BYTES]) {
    memset(program, 0, PROGRAM_BYTES);
    (void)unpack(single + PACKED_AT, PACKED_BYTES, program, PROGRAM_BYTES);
}

static void single_of(const uint8_t program[PROGRAM_BYTES], uint8_t single[PROPH_SINGLE_LENGTH]) {
    memcpy(single, kHeader, sizeof(kHeader));
    pack(program, single + PACKED_AT);
    single[PROPH_SINGLE_LENGTH - 1] = 0xF7;
}

static bool korg_message(const uint8_t * m, size_t len, uint8_t command) {
    return (len > 6) && (m[1] == 0x42) && ((m[2] & 0xF0) == 0x30) && (m[3] == 0x41) && (m[4] == command) && (m[len - 1] == 0xF7);
}

// notes §2: a program dump is a Single; a bank dump is split into its programs
static int add_if_single(const uint8_t * m, size_t len, uint8_t(*singles)[PROPH_SINGLE_LENGTH], int count, int capacity) {
    static uint8_t programs[LARGEST_MESSAGE];

    if ((count < capacity) && (len == PROPH_SINGLE_LENGTH) && korg_message(m, len, PROGRAM_DUMP)) {
        memcpy(singles[count], m, PROPH_SINGLE_LENGTH);
        singles[count][2] = 0x30;
        return count + 1;
    }

    if (korg_message(m, len, BANK_DUMP)) {
        for (size_t at = 6; at <= 8; at++) {   // notes §2: take the start that splits evenly; 8 for one program
            size_t made = unpack(m + at, len - at - 1, programs, sizeof(programs));

            if ((made >= PROGRAM_BYTES) && ((made % PROGRAM_BYTES) == 0)) {
                for (size_t p = 0; (p < made) && (count < capacity); p += PROGRAM_BYTES) {
                    single_of(&programs[p], singles[count++]);
                }

                break;
            }
        }
    }
    return count;
}

static int from_syx(const uint8_t * d, size_t n, uint8_t(*singles)[PROPH_SINGLE_LENGTH], int capacity) {
    int count = 0;

    for (size_t i = 0; i < n; i++) {
        if (d[i] != 0xF0) {
            continue;
        }
        size_t end = i + 1;

        while ((end < n) && (d[end] != 0xF7)) {
            end++;
        }

        if (end >= n) {
            break;
        }
        count = add_if_single(&d[i], end + 1 - i, singles, count, capacity);
        i     = end;
    }

    return count;
}

static bool vlq(const uint8_t * d, size_t n, size_t * i, uint32_t * value) {
    *value = 0;

    for (int k = 0; (k < 4) && (*i < n); k++) {
        uint8_t b = d[(*i)++];

        *value = (*value << 7) | (b & 0x7Fu);

        if ((b & 0x80u) == 0) {
            return true;
        }
    }

    return false;
}

// notes §2: every SysEx event of every track; an F7 event continues the message before it
static int from_mid(const uint8_t * d, size_t n, uint8_t(*singles)[PROPH_SINGLE_LENGTH], int capacity) {
    static uint8_t pending[LARGEST_MESSAGE];
    int            count = 0;
    size_t         i     = 14;

    while ((i + 8 <= n) && (count < capacity)) {
        uint32_t length = ((uint32_t)d[i + 4] << 24) | ((uint32_t)d[i + 5] << 16) | ((uint32_t)d[i + 6] << 8) | d[i + 7];
        size_t   j      = i + 8;
        size_t   end    = (j + length <= n) ? (j + length) : n;
        size_t   have   = 0;
        bool     open   = false;
        uint8_t  status = 0;

        if (memcmp(&d[i], "MTrk", 4) != 0) {
            i = end;
            continue;
        }

        while (j < end) {
            uint32_t delta, size;

            if (!vlq(d, end, &j, &delta) || (j >= end)) {
                break;
            }
            uint8_t  b = d[j];

            if (b == 0xFF) {
                j += 2;

                if (!vlq(d, end, &j, &size)) {
                    break;
                }
                j += size;
            } else if ((b == 0xF0) || (b == 0xF7)) {
                j++;

                if (!vlq(d, end, &j, &size) || (j + size > end)) {
                    break;
                }

                if (b == 0xF0) {
                    pending[0] = 0xF0;
                    have       = 1;
                    open       = true;
                }

                for (uint32_t k = 0; open && (k < size); k++) {
                    if (have >= sizeof(pending)) {
                        open = false;   // too long for a Single
                    } else {
                        pending[have++] = d[j + k];
                    }
                }

                j += size;

                if (open && (have > 0) && (pending[have - 1] == 0xF7)) {
                    count = add_if_single(pending, have, singles, count, capacity);
                    open  = false;
                }
            } else {
                if ((b & 0x80u) != 0) {
                    status = b;
                    j++;
                }
                j += (((status & 0xF0u) == 0xC0u) || ((status & 0xF0u) == 0xD0u)) ? 1 : 2;
            }
        }
        i = end;
    }
    return count;
}

int proph_patch_read_file(const char * path, uint8_t(*singles)[PROPH_SINGLE_LENGTH], int capacity) {
    FILE *    f = fopen(path, "rb");
    uint8_t * d;
    long      n;
    int       count;

    if (f == NULL) {
        return 0;
    }

    if ((fseek(f, 0, SEEK_END) != 0) || ((n = ftell(f)) <= 0) || (n > MAX_FILE_BYTES) || (fseek(f, 0, SEEK_SET) != 0)) {
        fclose(f);
        return 0;
    }
    d     = (uint8_t *)malloc((size_t)n);

    if ((d == NULL) || (fread(d, 1, (size_t)n, f) != (size_t)n)) {
        free(d);
        fclose(f);
        return 0;
    }
    fclose(f);
    count = ((n >= 14) && (memcmp(d, "MThd", 4) == 0)) ? from_mid(d, (size_t)n, singles, capacity) : from_syx(d, (size_t)n, singles, capacity);
    free(d);
    return count;
}

// notes §8: audio inputs are not built, and play as a Saw
static bool standard_on_osc1(const uint8_t program[PROGRAM_BYTES]) {
    return program[OSC_SET_AT] < STANDARD_SETS;
}

static int32_t stored_byte(const uint8_t program[PROGRAM_BYTES], size_t k) {
    return (kCarried[k].low < 0) ? (int32_t)(int8_t)program[kCarried[k].at] : (int32_t)program[kCarried[k].at];
}

// notes §9: a field's value, plain, from its bits (a signed field when its lowest value is below zero)
static int32_t field_value(const uint8_t program[PROGRAM_BYTES], const tProphField * f) {
    uint32_t mask = (1u << f->width) - 1u;
    int32_t  raw  = (int32_t)((program[f->at] >> f->shift) & mask);

    if ((f->low < 0) && (raw & (int32_t)(1u << (f->width - 1)))) {
        raw -= (int32_t)(1u << f->width);
    }
    return raw;
}

static void set_field(uint8_t program[PROGRAM_BYTES], const tProphField * f, int32_t value) {
    uint32_t mask = ((1u << f->width) - 1u) << f->shift;

    program[f->at] = (uint8_t)((program[f->at] & ~mask) | (((uint32_t)value << f->shift) & mask));
}

// notes §10: a model's field is the program's only while its OSC Set puts that model in that slot
static bool field_here(const uint8_t program[PROGRAM_BYTES], const tProphField * f) {
    return (f->slot == 0) || (proph_osc_set_model(program[OSC_SET_AT], f->slot) == f->model);
}

void proph_patch_from_single(const uint8_t single[PROPH_SINGLE_LENGTH], double normalized[kProphParamCount]) {
    uint8_t program[PROGRAM_BYTES];

    program_of(single, program);

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gProphParams[kCarried[k].paramId].stepCount;
        int32_t value = stored_byte(program, k) - kCarried[k].low;

        if (kCarried[k].standard && !standard_on_osc1(program)) {
            continue;   // notes §3: another oscillator, not modelled yet; OSC 1 keeps its controls
        }
        value                           = (value < 0) ? 0 : ((value > steps) ? steps : value);
        normalized[kCarried[k].paramId] = (double)value / steps;
    }

    for (uint32_t k = 0; k < gProphFieldCount; k++) {
        const tProphField * f     = &gProphFields[k];
        int32_t             steps = gProphParams[f->paramId].stepCount;
        int32_t             value;

        if (!field_here(program, f)) {
            continue;   // another model's: its parameters keep what they had
        }
        value                  = field_value(program, f) - f->low;
        value                  = (value < 0) ? 0 : ((value > steps) ? steps : value);
        normalized[f->paramId] = (double)value / steps;
    }
}

void proph_patch_name(const uint8_t single[PROPH_SINGLE_LENGTH], char name[PROPH_SINGLE_NAME_LENGTH + 1]) {
    uint8_t program[PROGRAM_BYTES];
    int     n = PROPH_SINGLE_NAME_LENGTH;

    program_of(single, program);

    for (int i = 0; i < PROPH_SINGLE_NAME_LENGTH; i++) {
        uint8_t c = program[NAME_AT + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    while ((n > 0) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';
}

void proph_patch_to_single(const double normalized[kProphParamCount], const uint8_t * base, const char * name, uint8_t out[PROPH_SINGLE_LENGTH]) {
    uint8_t program[PROGRAM_BYTES];
    double  was[kProphParamCount];
    size_t  len = (name != NULL) ? strlen(name) : 0;

    memset(program, 0, sizeof(program));

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        was[id] = -1.0;   // a field the base did not hold is always written
    }

    if (base != NULL) {
        program_of(base, program);
        proph_patch_from_single(base, was);
    }

    for (int pass = 0; pass < 2; pass++) {   // every program's fields first: the OSC Set decides the models'
        for (uint32_t k = 0; k < gProphFieldCount; k++) {
            const tProphField * f     = &gProphFields[k];
            int32_t             steps = gProphParams[f->paramId].stepCount;
            long                value = lround(fmin(1.0, fmax(0.0, normalized[f->paramId])) * steps);

            if (((f->slot == 0) != (pass == 0)) || !field_here(program, f)) {
                continue;
            }

            if ((base != NULL) && (value == lround(was[f->paramId] * steps))) {
                continue;   // notes §4
            }
            set_field(program, f, (int32_t)value + f->low);
        }
    }

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gProphParams[kCarried[k].paramId].stepCount;
        long    value = lround(fmin(1.0, fmax(0.0, normalized[kCarried[k].paramId])) * steps);

        if (kCarried[k].standard && !standard_on_osc1(program)) {
            continue;
        }

        // notes §4: a byte is kept as it came unless its parameter changed
        if ((base != NULL) && (value == lround(was[kCarried[k].paramId] * steps))) {
            continue;
        }
        program[kCarried[k].at] = (uint8_t)(value + kCarried[k].low);
    }

    for (size_t i = 0; (name != NULL) && (i < PROPH_SINGLE_NAME_LENGTH); i++) {
        char c = (i < len) ? name[i] : ' ';

        program[NAME_AT + i] = ((c >= 32) && (c < 127)) ? (uint8_t)c : ' ';
    }

    single_of(program, out);
}

void proph_patch_address(uint8_t single[PROPH_SINGLE_LENGTH], int number) {
    (void)single;   // notes §1: a program dump carries no address
    (void)number;
}

void proph_patch_init_single(uint8_t out[PROPH_SINGLE_LENGTH]) {
    double values[kProphParamCount];

    for (uint32_t id = 0; id < kProphParamCount; id++) {
        values[id] = gProphParams[id].defaultNormalized;
    }

    proph_patch_to_single(values, NULL, "Init", out);
}

bool proph_patch_save_file(const char * path, const uint8_t single[PROPH_SINGLE_LENGTH]) {
    FILE * f = fopen(path, "wb");
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(single, 1, PROPH_SINGLE_LENGTH, f) == PROPH_SINGLE_LENGTH;
    return (fclose(f) == 0) && ok;
}

const char * proph_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

static bool patch_file_name(const char * name) {
    size_t n = strlen(name);

    return (name[0] != '.') && (n > 4) && ((strcasecmp(name + n - 4, ".syx") == 0) || (strcasecmp(name + n - 4, ".mid") == 0));
}

static int by_name(const void * a, const void * b) {
    return strcasecmp(*(const char *const *)a, *(const char *const *)b);
}

// ---- the presets - notes §5 ---------------------------------------------------------------------------------


#if defined (__linux__) && defined (SYNTHLIB_NO_EDITOR)
#include "synthlibPluginFiles.h"

// on the MPC: the user's AllAlike Presets/ProphAlike.syx at the top of the drive, else Content/ in the plug-in's own folder
// (the library is <drive>/VST2 Plugins/<folder>/VST/) - SynthLib's synthlibPluginFiles notes
const char * proph_presets_path(void) {
    static char path[1024];
    char        dir[1024];

    if (synthlib_plugin_user_bank((const void *)proph_presets_path, 4, "AllAlike Presets", "ProphAlike", path, sizeof(path))) {
        return path;
    }

    if (!synthlib_plugin_library_dir((const void *)proph_presets_path, 2, dir, sizeof(dir))) {
        return "";
    }
    snprintf(path, sizeof(path), "%s/Content/%s", dir, PRESETS_FILE);
    return path;
}
#else

const char * proph_presets_path(void) {
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s/%s", getenv("HOME") ? getenv("HOME") : "", PRESETS_FOLDER, PRESETS_FILE);
    return path;
}
#endif

// slots past what was found are Init, and each is addressed to its own place
static void fill_and_address(uint8_t singles[PROPH_PRESETS][PROPH_SINGLE_LENGTH], int found) {
    for (int i = 0; i < PROPH_PRESETS; i++) {
        if (i >= found) {
            proph_patch_init_single(singles[i]);
        }
        proph_patch_address(singles[i], i + 1);
    }
}

// notes §6: in file order from A000; what is left over is Init
int proph_presets_read_file(const char * path, uint8_t singles[PROPH_PRESETS][PROPH_SINGLE_LENGTH]) {
    int count = proph_patch_read_file(path, singles, PROPH_PRESETS);

    fill_and_address(singles, count);
    return count;
}

// notes §6: every .syx and .mid in the folder, in name order, one after the other
int proph_presets_read_folder(const char * folder, uint8_t singles[PROPH_PRESETS][PROPH_SINGLE_LENGTH]) {
    const char *    names[MAX_FOLDER_FILES];
    int             files = 0, count = 0;
    DIR *           dir = opendir(folder);
    struct dirent * e;
    char            path[2048];

    if (dir == NULL) {
        return 0;
    }

    while (((e = readdir(dir)) != NULL) && (files < MAX_FOLDER_FILES)) {
        if (patch_file_name(e->d_name)) {
            names[files++] = strdup(e->d_name);
        }
    }
    closedir(dir);
    qsort(names, (size_t)files, sizeof(names[0]), by_name);

    for (int i = 0; i < files; i++) {
        if ((names[i] != NULL) && (count < PROPH_PRESETS)) {
            snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
            count += proph_patch_read_file(path, &singles[count], PROPH_PRESETS - count);
        }
        free((void *)names[i]);
    }

    fill_and_address(singles, count);
    return count;
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

static const char * (*gStartFolder)(void);
static void         (*gChanged)(int bank, int to);

static const char * start_folder(void) {
    return (gStartFolder != NULL) ? gStartFolder() : proph_patch_sounds_folder();
}

static void banks_changed(int bank, int to) {
    if (gChanged != NULL) {
        gChanged(bank, to);
    }
}

static void init_single(uint8_t * out) {
    proph_patch_init_single(out);
}

static void address_single(uint8_t * single, int number) {
    proph_patch_address(single, number);
}

static void name_single(const uint8_t * single, char * out) {
    proph_patch_name(single, out);
}

static int read_singles(const char * path, uint8_t * singles, int capacity) {
    return proph_patch_read_file(path, (uint8_t(*)[PROPH_SINGLE_LENGTH]) singles, capacity);
}

tPresetBanks * proph_presets(void) {
    static tPresetBanks * pb;

    if (pb == NULL) {
        pb = preset_banks_create(&(tPresetBanksDesc){
            .title         = "ProphAlike",
            .singleLength  = PROPH_SINGLE_LENGTH,
            .nameLength    = PROPH_SINGLE_NAME_LENGTH,
            .bankSize      = PROPH_BANK_SIZE,
            .minBanks      = PROPH_FACTORY_BANKS,
            .maxBanks      = PROPH_MAX_BANKS,
            .numberedBanks = false,
            .path          = proph_presets_path,
            .initSingle    = init_single,
            .address       = address_single,
            .name          = name_single,
            .readFile      = read_singles,
            .startFolder   = start_folder,
            .changed       = banks_changed,
        });
    }
    return pb;
}

void proph_presets_set_hooks(const char * (*startFolder)(void), void (*changed)(int bank, int to)) {
    gStartFolder = startFolder;
    gChanged     = changed;
}

void proph_preset_label(int number, char * out, size_t len) {
    char letters[8];

    preset_banks_letters(((number - 1) / PROPH_BANK_SIZE) + 1, letters, sizeof(letters));
    snprintf(out, len, "%s%03d", letters, ((number - 1) % PROPH_BANK_SIZE));   // the instrument counts from 000
}

int proph_presets_banks(void) {
    return preset_banks_banks(proph_presets());
}

int proph_presets_count(void) {
    return preset_banks_count(proph_presets());
}

bool proph_presets_refresh(void) {
    return preset_banks_refresh(proph_presets());
}

const uint8_t * proph_presets_single(int number) {
    return preset_banks_single(proph_presets(), number);
}

const char * proph_presets_name(int number) {
    return preset_banks_name(proph_presets(), number);
}

bool proph_presets_store(int number, const uint8_t single[PROPH_SINGLE_LENGTH]) {
    return preset_banks_store(proph_presets(), number, single);
}

bool proph_presets_store_all(const uint8_t singles[][PROPH_SINGLE_LENGTH], int count) {
    return preset_banks_store_all(proph_presets(), (const uint8_t *)singles, count);
}

bool proph_presets_write_file(const char * path) {
    return preset_banks_write_file(proph_presets(), path);
}

#include "prophKnobTargets.inc"

// notes §11: whose parameters the numbers from `first` on are
static const struct {
    uint8_t first, slot, model;
} kKnobBlocks[] = {
    {  0, 0, kProphModelAny}, {190, 1, kProphModelStd}, {196, 2, kProphModelStd  }, {201, 1, kProphModelComb}, {207, 2, kProphModelComb }, {213, 1, kProphModelVpm},
    {226, 2, kProphModelVpm}, {239, 2, kProphModelMod}, {243, 1, kProphModelBrass}, {248, 1, kProphModelReed}, {251, 1, kProphModelPluck},
};

// notes §11: how far along its travel a knob's curve has come
static double knob_curve(int curve, double position) {
    double at = 127.0 * position;

    if (curve == 1) {
        return 1.0 - (log(128.0 - at) / log(128.0));
    }
    return (curve == 2) ? (log(at + 1.0) / log(128.0)) : fmin(1.0, at / 126.0);
}

// notes §11: the parameter a number means in this OSC Set, and its steps from the lowest; -1 for none
static int knob_parameter(int number, int oscSet) {
    size_t   b     = (sizeof(kKnobBlocks) / sizeof(kKnobBlocks[0])) - 1;
    uint16_t at    = kKnobTarget[number];
    uint8_t  shift = (number == 183) ? 6 : ((number == 187) ? 4 : 0);   // the numbers that share a byte

    while (kKnobBlocks[b].first > number) {
        b--;
    }

    if ((at == 0) || ((kKnobBlocks[b].slot != 0) && (proph_osc_set_model(oscSet, kKnobBlocks[b].slot) != kKnobBlocks[b].model))) {
        return -1;
    }

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        if ((kCarried[k].at == at) && (kCarried[k].standard == ((kKnobBlocks[b].slot == 1) && (kKnobBlocks[b].model == kProphModelStd)))) {
            return (int)kCarried[k].paramId;
        }
    }

    for (uint32_t k = 0; k < gProphFieldCount; k++) {
        const tProphField * f = &gProphFields[k];

        if ((f->at == at) && (f->shift == shift) && (f->slot == kKnobBlocks[b].slot) && (f->model == kKnobBlocks[b].model)) {
            return (int)f->paramId;
        }
    }

    return -1;
}

int proph_patch_knob_target(const double normalized[kProphParamCount], uint32_t assign) {
    return knob_parameter((int)lround(normalized[assign] * 255.0), (int)lround(normalized[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount));
}

// notes §11
uint32_t proph_patch_knob(const double normalized[kProphParamCount], int knob, tProphKnobEdit out[PROPH_KNOB_PAGES]) {
    uint32_t count  = 0;
    int      oscSet = (int)lround(normalized[kProphPOSCSet] * gProphParams[kProphPOSCSet].stepCount);

    for (int page = 0; page < PROPH_KNOB_PAGES; page++) {
        const double * assign = &normalized[kProphPPE1Knob1Parameter + (((page * PROPH_KNOBS) + knob) * 4)];   // number, left, right, curve
        int            id     = knob_parameter((int)lround(assign[0] * 255.0), oscSet);

        if ((normalized[kProphPPE1SW + page] < 0.5) || (id < 0)) {
            continue;
        }
        double         x      = knob_curve((int)lround(assign[3] * 2.0), normalized[kProphPPENob1Value + knob]);
        double         steps  = gProphParams[id].stepCount;

        out[count++] = (tProphKnobEdit){
            .paramId = (uint32_t)id, .normalized = round((assign[1] + ((assign[2] - assign[1]) * x)) * steps) / steps
        };
    }

    return count;
}
