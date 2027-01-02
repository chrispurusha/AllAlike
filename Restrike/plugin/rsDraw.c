/*
 * Restrike - the panel.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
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
// Notes: Docs/code-notes/rsDraw.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "synthlibUpdate.h"
#include "synthlibDefs.h"
#include "synthlibGlobals.h"
#include "synthlibFolder.h"
#include "geometry.h"
#include "synthlibTypes.h"
#include "utilsGraphics.h"
#include "contextMenu.h"
#include "buttonPress.h"
#include "fileBrowser.h"
#include "alertDialog.h"
#include "prefs.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "synthlibUndo.h"
#include "tooltip.h"
#include "samplerSample.h"

#include "rsDraw.h"
#include "rsHelp.h"
#include "rsMenu.h"
#include "rsPlugin.h"

#if defined (_WIN32) || defined (__linux__)
#define FONT_PATH       alike_font_path()
#else
#define FONT_PATH       "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN          (16.0)
#define WIDTH           (RS_CANVAS_W - (2.0 * MARGIN))
#define TOP_Y           (32.0)
#define BUTTON_H        (14.0)
#define GAP             (6.0)
#define PAD_Y           (62.0)
#define PAD_H           (46.0)
#define SOUND_Y         (PAD_Y + PAD_H + 10.0)
#define SOUND_STEP      (20.0)
#define PICTURE_Y       (SOUND_Y + (2.0 * SOUND_STEP) + 4.0)
#define PICTURE_H       (112.0)
#define PAGE_Y          (PICTURE_Y + PICTURE_H + 22.0)
#define NAME_W          (170.0)
#define LOWEST_HZ       (30.0)
#define HIGHEST_HZ      (20000.0)
#define SHOWN_DB        (66.0)
#define LIT_S           (0.16)

#define PAD_COLOUR      {0.22, 0.22, 0.25}
#define PAD_SHOWN       {0.30, 0.42, 0.55}
#define PAD_LIT         {0.95, 0.75, 0.25}
#define DROP_COLOUR     {0.95, 0.80, 0.25}
#define TONE_COLOUR     {1.00, 0.72, 0.30}
#define NOISE_COLOUR    {0.20, 0.36, 0.46}
#define COLOUR_SOUND    {0.95, 0.80, 0.35}
#define COLOUR_PITCH    {0.90, 0.60, 0.30}
#define COLOUR_SHAPE    {0.40, 0.70, 0.90}

// ---- The controls - notes §1 -------------------------------------------------------------------------------------

#define DIAL(id, label)    {id, label, eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}}

static const char *const      kChoke[]    = {"Off", "1", "2", "3", "4"};
static const char *const      kKeys[]     = {"Off", "Pad 1", "Pad 2", "Pad 3", "Pad 4", "Pad 5", "Pad 6", "Pad 7", "Pad 8"};

static const tSynthLibControl kSound[]    = {DIAL(kRsMorph, "Morph"), DIAL(kRsBody, "Body"), DIAL(kRsNoise, "Noise")};
static const tSynthLibControl kPitch[]    = {DIAL(kRsTune, "Tune"), DIAL(kRsBend, "Bend"), DIAL(kRsBendTime, "Time"), DIAL(kRsSpread, "Spread")};
static const tSynthLibControl kShape[]    = {DIAL(kRsDecay, "Decay"), DIAL(kRsNoiseDecay, "Noise Decay"), DIAL(kRsSnap, "Snap"), DIAL(kRsTone, "Tone")};
static const tSynthLibControl kPlay[]     = {
    DIAL(kRsVelocity, "Velocity"), DIAL(kRsHuman,          "Human"),
    {kRsChoke,        "Choke",     eSynthLibControlChoice,        4,0.0, 1.0, NULL, kChoke, {0, 0, 0}}
};
static const tSynthLibControl kOutput[]   = {DIAL(kRsPan, "Pan"), DIAL(kRsLevel, "Level")};
static tSynthLibControl       gWhole[]    = {                                   // notes §1: their ids move with the pad shown
    {RS_GLOBAL_BASE + kRsKeysPad, "Keys", eSynthLibControlChoice, 8, 0.0, 1.0, NULL, kKeys, {0, 0, 0}},
    DIAL(RS_GLOBAL_BASE + kRsVolume, "Volume")
};

#define COUNT(a)    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

static const tSynthLibSection kSections[] = {
    {"SOUND",  COLOUR_SOUND,       kSound,  COUNT(kSound),  false, {0, 0, 0}, NULL},
    {"PITCH",  COLOUR_PITCH,       kPitch,  COUNT(kPitch),  false, {0, 0, 0}, NULL},
    {"SHAPE",  COLOUR_SHAPE,       kShape,  COUNT(kShape),  false, {0, 0, 0}, NULL},
    {"PLAY",   RGB_SECTION_PLAY,   kPlay,   COUNT(kPlay),   true,  {0, 0, 0}, NULL},
    {"OUTPUT", RGB_SECTION_OUTPUT, kOutput, COUNT(kOutput), false, {0, 0, 0}, NULL},
    {"WHOLE",  RGB_SECTION_PLUGIN, gWhole,  COUNT(gWhole),  false, {0, 0, 0}, NULL},
};

// ---- What is shown -----------------------------------------------------------------------------------------------

static void *                 gInst;
static int                    gPad;
static int                    gSide;                  // whose menu or browser is open
static int                    gDrop       = -1;
static tRectangle             gPadRect[RS_PADS], gKitRect, gOpenRect, gSaveRect, gSoundRect[2], gLearnRect[2], gOriginalRect[2], gPicture;
static tRsSlotView            gView[2];
static uint32_t               gHits[RS_PADS];
static double                 gLitUntil[RS_PADS];
static void *                 gHitsOf;
static tRsLearning            gLearning;

static double seconds_now(void) {
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)now.tv_sec + (1e-9 * (double)now.tv_nsec);
}

static uint32_t host_id(uint32_t paramId) {           // a control's, on the pad shown
    return ((uint32_t)gPad * RS_STRIDE) + paramId;
}

static tRectangle rect(double x, double y, double w, double h) {
    return (tRectangle){{
                            x, y
                        }, {
                            w, h
                        }
    };
}

static void text_at(double x, double y, double h, const char * text, tRgb colour) {
    set_rgb_colour(colour);
    render_text(mainArea, rect(x, y, 0.0, h), text);
}

static void fit(char * text, double h, double width) {
    while ((text[0] != '\0') && (get_text_width(text, h, eNoCache) > width)) {
        text[strlen(text) - 1] = '\0';
    }
}

static void button(tRectangle * at, tRectangle where, const char * text, tRgb colour, const char * help) {
    *at = where;
    draw_button(mainArea, *at, text, synthlib_button_held(at) ? synthlib_button_held_colour(colour) : colour);
    tooltip_at(draw_button_bounds(*at), help);
}

static bool over_button(tCoord at, tRectangle r) {
    return (r.size.w > 0.0) && within_rectangle(at, draw_button_bounds(r));
}

// ---- Drawing -----------------------------------------------------------------------------------------------------

static void draw_top(void) {
    char kit[96];

    snprintf(kit, sizeof(kit), "Kit: %s", rs_inst_kit_name(gInst));
    fit(kit, 11.0, NAME_W - 8.0);
    button(&gKitRect, rect(200.0, TOP_Y, NAME_W, BUTTON_H), kit, (tRgb)RGB_GREY_7, "Kit\nChooses a sound and its place for all eight pads at once.");
    button(&gOpenRect, rect(200.0 + NAME_W + GAP, TOP_Y, 76.0, BUTTON_H), "Open Kit...", (tRgb)RGB_GREY_7, "Open Kit\nOpens a kit you have saved.");
    button(&gSaveRect, rect(200.0 + NAME_W + 76.0 + (2.0 * GAP), TOP_Y, 76.0, BUTTON_H), "Save Kit...", (tRgb)RGB_GREY_7,
           "Save Kit\nKeeps all eight pads, their sounds and their controls, as one file.");
    sllv_draw(rs_inst_levels(gInst), "Restrike", RS_CANVAS_W);
}

static void draw_pads(void) {
    static const char *const kNote[RS_PADS] = {"C1", "C#1", "D1", "D#1", "E1", "F1", "F#1", "G1"};
    double                   w              = (WIDTH - ((RS_PADS - 1) * GAP)) / RS_PADS;
    double                   now            = seconds_now();

    for (int i = 0; i < RS_PADS; i++) {
        tRsSlotView a, b;
        char        name[2][RS_NAME], label[32];
        uint32_t    hits  = rs_inst_hits(gInst, i);
        bool        shown = (i == gPad);

        if ((gHitsOf == gInst) && (hits != gHits[i])) {
            gLitUntil[i] = now + LIT_S;
        } else if (gHitsOf != gInst) {
            gLitUntil[i] = 0.0;
        }
        gHits[i]    = hits;
        rs_inst_view(gInst, i, 0, &a);
        rs_inst_view(gInst, i, 1, &b);
        snprintf(name[0], RS_NAME, "%s", (a.kind != eRsNone) ? a.model.name : "empty");
        snprintf(name[1], RS_NAME, "%s", b.model.name);
        fit(name[0], 11.0, w - 12.0);
        fit(name[1], 10.0, w - 12.0);
        gPadRect[i] = rect(MARGIN + (i * (w + GAP)), PAD_Y, w, PAD_H);

        bool        lit   = now < gLitUntil[i];
        tRgb        ink   = lit ? (tRgb)RGB_BLACK : (shown ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7);

        (void)render_panel_shaded(mainArea, gPadRect[i], lit ? (tRgb)PAD_LIT : ((gDrop == i) ? (tRgb)DROP_COLOUR : (shown ? (tRgb)PAD_SHOWN : (tRgb)PAD_COLOUR)));
        snprintf(label, sizeof(label), "%d", i + 1);
        text_at(gPadRect[i].coord.x + 6.0, PAD_Y + 5.0, 10.0, label, ink);
        text_at(gPadRect[i].coord.x + w - 6.0 - get_text_width(kNote[i], 10.0, eNoCache), PAD_Y + 5.0, 10.0, kNote[i], ink);
        text_at(gPadRect[i].coord.x + 6.0, PAD_Y + 18.0, 11.0, name[0], ink);

        if (b.kind != eRsNone) {
            text_at(gPadRect[i].coord.x + 6.0, PAD_Y + 32.0, 10.0, name[1], ink);
        }
        tooltip_at(gPadRect[i], "Pad\nPlays it and shows its controls. A sound file dropped here is learned.");
    }

    gHitsOf = gInst;
}

static void draw_sound(int side) {
    double        y = SOUND_Y + (side * SOUND_STEP), x = MARGIN + 52.0;
    bool          ours = gLearning.on && (gLearning.pad == gPad) && (gLearning.side == side);
    char          name[RS_NAME + 8], about[256] = "";
    tRsSlotView * v    = &gView[side];

    text_at(MARGIN, y + 3.0, 11.0, (side == 0) ? "Sound A" : "Sound B", (tRgb)RGB_GREY_7);
    snprintf(name, sizeof(name), "%s", (v->kind != eRsNone) ? v->model.name : "None");
    fit(name, 11.0, NAME_W - 8.0);
    button(&gSoundRect[side], rect(x, y, NAME_W, BUTTON_H), name, (tRgb)RGB_GREY_7,
           (side == 0) ? "Sound A\nChooses the pad's sound from the ones that come with Restrike." : "Sound B\nChooses a second sound for Morph to go to, or none.");
    x                  += NAME_W + GAP;
    button(&gLearnRect[side], rect(x, y, 108.0, BUTTON_H), ours ? "Stop" : "Learn Sample...", ours ? (tRgb)PAD_LIT : (tRgb)RGB_GREY_7,
           ours ? "Stop\nGives up on this sample and any waiting after it." : "Learn Sample\nTakes a recording of one hit and makes this sound imitate it.");
    x                  += 108.0 + GAP;
    gOriginalRect[side] = rect(0.0, 0.0, 0.0, 0.0);

    if ((v->kind == eRsLearned) && (v->path[0] != '\0') && !ours) {
        button(&gOriginalRect[side], rect(x, y, 104.0, BUTTON_H), "Hear Original", (tRgb)RGB_GREEN_ON, "Hear Original\nPlays the recording this sound was learned from, to compare.");
        x += 104.0 + GAP;
    }

    if (ours) {
        snprintf(about, sizeof(about), "Learning %s: %.0f %%", gLearning.name, 100.0 * gLearning.done);
    } else if (v->kind == eRsLearned) {
        snprintf(about, sizeof(about), "%d tones and noise, %.1f dB from the recording", v->model.modes, (double)v->off);
    } else if (v->kind == eRsFactory) {
        snprintf(about, sizeof(about), (v->model.modes == 0) ? "Noise only" : "%d tones and noise", v->model.modes);
    }
    text_at(x + 4.0, y + 3.0, 11.0, about, (tRgb)RGB_GREY_7);
}

static double x_of(double hz) {
    return gPicture.coord.x + (gPicture.size.w * log(hz / LOWEST_HZ) / log(HIGHEST_HZ / LOWEST_HZ));
}

static double height_of(double db) {
    return gPicture.size.h * fmin(fmax(1.0 + (db / SHOWN_DB), 0.0), 1.0) * 0.94;
}

// notes §2
static void draw_picture(void) {
    static const double kMark[3] = {100.0, 1000.0, 10000.0};
    static const char * kName[3] = {"100 Hz", "1 kHz", "10 kHz"};
    tRsModel            m;
    const double *      now      = synthlib_panel_ui_values();
    double              band[RS_BANDS], floor = gPicture.coord.y + gPicture.size.h, most = -200.0;
    double              tune, spread, body, noise;
    tRsHit              h;
    double              values[kRsPadCount];

    for (int i = 0; i < kRsPadCount; i++) {
        values[i] = now[host_id((uint32_t)i)];
    }

    rs_param_hit(values, &h);
    tune     = pow(2.0, h.tune / 12.0);
    spread   = h.spread;
    body     = 20.0 * log10(fmax(h.body, 1e-6));
    noise    = 20.0 * log10(fmax(h.noise, 1e-6));
    gPicture = rect(MARGIN, PICTURE_Y, WIDTH, PICTURE_H);
    (void)render_screen_shaded(mainArea, gPicture);

    for (int i = 0; i < 3; i++) {
        double x = x_of(kMark[i]);

        set_rgb_colour((tRgb){0.22, 0.24, 0.26});
        render_line(mainArea, (tCoord){x, gPicture.coord.y + 2.0}, (tCoord){x, floor - 2.0}, 1.0);
        text_at(x + 3.0, gPicture.coord.y + 4.0, 9.0, kName[i], (tRgb)RGB_GREY_5);
    }

    if ((gView[0].kind != eRsNone) && (gView[1].kind != eRsNone)) {
        rs_model_morph(&m, &gView[0].model, &gView[1].model, h.morph);
    } else {
        m = (gView[0].kind != eRsNone) ? gView[0].model : gView[1].model;
    }

    for (int b = 0; b < RS_BANDS; b++) {
        double sum = 0.0;
        int    n   = 0;

        for (int p = 0; (p < RS_POINTS) && (rs_point_ms(&m, p) <= 100.0f); p++, n++) {
            sum += pow(10.0, 0.1 * m.noise[p][b]);
        }

        band[b] = (10.0 * log10(fmax(sum / fmax(n, 1), 1e-20))) + noise;
        most    = fmax(most, band[b]);
    }

    for (int k = 0; k < m.modes; k++) {
        most = fmax(most, (20.0 * log10(fmax(m.mode[k].level, 1e-9))) + body);
    }

    set_rgb_colour((tRgb)NOISE_COLOUR);
    render_clip_begin(gPicture);

    for (int b = 0; b < (RS_BANDS - 1); b++) {             // eight steps from each band to the next
        double from = x_of(rs_band_hz(b) * tune), to = x_of(rs_band_hz(b + 1) * tune);

        for (int s = 0; s < 8; s++) {
            double tall = height_of(band[b] + ((band[b + 1] - band[b]) * (s + 0.5) / 8.0) - most);

            render_rectangle(mainArea, rect(from + ((to - from) * s / 8.0), floor - tall, ((to - from) / 8.0) + 0.3, tall));
        }
    }

    for (int k = 0; k < m.modes; k++) {
        double low = m.mode[0].hz, hz;
        double tall  = height_of((20.0 * log10(fmax(m.mode[k].level, 1e-9))) + body - most);
        double shine = fmin(fmax(0.45 + (0.25 * log10(fmax(m.mode[k].ms, 1.0) / 40.0)), 0.25), 1.0);
        tRgb   c     = TONE_COLOUR;

        for (int q = 1; q < m.modes; q++) {
            low = fmin(low, m.mode[q].hz);
        }

        hz = low * tune * (1.0 + (((m.mode[k].hz / low) - 1.0) * spread));

        if ((hz > LOWEST_HZ) && (hz < HIGHEST_HZ) && (tall > 0.5)) {
            set_rgb_colour((tRgb){c.red * shine, c.green * shine, c.blue * shine});
            render_rectangle(mainArea, rect(x_of(hz) - 1.0, floor - tall, 2.0, tall));
        }
    }

    render_clip_end();
    tooltip_at(gPicture, "The sound\nEach line is a ringing tone: taller is louder, brighter rings longer. The noise is behind them. Low is on the left. Click to hear it.");
}

static void draw_before(void * user) {
    char why[640];

    (void)user;

    if (rs_inst_failure(gInst, why, sizeof(why))) {
        static char shown[640];                           // the alert keeps what it is given

        snprintf(shown, sizeof(shown), "%s", why);
        show_alert("Learn Sample", shown);
    }
    rs_inst_learning(gInst, &gLearning);
    draw_top();
    draw_pads();

    for (int side = 0; side < 2; side++) {
        rs_inst_view(gInst, gPad, side, &gView[side]);
        draw_sound(side);
    }

    draw_picture();
}

// ---- Choosing ----------------------------------------------------------------------------------------------------

#define ITEMS    (160)

static void action_sound(int index) {
    rs_inst_factory(gInst, gPad, gSide, (int)gContextMenu.items[index].param - 1);
    rs_inst_strike(gInst, gPad);
}

static void action_kit(int index) {
    rs_inst_kit(gInst, (int)gContextMenu.items[index].param);
}

// notes §3: a list in groups, each a flyout of its own
static void open_groups(tRectangle under, int count, int groups, const char * (*title)(int group), int (*group)(int index), const char * (*name)(int index), const char * none, uint32_t first, void (*action)(int index)) {
    static tMenuItem top[RS_GROUPS + 2], item[ITEMS + RS_GROUPS];
    int              tops = 0, items = 0;

    if (none != NULL) {
        top[tops++] = (tMenuItem){
            none, (tRgb)RGB_GREY_3, action, 0, NULL, 0, 0.0, NULL
        };
    }

    for (int g = 0; g < groups; g++) {
        int from = items;

        for (int i = 0; (i < count) && (items < (ITEMS + g)); i++) {
            if (group(i) == g) {
                item[items++] = (tMenuItem){
                    name(i), (tRgb)RGB_GREY_3, action, (uint32_t)i + first, NULL, 0, 0.0, NULL
                };
            }
        }

        if (items > from) {
            item[items++] = (tMenuItem){
                NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
            };
            top[tops++]   = (tMenuItem){
                title(g), (tRgb)RGB_GREY_3, NULL, 0, &item[from], 0, 0.0, NULL
            };
        }
    }

    top[tops] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(below_rect(under), top, 0, 0.0);
}

static const char * kit_name(int index) {
    return rs_kit(index)->name;
}

static int kit_group(int index) {
    return rs_kit(index)->group;
}

// ---- Files -------------------------------------------------------------------------------------------------------

static const char * own_folder(void) {
    static char folder[RS_PATH];

    (void)synthlib_folder_make("Restrike");
    return synthlib_folder("Restrike", folder, sizeof(folder));
}

static const char * sample_folder(void) {
    static char folder[RS_PATH];

    snprintf(folder, sizeof(folder), "%s", prefs_get_string("sampleFolder", "/Users/Shared"));
    return folder;
}

static void on_sample_folder(const char * path) {
    prefs_set_string("sampleFolder", path);
}

static bool ends_in(const char * name, const char * ext) {
    size_t n = strlen(name), e = strlen(ext);

    return (n > e) && (strcasecmp(name + n - e, ext) == 0);
}

static bool is_kit(const char * name) {
    return ends_in(name, RS_KIT_EXT);
}

static bool is_sound(const char * name) {
    return ends_in(name, RS_SOUND_EXT);
}

static const char * with_ext(const char * path, const char * ext, bool (*has)(const char * name)) {
    static char full[RS_PATH];

    snprintf(full, sizeof(full), "%s%s", path, has(path) ? "" : ext);
    return full;
}

static void on_kit(const char * path) {
    char error[160];

    if ((path != NULL) && !rs_inst_open_kit(gInst, path, error, sizeof(error))) {
        show_alert("Open Kit", (error[10] == 't') ? "That is not a Restrike kit." : "That kit could not be read.");
    }
}

static void on_kit_saved(const char * path) {
    if ((path != NULL) && !rs_inst_save_kit(gInst, with_ext(path, RS_KIT_EXT, is_kit))) {
        show_alert("Save Kit", "The kit could not be written there.");
    }
}

static void on_sound(const char * path) {
    char error[160];

    if (path == NULL) {
        return;
    }

    if (rs_inst_open_sound(gInst, gPad, gSide, path, error, sizeof(error))) {
        rs_inst_strike(gInst, gPad);
    } else {
        show_alert("Open Sound", "That file is not a Restrike sound, or could not be read.");
    }
}

static void on_sound_saved(const char * path) {
    if ((path != NULL) && !rs_inst_save_sound(gInst, gPad, gSide, with_ext(path, RS_SOUND_EXT, is_sound))) {
        show_alert("Save Sound", "The sound could not be written there.");
    }
}

static void on_sample(const char * path) {
    if (path != NULL) {
        rs_inst_learn(gInst, gPad, gSide, path);
    }
}

static void browse(bool ( *filter )(const char * name), const char * (*start)(void), void (*moved)(const char * path)) {
    set_file_browser_filter(filter);
    set_file_browser_start_directory_provider(start);
    set_file_browser_directory_changed_callback(moved);
}

void rs_draw_open_kit(void) {
    browse(is_kit, own_folder, NULL);
    open_file_browser_read(on_kit);
}

void rs_draw_save_kit(void) {
    static char name[RS_NAME + 16];

    snprintf(name, sizeof(name), "%s" RS_KIT_EXT, rs_inst_kit_name(gInst));
    browse(is_kit, own_folder, NULL);
    open_file_browser_write(on_kit_saved, name);
}

void rs_draw_open_sound(void) {                            // the File menu's are for sound A
    gSide = 0;
    browse(is_sound, own_folder, NULL);
    open_file_browser_read(on_sound);
}

void rs_draw_save_sound(void) {
    static char name[RS_NAME + 16];

    gSide = 0;

    if (gView[0].kind == eRsNone) {
        show_alert("Save Sound", "This pad has no sound A to save.");
        return;
    }
    snprintf(name, sizeof(name), "%s" RS_SOUND_EXT, gView[0].model.name);
    browse(is_sound, own_folder, NULL);
    open_file_browser_write(on_sound_saved, name);
}

static void learn(int side) {
    gSide = side;
    browse(sampler_sample_is_audio_file, sample_folder, on_sample_folder);
    open_file_browser_read(on_sample);
}

void rs_draw_learn(void) {
    learn(0);
}

static int pad_at(tCoord at) {
    for (int i = 0; i < RS_PADS; i++) {
        if (within_rectangle(at, gPadRect[i])) {
            return i;
        }
    }

    return -1;
}

static bool drop_over(void * user, double x, double y, bool inside) {
    int pad = pad_at((tCoord){x, y});

    (void)user;
    gDrop = (inside && !synthlib_panel_ui_menu_active()) ? ((pad >= 0) ? pad : gPad) : -1;
    return gDrop >= 0;
}

static bool drop(void * user, double x, double y, const char *const * paths, int count) {
    int pad = pad_at((tCoord){x, y}), taken = 0;

    gDrop = -1;

    if (synthlib_panel_ui_menu_active() || (count < 1)) {
        return false;
    }
    gPad  = (pad >= 0) ? pad : gPad;
    gSide = 0;
    rs_inst_show(user, gPad);

    if (is_kit(paths[0]) || is_sound(paths[0])) {
        synthlib_undo_open(user);
        (is_kit(paths[0]) ? on_kit : on_sound)(paths[0]);
        synthlib_undo_commit(user);
        return true;
    }

    for (int i = 0; (i < count) && ((gPad + taken) < RS_PADS); i++) {
        if (sampler_sample_is_audio_file(paths[i])) {
            rs_inst_learn(user, gPad + taken, 0, paths[i]);
            taken++;
        }
    }

    return taken > 0;
}

// ---- The pointer -------------------------------------------------------------------------------------------------

static bool press(void * user, tCoord at) {
    int          pad   = pad_at(at);

    if (pad < 0) {
        pad = within_rectangle(at, gPicture) ? gPad : -1;
    }

    if (pad >= 0) {                                        // a pad answers at once, as a drum does
        gPad = pad;
        rs_inst_show(user, pad);
        rs_inst_strike(user, pad);
        return true;
    }
    tRectangle * all[] = {&gKitRect, &gOpenRect, &gSaveRect, &gSoundRect[0], &gSoundRect[1], &gLearnRect[0], &gLearnRect[1], &gOriginalRect[0], &gOriginalRect[1]};

    for (uint32_t i = 0; i < COUNT(all); i++) {
        if (over_button(at, *all[i])) {
            synthlib_button_press(all[i]);
            return true;
        }
    }

    return false;
}

static bool clicked(const void * held, tRectangle * r, tCoord at, bool * ours) {
    *ours = *ours || (held == r);
    return synthlib_button_clicked(held, r, draw_button_bounds(*r), at);
}

static bool release(void * user, const void * held, tCoord at) {
    bool ours = false;

    if (clicked(held, &gKitRect, at, &ours)) {
        open_groups(gKitRect, rs_kit_count(), RS_KIT_GROUPS, rs_kit_group_name, kit_group, kit_name, NULL, 0, action_kit);
    } else if (clicked(held, &gOpenRect, at, &ours)) {
        rs_draw_open_kit();
    } else if (clicked(held, &gSaveRect, at, &ours)) {
        rs_draw_save_kit();
    }

    for (int side = 0; side < 2; side++) {
        if (clicked(held, &gSoundRect[side], at, &ours)) {
            gSide = side;
            open_groups(gSoundRect[side], rs_sound_count(), RS_GROUPS, rs_group_name, rs_sound_group, rs_sound_name, "None", 1, action_sound);
        } else if (clicked(held, &gLearnRect[side], at, &ours)) {
            if (gLearning.on && (gLearning.pad == gPad) && (gLearning.side == side)) {
                rs_inst_stop_learning(user);
            } else {
                learn(side);
            }
        } else if (clicked(held, &gOriginalRect[side], at, &ours)) {
            rs_inst_original(user, gView[side].path);
        }
    }

    return ours;
}

static bool key(void * user, int glfwKey, unsigned int codepoint) {
    (void)glfwKey;

    if (codepoint == ' ') {
        rs_inst_strike(user, gPad);
        return true;
    }

    if ((codepoint >= '1') && (codepoint <= '8')) {
        gPad = (int)(codepoint - '1');
        rs_inst_show(user, gPad);
        rs_inst_strike(user, gPad);
        return true;
    }
    return false;
}

static bool value_text(void * user, uint32_t paramId, const double * values, char * out, size_t len) {
    (void)user;
    rs_param_text(host_id(paramId), values[paramId], out, len);
    return true;
}

static bool lit(void * user, uint32_t paramId, const double * values) {
    (void)user;

    if (paramId == kRsMorph) {
        return (gView[0].kind != eRsNone) && (gView[1].kind != eRsNone);
    }
    return (paramId != kRsBendTime) || (fabs(rs_param_plain(kRsBend, values[kRsBend])) > 0.04);
}

static void update_tick(void) {
    SYNTHLIB_UPDATE_TICK("Restrike", "chrispurusha/AllAlike");
}

static const tSynthLibPanelUi gPanelUi = {
    .product      = "Restrike",
    .canvasWidth  = RS_CANVAS_W,
    .sectionsTop  = PAGE_Y,
    .cards        = true,
    .sections     = kSections,
    .sectionCount = COUNT(kSections),
    .menuBar      = gRsMenuBar,
    .tick         = update_tick,
    .help         = kRsHelp,
    .helpCount    = COUNT(kRsHelp),
    .hooks        = {.drawBefore = draw_before, .press = press, .release = release, .key = key, .text = value_text, .lit = lit},
};

static void panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);

    for (uint32_t i = 0; i < kRsPadCount; i++) {
        synthlib_panel_ui_set_steps(i, rs_param_steps(i));
        synthlib_panel_ui_set_default(i, rs_param_default(i));
    }

    for (uint32_t pad = 0; pad < RS_PADS; pad++) {         // notes §1
        for (uint32_t i = 0; i < kRsGlobalCount; i++) {
            uint32_t id = RS_GLOBAL_BASE + i;

            synthlib_panel_ui_set_steps(id - (pad * RS_STRIDE), rs_param_steps(id));
            synthlib_panel_ui_set_default(id - (pad * RS_STRIDE), rs_param_default(id));
        }
    }
}

static void panel_sync(void * user) {
    gInst             = user;
    gPad              = rs_inst_shown(user);

    for (uint32_t i = 0; i < RS_PARAMS; i++) {
        uint32_t id = rs_params()[i].id;

        synthlib_panel_ui_set_value(id, synthlib_plugin_param_value(user, id));
    }

    synthlib_panel_ui_set_param_base((uint32_t)gPad * RS_STRIDE);
    gWhole[0].paramId = RS_GLOBAL_BASE + kRsKeysPad - ((uint32_t)gPad * RS_STRIDE);
    gWhole[1].paramId = RS_GLOBAL_BASE + kRsVolume - ((uint32_t)gPad * RS_STRIDE);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = RS_CANVAS_W,
    .init         = panel_init,
    .sync         = panel_sync,
    .frame        = synthlib_panel_ui_frame,
    .press        = synthlib_panel_ui_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = synthlib_panel_ui_pointer,
    .menuActive   = synthlib_panel_ui_menu_active,
    .dropOver     = drop_over,
    .drop         = drop,
};

void * rs_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    (void)desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
