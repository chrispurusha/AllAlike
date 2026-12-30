/*
 * 909Alike - the engine: the circuit voices, their mixer and outputs, and their sample sets.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/x9Engine.md - "// notes §k" refers there.

#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef SYNTHLIB_NO_EDITOR
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "audioFile.h"
#include "synthlibPluginFiles.h"
#include "x9Engine.h"
#include "x9Metal.h"

#define CIN_KNOBS          (1u)
#define CIN_ACCENT         (2u)
#define CIN_TUNE           (4u)             // notes §6
#define CIN_DECAY          (8u)
#define CIN_PARTS          (16u)
#define CIN_STAND_INS      (32u)            // notes §5b
#define ROW_TUNE           (4)
#define ROW_DECAY          (5)
#define ROW_PARTS          (6)
#define ROW_STAND_INS      (10)
#define SET_SECONDS        (10)             // the longest hit a set holds
#ifndef ALIKE_SETS_ONLY                         // the MPC build: too slow for the circuits, so every hit is a render. notes §10
#define ALIKE_SETS_ONLY    (0)
#endif
#define SET_BUDGET         ((size_t)(ALIKE_SETS_ONLY ? 64 : 256) << 20) // bytes of sets held at most
#define SET_VARIANTS       (ALIKE_SETS_ONLY ? 4 : 8)
#define ASK_FIRST          (100)                                        // the velocity made ready at the start, for the MPC
#define NORMAL_GATE        (12.25)                                      // notes §2: a normal step's, code 21
#define TOP_GATE           (36.5)                                       // the accent DAC's top, code 63
#define PAIR_GAIN          (1.2023f)                                    // notes §3: +1.6 dB on a cymbal while the other runs (tr909Metal.md §6)
#define CLOSED_HAT         (7)
#define OPEN_HAT           (8)
#define ROM_LENGTH         (32768)
#define CEILING            (2.0)            // notes §8: voice units; full scale at the main output by default

typedef struct tX9Shadow {                  // notes §3: the worker's circuit, given what the live one was
    tTr909Circuit c;
    uint32_t      sig[X9_VOICES];
    tX9Vari       vari[X9_VOICES];
} tX9Shadow;

int x9_part_count(int voice) {   // notes §6
    static const int8_t kCount[X9_VOICES] = {4, 2, 3, 3, 3, 3, 0, 0, 0, 0, 0};

    return ((voice >= 0) && (voice < X9_VOICES)) ? kCount[voice] : 0;
}

static void apply_parts(tTr909Circuit * c, int v, const double * x) {
    if (v == 0) {
        tr909c_bd_parts(c, x[0], x[1], x[2], x[3]);
    } else if (v == 1) {
        tr909c_sd_parts(c, x[0], x[1]);
    } else if ((v >= 2) && (v <= 4)) {
        tr909c_tom_parts(c, v - 2, x[0], x[1], x[2]);
    } else if (v == 5) {
        tr909c_rs_parts(c, x[0], x[1], x[2]);
    }
}

static void apply_tune(tTr909Circuit * c, tX9Vari * s, int v, double ratio) {   // notes §6: a clocked voice by its clock
    s->ratio = tr909c_clocked(v) ? 1.0 : ratio;

    if (tr909c_clocked(v)) {
        tr909c_clock(c, v, ratio);
    }
}

static float vari_sample(tTr909Circuit * c, tX9Vari * s, int v) {   // notes §6: the circuit's own samples, read at its ratio
    if (s->ratio == 1.0) {
        s->prev = s->cur = tr909c_sample(c, v);
        return s->cur;
    }
    s->phase += s->ratio;

    while (s->phase >= 1.0) {
        s->prev   = s->cur;
        s->cur    = tr909c_sample(c, v);
        s->phase -= 1.0;
    }
    return s->prev + (s->cur - s->prev) * (float)s->phase;
}

// ---- The hats' and cymbals' samples - notes §5 -------------------------------------------------------------------

#define SAMPLED      (4)                    // CH, OH, CR, RD, from CLOSED_HAT on
#define FILE_FADE    (64)                   // codes over which a file too long for its place is faded out

static uint8_t           gRom[3][ROM_LENGTH];  // hats, crash, ride: 6-bit codes
static uint8_t           gOurs[3][ROM_LENGTH]; // the same places, all stand-ins. notes §5b
static bool              gYours[SAMPLED];
static pthread_once_t    gRomOnce        = PTHREAD_ONCE_INIT;
static const char *const kRomNames[3][2] = {{"hn61256p__c43.ic69", "c43"}, {"hn61256p__c42.ic62", "c42"}, {"hn61256p__c44.ic54", "c44"}};

static const struct {                         // where each drum's codes lie, and their clock with Tune in the middle. notes §5
    int    rom, at, length;
    double clock;
}                        kPlace[SAMPLED] = {{0, 24576, 8192, 33300.0}, {0, 0, 24576, 33300.0}, {1, 0, ROM_LENGTH, 34400.0}, {2, 0, ROM_LENGTH, 34400.0}};

bool x9_sample_folder(char * out, size_t size) {
#ifdef SYNTHLIB_NO_EDITOR   // the MPC: on its drive, beside the other plug-ins' samples
    char         drive[1024];
    const char * base   = synthlib_plugin_library_dir((const void *)x9_sample_folder, 4, drive, sizeof(drive)) ? drive : NULL;
    const char * format = "%s/AllAlike Samples/909Alike";
#elif defined (_WIN32)
    const char * base   = getenv("APPDATA");
    const char * format = "%s/909Alike/Samples";
#elif defined (__linux__)
    const char * base   = getenv("HOME");
    const char * format = "%s/.config/909Alike/Samples";
#else
    const char * base   = getenv("HOME");
    const char * format = "%s/Library/Application Support/909Alike/Samples";
#endif

    return (base != NULL) && (snprintf(out, size, format, base) < (int)size);
}

#ifdef SYNTHLIB_NO_EDITOR

static void folder_make(const char * dir) {   // notes §5a: there is no panel there to say where the samples go
    char   path[1400];
    FILE * f;

    snprintf(path, sizeof(path), "%.*s", (int)(strrchr(dir, '/') - dir), dir);
    (void)mkdir(path, 0755);
    (void)mkdir(dir, 0755);
    snprintf(path, sizeof(path), "%s/Read Me.txt", dir);

    if ((access(path, F_OK) != 0) && ((f = fopen(path, "w")) != NULL)) {
        fputs("909Alike's hats and cymbals play sounds generated by the plug-in, not recordings.\r\nTo hear yours in their place, put them here.\r\n\r\n"
              "Either a WAV or AIFF for each drum, named for it:\r\n\r\n"
              "    Closed Hat.wav   Open Hat.wav   Crash.wav   Ride.wav\r\n\r\n"
              "or dumps of the TR-909's three sample ROMs, 32 KB each:\r\n\r\n"
              "    hn61256p__c43.ic69 (hats)   hn61256p__c42.ic62 (crash)   hn61256p__c44.ic54 (ride)\r\n\r\n"
              "Then switch the MPC or Force off and on: they are read once, when 909Alike first loads.\r\n"
              "A drum with no sample here plays its generated sound.\r\n", f);
        fclose(f);
    }
}
#endif

static bool rom_read(const char * path, uint8_t * codes) {
    FILE *  f = fopen(path, "rb");
    uint8_t raw[ROM_LENGTH + 1];
    size_t  n = 0;

    if (f != NULL) {
        n = fread(raw, 1, sizeof(raw), f);
        fclose(f);
    }

    if (n != ROM_LENGTH) {   // a dump of one HN61256P is 32 KB exactly
        return false;
    }

    for (int i = 0; i < ROM_LENGTH; i++) {
        codes[i] = raw[i] >> 2;   // notes §5: the six bits the latch takes
    }

    return true;
}

static bool name_has(const char * name, const char * part) {
    char low[256];
    int  i = 0;

    for ( ; (name[i] != 0) && (i < 255); i++) {
        low[i] = (char)tolower((unsigned char)name[i]);
    }

    low[i] = 0;
    return strstr(low, part) != NULL;
}

int x9_file_drum(const char * name) {   // notes §5: 0 the closed hat, 1 the open, 2 the crash, 3 the ride; -1 none
    static const char *const kHats[2][6]     = {{"closedhat", "closedhihat", "closedhh", "hatclosed", "hhclosed", "hatcl"},
                                                {"openhat",   "openhihat",   "openhh",   "hatopen",   "hhopen",   "hatop"}};
    static const char *const kShort[SAMPLED] = {"ch", "oh", "cr", "rd"};
    char                     letters[256], word[256];
    int                      n = 0, w = 0, drum = -1;
    const char *             dot             = strrchr(name, '.');

    for (const char * p = name; (n < 255) && (drum < 0); p++) {   // the words one by one, and all their letters run together
        bool end = (*p == 0) || (p == dot);

        if (!end && isalpha((unsigned char)*p)) {
            letters[n++] = word[w++] = (char)tolower((unsigned char)*p);
            continue;
        }
        word[w] = 0;

        for (int d = 0; d < SAMPLED; d++) {
            drum = (strcmp(word, kShort[d]) == 0) ? d : drum;
        }

        drum    = (strncmp(word, "crash", 5) == 0) ? 2 : ((strncmp(word, "ride", 4) == 0) ? 3 : drum);
        w       = 0;

        if (end) {
            break;
        }
    }

    letters[n] = 0;

    for (int h = 0; (h < 2) && (drum < 0); h++) {
        for (int k = 0; k < 6; k++) {
            drum = (strstr(letters, kHats[h][k]) != NULL) ? h : drum;
        }
    }

    return drum;
}

static bool file_read(const char * path, int drum) {   // notes §5: a recording into the drum's place, as codes
    uint8_t *  code   = &gRom[kPlace[drum].rom][kPlace[drum].at];
    int        length = kPlace[drum].length;
    uint32_t   n      = 0;
    float      peak   = 0.0f;
    char       why[128];
    tAudioFile file;

    if (!audio_file_load(path, 5.0, &file, why, sizeof(why))) {
        return false;
    }
    float *    x      = audio_resample(file.data, file.frames, file.rate, kPlace[drum].clock, &n);

    audio_file_free(&file);

    for (uint32_t i = 0; (x != NULL) && (i < n); i++) {
        peak = fmaxf(peak, fabsf(x[i]));
    }

    for (int i = 0; (peak > 0.0f) && (i < length); i++) {   // the loudest sample takes the D/A's whole range
        float fade = ((n > (uint32_t)length) && (i > length - FILE_FADE)) ? (float)(length - i) / FILE_FADE : 1.0f;

        code[i] = (uint8_t)(32 + lroundf((((uint32_t)i < n) ? x[i] : 0.0f) * fade * 31.0f / peak));
    }

    free(x);
    return peak > 0.0f;
}

static void rom_load_once(void) {
    char  dir[1024], path[1400], own[SAMPLED][256] = {{0}};

    bool  rom[3], is = x9_sample_folder(dir, sizeof(dir));

    memset(gOurs, 32, sizeof(gOurs));   // the middle of the D/A

    for (int i = 0; i < SAMPLED; i++) {
        (void)x9_metal_make(i, kPlace[i].clock, &gOurs[kPlace[i].rom][kPlace[i].at], kPlace[i].length);
    }

    memcpy(gRom, gOurs, sizeof(gRom));
#ifdef SYNTHLIB_NO_EDITOR
    if (is) {
        folder_make(dir);
    }
#endif

    for (int r = 0; r < 3; r++) {   // the dump's own name first
        snprintf(path, sizeof(path), "%s/%s", dir, kRomNames[r][0]);
        rom[r] = is && rom_read(path, gRom[r]);
    }

    DIR * d = is ? opendir(dir) : NULL;

    for (struct dirent * f = (d != NULL) ? readdir(d) : NULL; f != NULL; f = readdir(d)) {   // then any 32 KB file naming its chip
        for (int r = 0; r < 3; r++) {
            if (!rom[r] && (f->d_name[0] != '.') && name_has(f->d_name, kRomNames[r][1])) {
                snprintf(path, sizeof(path), "%s/%s", dir, f->d_name);
                rom[r] = rom_read(path, gRom[r]);
            }
        }

        int drum = ((f->d_name[0] != '.') && audio_file_is_one(f->d_name) && (strlen(f->d_name) < sizeof(own[0]))) ? x9_file_drum(f->d_name) : -1;

        if ((drum >= 0) && ((own[drum][0] == 0) || (strcmp(f->d_name, own[drum]) < 0))) {   // the first by name
            strcpy(own[drum], f->d_name);
        }
    }

    if (d != NULL) {
        closedir(d);
    }

    for (int i = 0; i < SAMPLED; i++) {   // a drum's own file over the dump's
        snprintf(path, sizeof(path), "%s/%s", dir, own[i]);
        gYours[i] = ((own[i][0] != 0) && file_read(path, i)) || rom[kPlace[i].rom];
    }
}

void x9_rom_load(void) {
    pthread_once(&gRomOnce, rom_load_once);
}

int x9_rom_yours(void) {
    return gYours[0] + gYours[1] + gYours[2] + gYours[3];
}

static void rom_give(tTr909Circuit * c, bool ours) {   // notes §5b
    uint8_t(*rom)[ROM_LENGTH] = ours ? gOurs : gRom;

    tr909c_metal_rom(c, rom[0], rom[1], rom[2], ROM_LENGTH);
}

// ---- Keys and velocity - notes §2 -------------------------------------------------------------------------------

static const int8_t kKeys[128] = {   // General MIDI's drum map, voice + 1
    [35] = 1, [36] = 1, [37] = 6, [38] =  2, [39] =  7, [40] =  2, [41] =  3, [43] =  3, [45] =  4, [47] =  4, [48] = 5, [50] = 5,
    [42] = 8, [44] = 8, [46] = 9, [49] = 10, [52] = 10, [55] = 10, [57] = 10, [51] = 11, [53] = 11, [59] = 11,
};

int x9_key_voice(uint8_t key) {
    return (key < 128) ? kKeys[key] - 1 : -1;
}

static double gate_of(int velocity, double accent) {
    double v = (double)((velocity < 1) ? 1 : ((velocity > 127) ? 127 : velocity));

    return (v <= 100.0) ? NORMAL_GATE * v / 100.0 : NORMAL_GATE + (TOP_GATE - NORMAL_GATE) * accent * (v - 100.0) / 27.0;
}

// ---- Sample sets - notes §3 -------------------------------------------------------------------------------------

static uint32_t worker_sig(void * ctx, int v) {
    return sset_row_sig(&((tX9Engine *)ctx)->cin[v]);
}

static int worker_render(void * ctx, int v, int alt, int velocity, float * out, int max, uint32_t * sigOut) {
    tX9Engine * e  = ctx;
    tX9Shadow * sh = e->shadow;
    uint32_t    set, sig;
    double      row[SSET_ROW];

    (void)alt;

    if (!sset_row_read(&e->cin[v], &set, &sig, row)) {
        *sigOut = 0u;
        return 0;
    }

    if (sh->sig[v] != sig) {
        if (set & CIN_KNOBS) {
            tr909c_knobs(&sh->c, v, row[0], row[1], row[2]);
        }

        if (set & CIN_DECAY) {   // notes §6
            tr909c_decay(&sh->c, v, row[ROW_DECAY]);
        }

        if (set & CIN_PARTS) {
            apply_parts(&sh->c, v, &row[ROW_PARTS]);
        }
        sh->sig[v] = sig;
    }
    int n = 0;

    rom_give(&sh->c, (set & CIN_STAND_INS) && (row[ROW_STAND_INS] > 0.5));
    apply_tune(&sh->c, &sh->vari[v], v, (set & CIN_TUNE) ? row[ROW_TUNE] : 1.0);
    sh->vari[v].phase = 0.0;
    sh->vari[v].prev  = sh->vari[v].cur = 0.0f;
    tr909c_hit(&sh->c, v, gate_of(velocity, (set & CIN_ACCENT) ? row[3] : 0.5));

    while ((n < max) && tr909c_awake(&sh->c, v)) {
        tr909c_frame(&sh->c);
        out[n++] = vari_sample(&sh->c, &sh->vari[v], v);
    }
    *sigOut           = sig;
    return n;
}

static void sets_free(tX9Engine * e) {
    sset_free(e->sets);   // its worker first
    e->sets   = NULL;
    free(e->shadow);
    e->shadow = NULL;
}

static bool sets_make(tX9Engine * e) {
    e->shadow = calloc(1, sizeof(tX9Shadow));

    if (e->shadow == NULL) {
        return false;
    }
    tr909c_init(&e->shadow->c, e->rate);
    rom_give(&e->shadow->c, e->standIns);
    e->sets   = sset_create(X9_VOICES, SET_VARIANTS, SET_SECONDS * (int)e->rate, SET_BUDGET, worker_sig, worker_render, e);

    if (ALIKE_SETS_ONLY && (e->sets != NULL)) {
        sset_nearest(e->sets, true);
        sset_enable(e->sets, true);

        for (int v = 0; v < X9_VOICES; v++) {
            sset_ask(e->sets, v, 0, ASK_FIRST);
        }
    }
    return e->sets != NULL;
}

static bool sampled_hit(tX9Engine * e, int voice, uint8_t velocity) {
    if ((e->sets == NULL) || !sset_enabled(e->sets)) {
        return false;
    }

    if (!sset_sound_start(e->sets, &e->sound[voice], voice, 0, velocity, e->cin[voice].sig, e->retrigFade)) {
        return false;
    }

    if ((voice == CLOSED_HAT) || (voice == OPEN_HAT)) {   // the circuit's hats, if they ring, cut as its restart would
        tr909c_stop(e->circuit, voice);
    }
    e->playing |= (uint16_t)(1u << voice);
    return true;
}

static float plays(tX9Engine * e, int v) {
    bool  more = false;
    float out  = sset_sound_step(e->sets, &e->sound[v], &more);

    if (!more) {
        e->playing &= (uint16_t) ~(1u << v);
    }

    if ((v == 9) || (v == 10)) {   // rendered alone, but on the board the other's network lifts the shared accent
        int other = 19 - v;

        if ((e->playing & (1u << other)) || (!ALIKE_SETS_ONLY && tr909c_awake(e->circuit, other))) {
            out *= PAIR_GAIN;
        }
    }
    return out;
}

// ---- Set-up -----------------------------------------------------------------------------------------------------

static void apply_knobs(tX9Engine * e, int v) {
    sset_row_put(&e->cin[v], 0, e->knob[v], 3, CIN_KNOBS);

    if ((v == CLOSED_HAT) || (v == OPEN_HAT)) {   // one hats circuit: both hats are given it
        sset_row_put(&e->cin[15 - v], 0, e->knob[v], 3, CIN_KNOBS);
        memcpy(e->knob[15 - v], e->knob[v], sizeof(e->knob[v]));
    }
    tr909c_knobs(e->circuit, v, e->knob[v][0], e->knob[v][1], e->knob[v][2]);
}

static bool start(tX9Engine * e, double hostRate) {           // notes §1
    e->hostRate   = hostRate;
    e->glide      = (int)(FX_VOICE_DRIVE_GLIDE_S * hostRate); // notes §4
    e->over       = (hostRate < 80000.0) ? 2 : 1;
    e->rate       = hostRate * e->over;
    e->retrigFade = (float)pow(1e-3, 1.0 / (0.005 * e->rate)); // a cut hit: -60 dB in 5 ms
    tr909c_init(e->circuit, e->rate);
    memcpy(e->rest, e->circuit, sizeof(tTr909Circuit));        // notes §9
    tr909c_settle(e->rest);
    rom_give(e->circuit, e->standIns);

    for (int v = 0; v < X9_VOICES; v++) {
        double ratio = tr909c_clocked(v) ? e->part[v][0] : e->vari[v].ratio;

        hb_reset(&e->hb[v]);
        fx_voice_drive_init(&e->drive[v], e->rate);   // notes §8
        fx_voice_drive_set_ceiling(&e->drive[v], CEILING);
        fx_voice_drive_set_antialias(&e->drive[v], !e->plain);
        fx_voice_drive_set(&e->drive[v], e->gain[v]);
        fx_voice_drive_reset(&e->drive[v]);
        apply_knobs(e, v);
        tr909c_decay(e->circuit, v, e->decay[v]);
        e->vari[v] = (tX9Vari){
            1.0, 0.0, 0.0f, 0.0f
        };
        apply_tune(e->circuit, &e->vari[v], v, ratio);

        if (x9_part_count(v) > 0) {
            apply_parts(e->circuit, v, e->part[v]);
        }
    }

    memset(e->sound, 0, sizeof(e->sound));
    e->playing    = 0;
    e->eventCount = 0;
    return sets_make(e);
}

bool x9_init(tX9Engine * e, double hostRate) {
    memset(e, 0, sizeof(*e));
    e->circuit = calloc(1, sizeof(tTr909Circuit));
    e->spare   = calloc(1, sizeof(tTr909Circuit));
    e->rest    = calloc(1, sizeof(tTr909Circuit));

    if ((e->circuit == NULL) || (e->spare == NULL) || (e->rest == NULL)) {
        x9_free(e);
        return false;
    }
    x9_rom_load();

    for (int v = 0; v < X9_VOICES; v++) {
        e->knob[v][0] = e->knob[v][1] = e->knob[v][2] = 0.5;
        fx_ramp_at(&e->gainL[v], 1.0f);
        fx_ramp_at(&e->gainR[v], 1.0f);
        e->gain[v]    = 128;
        e->vari[v]    = (tX9Vari){
            1.0, 0.0, 0.0f, 0.0f
        };
        e->decay[v]   = 1.0;

        for (int i = 0; i < X9_PARTS; i++) {
            e->part[v][i] = 1.0;
        }
    }

    e->accent = 0.5;

    for (int v = 0; v < X9_VOICES; v++) {
        sset_row_put(&e->cin[v], 3, &e->accent, 1, CIN_ACCENT);
    }

    return start(e, hostRate);
}

bool x9_set_rate(tX9Engine * e, double hostRate) {   // not on the audio thread
    bool on = (e->sets != NULL) && sset_enabled(e->sets);

    if (hostRate == e->hostRate) {
        return true;
    }
    sets_free(e);

    if (!start(e, hostRate)) {
        return false;
    }
    sset_enable(e->sets, on);
    return true;
}

void x9_free(tX9Engine * e) {
    sets_free(e);
    free(e->circuit);
    free(e->spare);
    free(e->rest);
    e->circuit = e->spare = e->rest = NULL;
}

uint32_t x9_latency(const tX9Engine * e) {
    return (e->over == 2) ? HALFBAND_LATENCY : 0u;
}

void x9_knobs(tX9Engine * e, int voice, double a, double b, double c) {
    if ((voice < 0) || (voice >= X9_VOICES) || ((e->knob[voice][0] == a) && (e->knob[voice][1] == b) && (e->knob[voice][2] == c))) {
        return;
    }
    e->knob[voice][0] = a;
    e->knob[voice][1] = b;
    e->knob[voice][2] = c;
    apply_knobs(e, voice);
}

void x9_mix(tX9Engine * e, int voice, double gain, double pan, bool own) {   // notes §4
    fx_ramp_to(&e->gainL[voice], (float)(gain * fmin(1.0, 2.0 * (1.0 - pan))), e->glide);
    fx_ramp_to(&e->gainR[voice], (float)(gain * fmin(1.0, 2.0 * pan)), e->glide);
    e->own = own ? (uint16_t)(e->own | (1u << voice)) : (uint16_t)(e->own & ~(1u << voice));
}

void x9_accent(tX9Engine * e, double accent) {
    if (accent == e->accent) {
        return;
    }
    e->accent = accent;

    for (int v = 0; v < X9_VOICES; v++) {
        sset_row_put(&e->cin[v], 3, &accent, 1, CIN_ACCENT);
    }
}

void x9_gain(tX9Engine * e, int voice, int gain) {   // notes §8: after the sets, so not in the settings row
    if ((voice < 0) || (voice >= X9_VOICES) || (gain == e->gain[voice])) {
        return;
    }
    e->gain[voice] = gain;
    fx_voice_drive_set(&e->drive[voice], gain);
}

void x9_antialias(tX9Engine * e, bool on) {   // notes §8
    if (on == !e->plain) {
        return;
    }
    e->plain = !on;

    for (int v = 0; v < X9_VOICES; v++) {
        fx_voice_drive_set_antialias(&e->drive[v], on);
    }
}

void x9_stand_ins(tX9Engine * e, bool on) {   // notes §5b
    double row = on ? 1.0 : 0.0;

    if (on == e->standIns) {
        return;
    }
    e->standIns = on;
    rom_give(e->circuit, on);

    for (int v = CLOSED_HAT; v < CLOSED_HAT + SAMPLED; v++) {
        sset_row_put(&e->cin[v], ROW_STAND_INS, &row, 1, CIN_STAND_INS);
    }
}

void x9_sample_sets(tX9Engine * e, bool on) {
    sset_enable(e->sets, on || ALIKE_SETS_ONLY);
}

void x9_tune(tX9Engine * e, int voice, double ratio) {   // notes §6
    bool clocked = tr909c_clocked(voice);

    if ((voice < 0) || (voice >= X9_VOICES) || (ratio == (clocked ? e->part[voice][0] : e->vari[voice].ratio))) {
        return;
    }

    if (clocked) {
        e->part[voice][0] = ratio;   // a clocked voice has no parts: its ratio is kept here
    }
    apply_tune(e->circuit, &e->vari[voice], voice, ratio);
    sset_row_put(&e->cin[voice], ROW_TUNE, &ratio, 1, CIN_TUNE);
}

void x9_decay(tX9Engine * e, int voice, double factor) {
    if ((voice < 0) || (voice >= X9_VOICES) || (factor == e->decay[voice])) {
        return;
    }
    e->decay[voice] = factor;
    tr909c_decay(e->circuit, voice, factor);
    sset_row_put(&e->cin[voice], ROW_DECAY, &factor, 1, CIN_DECAY);
}

void x9_parts(tX9Engine * e, int voice, const double * ratios) {
    int n = x9_part_count(voice);

    if ((n == 0) || (memcmp(ratios, e->part[voice], (size_t)n * sizeof(double)) == 0)) {
        return;
    }
    memcpy(e->part[voice], ratios, (size_t)n * sizeof(double));
    apply_parts(e->circuit, voice, ratios);
    sset_row_put(&e->cin[voice], ROW_PARTS, ratios, n, CIN_PARTS);
}

void x9_note(tX9Engine * e, uint8_t key, uint8_t velocity, uint32_t offset) {   // kept in time order: the host's and the sequencer's meet here
    if ((velocity != 0) && (e->eventCount < X9_EVENTS)) {   // a note off does nothing: every voice runs its own course
        int at = e->eventCount++;

        while ((at > 0) && (e->event[at - 1].offset > offset)) {
            e->event[at] = e->event[at - 1];
            at--;
        }
        e->event[at].offset   = offset;
        e->event[at].key      = key;
        e->event[at].velocity = velocity;
    }
}

static bool rings(tX9Engine * e, int v) {
    return (e->playing & (1u << v)) || (!ALIKE_SETS_ONLY && tr909c_sounding(e->circuit, v));
}

// ---- Rendering --------------------------------------------------------------------------------------------------

static void play(tX9Engine * e, uint8_t key, uint8_t velocity) {
    int voice = x9_key_voice(key);

    if (voice < 0) {
        return;
    }

    if ((voice == CLOSED_HAT) || (voice == OPEN_HAT)) {   // one hats circuit: either hit stops the other
        int other = 15 - voice;

        sset_sound_cut(e->sets, &e->sound[other]);
        e->playing &= (uint16_t) ~(1u << other);
    }

    if (!sampled_hit(e, voice, velocity) && !ALIKE_SETS_ONLY) {
        tr909c_hit(e->circuit, voice, gate_of(velocity, e->accent));
    }
}

static void one_sample(tX9Engine * e, float out[X9_VOICES]) {
    if (!ALIKE_SETS_ONLY) {
        tr909c_frame(e->circuit);
    }

    for (int v = 0; v < X9_VOICES; v++) {
        if (e->done & (1u << v)) {
            out[v] = 0.0f;
            continue;
        }
        out[v] = (ALIKE_SETS_ONLY ? 0.0f : vari_sample(e->circuit, &e->vari[v], v)) + ((e->playing & (1u << v)) ? plays(e, v) : 0.0f);
        fx_voice_drive_process(&e->drive[v], &out[v], 1);   // notes §8: live and set alike, at the circuits' rate
    }
}

void x9_render(tX9Engine * e, float * left, float * right, float *const * own, float *const * meter, uint32_t frames) {
    int next = 0;

    sset_block(e->sets, true);   // a hit taken from a set lies inside a block

    for (uint32_t i = 0; i < frames; i++) {
        float a[X9_VOICES], b[X9_VOICES], l = 0.0f, r = 0.0f;

        while ((next < e->eventCount) && (e->event[next].offset <= i)) {
            play(e, e->event[next].key, e->event[next].velocity);
            next++;
        }
        one_sample(e, a);

        if (e->over == 2) {
            one_sample(e, b);
        }

        for (int v = 0; v < X9_VOICES; v++) {
            float x = (e->done & (1u << v)) ? 0.0f : ((e->over == 2) ? hb_decimate(&e->hb[v], a[v], b[v]) : a[v]);
            float xl, xr;

            if (e->tail && !rings(e, v)) {   // notes §9
                e->done |= (uint16_t)(1u << v);
            }

            if (x == 0.0f) {   // notes §4: a silent voice takes its level at once
                fx_ramp_at(&e->gainL[v], e->gainL[v].target);
                fx_ramp_at(&e->gainR[v], e->gainR[v].target);
            }
            xl = x * fx_ramp(&e->gainL[v]);
            xr = x * fx_ramp(&e->gainR[v]);

            if (meter != NULL) {   // notes §7
                meter[2 * v][i]     = xl;
                meter[2 * v + 1][i] = xr;
            }

            if ((e->own & (1u << v)) && (own[2 * v] != NULL) && (own[2 * v + 1] != NULL)) {
                own[2 * v][i]     = xl;
                own[2 * v + 1][i] = xr;
            } else {
                l += xl;
                r += xr;

                if ((own[2 * v] != NULL) && (own[2 * v + 1] != NULL)) {
                    own[2 * v][i] = own[2 * v + 1][i] = 0.0f;
                }
            }
        }

        left[i]  = l;
        right[i] = r;
    }

    while (next < e->eventCount) {   // an offset past the block
        play(e, e->event[next].key, e->event[next].velocity);
        next++;
    }
    e->eventCount = 0;
    sset_block(e->sets, false);
}

// ---- A change of kit - notes §9 ---------------------------------------------------------------------------------

bool x9_ringing(tX9Engine * e) {
    for (int v = 0; v < X9_VOICES; v++) {
        if (!(e->done & (1u << v)) && rings(e, v)) {
            return true;
        }
    }

    return false;
}

void x9_hand_over(tX9Engine * e, tX9Engine * tail) {   // the audio thread; the last tail over
    *tail            = *e;
    tail->eventCount = 0;
    tail->tail       = true;

    for (int v = 0; v < X9_VOICES; v++) {   // a silent voice is let go of at once
        tail->done |= rings(e, v) ? 0u : (uint16_t)(1u << v);
    }

    e->circuit       = e->spare;
    e->spare         = tail->circuit;
    memcpy(e->circuit, e->rest, sizeof(tTr909Circuit));
    tr909metal_pair(&e->circuit->crash, &e->circuit->ride);   // the copy's pointers, its own
    rom_give(e->circuit, e->standIns);

    for (int v = 0; v < X9_VOICES; v++) {   // its settings, already in the sets' rows
        tr909c_knobs(e->circuit, v, e->knob[v][0], e->knob[v][1], e->knob[v][2]);
        tr909c_decay(e->circuit, v, e->decay[v]);
        e->vari[v] = (tX9Vari){
            1.0, 0.0, 0.0f, 0.0f
        };
        apply_tune(e->circuit, &e->vari[v], v, tr909c_clocked(v) ? e->part[v][0] : tail->vari[v].ratio);

        if (x9_part_count(v) > 0) {
            apply_parts(e->circuit, v, e->part[v]);
        }
        hb_reset(&e->hb[v]);
        fx_voice_drive_reset(&e->drive[v]);
        memset(e->sound[v].play, 0, sizeof(e->sound[v].play));   // the tail has the hits; the render played last stays, so the next differs
    }

    e->playing = 0;
}

void x9_tail_end(tX9Engine * tail) {
    for (int v = 0; v < X9_VOICES; v++) {
        sset_sound_cut(tail->sets, &tail->sound[v]);
    }

    tail->playing = 0;
}
