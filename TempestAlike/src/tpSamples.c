/*
 * TempestAlike - Oscillators 3 and 4's samples: numbered files of the user's own.
 *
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
// Notes: Docs/code-notes/tpSamples.md - "// notes §k" refers there.

#include <dirent.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "samplerSample.h"
#include "tpSamples.h"
#include "tpStandIn.h"
#include "tpStandInLoops.h"

#define NAME_LENGTH    (32)

static _Atomic(tTpSample *) gSample[TP_SAMPLES];
static char            gName[TP_SAMPLES][NAME_LENGTH];        // written once, before gNamed
static atomic_bool     gNamed;
static atomic_int      gFound;
static atomic_bool     gReading;
static atomic_bool     gAgain;                                // asked for while it was reading
static pthread_mutex_t gOtherLock = PTHREAD_MUTEX_INITIALIZER;
static char            gOther[1024];                          // notes §5

void tps_data_folder(const char * name, char * out, size_t len) {   // beside SynthLib's presets
    const char * home = getenv("HOME");

#ifdef __APPLE__
    snprintf(out, len, "%s/Library/Application Support/TempestAlike/%s", (home != NULL) ? home : "", name);
#else
    const char * xdg  = getenv("XDG_CONFIG_HOME");

    if ((xdg != NULL) && (xdg[0] != '\0')) {
        snprintf(out, len, "%s/TempestAlike/%s", xdg, name);
    } else {
        snprintf(out, len, "%s/.config/TempestAlike/%s", (home != NULL) ? home : ".", name);
    }
#endif
}

void tps_folder(char * out, size_t len) {
    const char * other = getenv("TEMPESTALIKE_SAMPLES");   // for the tests

    if (other != NULL) {
        snprintf(out, len, "%s", other);
    } else {
        tps_data_folder("Samples", out, len);
    }
}

void tps_set_other(const char * path) {
    pthread_mutex_lock(&gOtherLock);
    snprintf(gOther, sizeof(gOther), "%s", (path != NULL) ? path : "");
    pthread_mutex_unlock(&gOtherLock);
}

void tps_other(char * out, size_t len) {
    pthread_mutex_lock(&gOtherLock);
    snprintf(out, len, "%s", gOther);
    pthread_mutex_unlock(&gOtherLock);
}

static void read_names(const char * folder) {   // "12 A Name" a line
    char   path[2048], line[256];
    int    number, at;

    if (atomic_load(&gNamed)) {
        return;
    }
    snprintf(path, sizeof(path), "%s/names.txt", folder);
    FILE * f = fopen(path, "r");

    while ((f != NULL) && (fgets(line, sizeof(line), f) != NULL)) {
        if ((sscanf(line, "%d %n", &number, &at) == 1) && (number > 0) && (number < TP_SAMPLES)) {
            line[strcspn(line, "\r\n")] = '\0';
            snprintf(gName[number], NAME_LENGTH, "%s", line + at);
        }
    }

    if (f != NULL) {
        fclose(f);
        atomic_store(&gNamed, true);
    }
}

static bool from_file(int number) {
    const tTpSample * s = atomic_load(&gSample[number]);

    return (s != NULL) && !s->ours;
}

static void plain_name(const char * file, char * out, size_t len) {   // "012 A Name loop.wav": "A Name"
    const char * from = file + strspn(file, "0123456789");
    size_t       n    = 0;
    const char * dot  = strrchr(from, '.');

    from += strspn(from, " _-");
    n     = (dot != NULL) && (dot > from) ? (size_t)(dot - from) : strlen(from);

    if ((n > 5) && (strncmp(from + n - 5, " loop", 5) == 0)) {
        n -= 5;
    }
    snprintf(out, len, "%.*s", (int)((n < len) ? n : len - 1), from);
}

static bool numbered(const char * file, int number) {
    return (file[0] >= '0') && (file[0] <= '9') && (atoi(file) == number) && sampler_sample_is_audio_file(file);
}

// "012 A Name.wav", "012 A Name loop.wav"; again: in place of another file
static void take(const char * folder, const char * file, bool again, bool elsewhere) {
    char             path[2048], why[256];
    int              number = atoi(file);

    if ((number <= 0) || (number >= TP_SAMPLES) || (from_file(number) && !again) || !sampler_sample_is_audio_file(file)) {
        return;
    }
    snprintf(path, sizeof(path), "%s/%s", folder, file);
    tSamplerSample * from   = sampler_sample_load(path, why, sizeof(why));
    tTpSample *      s      = calloc(1, sizeof(tTpSample));
    float *          data   = (from != NULL) ? malloc(sizeof(float) * (from->frames + 1)) : NULL;

    if ((s != NULL) && (data != NULL)) {
        for (uint32_t i = 0; i < from->frames; i++) {
            data[i] = 0.5f * (from->data[0][i] + from->data[1][i]);
        }

        s->data      = data;
        s->frames    = from->frames;
        s->rate      = from->rate;
        s->looped    = strstr(file, " loop.") != NULL;
        s->elsewhere = elsewhere;
        plain_name(file, s->name, sizeof(s->name));
        atomic_fetch_add(&gFound, from_file(number) ? 0 : 1);
        atomic_store(&gSample[number], s);   // kept while the plug-in is loaded, and so is what it takes the place of
    } else {
        free(s);
        free(data);
    }

    if (from != NULL) {
        sampler_sample_free(from);
    }
}

static float * drum(int number, int64_t * frames, double * rate) {
    const uint16_t * dial = tpd_drum(number);
    int64_t          room = (dial != NULL) ? tpd_render(dial, (uint32_t)number, NULL, 0) : 0;
    float *          data = (dial != NULL) ? malloc(sizeof(float) * (size_t)(room + 1)) : NULL;

    if (data != NULL) {
        *frames = tpd_render(dial, (uint32_t)number, data, room);
        *rate   = TPD_RATE;
        float * fit = realloc(data, sizeof(float) * (size_t)(*frames + 1));

        data    = (fit != NULL) ? fit : data;
    }
    return data;
}

static void fill_in(int number) {   // notes §3
    if (atomic_load(&gSample[number]) != NULL) {
        return;
    }
    tTpSample * s    = calloc(1, sizeof(tTpSample));
    float *     data = (s != NULL) ? tpd_loop(number, &s->frames, &s->rate) : NULL;

    if (data != NULL) {
        s->looped = true;
    } else if (s != NULL) {
        data = drum(number, &s->frames, &s->rate);
    }

    if (data == NULL) {
        free(s);
        return;
    }
    s->data = data;
    s->ours = true;
    atomic_store(&gSample[number], s);
}

static void read_files(const char * folder, int only, bool elsewhere) {   // only: one number, or 0 for them all
    DIR * d = opendir(folder);

    for (struct dirent * e; (d != NULL) && ((e = readdir(d)) != NULL);) {
        if ((only == 0) || numbered(e->d_name, only)) {
            take(folder, e->d_name, false, elsewhere);
        }
    }

    if (d != NULL) {
        closedir(d);
    }
}

static void forget(int number) {
    atomic_fetch_sub(&gFound, from_file(number) ? 1 : 0);
    atomic_store(&gSample[number], NULL);
}

static void read_other(int only) {   // notes §5: what the plug-in's own folder has not got
    char folder[1024];

    tps_other(folder, sizeof(folder));

    if (folder[0] != '\0') {
        read_names(folder);
        read_files(folder, only, true);
    }
}

static void read_all(void) {
    char folder[1024];

    for (int i = 1; i < TP_SAMPLES; i++) {   // the other folder may not be the one it was
        const tTpSample * s = atomic_load(&gSample[i]);

        if ((s != NULL) && s->elsewhere) {
            forget(i);
        }
    }

    tps_folder(folder, sizeof(folder));
    read_names(folder);
    read_files(folder, 0, false);
    read_other(0);

    for (int i = 1; i < TP_SAMPLES; i++) {   // after the files, which come first
        fill_in(i);
    }

    tpd_done();
}

static void * read_folder(void * unused) {
    (void)unused;

    do {
        atomic_store(&gAgain, false);
        read_all();
    } while (atomic_load(&gAgain));

    atomic_store(&gReading, false);

    if (atomic_load(&gAgain)) {   // asked for between the two lines above
        tps_open();
    }
    return NULL;
}

void tps_open(void) {
    pthread_t thread;

    if (atomic_exchange(&gReading, true)) {
        atomic_store(&gAgain, true);
        return;
    }

    if (pthread_create(&thread, NULL, read_folder, NULL) == 0) {
        pthread_detach(thread);
    } else {
        atomic_store(&gReading, false);
    }
}

// ---- One at a time - notes §4 -----------------------------------------------------------------------------------

static bool begin(char * folder, size_t folderLen, char * why, size_t len) {   // the thread that reads the folder is not at it
    if (atomic_exchange(&gReading, true)) {
        snprintf(why, len, "The samples are still being read. Try again in a moment.");
        return false;
    }
    tps_folder(folder, folderLen);
    return true;
}

static bool set_aside(const char * folder, int number, char * why, size_t len) {   // into Replaced, never deleted
    char  from[2048], aside[1100], to[2048];
    DIR * d    = opendir(folder);
    bool  done = true;

    snprintf(aside, sizeof(aside), "%s/Replaced", folder);

    for (struct dirent * e; done && (d != NULL) && ((e = readdir(d)) != NULL);) {
        if (!numbered(e->d_name, number)) {
            continue;
        }
        mkdir(aside, 0755);
        snprintf(from, sizeof(from), "%s/%s", folder, e->d_name);
        snprintf(to, sizeof(to), "%s/%s", aside, e->d_name);

        for (int i = 2; (access(to, F_OK) == 0) && (i < 1000); i++) {
            snprintf(to, sizeof(to), "%s/%03d (%d)%s", aside, number, i, e->d_name + strspn(e->d_name, "0123456789"));
        }

        done = (access(to, F_OK) != 0) && (rename(from, to) == 0);

        if (!done) {
            snprintf(why, len, "Could not move %s into %s", e->d_name, aside);
        }
    }

    if (d != NULL) {
        closedir(d);
    }
    return done;
}

static bool copy_file(const char * from, const char * to) {
    char   block[65536];
    size_t n   = 0;
    FILE * in  = fopen(from, "rb");
    FILE * out = (in != NULL) ? fopen(to, "wb") : NULL;
    bool   ok  = out != NULL;

    while (ok && ((n = fread(block, 1, sizeof(block), in)) > 0)) {
        ok = fwrite(block, 1, n, out) == n;
    }
    ok = ok && (ferror(in) == 0);

    if (in != NULL) {
        fclose(in);
    }

    if (out != NULL) {
        ok = (fclose(out) == 0) && ok;
    }
    return ok;
}

static bool use(const char * folder, int number, const char * path, char * why, size_t len) {
    const char *     file = path + strlen(path);

    while ((file > path) && (file[-1] != '/') && (file[-1] != '\\')) {   // Windows has both
        file--;
    }
    const char *     dot  = strrchr(file, '.');
    char             name[32], made[1100], part[2048], to[2048];
    bool             loop = (number <= TP_NOISES) || (number >= TP_WAVES) || (strstr(file, " loop.") != NULL);
    tSamplerSample * test = sampler_sample_load(path, why, len);    // before anything is touched

    if (test == NULL) {
        return false;
    }
    sampler_sample_free(test);
    snprintf(made, sizeof(made), "%s", folder);

    for (char * at = made + 1; (at = strchr(at, '/')) != NULL; at++) {
        *at = '\0';
        mkdir(made, 0755);
        *at = '/';
    }

    mkdir(made, 0755);
    plain_name(file, name, sizeof(name));
    snprintf(made, sizeof(made), "%03d %s%s%s", number, name, loop ? " loop" : "", (dot != NULL) ? dot : ".wav");
    snprintf(part, sizeof(part), "%s/.%d.part", folder, number);
    snprintf(to, sizeof(to), "%s/%s", folder, made);

    if (!copy_file(path, part)) {   // first, as path may be the very file about to be set aside
        unlink(part);
        snprintf(why, len, "Could not write into %s", folder);
        return false;
    }

    if (!set_aside(folder, number, why, len)) {
        unlink(part);
        return false;
    }

    if (rename(part, to) != 0) {
        unlink(part);
        snprintf(why, len, "Could not write %s", to);
        return false;
    }
    take(folder, made, true, false);
    return true;
}

bool tps_mine(int number) {
    return (number > 0) && (number < TP_SAMPLES) && from_file(number) && !atomic_load(&gSample[number])->elsewhere;
}

bool tps_use(int number, const char * path, char * why, size_t len) {
    char folder[1024];

    if ((number <= 0) || (number >= TP_SAMPLES) || !begin(folder, sizeof(folder), why, len)) {
        return false;
    }
    bool done = use(folder, number, path, why, len);

    atomic_store(&gReading, false);
    return done;
}

bool tps_take_out(int number, char * why, size_t len) {
    char folder[1024];

    if (!tps_mine(number) || !begin(folder, sizeof(folder), why, len)) {
        return false;
    }
    bool done = set_aside(folder, number, why, len);

    if (done) {
        forget(number);
        read_other(number);
        fill_in(number);
        tpd_done();
    }
    atomic_store(&gReading, false);
    return done;
}

void tps_wait(void) {
    while (atomic_load(&gReading)) {
        usleep(1000);
    }
}

const tTpSample * tps_sample(int number) {
    return ((number > 0) && (number < TP_SAMPLES)) ? atomic_load(&gSample[number]) : NULL;
}

int tps_found(void) {
    return atomic_load(&gFound);
}

int tps_ours(void) {
    int count = 0;

    for (int i = 1; i < TP_SAMPLES; i++) {
        count += (atomic_load(&gSample[i]) != NULL) && !from_file(i);
    }

    return count;
}

static const char * kind_of(int number) {
    static const struct {
        int          first;
        const char * name;
    }   kKind[] = {{367, "Wave"}, {276, "Percussion"}, {266, "Cowbell"}, {255, "Clap"}, {219, "Tom"}, {196, "Cymbal"}, {129, "Hi-Hat"}, {84, "Snare"}, {61, "Rim"}, {11, "Kick"}, {0, "Noise"}};
    int i       = 0;

    while (number < kKind[i].first) {
        i++;
    }
    return kKind[i].name;
}

void tps_name(int number, char * out, size_t len) {
    if ((number <= 0) || (number >= TP_SAMPLES)) {
        snprintf(out, len, "Off");
    } else if ((atomic_load(&gSample[number]) != NULL) && !from_file(number)) {   // never under the original's name
        snprintf(out, len, "%s %d (stand-in)", kind_of(number), number);
    } else if (from_file(number) && (atomic_load(&gSample[number])->name[0] != '\0')) {
        snprintf(out, len, "%s", atomic_load(&gSample[number])->name);
    } else if (atomic_load(&gNamed) && (gName[number][0] != '\0')) {
        snprintf(out, len, "%s", gName[number]);
    } else {
        snprintf(out, len, "%d", number);
    }
}
