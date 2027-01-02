/*
 * WavAlike - the user's waves, samples and programs, shared by every copy of the plug-in.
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
// Notes: Docs/code-notes/waLibrary.md - "// notes §k" refers there.
#include <ctype.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "nordSample.h"
#include "synthlibFolder.h"
#include "waLibrary.h"
#include "waParams.h"
#include "waSound.h"
#include "waUpdate.h"

#if defined (_WIN32)
#define LOOK           stat
#else
#define LOOK           lstat                   // no link is followed
#endif
#define PRODUCT        "WavAlike"
#define PATH_MOST      (1024)
#define NAME_MOST      (48)
#define FILE_MOST      (256u << 20)
#define KEPT           (6)                     // decoded, though nothing plays them
#define FILES_MOST     (1000)
#define DEEPEST        (5)
#define LATER_GAIN     (0.1f)                  // the later files are as loud as they go; the older are not
#define UPDATE_FILE    "OS Update/os.cab"
#define EMPTY          ((void *)&gEmpty)

typedef struct {
    char      path[PATH_MOST];                 // "" nothing there
    char      name[NAME_MOST];
    tWaInst * inst;
    bool      failed;
    int       users;
    uint64_t  used;
} tEntry;

typedef struct {
    char (*path)[PATH_MOST];
    int count;
} tFiles;

typedef struct tWaves {                        // notes §4: one source of waves, and what was made from it
    tWaUpdate *     update;                    // NULL those made here
    _Atomic(tWaTable *) table[WA_TABLES];
    _Atomic bool    want[WA_TABLES];
    tEntry          swave[WA_SWAVES];
    struct tWaves * before;
} tWaves;

static char            gEmpty;
static char            gFolder[PATH_MOST - 300];
static tEntry          gSample[WA_LIB_SAMPLES];
static const char *    gSampleNames[WA_LIB_SAMPLES], * gSwaveNames[WA_SWAVES], * gTableNames[WA_TABLES];
static _Atomic(tWaves *) gWaves;                            // the newest; those before it are kept while anything plays
static tWaLibBank *    gBank[WA_LIB_BANKS];
static _Atomic int     gBanks;
static pthread_once_t  gOnce = PTHREAD_ONCE_INIT;
static pthread_mutex_t gLock = PTHREAD_MUTEX_INITIALIZER;     // the entries and the seats
static pthread_t       gWorker;
static _Atomic bool    gQuit;
static tWaLibSeat *    gSeat[256];
static int             gSeats;
static uint64_t        gClock;

// ---- Files -----------------------------------------------------------------------------------------------------

static void folder_make(const char * path) {
    (void)mkdir(path, 0755);
}

static char * text_copy(const char * from, size_t most) {
    size_t n   = strlen(from);
    char * out = calloc(1, ((n < most) ? n : most) + 1);

    return (out != NULL) ? memcpy(out, from, (n < most) ? n : most) : NULL;
}

static uint8_t * file_read(const char * path, size_t * size) {
    FILE *    f     = fopen(path, "rb");
    uint8_t * bytes = NULL;
    long      n     = 0;

    if (f == NULL) {
        return NULL;
    }

    if ((fseek(f, 0, SEEK_END) == 0) && ((n = ftell(f)) > 0) && ((unsigned long)n < FILE_MOST)) {
        rewind(f);
        bytes = malloc((size_t)n);

        if ((bytes != NULL) && (fread(bytes, 1, (size_t)n, f) != (size_t)n)) {
            free(bytes);
            bytes = NULL;
        }
    }
    fclose(f);
    *size = (size_t)n;
    return bytes;
}

static bool file_write(const char * path, const void * bytes, size_t size) {
    FILE * f    = fopen(path, "wb");

    if (f == NULL) {
        return false;
    }
    bool   done = fwrite(bytes, 1, size, f) == size;

    return (fclose(f) == 0) && done;
}

static bool ends(const char * name, const char * with) {
    size_t n = strlen(name), m = strlen(with);

    return (n > m) && (strcasecmp(name + n - m, with) == 0);
}

static bool is_sample(const char * name) {
    return ends(name, ".nwi") || ends(name, ".nsmp") || ends(name, ".nsmp3") || ends(name, ".nsmp4");
}

static const char * last_part(const char * path) {
    const char * slash = strrchr(path, '/');

    return (slash != NULL) ? slash + 1 : path;
}

static int by_path(const void * a, const void * b) {
    return strcasecmp((const char *)a, (const char *)b);
}

static void files_add(tFiles * to, const char * folder, int deep) {
    DIR *           dir = opendir(folder);
    struct dirent * entry;
    char            path[PATH_MOST];

    while ((dir != NULL) && ((entry = readdir(dir)) != NULL) && (to->count < FILES_MOST)) {
        struct stat s;

        if ((entry->d_name[0] == '.') || (snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name) >= (int)sizeof(path)) || (LOOK(path, &s) != 0)) {
            continue;
        }

        if (S_ISDIR(s.st_mode) && (deep > 0)) {
            files_add(to, path, deep - 1);
        } else if (S_ISREG(s.st_mode)) {
            memcpy(to->path[to->count++], path, strlen(path) + 1);
        }
    }

    if (dir != NULL) {
        closedir(dir);
    }
}

static tFiles files_of(const char * folder, int deep) {
    tFiles f = {calloc(FILES_MOST, PATH_MOST), 0};

    if (f.path != NULL) {
        files_add(&f, folder, deep);
        qsort(f.path, (size_t)f.count, PATH_MOST, by_path);
    }
    return f;
}

// ---- The names - notes §1 --------------------------------------------------------------------------------------

static int own_number(const char * path, int most) {   // the place an instrument gave it, written in the file; or -1
    uint8_t      head[16];
    const char * name = last_part(path);
    FILE *       f    = is_sample(name) ? fopen(path, "rb") : NULL;

    if (f == NULL) {
        return -1;
    }
    size_t       n    = fread(head, 1, sizeof(head), f);

    fclose(f);
    return ((n == sizeof(head)) && (memcmp(head, "CBIN", 4) == 0) && (ends(name, ".nwi") || (head[4] == 1)) && (head[15] == 0) && (head[14] < most)) ? head[14] : -1;
}

static int number_in(const char * path, int most) {    // that, or any other file's in front of its name
    const char * name = last_part(path);
    int          own  = own_number(path, most);

    if ((own >= 0) || ends(name, ".nwi")) {
        return own;
    }
    return (isdigit((unsigned char)name[0]) && isdigit((unsigned char)name[1]) && (name[2] == ' ') && (atoi(name) < most)) ? atoi(name) : -1;
}

static void waves_trim(void);

static void tidy(char * name) {   // no run of spaces, and no maker's mark and version at the end: "SRv1", "PS v2"
    size_t n = 0;

    for (size_t i = 0; name[i] != '\0'; i++) {
        char c = ((name[i] == '_') || ((unsigned char)name[i] > 126)) ? ' ' : name[i];

        if ((c != ' ') || ((n > 0) && (name[n - 1] != ' '))) {
            name[n++] = c;
        }
    }

    while ((n > 1) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';

    if ((n > 6) && isdigit((unsigned char)name[n - 1]) && (name[n - 2] == 'v')) {
        n      -= 2;
        n      -= (name[n - 1] == ' ') ? 1 : 0;

        if (isupper((unsigned char)name[n - 1]) && isupper((unsigned char)name[n - 2]) && (name[n - 3] == ' ')) {
            n -= 3;
        }

        while ((n > 1) && (name[n - 1] == ' ')) {
            n--;
        }
        name[n] = '\0';
    }
}

static void name_of(tEntry * e, const char * path, bool numbered) {
    const char * name = last_part(path);

    snprintf(e->path, sizeof(e->path), "%s", path);
    name += (numbered && isdigit((unsigned char)name[0]) && isdigit((unsigned char)name[1]) && (name[2] == ' ')) ? 3 : 0;
    snprintf(e->name, sizeof(e->name), "%s", name);

    if (strrchr(e->name, '.') != NULL) {
        *strrchr(e->name, '.') = '\0';
    }
    tidy(e->name);
}

static int set_folder(int set, char * out, size_t len) {        // notes §1: "Samples", then "Samples/1 <name>"; where its name starts
    char            path[PATH_MOST];
    int             found = 0;
    struct dirent * entry;

    snprintf(path, sizeof(path), "%s/Samples", gFolder);
    snprintf(out, len, "%s", path);

    if (set == 0) {
        return (int)strlen(path);
    }
    DIR *           dir   = opendir(path);

    while ((dir != NULL) && (found == 0) && ((entry = readdir(dir)) != NULL)) {
        if ((entry->d_name[0] == '0' + set) && (entry->d_name[1] == ' ') && (snprintf(out, len, "%s/%s", path, entry->d_name) < (int)len)) {
            found = (int)strlen(path) + 3;
        }
    }

    if (dir != NULL) {
        closedir(dir);
    }
    return found;
}

static int set_of(const char * bank) {                          // whose samples a bank's programs count
    char path[PATH_MOST];

    for (int set = 1; set < WA_LIB_SETS; set++) {
        int at = set_folder(set, path, sizeof(path));

        if ((at > 0) && (path[at] != '\0') && (strncasecmp(bank, path + at, strlen(path + at)) == 0)) {
            return set;
        }
    }

    return 0;
}

static void entries_scan(tEntry * to, int most, const char * path, const char ** names) {
    tFiles f = files_of(path, 0);

    for (int pass = 0; pass < 2; pass++) {                      // those with a number of their own first
        for (int i = 0; i < f.count; i++) {
            bool known = false;
            int  at;

            for (int k = 0; k < most; k++) {
                known |= (strcmp(to[k].path, f.path[i]) == 0);
            }

            if (known || !is_sample(f.path[i])) {
                continue;
            }
            at = number_in(f.path[i], most);

            if ((pass == 0) && ((at < 0) || (to[at].path[0] != '\0'))) {
                continue;
            }

            for (at = (pass == 0) ? at : 0; (at < most) && (to[at].path[0] != '\0'); at++) {
            }

            if (at < most) {
                name_of(&to[at], f.path[i], own_number(f.path[i], most) < 0);
            }
        }
    }

    free(f.path);

    for (int i = 0; i < most; i++) {
        if (to[i].path[0] == '\0') {
            snprintf(to[i].name, sizeof(to[i].name), "%d -", (i % WA_LIB_SET) + 1);
        }
        names[i] = to[i].name;
    }
}

const char * const * wa_lib_names(tWaLibKind kind) {
    return (kind == eWaLibTable) ? gTableNames : ((kind == eWaLibSwave) ? gSwaveNames : gSampleNames);
}

const tWaTable * wa_lib_table(int index) {
    tWaves *         w = atomic_load(&gWaves);
    const tWaTable * t = (w != NULL) ? atomic_load(&w->table[index]) : NULL;

    if ((w != NULL) && (t == NULL)) {
        atomic_store(&w->want[index], true);
    }
    return t;
}

// ---- The programs - notes §3 -----------------------------------------------------------------------------------

typedef struct {
    int    place;
    char * path;
} tPlaced;

static int by_place(const void * a, const void * b) {
    const tPlaced * x = a, * y = b;

    return (x->place != y->place) ? (x->place - y->place) : strcasecmp(x->path, y->path);
}

static int seat_of(const tPlaced * p, int i, bool * taken) {   // its own slot, or the first no other program has
    int slot = p[i].place;

    if ((slot < SLP_SLOTS) && ((i == 0) || (p[i - 1].place != slot))) {
        return slot;
    }

    for (slot = 0; (slot < SLP_SLOTS) && taken[slot]; slot++) {
    }

    if (slot < SLP_SLOTS) {
        taken[slot] = true;
    }
    return slot;
}

static void bank_read(const char * folder) {
    static char  text[65536];
    tFiles       f                = files_of(folder, 0);
    tWaLibBank * b                = calloc(1, sizeof(tWaLibBank)); // for the life of the process: the lists point into it
    tPlaced *    p                = calloc(FILES_MOST, sizeof(tPlaced));
    int          set              = WA_LIB_SET * set_of(last_part(folder));
    bool         taken[SLP_SLOTS] = {false};

    for (int i = 0; (p != NULL) && (i < f.count); i++) {
        uint8_t head[16] = {0};
        FILE *  file     = ends(f.path[i], ".nwp") ? fopen(f.path[i], "rb") : NULL;

        p[i] = (tPlaced){
            FILES_MOST, f.path[i]
        };

        if (file != NULL) {
            p[i].place = (fread(head, 1, sizeof(head), file) == sizeof(head)) ? (head[14] | (head[15] << 8)) : FILES_MOST;
            fclose(file);
        }
    }

    if (p != NULL) {
        qsort(p, (size_t)f.count, sizeof(*p), by_place);

        for (int i = 0; i < f.count; i++) {
            if (p[i].place < SLP_SLOTS) {
                taken[p[i].place] = true;
            }
        }
    }

    for (int i = 0; (b != NULL) && (p != NULL) && (i < f.count); i++) {
        size_t     size    = 0;
        int        slot    = seat_of(p, i, taken);   // notes §1
        uint8_t *  bytes   = (ends(p[i].path, ".nwp") && (slot < SLP_SLOTS)) ? file_read(p[i].path, &size) : NULL;
        tWaProgram program = {0};

        if ((bytes != NULL) && wa_program_read(&program, bytes, size)) {
            char name[256];

            snprintf(name, sizeof(name), "%s", last_part(p[i].path));
            name[strlen(name) - 4] = '\0';
            tidy(name);

            for (int i = 0; i < 2; i++) {
                program.sound[i].value[eWaOsc2Inst] = (int16_t)(program.sound[i].value[eWaOsc2Inst] + set);
            }

            wa_sound_text(&program, text, sizeof(text));
            b->preset[slot]        = (tSlpFactory){
                text_copy(name, SLP_NAME), text_copy(text, sizeof(text))
            };
            b->count               = ((uint32_t)slot >= b->count) ? (uint32_t)slot + 1 : b->count;
        }
        free(bytes);
    }

    if ((b != NULL) && (b->count > 0) && (gBanks < WA_LIB_BANKS)) {
        snprintf(b->name, sizeof(b->name), "%s", last_part(folder));
        snprintf(b->file, sizeof(b->file), "%s Presets.txt", b->name);
        gBank[gBanks] = b;
        gBanks++;
    } else {
        free(b);
    }
    free(p);
    free(f.path);
}

static void banks_read(void) {
    char            path[PATH_MOST], found[WA_LIB_BANKS][256];
    int             count = 0;
    struct dirent * entry;
    DIR *           dir;

    snprintf(path, sizeof(path), "%s/Banks", gFolder);
    dir = opendir(path);

    while ((dir != NULL) && ((entry = readdir(dir)) != NULL) && (count < WA_LIB_BANKS)) {
        if (entry->d_name[0] != '.') {
            snprintf(found[count++], sizeof(found[0]), "%s", entry->d_name);
        }
    }

    if (dir != NULL) {
        closedir(dir);
    }
    qsort(found, (size_t)count, sizeof(found[0]), by_path);

    for (int i = 0; i < count; i++) {
        bool known = false;

        for (int k = 0; k < gBanks; k++) {
            known |= (strncmp(gBank[k]->name, found[i], sizeof(gBank[k]->name) - 1) == 0);
        }

        if (!known) {
            snprintf(path, sizeof(path), "%s/Banks/%s", gFolder, found[i]);
            bank_read(path);
        }
    }
}

int wa_lib_banks(void) {
    return gBanks;
}

const tWaLibBank * wa_lib_bank(int i) {
    return ((i >= 0) && (i < gBanks)) ? gBank[i] : NULL;
}

// ---- Decoding, on the worker - notes §2 ------------------------------------------------------------------------

static int by_top(const void * a, const void * b) {
    return ((const tWaRecording *)a)->top - ((const tWaRecording *)b)->top;
}

static bool zone_take(tWaRecording * to, const tNordZone * z, int top) {   // in numbers of our own: the file's are freed
    uint32_t frames = z->looped ? z->loopEnd : z->length;
    size_t   count  = (size_t)frames * z->channels;
    float *  data   = (count > 0) ? malloc(count * sizeof(float)) : NULL;

    if (data == NULL) {
        return false;
    }
    memcpy(data, z->data, count * sizeof(float));
    *to = (tWaRecording){
        .data = data, .channels = (int)z->channels, .frames = frames, .loop = z->loopStart, .looped = z->looped, .rate = z->sampleRate, .root = z->rootNote - z->detune,
        .gain = (float)z->gain * LATER_GAIN, .top = top
    };
    return true;
}

static tWaInst * other_sample(const char * path) {               // the later kinds of file
    static tWaRecording zones[NORD_SAMPLE_MAX_ZONES];
    static tNordSample  sample;
    const tNordSample * s     = nord_sample_load(path, &sample) ? &sample : NULL;
    int                 count = 0;

    for (uint32_t i = 0; (s != NULL) && (i < s->zoneCount); i++) {
        const tNordZone * z   = &s->zone[i];
        int               top = s->mapped ? z->keyHigh : (WA_KEYS - 1);

        if ((z->data == NULL) || (z->velHigh < 100) || (z->velLow > 100)) {
            continue;
        }

        for (uint32_t k = 0; !s->mapped && (k < s->zoneCount); k++) {                                   // no map: the nearest root plays
            int half = (int)((s->zone[k].rootNote + z->rootNote) / 2.0);

            top = ((s->zone[k].rootNote > z->rootNote) && (half < top)) ? half : top;
        }

        count += zone_take(&zones[count], z, (top > WA_KEYS - 1) ? (WA_KEYS - 1) : top) ? 1 : 0;
    }

    if (s != NULL) {
        nord_sample_free(&sample);
    }
    qsort(zones, (size_t)count, sizeof(zones[0]), by_top);
    return (count > 0) ? wa_inst_build(zones, count) : NULL;
}

static void entry_open(tEntry * e) {
    tWaves *     w    = atomic_load(&gWaves);
    const char * why  = NULL;
    size_t       size = 0;
    uint8_t *    bytes;

    if ((e >= w->swave) && (e < w->swave + WA_SWAVES)) {
        int i = (int)(e - w->swave);

        e->inst = (w->update != NULL) ? wa_update_swave(w->update, i) : wa_swave_make(i);
    } else if (e->path[0] != '\0') {
        bytes   = file_read(e->path, &size);
        e->inst = (bytes != NULL) ? wa_inst_open(bytes, size, &why) : NULL;
        free(bytes);

        if ((e->inst == NULL) && !ends(e->path, ".nwi")) {
            e->inst = other_sample(e->path);
        }
    }
    e->failed = (e->inst == NULL);
}

static tEntry * idle_oldest(tEntry * from, int count, tEntry * oldest, int * idle) {
    for (int i = 0; i < count; i++) {
        tEntry * e = &from[i];

        if ((e->inst != NULL) && (e->users == 0)) {
            (*idle)++;
            oldest = ((oldest == NULL) || (e->used < oldest->used)) ? e : oldest;
        }
    }

    return oldest;
}

static void entries_drop(int keep) {
    for ( ; ;) {
        int      idle   = 0;
        tEntry * oldest = idle_oldest(gSample, WA_LIB_SAMPLES, NULL, &idle);

        for (tWaves * w = atomic_load(&gWaves); w != NULL; w = w->before) {
            oldest = idle_oldest(w->swave, WA_SWAVES, oldest, &idle);
        }

        if (idle <= keep) {
            return;
        }
        wa_inst_free(oldest->inst);
        oldest->inst = NULL;
    }
}

static tEntry * entry_of(int want) {
    tWaves * w     = atomic_load(&gWaves);
    int      index = want % 1000;

    if (want < 0) {
        return NULL;
    }

    if ((want / 1000) == eWaLibSwave) {
        return ((w != NULL) && (index < WA_SWAVES)) ? &w->swave[index] : NULL;
    }
    return ((want / 1000) == eWaLibSample) && (index < WA_LIB_SAMPLES) ? &gSample[index] : NULL;
}

static void tables_serve(void) {
    tWaves * w = atomic_load(&gWaves);

    for (int i = 0; (w != NULL) && (i < WA_TABLES); i++) {
        if (atomic_exchange(&w->want[i], false) && (atomic_load(&w->table[i]) == NULL)) {
            atomic_store(&w->table[i], (w->update != NULL) ? wa_update_table(w->update, i) : wa_table_make(i));
        }
    }
}

static void seat_serve(tWaLibSeat * seat) {
    tEntry * back = atomic_exchange(&seat->retired, EMPTY);
    int      want = atomic_load(&seat->want);

    if ((void *)back != EMPTY) {
        back->users--;
    }

    if ((want == seat->given) || (atomic_load(&seat->box) != EMPTY)) {
        return;
    }
    tEntry * e    = entry_of(want);

    if ((e != NULL) && (e->inst == NULL) && !e->failed) {
        entry_open(e);
    }

    if ((e != NULL) && (e->inst != NULL)) {
        e->users++;
        e->used = ++gClock;
    } else {
        e = NULL;
    }
    seat->given = want;
    atomic_store(&seat->box, e);
    entries_drop(KEPT);
}

static void * worker(void * unused) {
    (void)unused;

    while (!atomic_load(&gQuit)) {
        pthread_mutex_lock(&gLock);

        tables_serve();

        for (int i = 0; i < gSeats; i++) {
            seat_serve(gSeat[i]);
        }

        pthread_mutex_unlock(&gLock);
        usleep(10000);
    }
    return NULL;
}

void wa_lib_sit(tWaLibSeat * seat) {
    atomic_store(&seat->want, -1);
    atomic_store(&seat->box, EMPTY);
    atomic_store(&seat->retired, EMPTY);
    seat->now   = NULL;
    seat->given = -1;
    pthread_mutex_lock(&gLock);

    if (gSeats < (int)(sizeof(gSeat) / sizeof(gSeat[0]))) {
        gSeat[gSeats++] = seat;
    }
    bool first = (gSeats == 1);

    pthread_mutex_unlock(&gLock);

    if (first) {
        atomic_store(&gQuit, false);
        pthread_create(&gWorker, NULL, worker, NULL);
    }
}

void wa_lib_leave(tWaLibSeat * seat) {
    pthread_mutex_lock(&gLock);

    for (int i = 0; i < gSeats; i++) {
        if (gSeat[i] == seat) {
            void * held[3] = {atomic_load(&seat->box), atomic_load(&seat->retired), seat->now};

            gSeat[i--] = gSeat[--gSeats];

            for (int k = 0; k < 3; k++) {
                if ((held[k] != EMPTY) && (held[k] != NULL)) {
                    ((tEntry *)held[k])->users--;
                }
            }
        }
    }

    bool last = (gSeats == 0);

    pthread_mutex_unlock(&gLock);

    if (last) {                                                  // nothing of ours may run on when the plug-in is unloaded
        atomic_store(&gQuit, true);
        pthread_join(gWorker, NULL);
        entries_drop(0);
        waves_trim();
    }
}

bool wa_lib_take(tWaLibSeat * seat, const tWaInst ** inst) {
    void * old  = seat->now;

    if (atomic_load(&seat->retired) != EMPTY) {
        return false;
    }
    void * next = atomic_exchange(&seat->box, EMPTY);

    if (next == EMPTY) {
        return false;
    }
    seat->now = next;
    *inst     = (next != NULL) ? ((tEntry *)next)->inst : NULL;

    if (old != NULL) {
        atomic_store(&seat->retired, old);
    }
    return true;
}

const tWaInst * wa_lib_has(const tWaLibSeat * seat) {
    const tEntry * e = seat->now;

    return ((e != NULL) && (e == entry_of(atomic_load(&seat->want)))) ? e->inst : NULL;
}

// ---- Bringing files in - notes §3 ------------------------------------------------------------------------------

static void keep_sample(const char * folder, const char * name, const uint8_t * bytes, size_t size, tWaLibCount * n) {
    char path[PATH_MOST];

    if ((folder[0] == '\0') || (snprintf(path, sizeof(path), "%s/%s", folder, name) >= (int)sizeof(path))) {
        n->failed++;
        return;
    }

    if (file_write(path, bytes, size)) {
        n->samples++;
    } else {
        n->failed++;
    }
}

static void keep_program(const char * bank, const char * name, const uint8_t * bytes, size_t size, tWaLibCount * n) {
    char       path[PATH_MOST];
    tWaProgram p;

    if (!wa_program_read(&p, bytes, size)) {
        n->failed++;
        return;
    }
    snprintf(path, sizeof(path), "%s/Banks/%s", gFolder, bank);
    folder_make(path);
    snprintf(path, sizeof(path), "%s/Banks/%s/%s", gFolder, bank, name);

    if (file_write(path, bytes, size)) {
        n->programs++;
    } else {
        n->failed++;
    }
}

static void bank_name(char * out, size_t len, const char * path, const char * extra) {   // of the file or folder it comes from
    const char * from = last_part(path);

    snprintf(out, len, "%.*s%s%s", (int)strcspn(from, "."), from, (extra[0] != '\0') ? " " : "", extra);

    for (char * c = out; *c != '\0'; c++) {
        *c = ((*c == '/') || (*c == ':')) ? '-' : *c;
    }
}

static uint32_t le(const uint8_t * p, int bytes) {
    uint32_t v = 0;

    while (bytes-- > 0) {
        v = (v << 8) | p[bytes];
    }
    return v;
}

static bool set_empty(int set) {
    for (int i = 0; i < WA_LIB_SET; i++) {
        if (gSample[(set * WA_LIB_SET) + i].path[0] != '\0') {
            return false;
        }
    }

    return true;
}

static void set_for(const char * backup, char * out, size_t len) {   // a backup's samples: a set of their own, empty if none is free
    if (set_empty(0)) {
        set_folder(0, out, len);
        return;
    }

    for (int set = 1; set < WA_LIB_SETS; set++) {
        if (set_folder(set, out, len) == 0) {
            snprintf(out, len, "%s/Samples/%d %s", gFolder, set, backup);
            folder_make(out);
            return;
        }
    }

    out[0] = '\0';
}

static void samples_scan(void) {
    char path[PATH_MOST];

    for (int set = 0; set < WA_LIB_SETS; set++) {
        int at = set * WA_LIB_SET;

        if (set_folder(set, path, sizeof(path)) == 0) {
            path[0] = '\0';
        }
        entries_scan(gSample + at, WA_LIB_SET - 1, path, gSampleNames + at);
        gSampleNames[at + WA_LIB_SET - 1] = "-";
    }
}

// A backup is a zip whose files are stored as they are: "Program/Bank 1/name.nwp", "Samp Lib/Bank 1/name.nwi"
static bool import_backup(const char * path, tWaLibCount * n) {
    size_t    size = 0, at = 0;
    uint8_t * bytes = file_read(path, &size);
    char      full[PATH_MOST], bank[64], samples[PATH_MOST];

    if (bytes == NULL) {
        return false;
    }
    bank_name(bank, sizeof(bank), path, "");
    set_for(bank, samples, sizeof(samples));

    while ((size - at > 30) && (memcmp(bytes + at, "PK\3\4", 4) == 0)) {
        uint32_t     flags = le(bytes + at + 6, 2), method = le(bytes + at + 8, 2), length = le(bytes + at + 18, 4);
        uint32_t     named = le(bytes + at + 26, 2), extra = le(bytes + at + 28, 2);
        size_t       data = at + 30 + named + extra;

        if ((flags & 9) || (data > size) || (length > size - data) || (named >= sizeof(full))) {
            n->failed++;
            break;
        }
        memcpy(full, bytes + at + 30, named);
        full[named] = '\0';
        at          = data + length;

        const char * name = last_part(full);

        if ((name[0] == '\0') || (name[0] == '.')) {
            continue;
        }

        if ((method != 0) && (is_sample(name) || ends(name, ".nwp"))) {
            n->failed++;
        } else if (is_sample(name)) {
            keep_sample(samples, name, bytes + data, length, n);
        } else if (ends(name, ".nwp")) {
            char * folder = strrchr(full, '/');

            if (folder != NULL) {
                *folder = '\0';
            }
            bank_name(bank, sizeof(bank), path, (folder != NULL) ? last_part(full) : "");
            keep_program(bank, name, bytes + data, length, n);
        }
    }
    free(bytes);
    return true;
}

static void import_file(const char * path, tWaLibCount * n) {
    char      folder[PATH_MOST], bank[64];
    size_t    size  = 0;
    bool      sound = ends(path, ".nwp");
    uint8_t * bytes = (sound || is_sample(path)) ? file_read(path, &size) : NULL;

    if (bytes == NULL) {
        n->failed += (sound || is_sample(path));
        return;
    }

    if (sound) {
        snprintf(folder, sizeof(folder), "%s", path);
        *strrchr(folder, '/') = '\0';
        bank_name(bank, sizeof(bank), folder, "");
        keep_program(bank, last_part(path), bytes, size, n);
    } else {
        set_folder(0, folder, sizeof(folder));
        keep_sample(folder, last_part(path), bytes, size, n);
    }
    free(bytes);
}

bool wa_lib_import(const char * path, tWaLibCount * n) {
    struct stat s;

    *n = (tWaLibCount){
        0, 0, 0
    };

    if ((stat(path, &s) != 0) || (strncmp(path, gFolder, strlen(gFolder)) == 0)) {
        return false;
    }

    if (S_ISDIR(s.st_mode)) {
        tFiles f = files_of(path, DEEPEST);

        for (int i = 0; i < f.count; i++) {
            import_file(f.path[i], n);
        }

        free(f.path);
    } else if (ends(path, ".nwb")) {
        import_backup(path, n);
    } else {
        import_file(path, n);
    }
    pthread_mutex_lock(&gLock);
    samples_scan();

    for (int i = 0; i < gSeats; i++) {
        gSeat[i]->given = -2;                                    // asked for before it was there
    }

    pthread_mutex_unlock(&gLock);
    banks_read();
    return (n->programs + n->samples) > 0;
}

// ---- Whose waves - notes §4 -------------------------------------------------------------------------------------

static void table_free(tWaves * w) {
    for (int i = 0; i < WA_TABLES; i++) {
        wa_table_free(atomic_exchange(&w->table[i], NULL));
    }
}

static void waves_trim(void) {                 // nothing plays
    tWaves * w = atomic_load(&gWaves);

    while ((w != NULL) && (w->before != NULL)) {
        tWaves * old = w->before;

        w->before = old->before;
        table_free(old);
        wa_update_free(old->update);
        free(old);
    }
}

static bool waves_from(tWaUpdate * u) {        // NULL those made here
    tWaves * w = calloc(1, sizeof(*w));

    if (w == NULL) {
        wa_update_free(u);
        return false;
    }
    w->update = u;

    for (int i = 0; i < WA_SWAVES; i++) {
        snprintf(w->swave[i].name, sizeof(w->swave[i].name), "%s", (u != NULL) ? wa_update_swave_name(u, i) : wa_swave_name(i));
        tidy(w->swave[i].name);
    }

    pthread_mutex_lock(&gLock);
    w->before = atomic_load(&gWaves);

    for (int i = 0; i < WA_TABLES; i++) {
        gTableNames[i] = (u != NULL) ? wa_update_table_name(u, i) : wa_table_name(i);
    }

    for (int i = 0; i < WA_SWAVES; i++) {
        gSwaveNames[i] = w->swave[i].name;
    }

    atomic_store(&gWaves, w);

    for (int i = 0; i < gSeats; i++) {
        gSeat[i]->given = -2;
    }

    pthread_mutex_unlock(&gLock);
    return true;
}

static tWaUpdate * update_read(const char * path, uint8_t ** bytes, size_t * size, const char ** why) {
    *bytes = file_read(path, size);
    *why   = "the file could not be read";
    return (*bytes != NULL) ? wa_update_open(*bytes, *size, why) : NULL;
}

static bool update_in(const char * path, char * out, size_t len) {   // the file itself, or the one in an update's folder
    struct stat s;
    bool        found = false;

    if (stat(path, &s) != 0) {
        return false;
    }

    if (!S_ISDIR(s.st_mode)) {
        return snprintf(out, len, "%s", path) < (int)len;
    }
    tFiles      f     = files_of(path, DEEPEST);

    for (int i = 0; !found && (i < f.count); i++) {
        found = ends(f.path[i], ".cab") && (snprintf(out, len, "%s", f.path[i]) < (int)len);
    }

    free(f.path);
    return found;
}

bool wa_lib_update(const char * path, const char ** why) {
    char        from[PATH_MOST], to[PATH_MOST];
    uint8_t *   bytes = NULL;
    size_t      size  = 0;
    tWaUpdate * u;

    *why = "there is no os.cab there";

    if (!update_in(path, from, sizeof(from)) || ((u = update_read(from, &bytes, &size, why)) == NULL)) {
        free(bytes);
        return false;
    }
    snprintf(to, sizeof(to), "%s/%s", gFolder, UPDATE_FILE);

    if (strcmp(from, to) != 0) {
        (void)file_write(to, bytes, size);     // without a copy it is asked for again next time
    }
    free(bytes);
    return waves_from(u);
}

void wa_lib_forget(void) {
    char path[PATH_MOST];

    snprintf(path, sizeof(path), "%s/%s", gFolder, UPDATE_FILE);
    (void)remove(path);
    (void)waves_from(NULL);
}

bool wa_lib_has_update(void) {
    return atomic_load(&gWaves)->update != NULL;
}

const char * wa_lib_waves(void) {
    const tWaUpdate * u = atomic_load(&gWaves)->update;

    if (u == NULL) {
        return "WavAlike's own waves are playing.";
    }
    return wa_update_known(u) ? "The update is version 2.14, and its checksum is right." : "The checksum is not one WavAlike knows, but everything in the file was where it should be.";
}

// ---- The start -------------------------------------------------------------------------------------------------

static void start(void) {
    static const char *const kFolders[] = {"Samples", "Banks", "OS Update"};
    char                     path[PATH_MOST];
    const char *             why        = NULL;
    uint8_t *                bytes      = NULL;
    size_t                   size       = 0;

    (void)synthlib_folder_make(PRODUCT);
    synthlib_folder(PRODUCT, gFolder, sizeof(gFolder));

    for (int i = 0; i < 3; i++) {
        snprintf(path, sizeof(path), "%s/%s", gFolder, kFolders[i]);
        folder_make(path);
    }

    snprintf(path, sizeof(path), "%s/%s", gFolder, UPDATE_FILE);
    (void)waves_from(update_read(path, &bytes, &size, &why));
    free(bytes);
    samples_scan();
    banks_read();
}

void wa_lib_start(void) {
    pthread_once(&gOnce, start);
}
