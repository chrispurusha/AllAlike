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
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <math.h>
#include <stdatomic.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "vyPatch.h"
#include "vyVoyager.h"

// notes §1
#define VALUE_MAX    (2097151.0)   // 21 bits

static const uint8_t kHeader[5] = {0xF0, 0x7D, 0x56, 0x59, 0x01};

bool vy_patch_carries(uint32_t id) {
    return (id != kVyParamVoices) && (id != kVyParamSameNote) && (id != kVyParamOversample) && (id != kVyParamAnomalies) && (id != kVyParamHiss) && (id != kVyParamThump) && (id != kVyParamHeadroom) && (id != kVyParamAftertouch) && (id != kVyParamHwLink)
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

// A file's sound, with its category
static bool file_sound(const char * path, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1], uint8_t * category) {
    uint8_t buffer[VY_DUMP_LENGTH + 16];
    FILE *  f   = fopen(path, "rb");

    if (f == NULL) {
        return false;
    }
    size_t  len = fread(buffer, 1, sizeof(buffer), f);

    fclose(f);

    if (vy_patch_from_syx(buffer, len, normalized, name)) {
        *category = buffer[VY_DUMP_CATEGORY];
        return true;
    }
    *category = (uint8_t)vy_voyager_category(buffer, len);
    return vy_voyager_from_single(buffer, len, normalized, name) || vy_voyager_from_panel(buffer, len, normalized, name);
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
    FILE * f = fopen(path, "wb");
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(dump, 1, VY_DUMP_LENGTH, f) == VY_DUMP_LENGTH;
    return (fclose(f) == 0) && ok;
}

// notes §2
#define SOUNDS_FOLDER     "Library/Mobile Documents/com~apple~CloudDocs/Patches/Voyager" // under $HOME, used where it exists
#define PRESETS_FOLDER    "Library/Application Support/VoyAlike"                         // beside prefs.txt
#if defined (__linux__) && !defined (SYNTHLIB_NO_EDITOR)   // a Linux desktop, not the MPC: beside prefs.txt there
#undef PRESETS_FOLDER
#define PRESETS_FOLDER    ".config/VoyAlike"
#endif
#define PRESETS_FILE      "sounds.syx"                                                   // notes §2: presets.syx held the Pulse 2's format, which loses most of a sound
#define VOICES_FILE       "voices.txt"                                                   // beside presets.syx

// notes §5: each slot is a seqlock - the main thread writes it, the audio thread copies it and keeps the copy only
// if the generation did not move (odd = being written)
static uint8_t          gCache[VY_PATCH_SLOTS][VY_DUMP_LENGTH];
static _Atomic uint32_t gGeneration[VY_PATCH_SLOTS];
static char             gCacheName[VY_PATCH_SLOTS][VY_SOUND_NAME_LENGTH + 1];
static struct timespec  gFileTime;   // the presets file's modification time when last read or written
// each preset's voice count, which a sound dump does not carry - 0 stands for 1, the default; read by the audio thread
static _Atomic uint8_t  gVoices[VY_PATCH_SLOTS];
static struct timespec  gVoicesTime; // the voices file's modification time when last read or written
static pthread_once_t   gCacheOnce = PTHREAD_ONCE_INIT;
// notes §10: the Voyager's own presets, read once from the sounds folder; a slot stored in the plug-in plays instead
static double           gVoyager[VY_PATCH_SLOTS][kVyParamCount];
static char             gVoyagerName[VY_PATCH_SLOTS][VY_SOUND_NAME_LENGTH + 1];
static uint8_t          gVoyagerCategory[VY_PATCH_SLOTS];
static bool             gVoyagerHave[VY_PATCH_SLOTS];
static bool             gVoyagerRead;
static _Atomic bool     gStored[VY_PATCH_SLOTS];

// notes §11: the banks added beside the Voyager's own, as their All Presets Dumps
#define BANKS_FOLDER    "Banks"   // in the sounds folder
static uint8_t          gBank[VY_ADDED_BANKS][VY_VOYAGER_BANK_LENGTH];
static char             gBankName[VY_ADDED_BANKS][VY_PATCH_SLOTS][VY_SOUND_NAME_LENGTH + 1];
static _Atomic int      gBanks;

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
    vy_presets_load();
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
        snprintf(folder, sizeof(folder), "%s/%s/Voyager", home, PRESETS_FOLDER);
    }
    return folder;
}

#if defined (__linux__) && defined (SYNTHLIB_NO_EDITOR)
#include "synthlibPluginFiles.h"

// on the MPC: the user's AllAlike Presets/VoyAlike.syx at the top of the drive, else Content/ in the plug-in's own folder
// (the library is <drive>/VST2 Plugins/<folder>/VST/) - SynthLib's synthlibPluginFiles notes
const char * vy_presets_path(void) {
    static char path[1024];
    char        dir[1024];

    if (synthlib_plugin_user_bank((const void *)vy_presets_path, 4, "AllAlike Presets", "VoyAlike", path, sizeof(path))) {
        return path;
    }

    if (!synthlib_plugin_library_dir((const void *)vy_presets_path, 2, dir, sizeof(dir))) {
        return "";
    }
    snprintf(path, sizeof(path), "%s/Content/%s", dir, PRESETS_FILE);
    return path;
}
#else

const char * vy_presets_path(void) {
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s/%s", getenv("HOME") ? getenv("HOME") : "", PRESETS_FOLDER, PRESETS_FILE);
    return path;
}
#endif

const char * vy_presets_voices_path(void) {
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s/%s", getenv("HOME") ? getenv("HOME") : "", PRESETS_FOLDER, VOICES_FILE);
    return path;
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
    vy_patch_to_syx(values, NULL, "INIT", dump);
    vy_patch_address(dump, number);
}

static void slot_write(int number, const uint8_t dump[VY_DUMP_LENGTH]) {
    int     i                     = number - 1;
    double  values[kVyParamCount] = {0};
    double  empty[kVyParamCount]  = {0};
    char    emptyName[VY_SOUND_NAME_LENGTH + 1];
    uint8_t init[VY_DUMP_LENGTH];
    bool    stored;

    atomic_fetch_add(&gGeneration[i], 1);
    memcpy(gCache[i], dump, VY_DUMP_LENGTH);
    (void)vy_patch_from_syx(dump, VY_DUMP_LENGTH, values, gCacheName[i]);

    for (int k = (int)strlen(gCacheName[i]) - 1; (k >= 0) && (gCacheName[i][k] == ' '); k--) {
        gCacheName[i][k] = '\0';           // the dump pads it
    }

    // notes §10: an INIT is not a stored sound, whatever parameters were added since it was written
    vy_patch_init_dump(number, init);
    (void)vy_patch_from_syx(init, VY_DUMP_LENGTH, empty, emptyName);
    stored = strcmp(gCacheName[i], emptyName) != 0;

    for (uint32_t id = 0; !stored && (id < kVyParamCount); id++) {
        stored = vy_patch_carries(id) && (values[id] != empty[id]);
    }

    atomic_store(&gStored[i], stored);
    atomic_fetch_add(&gGeneration[i], 1);
}

static bool path_time(const char * path, struct timespec * t) {
    struct stat st;

    if (stat(path, &st) != 0) {
        return false;
    }
#if defined (_WIN32)
    t->tv_sec  = st.st_mtime;
    t->tv_nsec = 0;
#elif defined (__linux__)
    *t         = st.st_mtim; // the MPC build
#else
    *t         = st.st_mtimespec;
#endif
    return true;
}

static bool file_time(struct timespec * t) {
    return path_time(vy_presets_path(), t);
}

static bool same_time(const struct timespec * a, const struct timespec * b) {
    return (a->tv_sec == b->tv_sec) && (a->tv_nsec == b->tv_nsec);
}

static bool voices_write(void);

// The voices file: a line "NNN V" for each preset; a preset with no line is 1. With no file, one is made, every
// preset at 1
static void voices_read(void) {
    FILE *  f                     = fopen(vy_presets_voices_path(), "r");
    uint8_t found[VY_PATCH_SLOTS] = {0};
    int     number                = 0;
    int     voices                = 0;
    int     n                     = 0;

    while ((f != NULL) && (fscanf(f, "%d %d", &number, &voices) == 2)) {
        if ((number >= 1) && (number <= VY_PATCH_SLOTS) && (voices >= 1) && (voices <= VY_PRESET_VOICES_MAX)) {
            found[number - 1] = (uint8_t)voices;
        }
    }

    if (f != NULL) {
        fclose(f);
    }

    for (n = 0; n < VY_PATCH_SLOTS; n++) {
        atomic_store(&gVoices[n], (found[n] > 1) ? found[n] : 0);
    }

    if ((f == NULL) && (access(vy_presets_voices_path(), F_OK) != 0)) {
        (void)voices_write();
    }

    if (!path_time(vy_presets_voices_path(), &gVoicesTime)) {
        gVoicesTime = (struct timespec){
            0, 0
        };
    }
}

// The whole voices file - a line for each of the 500 - through a temporary, so a failed write never leaves half a file
static bool voices_write(void) {
    char   temp[1100];
    FILE * f      = NULL;
    bool   ok     = true;
    int    n      = 0;
    int    voices = 0;

    vy_presets_make_folder();
    snprintf(temp, sizeof(temp), "%s.tmp", vy_presets_voices_path());
    f  = fopen(temp, "w");

    if (f == NULL) {
        return false;
    }

    for (n = 0; n < VY_PATCH_SLOTS; n++) {
        voices = atomic_load(&gVoices[n]);
        ok     = (fprintf(f, "%03d %d\n", n + 1, (voices > 1) ? voices : 1) > 0) && ok;
    }

    ok = (fclose(f) == 0) && ok && (rename(temp, vy_presets_voices_path()) == 0);
    (void)path_time(vy_presets_voices_path(), &gVoicesTime);
    return ok;
}

static bool file_write_all(void);

// notes §6: slot n from the file's dump n, or INIT where the file is missing, short or not a sound there. With no
// file, one is made of the 500 INITs
static void cache_read(void) {
    FILE *  f = fopen(vy_presets_path(), "rb");
    uint8_t dump[VY_DUMP_LENGTH];

    if (!gVoyagerRead) {
        gVoyagerRead = true;
        (void)vy_voyager_read_folder(vy_patch_sounds_folder(), gVoyager, gVoyagerName, gVoyagerCategory, gVoyagerHave);
        banks_read();
    }

    for (int n = 1; n <= VY_PATCH_SLOTS; n++) {
        double values[kVyParamCount];
        char   name[VY_SOUND_NAME_LENGTH + 1];

        if (  (f == NULL) || (fread(dump, 1, VY_DUMP_LENGTH, f) != VY_DUMP_LENGTH)
           || !vy_patch_from_syx(dump, VY_DUMP_LENGTH, values, name)) {
            vy_patch_init_dump(n, dump);
        }

        if (memcmp(dump, gCache[n - 1], VY_DUMP_LENGTH) != 0) {
            slot_write(n, dump);
        }
    }

    if (f != NULL) {
        fclose(f);
    } else if (access(vy_presets_path(), F_OK) != 0) {
        (void)file_write_all();
    }

    if (!file_time(&gFileTime)) {
        gFileTime = (struct timespec){
            0, 0
        };
    }
    voices_read();
}

void vy_presets_load(void) {
    pthread_once(&gCacheOnce, cache_read);
}

bool vy_presets_refresh(void) {
    struct timespec now       = {0, 0};
    struct timespec voicesNow = {0, 0};

    vy_presets_load();

    // a missing file reads as time 0, so one deleted elsewhere is seen too
    (void)path_time(vy_presets_voices_path(), &voicesNow);

    if (!same_time(&voicesNow, &gVoicesTime)) {
        voices_read();
    }

    if (!file_time(&now) || same_time(&now, &gFileTime)) {
        return false;
    }
    cache_read();
    return true;
}

// The presets file's folder, and each missing one on the way, as mkdir -p
void vy_presets_make_folder(void) {
    char dir[1024];

    snprintf(dir, sizeof(dir), "%s", vy_presets_path());
    *strrchr(dir, '/') = '\0';

    for (char * c = dir + 1; *c != '\0'; c++) {
        if (*c == '/') {
            *c = '\0';
            mkdir(dir, 0755);
            *c = '/';
        }
    }

    mkdir(dir, 0755);
}

// The whole cache to the file, through a temporary so a failed write never leaves half a file
static bool file_write_all(void) {
    char   temp[1100];
    FILE * f;
    bool   ok;

    vy_presets_make_folder();
    snprintf(temp, sizeof(temp), "%s.tmp", vy_presets_path());
    f  = fopen(temp, "wb");

    if (f == NULL) {
        return false;
    }
    ok = fwrite(gCache, 1, sizeof(gCache), f) == sizeof(gCache);
    ok = (fclose(f) == 0) && ok && (rename(temp, vy_presets_path()) == 0);
    return ok;
}

// notes §6: write-through - the slot in the cache, then its 137 bytes in place (the whole file if it is not whole);
// its voice count to the voices file
bool vy_presets_store(int number, const uint8_t dump[VY_DUMP_LENGTH], int voices) {
    uint8_t     slot[VY_DUMP_LENGTH];
    struct stat st;
    bool        ok = false;

    if ((number < 1) || (number > VY_PATCH_SLOTS)) {
        return false;
    }
    vy_presets_refresh();
    memcpy(slot, dump, VY_DUMP_LENGTH);
    vy_patch_address(slot, number);
    slot_write(number, slot);

    if ((stat(vy_presets_path(), &st) == 0) && (st.st_size == (off_t)sizeof(gCache))) {
        int fd = open(vy_presets_path(), O_WRONLY);

        ok = (fd >= 0) && (pwrite(fd, slot, VY_DUMP_LENGTH, (off_t)(number - 1) * VY_DUMP_LENGTH) == VY_DUMP_LENGTH);
        ok = (fd >= 0) && (close(fd) == 0) && ok;
    } else {
        ok = file_write_all();
    }
    (void)file_time(&gFileTime);

    voices = ((voices > 1) && (voices <= VY_PRESET_VOICES_MAX)) ? voices : 0;

    if (atomic_load(&gVoices[number - 1]) != voices) {
        atomic_store(&gVoices[number - 1], (uint8_t)voices);
        ok = voices_write() && ok;
    }
    return ok;
}

// notes §6: all 500 at once (an import), one file write; every preset back to one voice, as dumps carry none
bool vy_presets_store_all(const uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]) {
    bool ok;

    vy_presets_load();

    for (int n = 1; n <= VY_PATCH_SLOTS; n++) {
        uint8_t slot[VY_DUMP_LENGTH];

        memcpy(slot, dumps[n - 1], VY_DUMP_LENGTH);
        vy_patch_address(slot, n);
        slot_write(n, slot);
    }

    ok = file_write_all();
    (void)file_time(&gFileTime);

    for (int n = 0; n < VY_PATCH_SLOTS; n++) {
        atomic_store(&gVoices[n], 0);
    }

    ok = voices_write() && ok;
    return ok;
}

// notes §7: a .syx of sound dumps - each to the slot it is addressed to, or in turn when it is addressed to the edit
// buffer; the rest INIT. The number of sounds read; 0 leaves dumps untouched
int vy_presets_read_file(const char * path, uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]) {
    static uint8_t data[VY_PATCH_SLOTS * VY_DUMP_LENGTH * 2];
    static uint8_t found[VY_PATCH_SLOTS][VY_DUMP_LENGTH];
    bool           have[VY_PATCH_SLOTS] = {false};
    FILE *         f                    = fopen(path, "rb");
    size_t         len;
    int            count = 0, next = 0;

    if (f == NULL) {
        return 0;
    }
    len = fread(data, 1, sizeof(data), f);
    fclose(f);

    for (size_t at = 0; at + VY_DUMP_LENGTH <= len;) {
        double values[kVyParamCount];
        char   name[VY_SOUND_NAME_LENGTH + 1];

        if (!vy_patch_from_syx(data + at, VY_DUMP_LENGTH, values, name)) {
            at++;            // not a sound dump here: look further
            continue;
        }
        int    slot = (data[at + 5] << 7) | data[at + 6];

        slot = ((data[at + 5] == 0x7F) || (slot >= VY_PATCH_SLOTS)) ? next : slot;

        if ((slot < VY_PATCH_SLOTS) && !have[slot]) {
            memcpy(found[slot], data + at, VY_DUMP_LENGTH);
            have[slot] = true;
            count++;
        }
        next = slot + 1;
        at  += VY_DUMP_LENGTH;
    }

    for (int n = 1; (count > 0) && (n <= VY_PATCH_SLOTS); n++) {
        if (have[n - 1]) {
            memcpy(dumps[n - 1], found[n - 1], VY_DUMP_LENGTH);
        } else {
            vy_patch_init_dump(n, dumps[n - 1]);
        }
    }

    return count;
}

// notes §7: "NNN Name.syx" files, each to slot NNN; the rest INIT. The number read; 0 leaves dumps untouched
int vy_presets_read_folder(const char * folder, uint8_t dumps[VY_PATCH_SLOTS][VY_DUMP_LENGTH]) {
    static uint8_t  found[VY_PATCH_SLOTS][VY_DUMP_LENGTH];
    bool            have[VY_PATCH_SLOTS] = {false};
    DIR *           dir                  = opendir(folder);
    struct dirent * e;
    int             count                = 0;

    while ((dir != NULL) && ((e = readdir(dir)) != NULL)) {
        size_t n      = strlen(e->d_name);
        int    number = vy_patch_file_number(e->d_name);
        char   path[2048];

        if ((number == 0) || (n < 5) || (strcmp(e->d_name + n - 4, ".syx") != 0) || have[number - 1]) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s", folder, e->d_name);

        if (vy_patch_read_dump(path, found[number - 1])) {
            have[number - 1] = true;
            count++;
        }
    }

    if (dir != NULL) {
        closedir(dir);
    }

    for (int n = 1; (count > 0) && (n <= VY_PATCH_SLOTS); n++) {
        if (have[n - 1]) {
            memcpy(dumps[n - 1], found[n - 1], VY_DUMP_LENGTH);
            vy_patch_address(dumps[n - 1], n);
        } else {
            vy_patch_init_dump(n, dumps[n - 1]);
        }
    }

    return count;
}

// notes §7: the 500 as they are, to any file
bool vy_presets_write_file(const char * path) {
    FILE * f;
    bool   ok;

    vy_presets_refresh();
    f  = fopen(path, "wb");

    if (f == NULL) {
        return false;
    }
    ok = fwrite(gCache, 1, sizeof(gCache), f) == sizeof(gCache);
    return (fclose(f) == 0) && ok;
}

// notes §7: one "NNN Name.syx" per preset, the name trimmed and kept to what a file name can hold
int vy_presets_write_folder(const char * folder) {
    int written = 0;

    vy_presets_refresh();

    for (int n = 1; n <= VY_PATCH_SLOTS; n++) {
        char name[VY_SOUND_NAME_LENGTH + 1], path[2048];
        int  k = (int)strlen(gCacheName[n - 1]);

        snprintf(name, sizeof(name), "%s", gCacheName[n - 1]);

        while ((k > 0) && (name[k - 1] == ' ')) {
            name[--k] = '\0';
        }

        for (int i = 0; i < k; i++) {
            name[i] = ((name[i] == '/') || (name[i] == ':')) ? '-' : name[i];
        }

        snprintf(path, sizeof(path), "%s/%03d %s.syx", folder, n, name);
        written += vy_patch_save_file(path, gCache[n - 1]) ? 1 : 0;
    }

    return written;
}

// The audio thread's read: no lock, no file - a copy that is kept only if no write overlapped it
bool vy_patch_cached(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    uint8_t  copy[VY_DUMP_LENGTH];
    uint32_t before, after;
    int      index, bank = added_bank(number, &index);

    if (bank >= 0) {
        vy_voyager_from_bank(gBank[bank], index, normalized, name);
        return true;
    }

    if ((number < 1) || (number > VY_PATCH_SLOTS)) {
        return false;
    }
    before = atomic_load_explicit(&gGeneration[number - 1], memory_order_acquire);

    if (before & 1u) {
        return false;
    }

    if (!atomic_load(&gStored[number - 1]) && gVoyagerHave[number - 1]) {   // notes §10
        memcpy(normalized, gVoyager[number - 1], sizeof(gVoyager[0]));
        snprintf(name, VY_SOUND_NAME_LENGTH + 1, "%s", gVoyagerName[number - 1]);
        return true;
    }
    memcpy(copy, gCache[number - 1], VY_DUMP_LENGTH);
    atomic_thread_fence(memory_order_acquire);
    after  = atomic_load_explicit(&gGeneration[number - 1], memory_order_relaxed);
    return (before == after) && vy_patch_from_syx(copy, VY_DUMP_LENGTH, normalized, name);
}

// Main thread only, as are the writes
void vy_presets_dump(int number, uint8_t dump[VY_DUMP_LENGTH]) {
    int i = ((number >= 1) && (number <= VY_PATCH_SLOTS)) ? number - 1 : 0;
    int index, bank;

    vy_presets_load();

    if ((bank = added_bank(number, &index)) >= 0) {
        double values[kVyParamCount];
        char   name[VY_SOUND_NAME_LENGTH + 1];

        vy_voyager_from_bank(gBank[bank], index, values, name);
        vy_patch_to_syx(values, NULL, name, dump);
        dump[VY_DUMP_CATEGORY] = (uint8_t)vy_voyager_bank_category(gBank[bank], index);
        vy_patch_address(dump, index + 1);
        return;
    }

    if (!atomic_load(&gStored[i]) && gVoyagerHave[i]) {   // notes §10: as a dump, for the comparisons and a save
        vy_patch_to_syx(gVoyager[i], NULL, gVoyagerName[i], dump);
        dump[VY_DUMP_CATEGORY] = gVoyagerCategory[i];
        vy_patch_address(dump, i + 1);
        return;
    }
    memcpy(dump, gCache[i], VY_DUMP_LENGTH);
}

// Main thread: the preset at full resolution - the Voyager's, or the dump stored in its place
bool vy_presets_values(int number, double normalized[kVyParamCount], char name[VY_SOUND_NAME_LENGTH + 1]) {
    uint8_t dump[VY_DUMP_LENGTH];
    int     i = number - 1;
    int     index, bank;

    vy_presets_load();

    if ((bank = added_bank(number, &index)) >= 0) {
        vy_voyager_from_bank(gBank[bank], index, normalized, name);
        return true;
    }

    if ((number < 1) || (number > VY_PATCH_SLOTS)) {
        return false;
    }

    if (!atomic_load(&gStored[i]) && gVoyagerHave[i]) {
        memcpy(normalized, gVoyager[i], sizeof(gVoyager[0]));
        snprintf(name, VY_SOUND_NAME_LENGTH + 1, "%s", gVoyagerName[i]);
        return true;
    }
    memcpy(dump, gCache[i], VY_DUMP_LENGTH);
    return vy_patch_from_syx(dump, VY_DUMP_LENGTH, normalized, name);
}

// Any thread: the preset's voice count, 1 unless it was stored with more
int vy_presets_voices(int number) {
    int voices = 0;

    if ((number < 1) || (number > VY_PATCH_SLOTS)) {
        return 1;
    }
    voices = atomic_load(&gVoices[number - 1]);
    return (voices > 1) ? voices : 1;
}

const char * vy_presets_name(int number) {
    int i = ((number >= 1) && (number <= VY_PATCH_SLOTS)) ? number - 1 : 0;
    int index, bank;

    vy_presets_load();

    if ((bank = added_bank(number, &index)) >= 0) {
        return gBankName[bank][index];
    }
    return (!atomic_load(&gStored[i]) && gVoyagerHave[i]) ? gVoyagerName[i] : gCacheName[i];
}

// notes §3, §11: as the Voyager picks a preset - program n is preset n + 1; Bank Select 1 on picks an added bank
int vy_patch_program_number(int bank, int program) {
    bank = ((bank >= 1) && (bank <= atomic_load(&gBanks))) ? bank : 0;
    return (bank * VY_PATCH_SLOTS) + ((program < 0) ? 0 : ((program > 127) ? 127 : program)) + 1;
}
