/*
 * OneShot - the editor panel.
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
// Notes: Docs/code-notes/osDraw.md - "// notes §k" refers there. OneShot's own part of the panel: the sample bar,
// the layer tabs and the waveform, and the sample's loading. The dials and buttons are SynthLib's synthlibPanelUi.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "osDraw.h"
#include "osPreset.h"

#include "synthlibUpdate.h"
#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "geometry.h"
#include "synthlibTypes.h"
#include "utilsGraphics.h"
#include "renderBackend.h"
#include "contextMenu.h"
#include "buttonPress.h"
#include "fileBrowser.h"
#include "alertDialog.h"
#include "menuBar.h"
#include "synthlibPopups.h"
#include "synthlibPanelUi.h"

#include "osEnvelope.h"
#include "osMenu.h"
#include "osParams.h"
#include "osPrefs.h"
#include "osVoice.h"

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH              alike_font_path()      // AllAlike's tools/windows/alikeWin.c: Arial from the Windows fonts folder
#else
#define FONT_PATH              "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN_X               (16.0)
#define TITLE_Y                (30.0)        // below the menu bar
#define BAR_X                  (130.0)
#define BAR_BUTTON_H           (14.0)
#define TAB_Y                  (54.0)        // notes §14: the layer tabs, between the sample bar and the waveform
#define TAB_H                  (18.0)
#define TAB_GAP                (6.0)
#define MUTE_Y                 (TAB_Y + TAB_H + 3.0)      // notes §15: a Mute under each tab
#define MUTE_H                 (13.0)
#define WAVE_Y                 (98.0)
#define WAVE_H                 (130.0)
#define PAGE_Y                 (248.0)
#define CONTROL_W              (50.0)      // twelve controls across the first row
#define MAX_FOLDER_FILES       (4096)
#define START_COLOUR           {0.95, 0.80, 0.25}
#define PROTECT_COLOUR         {0.80, 0.55, 0.85}
#define OUTSIDE_COLOUR         {0.07, 0.07, 0.08}    // notes §12: the parts of the view that do not play
#define TAB_COLOUR_TEXT_OFF    {0.40, 0.40, 0.42}
#define MUTE_ON_COLOUR         {0.95, 0.55, 0.25}
#define TAB_COLOUR             {0.22, 0.22, 0.25}
#define TAB_SHOWN_COLOUR       {0.30, 0.42, 0.55}
#define DELAY_COLOUR           {0.20, 0.18, 0.09}    // notes §13: the wait between the note on and Start
#define WAVE_COLUMNS           (512)
#define VIEW_MARGIN            (0.06)                // notes §12: the sliver shown either side of Start..End
#define NOTE_OFF_AT            (0.5)                 // notes §5: Gate's drawing releases halfway along
#define ENV_SUBSTEPS           (32)                  // envelope steps per waveform column, so a short attack shows

static int                   gLayer;
static tRectangle            gTabRect[OS_LAYERS];
static tRectangle            gMuteRect[OS_LAYERS];
static tRectangle            gClearRect[OS_LAYERS];
static tRectangle            gOversampleRect; // notes §16
static int                   gClearing;       // the layer a Clear is being confirmed for

static const tOsSampleHost * gHost;
static void *                gUser;
static tRectangle            gPrevRect, gNextRect, gLoadRect, gPlayRect, gResetRect, gWaveRect;

// notes §14: the panel holds every layer's parameters by host id; a layer's are a stride apart
static const double * layer_values(int layer) {
    return synthlib_panel_ui_values() + ((uint32_t)layer * OS_LAYER_STRIDE);
}

#define gValue    layer_values(gLayer)   // the shown layer's

// notes §1 (SynthLib buttonPress.h): a button is lit while held, and acts on the release
static tRgb held_colour(const void * id, tRgb colour) {
    return synthlib_button_held(id) ? synthlib_button_held_colour(colour) : colour;
}

// notes §2: the folder of the sample shown, listed again only when the folder changes
static char                  gFolder[2048];
static char *                gFolderFiles[MAX_FOLDER_FILES];
static int                   gFolderCount;

int os_draw_layer(void) {
    return gLayer;
}

static void select_layer(int layer) {
    gLayer = layer;
    synthlib_panel_ui_set_param_base((uint32_t)layer * OS_LAYER_STRIDE);
}

void os_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
}

void os_draw_set_host(const tOsSampleHost * host) {
    gHost = host;
}

void os_draw_set_user(void * user) {
    gUser = user;
}

// The last / or \ in a path - a Windows path may have either (osDraw notes §17)
static char * last_separator(const char * path) {
    const char * a = strrchr(path, '/');
    const char * b = strrchr(path, '\\');

    return (char *)((a == NULL) ? b : ((b == NULL) ? a : ((a > b) ? a : b)));
}

static bool have_host(void) {
    return (gHost != NULL) && (gUser != NULL);
}

static const char * current_path(void) {
    return have_host() ? gHost->path(gUser, gLayer) : "";
}

// ---- loading - notes §1, §2 ---------------------------------------------------------------------------------

static void on_reset_confirmed(bool confirmed) {
    if (confirmed && have_host()) {
        gHost->reset(gUser, gLayer);
    }
}

bool os_draw_oversampling(void) {
    return have_host() && gHost->oversampling(gUser);
}

void os_draw_set_oversampling(bool on) {
    if (have_host()) {
        gHost->setOversampling(gUser, on);
    }
}

bool os_draw_tails(void) {
    return have_host() && gHost->tails(gUser);
}

void os_draw_set_tails(bool on) {
    if (have_host()) {
        gHost->setTails(gUser, on);
    }
}

static void on_clear_confirmed(bool confirmed) {
    if (confirmed && have_host()) {
        gHost->clear(gUser, gClearing);
    }
}

void os_draw_reset_controls(void) {
    static char message[160];

    snprintf(message, sizeof(message), "Set every dial and switch of layer %d to its default? Its sample stays loaded.", gLayer + 1);
    show_confirm("Reset Controls", message, "Reset", on_reset_confirmed);
}

static const char * preset_start(void) {
    return os_preset_folder();
}

static void remember_preset_folder(const char * path) {
    char   folder[2048];

    snprintf(folder, sizeof(folder), "%s", path);
    char * slash = last_separator(folder);

    if (slash != NULL) {
        *slash = '\0';
        os_set_preset_folder(folder);
    }
}

static void on_preset_saving(const char * path) {
    static char message[2400];
    char        named[2048];
    char        error[512] = "";

    if ((path == NULL) || (path[0] == '\0') || !have_host()) {
        return;
    }
    size_t      n          = strlen(path);
    size_t      e          = strlen(OS_PRESET_EXTENSION);

    snprintf(named, sizeof(named), "%s%s", path, ((n > e) && (strcasecmp(path + n - e, OS_PRESET_EXTENSION) == 0)) ? "" : OS_PRESET_EXTENSION);
    remember_preset_folder(named);

    if (!gHost->savePreset(gUser, named, error, sizeof(error))) {
        snprintf(message, sizeof(message), "%s\n\n%s", last_separator(named) ? last_separator(named) + 1 : named, error);
        show_alert("Save Preset", message);
    }
}

static void on_preset_chosen(const char * path) {
    static char message[2400];
    char        error[1024] = "";

    if ((path == NULL) || (path[0] == '\0') || !have_host()) {
        return;
    }
    remember_preset_folder(path);
    bool        loaded      = gHost->loadPreset(gUser, path, error, sizeof(error));

    if (!loaded || (error[0] != '\0')) {   // read, but a sample it names is missing: say which
        snprintf(message, sizeof(message), "%s\n\n%s", last_separator(path) ? last_separator(path) + 1 : path, error);
        show_alert("Load Preset", message);
    }
}

void os_draw_save_preset(void) {
    set_file_browser_start_directory_provider(preset_start);
    set_file_browser_directory_changed_callback(NULL);
    open_file_browser_write(on_preset_saving, "Preset" OS_PRESET_EXTENSION);
}

void os_draw_load_preset(void) {
    set_file_browser_start_directory_provider(preset_start);
    set_file_browser_directory_changed_callback(NULL);
    open_file_browser_read(on_preset_chosen);
}

void os_draw_audition(bool stack) {
    if (have_host()) {
        gHost->audition(gUser, gLayer, stack);
    }
}

static bool load(const char * path, bool reportFailure) {
    static char message[2400];
    char        error[512] = "";

    if (!have_host()) {
        return false;
    }

    if (gHost->load(gUser, gLayer, path, error, sizeof(error))) {
        if (os_audition_on_browse()) {
            gHost->audition(gUser, gLayer, false);
        }
        return true;
    }

    if (reportFailure) {
        snprintf(message, sizeof(message), "%s\n\n%s", last_separator(path) ? last_separator(path) + 1 : path, error);
        show_alert("Load Sample", message);
    }
    return false;
}

static void on_file_chosen(const char * path) {
    if ((path != NULL) && (path[0] != '\0')) {
        (void)load(path, true);
    }
}

static const char * browser_start(void) {
    static char folder[2048];

    snprintf(folder, sizeof(folder), "%s", current_path());
    char *      slash = last_separator(folder);

    if (slash != NULL) {
        *slash = '\0';
        return folder;
    }
    return os_last_folder();
}

static void on_folder_changed(const char * path) {
    os_set_last_folder(path);
}

void os_draw_open_sample(void) {
    set_file_browser_start_directory_provider(browser_start);
    set_file_browser_directory_changed_callback(on_folder_changed);
    open_file_browser_read(on_file_chosen);
}

static int compare_names(const void * a, const void * b) {
    return strcasecmp(*(char *const *)a, *(char *const *)b);
}

static void list_folder(const char * folder) {
    DIR *           dir;
    struct dirent * entry;

    if (strcmp(folder, gFolder) == 0) {
        return;
    }

    for (int i = 0; i < gFolderCount; i++) {
        free(gFolderFiles[i]);
    }

    gFolderCount = 0;
    snprintf(gFolder, sizeof(gFolder), "%s", folder);
    dir          = opendir(folder);

    if (dir == NULL) {
        return;
    }

    while (((entry = readdir(dir)) != NULL) && (gFolderCount < MAX_FOLDER_FILES)) {
        if (os_sample_is_audio_file(entry->d_name)) {
            gFolderFiles[gFolderCount] = strdup(entry->d_name);
            gFolderCount              += (gFolderFiles[gFolderCount] != NULL) ? 1 : 0;
        }
    }
    closedir(dir);
    qsort(gFolderFiles, (size_t)gFolderCount, sizeof(gFolderFiles[0]), compare_names);
}

// The current sample's folder, listed, and its place there (-1 when not found)
static int place_in_folder(void) {
    char         folder[2048];
    const char * path  = current_path();
    const char * slash = last_separator(path);

    if (slash == NULL) {
        return -1;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(slash - path), path);
    list_folder(folder);

    for (int i = 0; i < gFolderCount; i++) {
        if (strcmp(gFolderFiles[i], slash + 1) == 0) {
            return i;
        }
    }

    return -1;
}

// notes §2: wraps, and passes over a file that will not load
void os_draw_step_sample(int direction) {
    int  at = place_in_folder();
    char path[4200];

    if (gFolderCount == 0) {
        os_draw_open_sample();
        return;
    }

    if (at < 0) {
        at = (direction > 0) ? -1 : 0;
    }

    for (int tries = 0; tries < gFolderCount; tries++) {
        at = (((at + direction) % gFolderCount) + gFolderCount) % gFolderCount;
        snprintf(path, sizeof(path), "%s/%s", gFolder, gFolderFiles[at]);

        if (load(path, false)) {
            return;
        }
    }
}

// ---- drawing ------------------------------------------------------------------------------------------------

// The text fitted to a width by cutting its end
static void fit_text(char * text, double height, double width) {
    while ((text[0] != '\0') && (get_text_width(text, height, eNoCache) > width)) {
        text[strlen(text) - 1] = '\0';
    }
}

// notes §14: one tab a layer - its number, its sample, and its keys when not the whole keyboard; the shown one lit
static void draw_tabs(void) {
    double width = (OS_CANVAS_W - (2.0 * MARGIN_X) - ((OS_LAYERS - 1) * TAB_GAP)) / OS_LAYERS;

    for (int i = 0; i < OS_LAYERS; i++) {
        const char * path = have_host() ? gHost->path(gUser, i) : "";
        const char * base = last_separator(path);
        bool         full = (lround(layer_values(i)[kOsParamLowKey] * 127.0) == 0) && (lround(layer_values(i)[kOsParamHighKey] * 127.0) == 127);
        char         keys[32] = "", low[8], high[8], text[600];

        gTabRect[i] = (tRectangle){{
                                       MARGIN_X + (i * (width + TAB_GAP)), TAB_Y
                                   }, {
                                       width, TAB_H
                                   }
        };
        set_rgb_colour(held_colour(&gTabRect[i], (i == gLayer) ? (tRgb)TAB_SHOWN_COLOUR : (tRgb)TAB_COLOUR));
        (void)render_rectangle(mainArea, gTabRect[i]);

        if (!full) {
            os_param_text(kOsParamLowKey, layer_values(i)[kOsParamLowKey], low, sizeof(low));
            os_param_text(kOsParamHighKey, layer_values(i)[kOsParamHighKey], high, sizeof(high));
            snprintf(keys, sizeof(keys), "  %s-%s", low, high);
        }
        snprintf(text, sizeof(text), "%d  %s", i + 1, ((base != NULL) && (base[1] != '\0')) ? base + 1 : "empty");
        fit_text(text, 11.0, width - 10.0 - get_text_width(keys, 11.0, eNoCache));
        strcat(text, keys);
        set_rgb_colour(((base != NULL) && (base[1] != '\0')) ? ((i == gLayer) ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7) : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gTabRect[i].coord.x + 5.0, TAB_Y + 3.0}, {0.0, 11.0}}, text);

        // notes §15: its Mute, lit when muted
        bool   muted = layer_values(i)[kOsParamMute] > 0.5;

        double half  = (width - TAB_GAP) / 2.0;
        bool   empty = (base == NULL) || (base[1] == '\0');

        gMuteRect[i]  = (tRectangle){{
                                         gTabRect[i].coord.x, MUTE_Y
                                     }, {
                                         half, MUTE_H
                                     }
        };
        gClearRect[i] = (tRectangle){{
                                         gTabRect[i].coord.x + half + TAB_GAP, MUTE_Y
                                     }, {
                                         half, MUTE_H
                                     }
        };
        set_rgb_colour(held_colour(&gClearRect[i], (tRgb)TAB_COLOUR));
        (void)render_rectangle(mainArea, gClearRect[i]);
        set_rgb_colour(empty ? (tRgb)TAB_COLOUR_TEXT_OFF : (tRgb)RGB_GREY_7);
        render_text(mainArea, (tRectangle){{gClearRect[i].coord.x + 5.0, MUTE_Y + 2.0}, {0.0, 9.0}}, "Clear");
        set_rgb_colour(held_colour(&gMuteRect[i], muted ? (tRgb)MUTE_ON_COLOUR : (tRgb)TAB_COLOUR));
        (void)render_rectangle(mainArea, gMuteRect[i]);
        set_rgb_colour(muted ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{gMuteRect[i].coord.x + 5.0, MUTE_Y + 2.0}, {0.0, 9.0}}, muted ? "Muted" : "Mute");
    }
}

static void draw_sample_bar(void) {
    char         label[600];
    char         place[32] = "";
    const char * path      = current_path();
    const char * base      = last_separator(path);
    int          at        = place_in_folder();
    double       x;

    gPrevRect  = (tRectangle){{
                                  BAR_X, TITLE_Y + 2.0
                              }, {
                                  52.0, BAR_BUTTON_H
                              }
    };
    gNextRect  = (tRectangle){{
                                  BAR_X + 58.0, TITLE_Y + 2.0
                              }, {
                                  52.0, BAR_BUTTON_H
                              }
    };
    gLoadRect  = (tRectangle){{
                                  BAR_X + 116.0, TITLE_Y + 2.0
                              }, {
                                  56.0, BAR_BUTTON_H
                              }
    };
    gPlayRect  = (tRectangle){{
                                  BAR_X + 178.0, TITLE_Y + 2.0
                              }, {
                                  40.0, BAR_BUTTON_H
                              }
    };
    gResetRect = (tRectangle){{
                                  BAR_X + 224.0, TITLE_Y + 2.0
                              }, {
                                  44.0, BAR_BUTTON_H
                              }
    };
    draw_button(mainArea, gPrevRect, "< Prev", held_colour(&gPrevRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gNextRect, "Next >", held_colour(&gNextRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gLoadRect, "Load...", held_colour(&gLoadRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gPlayRect, "Play", held_colour(&gPlayRect, (tRgb)RGB_GREEN_ON));
    draw_button(mainArea, gResetRect, "Reset", held_colour(&gResetRect, (tRgb)RGB_GREY_7));

    x          = gResetRect.coord.x + draw_button_bounds(gResetRect).size.w + 10.0;

    if ((base == NULL) || (base[1] == '\0')) {
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, "No sample - Load... one");
        return;
    }

    if (at >= 0) {
        snprintf(place, sizeof(place), "  %d/%d", at + 1, gFolderCount);
    }
    snprintf(label, sizeof(label), "%s", base + 1);
    fit_text(label, 11.0, OS_CANVAS_W - MARGIN_X - x - get_text_width(place, 11.0, eNoCache));
    strcat(label, place);
    set_rgb_colour((tRgb)RGB_WHITE);
    render_text(mainArea, (tRectangle){{x, TITLE_Y + 4.0}, {0.0, 11.0}}, label);
}

// notes §12: the peaks of the frames [from, to) as played, a column each - worked out again only when the view moves
static struct {
    uint32_t serial;
    int64_t  from, to;          // may start before the sample: a long Delay is drawn ahead of it (§13)
    bool     reverse;
    float    lo[WAVE_COLUMNS], hi[WAVE_COLUMNS];
} gView;

static void view_peaks(const tOsSample * s, int64_t from, int64_t to, bool reverse) {
    if ((gView.serial == s->serial) && (gView.from == from) && (gView.to == to) && (gView.reverse == reverse)) {
        return;
    }
    gView.serial  = s->serial;
    gView.from    = from;
    gView.to      = to;
    gView.reverse = reverse;

    for (int i = 0; i < WAVE_COLUMNS; i++) {
        int64_t a = from + (((to - from) * i) / WAVE_COLUMNS);
        int64_t b = from + (((to - from) * (i + 1)) / WAVE_COLUMNS);
        float   lo = 0.0f, hi = 0.0f;

        b           = (b <= a) ? a + 1 : b;
        a           = (a < 0) ? 0 : a; // before the sample: nothing

        for (int64_t j = a; (j < b) && (j < (int64_t)s->frames); j++) {
            uint32_t k = reverse ? (uint32_t)(s->frames - 1 - j) : (uint32_t)j;

            // notes §19: either channel's extremes, so Normalise at 100% takes the tallest column to the top
            lo = fminf(lo, fminf(s->data[0][k], s->data[1][k]));
            hi = fmaxf(hi, fmaxf(s->data[0][k], s->data[1][k]));
        }

        gView.lo[i] = lo;
        gView.hi[i] = hi;
    }
}

static void wave_marker(double x, tRgb colour, double width) {
    set_rgb_colour(colour);
    render_line(mainArea, (tCoord){x, gWaveRect.coord.y + 2.0}, (tCoord){x, gWaveRect.coord.y + WAVE_H - 2.0}, width);
}

// notes §3, §12: what plays, from Start to End, with a sliver either side of what does not
static void draw_waveform(void) {
    const tOsSample * s        = have_host() ? gHost->sample(gUser, gLayer) : NULL;
    char              text[600];

    gWaveRect = (tRectangle){{
                                 MARGIN_X, WAVE_Y
                             }, {
                                 OS_CANVAS_W - (2.0 * MARGIN_X), WAVE_H
                             }
    };
    set_rgb_colour((tRgb){0.12, 0.12, 0.14});
    (void)render_rectangle(mainArea, gWaveRect);

    double            mid      = gWaveRect.coord.y + (WAVE_H / 2.0);
    double            half     = (WAVE_H / 2.0) - 4.0;

    if (s == NULL) {
        const char * path = current_path();

        set_rgb_colour((tRgb)RGB_GREY_5);
        render_line(mainArea, (tCoord){gWaveRect.coord.x, mid}, (tCoord){gWaveRect.coord.x + gWaveRect.size.w, mid}, 1.0);

        if (path[0] != '\0') {
            snprintf(text, sizeof(text), "Missing: %s", path);
            fit_text(text, 11.0, gWaveRect.size.w - 12.0);
            set_rgb_colour((tRgb){0.95, 0.45, 0.35});
            render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 6.0, mid - 6.0}, {0.0, 11.0}}, text);
        }
        return;
    }
    // notes §6: Start and End snapped as the voice snaps them, in frames as played
    bool              reverse  = gValue[kOsParamReverse] > 0.5;
    tOsPlay           play     = {
        .start = os_start_time(gValue[kOsParamStart]), .end     = os_end_fraction(gValue[kOsParamEnd]),
        .snap  = gValue[kOsParamSnap] > 0.5,           .reverse = reverse
    };
    uint32_t          start    = os_voices_start_frame(s, &play);
    uint32_t          end      = os_voices_end_frame(s, &play);
    bool              silent   = (end <= start);
    uint32_t          span     = silent ? s->frames : (end - start);
    int64_t           margin   = (int64_t)(span * VIEW_MARGIN);
    // notes §13: the Delay in the sample's frames - real time, so shorter by the Stretch multiple (Sync not counted)
    double            wait     = os_delay_time(gValue[kOsParamDelay]) * s->rate / os_stretch_multiple(gValue[kOsParamStretch]);
    int64_t           noteOn   = (int64_t)start - (int64_t)llround(wait);
    int64_t           from     = silent ? 0 : (((int64_t)start > margin) ? (int64_t)start - margin : 0);
    int64_t           to       = silent ? s->frames : (((int64_t)end + margin < (int64_t)s->frames) ? (int64_t)end + margin : s->frames);
    bool              delayed  = !silent && (wait > 0.0);

    if (delayed && (noteOn - (margin / 2) < from)) {
        from = noteOn - (margin / 2);   // the note-on line in view, with a little before it
    }
    to = (to <= from) ? from + 1 : to;
    view_peaks(s, from, to, reverse);
    double            perFrame = gWaveRect.size.w / (double)(to - from);
    double            xStart   = gWaveRect.coord.x + ((double)((int64_t)start - from) * perFrame);
    double            xEnd     = gWaveRect.coord.x + ((double)((int64_t)end - from) * perFrame);
    double            xNoteOn  = gWaveRect.coord.x + ((double)(noteOn - from) * perFrame);

    // the parts that do not play, darker; the Delay's wait between the note on and Start, tinted (§13)
    set_rgb_colour((tRgb)OUTSIDE_COLOUR);

    if (!silent && (xStart > gWaveRect.coord.x)) {
        (void)render_rectangle(mainArea, (tRectangle){gWaveRect.coord, {xStart - gWaveRect.coord.x, WAVE_H}});
    }

    if (delayed) {
        double x0 = fmin(xNoteOn, xStart - 2.0);   // never thinner than a line

        set_rgb_colour((tRgb)DELAY_COLOUR);
        (void)render_rectangle(mainArea, (tRectangle){{x0, gWaveRect.coord.y}, {xStart - x0, WAVE_H}});
    }

    if (!silent && (xEnd < gWaveRect.coord.x + gWaveRect.size.w)) {
        set_rgb_colour((tRgb)OUTSIDE_COLOUR);
        (void)render_rectangle(mainArea, (tRectangle){{xEnd, gWaveRect.coord.y}, {gWaveRect.coord.x + gWaveRect.size.w - xEnd, WAVE_H}});
    }
    set_rgb_colour((tRgb)RGB_GREY_5);
    render_line(mainArea, (tCoord){gWaveRect.coord.x, mid}, (tCoord){gWaveRect.coord.x + gWaveRect.size.w, mid}, 1.0);

    // notes §5: the envelope from Start, as a note held throughout, stopped at End; Gate's note off halfway between
    tOsEnvShape shape    = os_env_shape(gValue);
    tOsEnv      env;
    double      level[WAVE_COLUMNS];
    double      column   = (double)(to - from) / WAVE_COLUMNS;         // frames a column
    double      dt       = column / s->rate / ENV_SUBSTEPS;
    bool        gate     = os_is_gate(gValue);
    double      noteOff  = (double)start + (NOTE_OFF_AT * (double)span);
    bool        released = false;

    os_env_start(&env);

    for (int i = 0; i < WAVE_COLUMNS; i++) {
        double at   = (double)from + ((i + 0.5) * column);
        double peak = 0.0;

        if (silent || (at < (double)start) || (at >= (double)end)) {
            level[i] = 0.0;
            continue;
        }

        if (gate && !released && (at >= noteOff)) {
            os_env_release(&env);
            released = true;
        }

        for (int k = 0; k < ENV_SUBSTEPS; k++) {
            peak = fmax(peak, os_env_step(&env, &shape, dt));
        }

        level[i] = peak;
    }

    // notes §19: drawn at Normalise's gain, with the gain and the most there is written in the corner
    double norm = os_normalise_gain(s, gValue[kOsParamNormalise]);
    double most = os_normalise_gain(s, 1.0);

    if (most > 1.0) {
        char gainText[48];

        snprintf(gainText, sizeof(gainText), "Normalise %+.1f dB of %+.1f", 20.0 * log10(norm), 20.0 * log10(most));
        set_rgb_colour((tRgb){0.55, 0.60, 0.65});
        render_text(mainArea, (tRectangle){{gWaveRect.coord.x + gWaveRect.size.w - 190.0, gWaveRect.coord.y + 4.0}, {0.0, 11.0}}, gainText);
    }

    for (int i = 0; i < WAVE_COLUMNS; i++) {
        double x = gWaveRect.coord.x + ((i + 0.5) * gWaveRect.size.w / WAVE_COLUMNS);
        double lo = fmax(-1.0, gView.lo[i] * norm), hi = fmin(1.0, gView.hi[i] * norm);

        set_rgb_colour((tRgb){0.28, 0.32, 0.38});
        render_line(mainArea, (tCoord){x, mid - (hi * half)}, (tCoord){x, mid - (lo * half) + 0.5}, 1.0);

        if (level[i] > 0.0) {
            set_rgb_colour((tRgb){0.40, 0.75, 0.95});
            render_line(mainArea, (tCoord){x, mid - (hi * level[i] * half)}, (tCoord){x, mid - (lo * level[i] * half) + 0.5}, 1.0);
        }
    }

    set_rgb_colour((tRgb){0.55, 0.85, 0.40});

    for (int i = 1; i < WAVE_COLUMNS; i++) {
        double x0 = gWaveRect.coord.x + ((i - 0.5) * gWaveRect.size.w / WAVE_COLUMNS);
        double x1 = gWaveRect.coord.x + ((i + 0.5) * gWaveRect.size.w / WAVE_COLUMNS);
        double top = gWaveRect.coord.y + 4.0, h = WAVE_H - 8.0;

        render_line(mainArea, (tCoord){x0, top + ((1.0 - level[i - 1]) * h)}, (tCoord){x1, top + ((1.0 - level[i]) * h)}, 1.5);
    }

    if (gate && !silent) {
        double x = gWaveRect.coord.x + ((noteOff - (double)from) * perFrame);

        set_rgb_colour((tRgb)RGB_GREY_7);
        render_line(mainArea, (tCoord){x, gWaveRect.coord.y + 16.0}, (tCoord){x, gWaveRect.coord.y + WAVE_H - 2.0}, 1.0);
        render_text(mainArea, (tRectangle){{x + 4.0, gWaveRect.coord.y + 16.0}, {0.0, 10.0}}, "note off");
    }

    if ((start > 0) || delayed) {
        wave_marker(xStart, (tRgb)START_COLOUR, 1.5);
    }

    if (delayed) {
        char   label[64] = "delay ";
        double x0        = fmin(xNoteOn, xStart - 2.0);

        wave_marker(x0, (tRgb)RGB_GREY_7, 1.0);
        os_param_text(kOsParamDelay, gValue[kOsParamDelay], label + 6, sizeof(label) - 6);
        set_rgb_colour((tRgb)RGB_GREY_7);
        render_text(mainArea, (tRectangle){{x0 + 4.0, gWaveRect.coord.y + WAVE_H - 16.0}, {0.0, 10.0}}, label);
        render_text(mainArea, (tRectangle){{x0 + 4.0, gWaveRect.coord.y + WAVE_H - 28.0}, {0.0, 10.0}}, "note on");
    }

    if (end < s->frames) {
        wave_marker(xEnd, (tRgb)START_COLOUR, 1.5);
    }

    // notes §9: where the protected part ends, while stretching
    if (os_param_active(kOsParamProtect, gValue)) {
        tOsPlay snapped = {.protect = os_protect_time(gValue[kOsParamProtect]), .protectSnap = gValue[kOsParamProtectSnap] > 0.5, .reverse = reverse};
        double  protect = (double)os_voices_protect_frame(s, &snapped);   // notes §9: snapped as the copy is built

        if ((protect >= (double)from) && (protect <= (double)to)) {
            wave_marker(gWaveRect.coord.x + ((protect - (double)from) * perFrame), (tRgb)PROTECT_COLOUR, 1.0);
        }
    }
    snprintf(text, sizeof(text), "%.3f s   %.0f Hz   %s", s->frames / s->rate, s->rate, (s->channels == 2) ? "stereo" : "mono");

    if ((from != 0) || (to < (int64_t)s->frames)) {
        size_t used = strlen(text);

        snprintf(text + used, sizeof(text) - used, "   showing %.3f - %.3f s", from / s->rate, to / s->rate);
    }
    set_rgb_colour((tRgb)RGB_GREY_7);
    render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 6.0, gWaveRect.coord.y + 4.0}, {0.0, 10.0}}, text);
}


// ---- OneShot's part of the panel: SynthLib's hooks (synthlibPanelUi notes §7) ------------------------------

static void draw_before(void * user) {
    (void)user;
    draw_sample_bar();
    draw_tabs();
    draw_waveform();
}

// notes §16: oversampling - the instance's, so a button on the heading rather than a control of the layer
static void draw_heading(void * user, const tSynthLibSection * section, double x, double y) {
    (void)user;

    if (strcmp(section->title, "SATURATION") != 0) {
        return;
    }
    bool on = os_draw_oversampling();

    gOversampleRect = (tRectangle){{
                                       x + get_text_width(section->title, 12.0, eNoCache) + 10.0, y - 1.0
                                   }, {
                                       86.0, 13.0
                                   }
    };
    set_rgb_colour(held_colour(&gOversampleRect, on ? (tRgb){section->colour[0], section->colour[1], section->colour[2]}
                                                                                                                         : (tRgb)TAB_COLOUR));
    (void)render_rectangle(mainArea, gOversampleRect);
    set_rgb_colour(on ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_7);
    render_text(mainArea, (tRectangle){{gOversampleRect.coord.x + 5.0, gOversampleRect.coord.y + 2.0}, {0.0, 9.0}}, "2x Oversample");

    if (on) {
        bool saturating = false;   // as the plug-in decides it: some layer with a sample saturating

        for (int i = 0; i < OS_LAYERS; i++) {
            saturating |= (layer_values(i)[kOsParamSaturate] > 0.5) && have_host() && (gHost->sample(gUser, i) != NULL);
        }

        set_rgb_colour((tRgb)RGB_GREY_7);
        render_text(mainArea, (tRectangle){{gOversampleRect.coord.x + gOversampleRect.size.w + 8.0, y + 1.0}, {0.0, 9.0}},
                    saturating ? "0.5 ms latency" : "no latency - nothing saturating");
    }
}

static bool lit(void * user, uint32_t paramId, const double * values) {
    (void)user;
    return os_param_active(paramId, values);
}

static bool value_text(void * user, uint32_t paramId, const double * values, char * out, size_t len) {
    (void)user;
    os_param_text(paramId, values[paramId], out, len);

    if ((paramId == kOsParamEnd) && have_host() && (gHost->sample(gUser, gLayer) != NULL)) {
        const tOsSample * s    = gHost->sample(gUser, gLayer);
        tOsPlay           play = {
            .end = os_end_fraction(values[kOsParamEnd]), .snap = values[kOsParamSnap] > 0.5, .reverse = values[kOsParamReverse] > 0.5
        };

        os_time_text(os_voices_end_frame(s, &play) / s->rate, out, len);   // notes §12: End as a time
    }
    return true;
}

// notes §1 (SynthLib buttonPress.h): the buttons are armed here and act on the release
static bool press(void * user, tCoord at) {
    (void)user;

    if (within_rectangle(at, draw_button_bounds(gPrevRect))) {
        synthlib_button_press(&gPrevRect);
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gNextRect))) {
        synthlib_button_press(&gNextRect);
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gLoadRect))) {
        synthlib_button_press(&gLoadRect);
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gResetRect))) {
        synthlib_button_press(&gResetRect);
        return true;
    }

    // notes §16: the oversampling button, for the whole instance
    if (within_rectangle(at, gOversampleRect)) {
        synthlib_button_press(&gOversampleRect);
        return true;
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        if (within_rectangle(at, gMuteRect[i])) {
            synthlib_button_press(&gMuteRect[i]);
            return true;
        }

        if (within_rectangle(at, gClearRect[i])) {
            synthlib_button_press(&gClearRect[i]);
            return true;
        }

        if (within_rectangle(at, gTabRect[i])) {
            synthlib_button_press(&gTabRect[i]);
            return true;
        }
    }

    // an audition sounds at the press, as a pad does; the button is only lit while held
    if (within_rectangle(at, draw_button_bounds(gPlayRect))) {
        synthlib_button_press(&gPlayRect);
        os_draw_audition(true);
        return true;
    }

    if (within_rectangle(at, gWaveRect)) {
        os_draw_audition(false);
        return true;
    }
    return false;
}

// A button of OneShot's own acts on the release that lands on it; true when the held one is OneShot's
static bool release(void * user, const void * held, tCoord at) {
    bool ours = (held == &gPrevRect) || (held == &gNextRect) || (held == &gLoadRect) || (held == &gResetRect)
                || (held == &gOversampleRect) || (held == &gPlayRect);

    if (synthlib_button_clicked(held, &gPrevRect, draw_button_bounds(gPrevRect), at)) {
        os_draw_step_sample(-1);
    } else if (synthlib_button_clicked(held, &gNextRect, draw_button_bounds(gNextRect), at)) {
        os_draw_step_sample(1);
    } else if (synthlib_button_clicked(held, &gLoadRect, draw_button_bounds(gLoadRect), at)) {
        os_draw_open_sample();
    } else if (synthlib_button_clicked(held, &gResetRect, draw_button_bounds(gResetRect), at)) {
        os_draw_reset_controls();
    } else if (synthlib_button_clicked(held, &gOversampleRect, gOversampleRect, at)) {
        os_draw_set_oversampling(!os_draw_oversampling());
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        ours |= (held == &gMuteRect[i]) || (held == &gClearRect[i]) || (held == &gTabRect[i]);

        // notes §15: a Mute flips its own layer's, whichever is shown
        if (synthlib_button_clicked(held, &gMuteRect[i], gMuteRect[i], at)) {
            synthlib_panel_ui_edit(user, ((uint32_t)i * OS_LAYER_STRIDE) + kOsParamMute, (layer_values(i)[kOsParamMute] > 0.5) ? 0.0 : 1.0);
        }

        // notes §15: Clear empties its layer, once confirmed
        if (synthlib_button_clicked(held, &gClearRect[i], gClearRect[i], at)) {
            const char * path = have_host() ? gHost->path(gUser, i) : "";

            if (path[0] != '\0') {
                static char message[160];

                gClearing = i;
                snprintf(message, sizeof(message), "Empty layer %d? Its settings stay; Load... fills it again.", i + 1);
                show_confirm("Clear Layer", message, "Clear", on_clear_confirmed);
            }
        }

        // notes §14: a tab shows its layer
        if (synthlib_button_clicked(held, &gTabRect[i], gTabRect[i], at)) {
            select_layer(i);
        }
    }

    return ours;
}

// notes §4: with no popup open, the arrow keys step through the folder and Space plays
static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)user;

    if ((glfwKey == GLFW_KEY_RIGHT) || (glfwKey == GLFW_KEY_DOWN)) {
        os_draw_step_sample(1);
        return true;
    }

    if ((glfwKey == GLFW_KEY_LEFT) || (glfwKey == GLFW_KEY_UP)) {
        os_draw_step_sample(-1);
        return true;
    }

    if ((glfwKey == GLFW_KEY_SPACE) || ((glfwKey == GLFW_KEY_UNKNOWN) && (codepoint == ' '))) {
        os_draw_audition(true);
        return true;
    }
    return false;
}

static void update_tick(void) {
    SYNTHLIB_UPDATE_TICK("OneShot", "chrispurusha/AllAlike");
}

static const tSynthLibPanelUi gPanelUi = {
    .product            = "OneShot",
    .canvasWidth        = OS_CANVAS_W,
    .controlWidth       = CONTROL_W,
    .sectionsTop        = PAGE_Y,
    .dimmedRefusesEdits = true,       // notes §4: greyed does nothing in this mode
    .sections           = gOsSections,
    .menuBar            = gOsMenuBar,
    .tick               = update_tick,
    .hooks              = {
        .drawBefore = draw_before, .drawHeading     = draw_heading, .press = press, .release = release, .key = key,
        .lit        = lit,         .text            = value_text,
    },
};

void os_draw_init(void) {
    static tSynthLibPanelUi ui;

    ui              = gPanelUi;
    ui.sectionCount = gOsSectionCount;   // not a constant expression in another file
    synthlib_panel_ui_init(&ui, FONT_PATH);

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        synthlib_panel_ui_set_steps(id, gOsParams[id].stepCount);
        synthlib_panel_ui_set_default(id, gOsParams[id].defaultNormalized);   // notes §10: a double-click resets
    }

    select_layer(gLayer);
}
