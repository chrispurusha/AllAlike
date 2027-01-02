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
#include <sys/stat.h>

#include "osDraw.h"
#include "osBrowse.h"
#include "sampleFolder.h"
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
#include "synthlibUndo.h"
#include "meterView.h"
#include "tooltip.h"

#include "samplerEnvelope.h"
#include "osHelp.h"
#include "osMenu.h"
#include "osParams.h"
#include "osPrefs.h"
#include "samplerVoice.h"

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>           // the key constants SynthLib's popups speak

#if defined (_WIN32)
#define FONT_PATH              alike_font_path()      // AllAlike's tools/windows/alikeWin.c: Arial from the Windows fonts folder
#elif defined (__linux__)
#define FONT_PATH              alike_font_path()      // tools/linux/alikeLinux.c: Arial, or Liberation Sans
#else
#define FONT_PATH              "/System/Library/Fonts/Supplemental/Arial.ttf"
#endif

#define MARGIN_X               (16.0)
#define TITLE_Y                (30.0)        // below the menu bar
#define BAR_X                  (146.0)
#define BAR_BUTTON_H           (14.0)
#define BAR_GAP                (6.0)
#define STEP_W                 (64.0)        // notes §29: < and > of a preset or a sample, Load, Play / Reset, Auto-play
#define LOAD_W                 (100.0)
#define PLAY_W                 (44.0)
#define AUTO_W                 (64.0)
#define LEVELS_W               (102.0)       // notes §29: as the other Alikes'
#define LEVELS_H               (32.0)
#define LEVELS_Y               (23.0)
#define LEVELS_X               (OS_CANVAS_W - MARGIN_X - LEVELS_W)
#define SCOPE_COLOUR           {0.40, 0.95, 0.60}
#define CLIP_COLOUR            {1.0, 0.15, 0.1}
#define AUTO_COLOUR            {0.95, 0.75, 0.25}
#define TAB_Y                  (60.0)        // notes §14: the layer tabs, under the levels
#define TAB_H                  (18.0)
#define TAB_GAP                (6.0)
#define MUTE_Y                 (TAB_Y + TAB_H + 3.0)      // notes §15: a Mute under each tab
#define MUTE_H                 (13.0)
#define SAMPLE_Y               (MUTE_Y + MUTE_H + 6.0)    // notes §29: the shown layer's sample row
#define WAVE_Y                 (SAMPLE_Y + BAR_BUTTON_H + 8.0)
#define WAVE_H                 (130.0)
#define PAGE_Y                 (WAVE_Y + WAVE_H + 20.0)
#define CONTROL_W              (50.0)      // twelve controls across the first row
#define START_COLOUR           {0.95, 0.80, 0.25}
#define PROTECT_COLOUR         {0.80, 0.55, 0.85}
#define PLAYHEAD_COLOUR        {0.95, 0.95, 0.95}
#define OUTSIDE_COLOUR         {0.07, 0.07, 0.08}    // notes §12: the parts of the view that do not play
#define TAB_COLOUR_TEXT_OFF    {0.40, 0.40, 0.42}
#define MUTE_ON_COLOUR         {0.95, 0.55, 0.25}
#define BODY_ON_COLOUR         {0.55, 0.80, 0.40}   // notes §23: the Body page's colour
#define TAB_COLOUR             {0.22, 0.22, 0.25}
#define TAB_SHOWN_COLOUR       {0.30, 0.42, 0.55}
#define DELAY_COLOUR           {0.20, 0.18, 0.09}                // notes §13: the wait between the note on and Start
#define WAVE_COLUMNS           (512)
#define VIEW_MARGIN            (0.06)                            // notes §12: the sliver shown either side of Start..End
#define NOTE_OFF_AT            (0.5)                             // notes §5: Gate's drawing releases halfway along
#define ENV_SUBSTEPS           (32)                              // envelope steps per waveform column, so a short attack shows
#define GLOBAL_TAB_W           (64.0)                            // notes §21: the Global tab, after the layers'
#define MAX_PRESETS            (4096)
#define BROWSE_W               (56.0)
#define DROP_COLOUR            {0.95, 0.80, 0.25}

static int                      gLayer;
static tRectangle               gTabRect[OS_LAYERS];
static tRectangle               gMuteRect[OS_LAYERS];
static tRectangle               gClearRect[OS_LAYERS];
static tRectangle               gSourceRect[OS_LAYERS]; // osParams notes §12: Sample / Drum / Body
static int                      gSourceLayer;           // the layer whose Source list is open
static tRectangle               gOversampleRect;        // notes §16
static tRectangle               gPhaseRect;             // notes §25
static tRectangle               gWaveFileRect;          // notes §26
static int                      gClearing;              // the layer a Clear is being confirmed for
static bool                     gRecallTab;             // notes §28: the next instance named recalls its tab
static bool                     gGlobal;                // notes §21: the Global tab is shown
static tRectangle               gGlobalRect;
static tRectangle               gPresetPrevRect, gPresetNextRect, gPresetLoadRect;
static char                     gPresetPath[2048]; // notes §22: the shown instance's preset last loaded or saved - a copy of its own
static const tSynthLibSection * gShownSections;
static uint32_t                 gShownCount;

static const tOsSampleHost *    gHost;
static void *                   gUser;
static tRectangle               gPrevRect, gNextRect, gLoadRect, gPlayRect, gAutoRect, gResetRect, gWaveRect, gBrowseRect;
static int                      gDropLayer = -1;   // notes §33: what a file held over the panel would load into

static bool have_host(void);
static bool load(const char * path, bool reportFailure);
static void on_preset_chosen(const char * path);

// notes §14: the panel holds every layer's parameters by host id; a layer's are a stride apart
static const double * layer_values(int layer) {
    return synthlib_panel_ui_values() + ((uint32_t)layer * OS_LAYER_STRIDE);
}

#define gValue    layer_values(gLayer)   // the shown layer's

// notes §1 (SynthLib buttonPress.h): a button is lit while held, and acts on the release
static tRgb held_colour(const void * id, tRgb colour) {
    return synthlib_button_held(id) ? synthlib_button_held_colour(colour) : colour;
}

// notes §24: a button in SynthLib's own face (shaded or flat, as the panel's), filling `outer`; its label at
// the size the button's height calls for, a little in from the left
static void face(const void * id, tRectangle outer, const char * text, tRgb colour, tRgb textColour) {
    tRectangle inner = {
        {outer.coord.x + DRAW_BUTTON_MARGIN, outer.coord.y + DRAW_BUTTON_MARGIN}, {outer.size.w - (2.0 * DRAW_BUTTON_MARGIN), outer.size.h - (2.0 * DRAW_BUTTON_MARGIN)}
    };
    double     h     = (outer.size.h >= TAB_H) ? 11.0 : 9.0;

    draw_button(mainArea, inner, "", held_colour(id, colour));
    set_rgb_colour(textColour);
    render_text(mainArea, (tRectangle){{inner.coord.x + DRAW_BUTTON_MARGIN + 2.0, inner.coord.y + DRAW_BUTTON_MARGIN + ((inner.size.h - h) / 2.0)}, {0.0, h}}, text);
}

int os_draw_layer(void) {
    return gLayer;
}

// osParams notes §12, notes §21: the page for what is shown - a Sample layer's, a Body layer's, or the Global tab's
static void show_sections(void) {
    const double *           v     = layer_values(gLayer);
    bool                     is909 = os_drum_is_909(v);
    const tSynthLibSection * want  = gOsSections;
    uint32_t                 count = gOsSectionCount;

    if (os_draw_browsing()) {   // the browser has the page's place
        want  = gOsGlobalSections;
        count = 0;
    } else if (gGlobal) {
        want  = gOsGlobalSections;
        count = gOsGlobalSectionCount;
    } else if (os_is_body(v)) {
        want  = gOsBodySections;
        count = gOsBodySectionCount;
    } else if (os_is_drum(v)) {   // osParams notes §17
        want  = is909 ? gOsDrum909Sections : gOsDrum808Sections;
        count = is909 ? gOsDrum909SectionCount : gOsDrum808SectionCount;
    } else if (os_is_perc(v)) {
        want  = gOsPercSections;
        count = gOsPercSectionCount;
    }

    if ((want != gShownSections) || (count != gShownCount)) {
        gShownSections = want;
        gShownCount    = count;
        synthlib_panel_ui_set_sections(want, count);
    }
}

// notes §28: show a tab; select_ also stores it in the instance, so a reopened editor or project recalls it
static void show_tab(int tab) {
    gGlobal = (tab >= OS_LAYERS);
    gLayer  = gGlobal ? gLayer : tab;
    synthlib_panel_ui_set_param_base(gGlobal ? 0 : ((uint32_t)gLayer * OS_LAYER_STRIDE));   // Global's controls name their own ids
    show_sections();
}

static void select_tab(int tab) {
    show_tab(tab);

    if ((gHost != NULL) && (gUser != NULL) && (gHost->setTab != NULL)) {
        gHost->setTab(gUser, tab);
    }
}

static void select_layer(int layer) {
    select_tab(layer);
}

static void select_global(void) {
    select_tab(OS_LAYERS);
}

void os_draw_set_mouse(double x, double y) {
    synthlib_panel_ui_pointer(x, y);
    (void)handle_file_browser_mouse_move((tCoord){x, y});
}

void os_draw_set_host(const tOsSampleHost * host) {
    gHost = host;
}

// notes §22: the instance keeps the path, so a project and every instance show their own
static void store_preset_path(void) {
    if ((gHost != NULL) && (gUser != NULL) && (gHost->setPresetPath != NULL)) {
        gHost->setPresetPath(gUser, gPresetPath);
    }
}

void os_draw_set_user(void * user) {
    if ((user != gUser) || gRecallTab) {   // notes §28: an editor opening, or another instance's, shows its own tab
        gUser          = user;
        gRecallTab     = false;
        gPresetPath[0] = '\0';

        if ((gHost != NULL) && (gUser != NULL) && (gHost->presetPath != NULL)) {
            gHost->presetPath(gUser, gPresetPath, sizeof(gPresetPath));
        }
        int tab = ((gHost != NULL) && (gUser != NULL) && (gHost->tab != NULL)) ? gHost->tab(gUser) : 0;

        show_tab(((tab >= 0) && (tab <= OS_LAYERS)) ? tab : 0);
    }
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

bool os_draw_minimum_phase(void) {
    return have_host() && gHost->minimumPhase(gUser);
}

void os_draw_set_minimum_phase(bool on) {
    if (have_host()) {
        gHost->setMinimumPhase(gUser, on);
    }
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

// notes §23: a Source picked from its list
static void on_source_chosen(void * user, int index) {
    synthlib_panel_ui_edit(user, ((uint32_t)gSourceLayer * OS_LAYER_STRIDE) + kOsParamSource, (double)index / gOsParams[kOsParamSource].stepCount);
    select_layer(gSourceLayer);
}

static void on_clear_confirmed(bool confirmed) {
    if (confirmed && have_host()) {
        gHost->clear(gUser, gClearing);
    }
}

// notes §31: the whole instance as new, after asking
static void on_init_confirmed(bool confirmed) {
    if (confirmed && have_host() && (gHost->init != NULL)) {
        gHost->init(gUser);
        char * slash = path_last_separator(gPresetPath);   // named Init, in the same folder, so < Preset / Preset > still step from there

        if (slash != NULL) {
            snprintf(slash + 1, sizeof(gPresetPath) - (size_t)(slash + 1 - gPresetPath), "Init");
            store_preset_path();
        }
        select_layer(0);
    }
}

void os_draw_init_preset(void) {
    show_confirm("Init Preset", "Empty every layer and set every control, the Global tab's too, to its default?", "Init", on_init_confirmed);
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
    char * slash = path_last_separator(folder);

    if (slash != NULL) {
        *slash = '\0';
        os_set_preset_folder(folder);
    }
}

// notes §22: the previous or next preset in the folder of the one last loaded, wrapping; the browser when there is none
static void on_preset_chosen(const char * path);

void os_draw_step_preset(int direction) {
    static char *   names[MAX_PRESETS];
    int             count = 0, at = -1;
    char            folder[2048];
    const char *    slash = path_last_separator(gPresetPath);

    if (slash == NULL) {
        os_draw_load_preset();
        return;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(slash - gPresetPath), gPresetPath);
    DIR *           dir   = opendir(folder);

    if (dir == NULL) {
        os_draw_load_preset();
        return;
    }
    struct dirent * e;
    size_t          ext   = strlen(OS_PRESET_EXTENSION);

    while (((e = readdir(dir)) != NULL) && (count < MAX_PRESETS)) {
        size_t n = strlen(e->d_name);

        if ((e->d_name[0] != '.') && (n > ext) && (strcasecmp(e->d_name + n - ext, OS_PRESET_EXTENSION) == 0)) {
            names[count] = strdup(e->d_name);
            count       += (names[count] != NULL) ? 1 : 0;
        }
    }
    closedir(dir);
    qsort(names, (size_t)count, sizeof(names[0]), path_compare);

    for (int i = 0; i < count; i++) {
        at = (strcmp(names[i], slash + 1) == 0) ? i : at;
    }

    if (count > 0) {
        char path[4200];

        at = (at < 0) ? ((direction > 0) ? 0 : count - 1) : ((((at + direction) % count) + count) % count);
        snprintf(path, sizeof(path), "%s/%s", folder, names[at]);
        on_preset_chosen(path);
    }

    for (int i = 0; i < count; i++) {
        free(names[i]);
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
    snprintf(gPresetPath, sizeof(gPresetPath), "%s", named);
    store_preset_path();

    if (!gHost->savePreset(gUser, named, error, sizeof(error))) {
        snprintf(message, sizeof(message), "%s\n\n%s", path_last_separator(named) ? path_last_separator(named) + 1 : named, error);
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

    if (loaded) {
        snprintf(gPresetPath, sizeof(gPresetPath), "%s", path);
        store_preset_path();

        if (os_audition_on_browse() && (gHost->auditionWhenMade != NULL)) {   // osPlugin notes §21
            gHost->auditionWhenMade(gUser, gLayer);
        }
    }

    if (!loaded || (error[0] != '\0')) {   // read, but a sample it names is missing: say which
        snprintf(message, sizeof(message), "%s\n\n%s", path_last_separator(path) ? path_last_separator(path) + 1 : path, error);
        show_alert("Load Preset", message);
    }
}

// notes §27: the browser lists only what the button can open
static bool preset_file(const char * name) {
    size_t n = strlen(name), e = strlen(OS_PRESET_EXTENSION);

    return (n > e) && (strcasecmp(name + n - e, OS_PRESET_EXTENSION) == 0);
}

void os_draw_save_preset(void) {
    set_file_browser_filter(preset_file);
    set_file_browser_start_directory_provider(preset_start);
    set_file_browser_directory_changed_callback(NULL);
    open_file_browser_write(on_preset_saving, "Preset" OS_PRESET_EXTENSION);
}

void os_draw_load_preset(void) {
    set_file_browser_filter(preset_file);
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
        snprintf(message, sizeof(message), "%s\n\n%s", path_last_separator(path) ? path_last_separator(path) + 1 : path, error);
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
    char *      slash = path_last_separator(folder);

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
    set_file_browser_filter(sampler_sample_is_audio_file);   // notes §27
    set_file_browser_start_directory_provider(browser_start);
    set_file_browser_directory_changed_callback(on_folder_changed);
    open_file_browser_read(on_file_chosen);
}

// notes §2: wraps, and passes over a file that will not load
void os_draw_step_sample(int direction) {
    int  at = sample_folder_place(current_path());
    char path[4200];

    if (sample_folder_count() == 0) {
        os_draw_open_sample();
        return;
    }

    if (at < 0) {
        at = (direction > 0) ? -1 : 0;
    }

    for (int tries = 0; tries < sample_folder_count(); tries++) {
        at = (((at + direction) % sample_folder_count()) + sample_folder_count()) % sample_folder_count();
        sample_folder_file(at, path, sizeof(path));

        if (load(path, false)) {
            return;
        }
    }
}

// ---- the browser in the panel, and files dropped on it - osBrowse notes, notes §33 ---------------------------

bool os_draw_browsing(void) {
    return have_host() && (gHost->browsing != NULL) && gHost->browsing(gUser);
}

static void toggle_browsing(void) {
    bool on = !os_draw_browsing();

    if (!have_host() || (gHost->setBrowsing == NULL)) {
        return;
    }

    if (on) {
        os_browse_go(browser_start());
        os_browse_choose(current_path());
    } else {
        gHost->preview(gUser, NULL);
    }
    gHost->setBrowsing(gUser, on);
}

static void browse_preview(const char * path) {
    if (have_host()) {
        gHost->preview(gUser, path);
    }
}

static bool browse_previewing(void) {
    return have_host() && gHost->previewing(gUser);
}

static bool browse_unreadable(void) {
    return have_host() && gHost->previewFailed(gUser);
}

static void browse_load(const char * path) {
    select_layer(gLayer);   // from the Global tab too
    (void)load(path, true);
}

// A layer's tab, or the row of buttons under it; elsewhere the shown layer
static int layer_under(tCoord at, bool tabsOnly) {
    for (int i = 0; i < OS_LAYERS; i++) {
        tRectangle r = gTabRect[i];

        r.size.h = (MUTE_Y + MUTE_H) - TAB_Y;

        if (within_rectangle(at, r)) {
            return i;
        }
    }

    return (!tabsOnly || ((at.y >= SAMPLE_Y) && (at.y < WAVE_Y + WAVE_H))) ? gLayer : -1;
}

static bool browse_over(tCoord at, const char * path) {
    gDropLayer = (path != NULL) ? layer_under(at, true) : -1;   // back on the list is no drop
    return gDropLayer >= 0;
}

static void browse_drop(tCoord at, const char * path) {
    int layer = layer_under(at, true);

    if (layer >= 0) {
        select_layer(layer);
        (void)load(path, true);
    }
}

static const tOsBrowseActions kBrowse = {
    browse_preview, browse_previewing, browse_unreadable, browse_load, browse_over, browse_drop
};

bool os_draw_drop_over(void * user, double x, double y, bool inside) {
    (void)user;
    gDropLayer = (inside && !synthlib_panel_ui_menu_active()) ? layer_under((tCoord){x, y}, false) : -1;
    return gDropLayer >= 0;
}

// notes §33: one sound into the layer it lands on, several into that one and those after it; a preset or a folder opens
bool os_draw_drop(void * user, double x, double y, const char *const * paths, int count) {
    int         layer = layer_under((tCoord){x, y}, false);

    gDropLayer = -1;

    if (!have_host() || synthlib_panel_ui_menu_active()) {
        return false;
    }

    if (preset_file(paths[0])) {
        on_preset_chosen(paths[0]);
        return true;
    }
    struct stat about;

    if ((stat(paths[0], &about) == 0) && S_ISDIR(about.st_mode)) {
        os_browse_go(paths[0]);

        if (gHost->setBrowsing != NULL) {
            gHost->setBrowsing(gUser, true);
        }
        return true;
    }
    bool        taken = false;

    synthlib_undo_open(user);

    for (int i = 0; (i < count) && ((layer + i) < OS_LAYERS); i++) {
        select_layer(layer + i);
        taken = load(paths[i], true) || taken;
    }

    select_layer(layer);
    synthlib_undo_commit(user);
    return taken;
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
    double width = (OS_CANVAS_W - (2.0 * MARGIN_X) - GLOBAL_TAB_W - (OS_LAYERS * TAB_GAP)) / OS_LAYERS;

    // notes §21: the Global tab
    gGlobalRect = (tRectangle){{
                                   OS_CANVAS_W - MARGIN_X - GLOBAL_TAB_W, TAB_Y
                               }, {
                                   GLOBAL_TAB_W, TAB_H
                               }
    };
    face(&gGlobalRect, gGlobalRect, "Global", gGlobal ? (tRgb)TAB_SHOWN_COLOUR : (tRgb)TAB_COLOUR, gGlobal ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7);
    tooltip_at(gGlobalRect, "Global\nShows what works on every layer together: punch, clipping, tone, saturation and the level of the whole.");

    for (int i = 0; i < OS_LAYERS; i++) {
        const char * path   = have_host() ? gHost->path(gUser, i) : "";
        const char * base   = path_last_separator(path);
        bool         full   = (lround(layer_values(i)[kOsParamLowKey] * 127.0) == 0) && (lround(layer_values(i)[kOsParamHighKey] * 127.0) == 127);
        char         keys[32] = "", low[8], high[8], text[600];

        gTabRect[i] = (tRectangle){{
                                       MARGIN_X + (i * (width + TAB_GAP)), TAB_Y
                                   }, {
                                       width, TAB_H
                                   }
        };
        bool         body   = os_is_made(layer_values(i));   // osParams notes §17, §19: Perc, Drum or Body
        const char * source = gOsSources[lround(layer_values(i)[kOsParamSource] * gOsParams[kOsParamSource].stepCount)];
        bool         shown  = (i == gLayer) && !gGlobal;

        if (!full) {
            os_param_text(kOsParamLowKey, layer_values(i)[kOsParamLowKey], low, sizeof(low));
            os_param_text(kOsParamHighKey, layer_values(i)[kOsParamHighKey], high, sizeof(high));
            snprintf(keys, sizeof(keys), "  %s-%s", low, high);
        }
        bool         filled = body || ((base != NULL) && (base[1] != '\0'));

        snprintf(text, sizeof(text), "%d  %s", i + 1, body ? source : (filled ? base + 1 : "empty"));
        fit_text(text, 11.0, width - 10.0 - get_text_width(keys, 11.0, eNoCache));
        strcat(text, keys);
        face(&gTabRect[i], gTabRect[i], text, shown ? (tRgb)TAB_SHOWN_COLOUR : (tRgb)TAB_COLOUR,
             filled ? (shown ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7) : (tRgb)RGB_GREY_5);
        tooltip_at(gTabRect[i], "Layer\nShows this layer's sound and its controls. A note plays every layer whose keys it falls in, all together.");

        // notes §15: its Mute, lit when muted
        bool         muted  = layer_values(i)[kOsParamMute] > 0.5;

        double       third  = (width - (2.0 * TAB_GAP)) / 3.0;
        bool         empty  = !filled;

        // notes §23: Source, Mute, Clear
        gSourceRect[i] = (tRectangle){{
                                          gTabRect[i].coord.x, MUTE_Y
                                      }, {
                                          third, MUTE_H
                                      }
        };
        gMuteRect[i]   = (tRectangle){{
                                          gTabRect[i].coord.x + third + TAB_GAP, MUTE_Y
                                      }, {
                                          third, MUTE_H
                                      }
        };
        gClearRect[i]  = (tRectangle){{
                                          gTabRect[i].coord.x + (2.0 * (third + TAB_GAP)), MUTE_Y
                                      }, {
                                          third, MUTE_H
                                      }
        };
        face(&gSourceRect[i], gSourceRect[i], source, body ? (tRgb)BODY_ON_COLOUR : (tRgb)TAB_COLOUR,
             body ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_7);
        // notes §29: a small arrow says the button opens a list
        tRectangle r   = gSourceRect[i];
        tCoord     tip = {r.coord.x + r.size.w - 9.0, r.coord.y + 4.0};

        set_rgb_colour(body ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_7);
        render_triangle(mainArea, (tTriangle){tip, {6.0, 0.0}, {3.0, 5.0}});
        face(&gMuteRect[i], gMuteRect[i], muted ? "Muted" : "Mute", muted ? (tRgb)MUTE_ON_COLOUR : (tRgb)TAB_COLOUR,
             muted ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_5);
        face(&gClearRect[i], gClearRect[i], "Clear", (tRgb)TAB_COLOUR, empty ? (tRgb)TAB_COLOUR_TEXT_OFF : (tRgb)RGB_GREY_7);
        tooltip_at(gSourceRect[i], "Source\nWhat the layer plays: a sample from a file, or a percussion sound, a drum machine's kick or a kick body made from its controls.");
        tooltip_at(gMuteRect[i], "Mute\nSilences this layer, and keeps everything it is set to.");
        tooltip_at(gClearRect[i], "Clear\nEmpties this layer, after asking. Its settings stay.");
    }
}

static tRectangle bar_rect(double x, double y, double w) {
    return (tRectangle){{
                            x, y
                        }, {
                            w, BAR_BUTTON_H
                        }
    };
}

// notes §29: the top row - the preset's Prev / Next / Load and name, Play and Auto-play, the levels
static void draw_preset_bar(void) {
    char         preset[600];
    const char * presetBase = path_last_separator(gPresetPath);

    gPresetPrevRect = bar_rect(BAR_X, TITLE_Y + 2.0, STEP_W);
    gPresetNextRect = bar_rect(BAR_X + STEP_W + BAR_GAP, TITLE_Y + 2.0, STEP_W);
    gPresetLoadRect = bar_rect(BAR_X + (2.0 * (STEP_W + BAR_GAP)), TITLE_Y + 2.0, LOAD_W);
    gPlayRect       = bar_rect(LEVELS_X - BAR_GAP - AUTO_W - BAR_GAP - PLAY_W, TITLE_Y + 2.0, PLAY_W);
    gAutoRect       = bar_rect(LEVELS_X - BAR_GAP - AUTO_W, TITLE_Y + 2.0, AUTO_W);
    draw_button(mainArea, gPresetPrevRect, "< Preset", held_colour(&gPresetPrevRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gPresetNextRect, "Preset >", held_colour(&gPresetNextRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gPresetLoadRect, "Load Preset...", held_colour(&gPresetLoadRect, (tRgb)RGB_GREY_7));
    draw_button(mainArea, gPlayRect, "Play", held_colour(&gPlayRect, (tRgb)RGB_GREEN_ON));
    synthlib_panel_ui_fitted_button(gAutoRect, "Auto-play", held_colour(&gAutoRect, os_audition_on_browse() ? (tRgb)AUTO_COLOUR : synthlib_button_off_colour((tRgb)AUTO_COLOUR)),
                                    os_audition_on_browse() ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);

    tooltip_at(draw_button_bounds(gPresetPrevRect), "< Preset\nLoads the preset before this one in its folder.");
    tooltip_at(draw_button_bounds(gPresetNextRect), "Preset >\nLoads the preset after this one in its folder.");
    tooltip_at(draw_button_bounds(gPresetLoadRect), "Load Preset\nChooses a preset: every layer's sound and settings. Save Preset is in the File menu.");
    tooltip_at(draw_button_bounds(gPlayRect), "Play\nPlays every layer together, at the root key of the one shown.");
    tooltip_at(gAutoRect, "Auto-play\nWhile lit, a sample is played as soon as it loads, so a folder can be listened through.");
    snprintf(preset, sizeof(preset), "%s", (presetBase != NULL) ? presetBase + 1 : "No preset");
    char *       dot        = strrchr(preset, '.');

    if ((dot != NULL) && (strcasecmp(dot, OS_PRESET_EXTENSION) == 0)) {
        *dot = '\0';
    }
    double       presetX    = gPresetLoadRect.coord.x + draw_button_bounds(gPresetLoadRect).size.w + 8.0;

    fit_text(preset, 11.0, gPlayRect.coord.x - 10.0 - presetX);
    set_rgb_colour((presetBase != NULL) ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_5);
    render_text(mainArea, (tRectangle){{presetX, TITLE_Y + 4.0}, {0.0, 11.0}}, preset);
    tooltip_at((tRectangle){{presetX, TITLE_Y + 2.0}, {get_text_width(preset, 11.0, eNoCache), BAR_BUTTON_H}}, "The preset last loaded or saved here.");
}

// notes §29: the shown layer's row, under the tabs - its sample's Prev / Next / Load, Reset and name
static void draw_sample_bar(void) {
    char         label[600];
    char         place[32] = "";
    const char * path      = current_path();
    const char * base      = path_last_separator(path);
    int          at        = sample_folder_place(current_path());
    double       x         = BAR_X + (2.0 * (STEP_W + BAR_GAP)) + LOAD_W + BAR_GAP;

    set_rgb_colour((tRgb)RGB_GREY_7);

    gBrowseRect = bar_rect((gGlobal || os_is_made(gValue)) ? BAR_X : x, SAMPLE_Y, BROWSE_W);
    draw_button(mainArea, gBrowseRect, "Browse", held_colour(&gBrowseRect, os_draw_browsing() ? (tRgb)AUTO_COLOUR : (tRgb)RGB_GREY_7));
    tooltip_at(draw_button_bounds(gBrowseRect), "Browse\nShows folders and sounds in place of the controls: click a sound to hear it, double-click it to load it, or drag it to a layer. Click again for the controls.");
    set_rgb_colour((tRgb)RGB_GREY_7);

    if (gGlobal) {   // notes §21: the sample's buttons act on a layer; the Global tab shows none of them
        gPrevRect = gNextRect = gLoadRect = gResetRect = (tRectangle){{
                                                                          0.0, 0.0
                                                                      }, {
                                                                          0.0, 0.0
                                                                      }
        };
        render_text(mainArea, (tRectangle){{MARGIN_X, SAMPLE_Y + 2.0}, {0.0, 11.0}}, "Global");
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{BAR_X + BROWSE_W + (2.0 * BAR_GAP), SAMPLE_Y + 2.0}, {0.0, 11.0}}, "On the sum of every layer, after them");
        return;
    }
    snprintf(label, sizeof(label), "Layer %d", gLayer + 1);
    render_text(mainArea, (tRectangle){{MARGIN_X, SAMPLE_Y + 2.0}, {0.0, 11.0}}, label);
    gResetRect  = bar_rect((os_is_made(gValue) ? BAR_X : x) + BROWSE_W + BAR_GAP, SAMPLE_Y, PLAY_W);  // notes §29: first on a made layer's row
    draw_button(mainArea, gResetRect, "Reset", held_colour(&gResetRect, (tRgb)RGB_GREY_7));
    tooltip_at(draw_button_bounds(gResetRect), "Reset\nPuts this layer's controls back to where they started, after asking. Its sound stays.");

    if (os_is_made(gValue)) {   // notes §29: a made layer has no sample to step or load
        gPrevRect = gNextRect = gLoadRect = (tRectangle){{
                                                             0.0, 0.0
                                                         }, {
                                                             0.0, 0.0
                                                         }
        };
    } else {
        gPrevRect = bar_rect(BAR_X, SAMPLE_Y, STEP_W);
        gNextRect = bar_rect(BAR_X + STEP_W + BAR_GAP, SAMPLE_Y, STEP_W);
        gLoadRect = bar_rect(BAR_X + (2.0 * (STEP_W + BAR_GAP)), SAMPLE_Y, LOAD_W);
        draw_button(mainArea, gPrevRect, "< Sample", held_colour(&gPrevRect, (tRgb)RGB_GREY_7));
        draw_button(mainArea, gNextRect, "Sample >", held_colour(&gNextRect, (tRgb)RGB_GREY_7));
        draw_button(mainArea, gLoadRect, "Load Sample...", held_colour(&gLoadRect, (tRgb)RGB_GREY_7));
        tooltip_at(draw_button_bounds(gPrevRect), "< Sample\nLoads the sample before this one in its folder.");
        tooltip_at(draw_button_bounds(gNextRect), "Sample >\nLoads the sample after this one in its folder.");
        tooltip_at(draw_button_bounds(gLoadRect), "Load Sample\nChooses a sound file for this layer.");
    }
    x = gResetRect.coord.x + draw_button_bounds(gResetRect).size.w + 8.0;
    double room = OS_CANVAS_W - MARGIN_X - x;

    if (os_is_made(gValue)) {                                                                 // osParams notes §12, §17
        bool making = have_host() && (gHost->making != NULL) && gHost->making(gUser, gLayer); // notes §30

        set_rgb_colour(making ? (tRgb)AUTO_COLOUR : (tRgb)RGB_GREY_7);
        snprintf(label, sizeof(label), making ? "%s - rendering to a sample in memory..." : "%s - made from its controls, as a sample in memory",
                 gOsSources[lround(gValue[kOsParamSource] * gOsParams[kOsParamSource].stepCount)]);
        fit_text(label, 11.0, room);
        render_text(mainArea, (tRectangle){{x, SAMPLE_Y + 2.0}, {0.0, 11.0}}, label);
        return;
    }

    if ((base == NULL) || (base[1] == '\0')) {
        set_rgb_colour((tRgb)RGB_GREY_5);
        render_text(mainArea, (tRectangle){{x, SAMPLE_Y + 2.0}, {0.0, 11.0}}, "No sample - Load Sample..., Browse, or drop a sound file here");
        return;
    }

    if (at >= 0) {
        snprintf(place, sizeof(place), "  %d/%d", at + 1, sample_folder_count());
    }
    snprintf(label, sizeof(label), "%s", base + 1);
    fit_text(label, 11.0, room - get_text_width(place, 11.0, eNoCache));
    strcat(label, place);
    set_rgb_colour((tRgb)RGB_WHITE);
    render_text(mainArea, (tRectangle){{x, SAMPLE_Y + 2.0}, {0.0, 11.0}}, label);
}

// notes §29: the CLIP lamp beside the title, and the oscilloscope and meters of what leaves the plug-in
static bool              gClip;
static tSynthLibLevels * gLevels;

void os_draw_set_levels(tSynthLibLevels * levels, bool clip) {
    gLevels = levels;
    gClip   = clip;
}

static void draw_levels(void) {
    synthlib_panel_ui_fitted_button((tRectangle){{MARGIN_X + 92.0, TITLE_Y + 8.5 - (PANEL_CLIP_H / 2.0)}, {PANEL_CLIP_W, PANEL_CLIP_H}}, "CLIP",
                                    gClip ? (tRgb)CLIP_COLOUR : synthlib_button_off_colour((tRgb)CLIP_COLOUR),
                                    gClip ? (tRgb)RGB_BLACK : (tRgb)RGB_PANEL_OFF_TEXT);

    if (gLevels != NULL) {
        synthlib_levels_draw((tRectangle){{LEVELS_X, LEVELS_Y}, {LEVELS_W, LEVELS_H}}, gLevels, (tRgb)SCOPE_COLOUR);
    }
}

// notes §12: the peaks of the frames [from, to) as played, a column each - worked out again only when the view moves
static struct {
    uint32_t serial;
    int64_t  from, to;          // may start before the sample: a long Delay is drawn ahead of it (§13)
    bool     reverse;
    float    lo[WAVE_COLUMNS], hi[WAVE_COLUMNS];
} gView;

static void view_peaks(const tSamplerSample * s, int64_t from, int64_t to, bool reverse) {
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
    const tSamplerSample * s = have_host() ? gHost->sample(gUser, gLayer) : NULL;
    char                   text[600];

    if (gGlobal) {   // notes §21
        gWaveRect = (tRectangle){{
                                     MARGIN_X, WAVE_Y
                                 }, {
                                     OS_CANVAS_W - (2.0 * MARGIN_X), WAVE_H
                                 }
        };
        set_rgb_colour((tRgb){0.12, 0.12, 0.14});
        (void)render_rectangle(mainArea, gWaveRect);
        set_rgb_colour((tRgb)RGB_GREY_7);
        render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 10.0, gWaveRect.coord.y + 12.0}, {0.0, 12.0}},
                    "Global: on every layer together, after each layer's own controls.");
        render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 10.0, gWaveRect.coord.y + 32.0}, {0.0, 11.0}},
                    "Punch shapes the first 18 ms of each note; Clip limits the sum; then the shelf and EQ, then Level.");
        render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 10.0, gWaveRect.coord.y + 50.0}, {0.0, 11.0}},
                    "Anti-alias makes each body at 4x and filters it down; Precision 32-bit rounds its settings to 32-bit floats, 64-bit keeps them whole.");
        return;
    }
    gWaveRect = (tRectangle){{
                                 MARGIN_X, WAVE_Y
                             }, {
                                 OS_CANVAS_W - (2.0 * MARGIN_X), WAVE_H
                             }
    };
    set_rgb_colour((tRgb){0.12, 0.12, 0.14});
    (void)render_rectangle(mainArea, gWaveRect);

    double       mid      = gWaveRect.coord.y + (WAVE_H / 2.0);
    double       half     = (WAVE_H / 2.0) - 4.0;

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
    bool         reverse  = gValue[kOsParamReverse] > 0.5;
    tSamplerPlay play     = {
        .start = os_start_time(gValue[kOsParamStart]), .end     = os_end_fraction(gValue[kOsParamEnd]),
        .snap  = gValue[kOsParamSnap] > 0.5,           .reverse = reverse
    };
    uint32_t     start    = sampler_voices_start_frame(s, &play);
    uint32_t     end      = sampler_voices_end_frame(s, &play);
    bool         silent   = (end <= start);
    uint32_t     span     = silent ? s->frames : (end - start);
    int64_t      margin   = (int64_t)(span * VIEW_MARGIN);
    // notes §13: the Delay in the sample's frames - real time, so shorter by the Stretch multiple (Sync not counted)
    double       wait     = os_delay_time(gValue[kOsParamDelay]) * s->rate / os_stretch_multiple(gValue[kOsParamStretch]);
    int64_t      noteOn   = (int64_t)start - (int64_t)llround(wait);
    int64_t      from     = silent ? 0 : (((int64_t)start > margin) ? (int64_t)start - margin : 0);
    int64_t      to       = silent ? s->frames : (((int64_t)end + margin < (int64_t)s->frames) ? (int64_t)end + margin : s->frames);
    bool         delayed  = !silent && (wait > 0.0);

    if (delayed && (noteOn - (margin / 2) < from)) {
        from = noteOn - (margin / 2);   // the note-on line in view, with a little before it
    }
    to = (to <= from) ? from + 1 : to;
    view_peaks(s, from, to, reverse);
    double       perFrame = gWaveRect.size.w / (double)(to - from);
    double       xStart   = gWaveRect.coord.x + ((double)((int64_t)start - from) * perFrame);
    double       xEnd     = gWaveRect.coord.x + ((double)((int64_t)end - from) * perFrame);
    double       xNoteOn  = gWaveRect.coord.x + ((double)(noteOn - from) * perFrame);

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
    tSamplerEnvShape shape    = os_env_shape(gValue);
    tSamplerEnv      env;
    double           level[WAVE_COLUMNS];
    double           column   = (double)(to - from) / WAVE_COLUMNS;    // frames a column
    double           dt       = column / s->rate / ENV_SUBSTEPS;
    bool             gate     = os_is_gate(gValue);
    double           noteOff  = (double)start + (NOTE_OFF_AT * (double)span);
    bool             released = false;

    sampler_env_start(&env);

    for (int i = 0; i < WAVE_COLUMNS; i++) {
        double at   = (double)from + ((i + 0.5) * column);
        double peak = 0.0;

        if (silent || (at < (double)start) || (at >= (double)end)) {
            level[i] = 0.0;
            continue;
        }

        if (gate && !released && (at >= noteOff)) {
            sampler_env_release(&env);
            released = true;
        }

        for (int k = 0; k < ENV_SUBSTEPS; k++) {
            peak = fmax(peak, sampler_env_step(&env, &shape, dt));
        }

        level[i] = peak;
    }

    // notes §19: drawn at Normalise's gain, with the gain and the most there is written in the corner
    double norm = sampler_normalise_gain(s, gValue[kOsParamNormalise]);
    double most = sampler_normalise_gain(s, 1.0);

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
        tSamplerPlay snapped = {.protect = os_protect_time(gValue[kOsParamProtect]), .protectSnap = gValue[kOsParamProtectSnap] > 0.5, .reverse = reverse};
        double       protect = (double)sampler_voices_protect_frame(s, &snapped); // notes §9: snapped as the copy is built

        if ((protect >= (double)from) && (protect <= (double)to)) {
            wave_marker(gWaveRect.coord.x + ((protect - (double)from) * perFrame), (tRgb)PROTECT_COLOUR, 1.0);
        }
    }
    double playhead = (gHost->playhead != NULL) ? gHost->playhead(gUser, gLayer) : -1.0;   // notes §32

    if ((playhead >= (double)from) && (playhead <= (double)to)) {
        double x = gWaveRect.coord.x + ((playhead - (double)from) * perFrame);

        set_rgb_colour((tRgb)PLAYHEAD_COLOUR);
        render_line(mainArea, (tCoord){x, gWaveRect.coord.y}, (tCoord){x, gWaveRect.coord.y + WAVE_H}, 1.5);
    }
    snprintf(text, sizeof(text), "%.3f s   %.0f Hz   %s", s->frames / s->rate, s->rate, (s->channels == 2) ? "stereo" : "mono");

    if ((from != 0) || (to < (int64_t)s->frames)) {
        size_t used = strlen(text);

        snprintf(text + used, sizeof(text) - used, "   showing %.3f - %.3f s", from / s->rate, to / s->rate);
    }
    set_rgb_colour((tRgb)RGB_GREY_7);
    render_text(mainArea, (tRectangle){{gWaveRect.coord.x + 6.0, gWaveRect.coord.y + 4.0}, {0.0, 10.0}}, text);
    tooltip_at(gWaveRect, "Waveform\nA click plays this layer alone. Yellow lines are Start and End, purple is the end of the protected part, green is the envelope.");
}


// ---- OneShot's part of the panel: SynthLib's hooks (synthlibPanelUi notes §7) ------------------------------

static void draw_before(void * user) {
    (void)user;
    show_sections();                                                            // a layer's Source may have changed
    gWaveFileRect = (tRectangle){{
                                     0.0, 0.0
                                 }, {
                                     0.0, 0.0
                                 }
    };                                                      // drawn again only where the WAVE heading is
    draw_preset_bar();
    draw_levels();
    draw_tabs();
    draw_sample_bar();
    draw_waveform();

    if (os_draw_browsing()) {
        os_browse_draw((tRectangle){{MARGIN_X - 6.0, PAGE_Y - 12.0}, {OS_CANVAS_W - (2.0 * (MARGIN_X - 6.0)), OS_CANVAS_H - PAGE_Y + 4.0}});
    }

    if (!gGlobal && have_host() && (gHost->making != NULL) && gHost->making(gUser, gLayer)) {   // notes §30
        const char * text = "Rendering...";
        double       w    = get_text_width(text, 12.0, eNoCache);

        set_rgb_colour((tRgb)AUTO_COLOUR);
        render_text(mainArea, (tRectangle){{(OS_CANVAS_W - w) / 2.0, WAVE_Y + (WAVE_H / 2.0) - 20.0}, {0.0, 12.0}}, text);
    }
}

static void outline(tRectangle r, tRgb colour) {
    double x = r.coord.x, y = r.coord.y, w = r.size.w, h = r.size.h;

    set_rgb_colour(colour);
    render_line(mainArea, (tCoord){x, y}, (tCoord){x + w, y}, 2.0);
    render_line(mainArea, (tCoord){x, y + h}, (tCoord){x + w, y + h}, 2.0);
    render_line(mainArea, (tCoord){x, y}, (tCoord){x, y + h}, 2.0);
    render_line(mainArea, (tCoord){x + w, y}, (tCoord){x + w, y + h}, 2.0);
}

// notes §33: where a file held over the panel would go
static void draw_after(void * user) {
    (void)user;

    if (gDropLayer >= 0) {
        outline(gTabRect[gDropLayer], (tRgb)DROP_COLOUR);

        if ((gDropLayer == gLayer) && !gGlobal) {
            outline(gWaveRect, (tRgb)DROP_COLOUR);
        }
    }

    if (os_draw_browsing()) {
        os_browse_draw_held(synthlib_panel_ui_pointed());
    }
}

// notes §26: a Body layer's Drive wave, chosen in the file browser
static void on_wave_chosen(const char * path) {
    char error[512] = "";

    if ((path != NULL) && (path[0] != '\0') && have_host() && !gHost->loadWave(gUser, gLayer, path, error, sizeof(error))) {
        show_alert("Wave", error);
    }
}

static void draw_wave_heading(const tSynthLibSection * section, double x, double y) {
    const char * path = have_host() ? gHost->wavePath(gUser, gLayer) : "";
    const char * base = path_last_separator(path);
    char         name[600];

    gWaveFileRect = (tRectangle){{
                                     x + get_text_width(section->title, 12.0, eNoCache) + 10.0, y - 1.0
                                 }, {
                                     48.0, 13.0
                                 }
    };
    face(&gWaveFileRect, gWaveFileRect, "Wave...", (tRgb)TAB_COLOUR, (tRgb)RGB_GREY_7);
    tooltip_at(gWaveFileRect, "Wave\nChooses a sound file of one cycle, which Drive mixes in when Mode is Wave.");
    snprintf(name, sizeof(name), "%s", (base != NULL) ? base + 1 : ((path[0] != '\0') ? path : "no wave: Wave mixes a sine"));
    fit_text(name, 9.0, 150.0);
    set_rgb_colour((path[0] != '\0') ? (tRgb)RGB_GREY_7 : (tRgb)RGB_GREY_5);
    render_text(mainArea, (tRectangle){{gWaveFileRect.coord.x + gWaveFileRect.size.w + 6.0, y + 1.0}, {0.0, 9.0}}, name);
}

// notes §16: oversampling - the instance's, so a button on the heading rather than a control of the layer
static void draw_heading(void * user, const tSynthLibSection * section, double x, double y) {
    (void)user;

    if ((strcmp(section->title, "WAVE") == 0) && !gGlobal) {
        draw_wave_heading(section, x, y);
        return;
    }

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
    face(&gOversampleRect, gOversampleRect, "2x Oversample", on ? (tRgb){section->colour[0], section->colour[1], section->colour[2]}
                                                                                                                                     : (tRgb)TAB_COLOUR,
         on ? (tRgb)RGB_BLACK : (tRgb)RGB_GREY_7);
    tooltip_at(gOversampleRect, "2x Oversample\nMakes the saturation cleaner, with fewer harsh tones at the top, for a little more work. It acts on every layer.");

    gPhaseRect      = (tRectangle){{
                                       0.0, 0.0
                                   }, {
                                       0.0, 0.0
                                   }
    };

    if (on) {
        bool minimum    = os_draw_minimum_phase();
        bool saturating = false;   // as the plug-in decides it: some layer with a sample saturating

        for (int i = 0; i < OS_LAYERS; i++) {
            saturating |= (layer_values(i)[kOsParamSaturate] > 0.5) && have_host() && (gHost->sample(gUser, i) != NULL);
        }

        // notes §25: Linear or Min Phase, flipped by a click
        gPhaseRect = (tRectangle){{
                                      gOversampleRect.coord.x + gOversampleRect.size.w + 6.0, y - 1.0
                                  }, {
                                      62.0, 13.0
                                  }
        };
        face(&gPhaseRect, gPhaseRect, minimum ? "Min Phase" : "Linear", (tRgb){section->colour[0], section->colour[1], section->colour[2]},
             (tRgb)RGB_BLACK);
        tooltip_at(gPhaseRect, "Linear / Min Phase\nLinear keeps the sound exact and is half a millisecond late, which the host makes up. Min Phase is not late, but shifts the very top slightly.");
        set_rgb_colour((tRgb)RGB_GREY_7);
        render_text(mainArea, (tRectangle){{gPhaseRect.coord.x + gPhaseRect.size.w + 8.0, y + 1.0}, {0.0, 9.0}},
                    minimum ? "no latency" : (saturating ? "0.5 ms latency" : "no latency - nothing saturating"));
    }
}

// osDrum notes §8: BOARD - lit while every part is at the board's value; a click puts them back there
#define BOARD_H    (14.0)

static tRectangle board_rect(double x, double w, tRectangle dial) {
    return (tRectangle){{
                            x + 2.0, dial.coord.y + ((dial.size.h - BOARD_H) / 2.0)
                        }, {
                            w - 10.0, BOARD_H
                        }
    };
}

static void draw_control(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tRgb colour) {
    uint32_t first = c->paramId - OS_DRUM_BOARD;
    bool     board = true;

    (void)user;

    for (uint32_t id = first; id < first + eOsKickParts; id++) {
        board = board && (fabs(layer_values(gLayer)[id] - gOsParams[id].defaultNormalized) < 1e-4);
    }

    synthlib_panel_ui_fitted_button(board_rect(x, w, dial), "BOARD", board ? colour : synthlib_button_off_colour(colour), (tRgb)RGB_BLACK);
}

static bool release_control(void * user, const tSynthLibControl * c, double x, double w, tRectangle dial, tCoord at) {
    uint32_t first = c->paramId - OS_DRUM_BOARD;

    if (!within_rectangle(at, board_rect(x, w, dial))) {
        return false;
    }

    for (uint32_t id = first; id < first + eOsKickParts; id++) {
        synthlib_panel_ui_edit(user, ((uint32_t)gLayer * OS_LAYER_STRIDE) + id, gOsParams[id].defaultNormalized);
    }

    return true;
}

static bool lit(void * user, uint32_t paramId, const double * values) {
    (void)user;

    if ((paramId >= OS_GLOBAL_BASE) && (paramId < OS_GLOBAL_BASE + kOsGlobalCount)) {   // notes §21
        return os_global_active(paramId - OS_GLOBAL_BASE, values + OS_GLOBAL_BASE);
    }
    return (paramId >= kOsParamCount) || os_param_active(paramId, values);
}

static bool value_text(void * user, uint32_t paramId, const double * values, char * out, size_t len) {
    (void)user;

    if ((paramId >= OS_GLOBAL_BASE) && (paramId < OS_GLOBAL_BASE + kOsGlobalCount)) {   // notes §21
        os_global_text(paramId - OS_GLOBAL_BASE, values[paramId], out, len);
        return true;
    }

    if (paramId >= kOsParamCount) {   // the BOARD button's
        return false;
    }
    os_param_text(paramId, values[paramId], out, len);

    if ((paramId == kOsParamEnd) && have_host() && (gHost->sample(gUser, gLayer) != NULL)) {
        const tSamplerSample * s    = gHost->sample(gUser, gLayer);
        tSamplerPlay           play = {
            .end = os_end_fraction(values[kOsParamEnd]), .snap = values[kOsParamSnap] > 0.5, .reverse = values[kOsParamReverse] > 0.5
        };

        os_time_text(sampler_voices_end_frame(s, &play) / s->rate, out, len);   // notes §12: End as a time
    }
    return true;
}

// notes §1 (SynthLib buttonPress.h): the buttons are armed here and act on the release
static bool press(void * user, tCoord at) {
    (void)user;

    if (within_rectangle(at, draw_button_bounds(gBrowseRect))) {
        synthlib_button_press(&gBrowseRect);
        return true;
    }

    if (os_draw_browsing() && (at.y > WAVE_Y + WAVE_H)) {   // the controls are not there
        (void)os_browse_press(at);
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gPrevRect))) {
        synthlib_button_press_repeating(&gPrevRect);   // SynthLib buttonPress.h notes §4
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gNextRect))) {
        synthlib_button_press_repeating(&gNextRect);   // SynthLib buttonPress.h notes §4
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

    if (within_rectangle(at, draw_button_bounds(gPresetPrevRect))) {
        synthlib_button_press_repeating(&gPresetPrevRect);   // SynthLib buttonPress.h notes §4
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gPresetLoadRect))) {
        synthlib_button_press(&gPresetLoadRect);
        return true;
    }

    if (within_rectangle(at, draw_button_bounds(gPresetNextRect))) {
        synthlib_button_press_repeating(&gPresetNextRect);   // SynthLib buttonPress.h notes §4
        return true;
    }

    if (within_rectangle(at, gGlobalRect)) {
        synthlib_button_press(&gGlobalRect);
        return true;
    }

    // notes §16: the oversampling button, for the whole instance
    if (within_rectangle(at, gOversampleRect)) {
        synthlib_button_press(&gOversampleRect);
        return true;
    }

    if (within_rectangle(at, gPhaseRect)) {
        synthlib_button_press(&gPhaseRect);
        return true;
    }

    if (within_rectangle(at, gWaveFileRect)) {
        synthlib_button_press(&gWaveFileRect);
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

        if (within_rectangle(at, gSourceRect[i])) {
            synthlib_button_press(&gSourceRect[i]);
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

    if (within_rectangle(at, gAutoRect)) {   // notes §29: Play on Load, as the Controls menu's
        synthlib_button_press(&gAutoRect);
        return true;
    }

    if (within_rectangle(at, gWaveRect) && !gGlobal) {
        os_draw_audition(false);
        return true;
    }
    return false;
}

// A button of OneShot's own acts on the release that lands on it; true when the held one is OneShot's
static bool release(void * user, const void * held, tCoord at) {
    bool ours = (held == &gPrevRect) || (held == &gNextRect) || (held == &gLoadRect) || (held == &gResetRect)
                || (held == &gOversampleRect) || (held == &gPhaseRect) || (held == &gWaveFileRect) || (held == &gPlayRect) || (held == &gAutoRect) || (held == &gPresetPrevRect) || (held == &gPresetNextRect) || (held == &gPresetLoadRect)
                || (held == &gGlobalRect) || (held == &gBrowseRect);

    if (synthlib_button_clicked(held, &gBrowseRect, draw_button_bounds(gBrowseRect), at)) {
        toggle_browsing();
        return true;
    }

    if (synthlib_button_clicked(held, &gPresetPrevRect, draw_button_bounds(gPresetPrevRect), at)) {
        os_draw_step_preset(-1);
    } else if (synthlib_button_clicked(held, &gPresetNextRect, draw_button_bounds(gPresetNextRect), at)) {
        os_draw_step_preset(1);
    } else if (synthlib_button_clicked(held, &gPresetLoadRect, draw_button_bounds(gPresetLoadRect), at)) {
        os_draw_load_preset();
    } else if (synthlib_button_clicked(held, &gGlobalRect, gGlobalRect, at)) {
        select_global();
    } else if (synthlib_button_clicked(held, &gAutoRect, gAutoRect, at)) {
        os_set_audition_on_browse(!os_audition_on_browse());
    }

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
    } else if (synthlib_button_clicked(held, &gPhaseRect, gPhaseRect, at)) {
        os_draw_set_minimum_phase(!os_draw_minimum_phase());
    } else if (synthlib_button_clicked(held, &gWaveFileRect, gWaveFileRect, at)) {
        set_file_browser_filter(sampler_sample_is_audio_file);
        set_file_browser_start_directory_provider(browser_start);
        set_file_browser_directory_changed_callback(NULL);
        open_file_browser_read(on_wave_chosen);
    }

    for (int i = 0; i < OS_LAYERS; i++) {
        ours |= (held == &gMuteRect[i]) || (held == &gClearRect[i]) || (held == &gTabRect[i]) || (held == &gSourceRect[i]);

        // notes §23: Source opens its own layer's list - Sample, Perc, Drum or Body - and shows that layer
        if (synthlib_button_clicked(held, &gSourceRect[i], gSourceRect[i], at)) {
            gSourceLayer = i;
            select_layer(i);
            synthlib_panel_ui_open_menu(gSourceRect[i], gOsSources, OS_SOURCES, 1, 0.0, on_source_chosen, at);
        }

        // notes §15: a Mute flips its own layer's, whichever is shown
        if (synthlib_button_clicked(held, &gMuteRect[i], gMuteRect[i], at)) {
            synthlib_panel_ui_edit(user, ((uint32_t)i * OS_LAYER_STRIDE) + kOsParamMute, (layer_values(i)[kOsParamMute] > 0.5) ? 0.0 : 1.0);
        }

        // notes §15: Clear empties its layer, once confirmed
        if (synthlib_button_clicked(held, &gClearRect[i], gClearRect[i], at)) {
            const char * path = have_host() ? gHost->path(gUser, i) : "";

            if ((path[0] != '\0') || os_is_made(layer_values(i))) {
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

    if (os_draw_browsing() && os_browse_key(glfwKey, codepoint)) {
        return true;
    }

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
    .cards              = true,
    .dimmedRefusesEdits = true,                                // notes §4: greyed does nothing in this mode
    .sections           = gOsSections,
    .menuBar            = gOsMenuBar,
    .tick               = update_tick,
    .help               = kOsHelp,
    .helpCount          = sizeof(kOsHelp) / sizeof(kOsHelp[0]),
    .hooks              = {
        .drawAfter   = draw_after,
        .drawBefore  = draw_before, .drawHeading                                      = draw_heading,    .press    = press, .release = release, .key = key,
        .lit         = lit,         .text                                             = value_text,
        .drawControl = draw_control, .releaseControl                                  = release_control,
    },
};

void os_draw_init(void) {
    static tSynthLibPanelUi ui;

    os_browse_set_actions(&kBrowse);
    ui              = gPanelUi;
    ui.sectionCount = gOsSectionCount; // not a constant expression in another file
    synthlib_panel_ui_init(&ui, FONT_PATH);
    gShownSections  = ui.sections;     // a reopened editor starts on these, whatever the last one showed
    gRecallTab      = true;

    for (uint32_t id = 0; id < kOsParamCount; id++) {
        synthlib_panel_ui_set_steps(id, gOsParams[id].stepCount);
        synthlib_panel_ui_set_default(id, gOsParams[id].defaultNormalized);   // notes §10: a double-click resets
    }

    for (uint32_t i = 0; i < kOsGlobalCount; i++) {
        synthlib_panel_ui_set_steps(OS_GLOBAL_BASE + i, gOsGlobals[i].stepCount);
        synthlib_panel_ui_set_default(OS_GLOBAL_BASE + i, gOsGlobals[i].defaultNormalized);
    }

    show_tab(gGlobal ? OS_LAYERS : gLayer);   // shown only: the instance is not named yet (notes §28)
}
