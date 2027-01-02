/*
 * OneShot - the browser in the panel: a click plays a sound, a double-click or a drag loads it.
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
// Notes: Docs/code-notes/osBrowse.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "osBrowse.h"
#include "osPrefs.h"
#include "sampleFolder.h"
#include "samplerSample.h"

#include "buttonPress.h"
#include "fileBrowser.h"
#include "synthlibDefs.h"
#include "synthlibHost.h"
#include "synthlibPanelUi.h"
#include "synthlibTypes.h"
#include "tooltip.h"
#include "utils.h"
#include "utilsGraphics.h"

#define GL_SILENCE_DEPRECATION    1
#include <GLFW/glfw3.h>

#define MOST_ROWS                 (8192)
#define ROW_H                     (15.0)
#define TEXT_H                    (11.0)
#define PLACES_W                  (150.0)
#define FOLDERS_W                 (230.0)
#define GAP                       (8.0)
#define HEAD_H                    (22.0)
#define BUTTON_H                  (14.0)
#define DRAG_STARTS               (4.0) // units a press moves before it is a drag
#define DOUBLE_CLICK_MS           (400.0)
#define CARD_COLOUR               {0.45, 0.62, 0.78}
#define LIST_COLOUR               {0.07, 0.07, 0.08}
#define CHOSEN_COLOUR             {0.30, 0.42, 0.55}
#define OVER_COLOUR               {0.17, 0.17, 0.20}

typedef struct {
    char *    name;
    long long bytes;
} tRow;

typedef struct {
    tRow *     row;
    int        count;
    int        chosen;
    double     scroll;
    tRectangle area;
} tList;

static char                     gFolder[2048];
static tRow                     gFolderRow[MOST_ROWS], gFileRow[MOST_ROWS];
static tList                    gFolders    = {gFolderRow, 0, -1, 0.0, {{0.0, 0.0}, {0.0, 0.0}}};
static tList                    gFiles      = {gFileRow, 0, -1, 0.0, {{0.0, 0.0}, {0.0, 0.0}}};
static tRectangle               gPlaces, gUp, gStop, gLoad;
static int                      gPlaceCount;
static const tOsBrowseActions * gDo;

static bool                     gHeld;            // a press of ours is down
static tList *                  gBar;             // whose scroll bar it is on
static tCoord                   gPressedAt;
static int                      gDragRow    = -1; // the file pressed
static bool                     gDragging;
static double                   gPressedMs;
static int                      gPressedRow = -1;

// ---- the folder ---------------------------------------------------------------------------------------------

static int compare_rows(const void * a, const void * b) {
    return strcasecmp(((const tRow *)a)->name, ((const tRow *)b)->name);
}

static void empty(tList * list) {
    for (int i = 0; i < list->count; i++) {
        free(list->row[i].name);
    }

    list->count  = 0;
    list->chosen = -1;
    list->scroll = 0.0;
}

static void add(tList * list, const char * name, long long bytes) {
    if (list->count < MOST_ROWS) {
        list->row[list->count] = (tRow){
            strdup(name), bytes
        };
        list->count           += (list->row[list->count].name != NULL) ? 1 : 0;
    }
}

static void path_in_folder(const char * name, char * out, size_t len) {
    size_t used = strlen(gFolder);

    snprintf(out, len, "%s%s%s", gFolder, ((used > 0) && ((gFolder[used - 1] == '/') || (gFolder[used - 1] == '\\'))) ? "" : "/", name);
}

void os_browse_go(const char * folder) {
    struct stat     about;
    struct dirent * entry;
    DIR *           dir = ((folder != NULL) && (folder[0] != '\0')) ? opendir(folder) : NULL;

    if (dir == NULL) {
        return;
    }

    if (folder != gFolder) {
        snprintf(gFolder, sizeof(gFolder), "%s", folder);
    }
    empty(&gFolders);
    empty(&gFiles);

    while ((entry = readdir(dir)) != NULL) {
        char path[4200];

        path_in_folder(entry->d_name, path, sizeof(path));

        if ((entry->d_name[0] == '.') || (stat(path, &about) != 0)) {
            continue;
        }

        if (S_ISDIR(about.st_mode)) {
            add(&gFolders, entry->d_name, 0);
        } else if (sampler_sample_is_audio_file(entry->d_name)) {
            add(&gFiles, entry->d_name, (long long)about.st_size);
        }
    }
    closedir(dir);
    qsort(gFolders.row, (size_t)gFolders.count, sizeof(tRow), compare_rows);
    qsort(gFiles.row, (size_t)gFiles.count, sizeof(tRow), compare_rows);
    os_set_last_folder(gFolder);
    gPlaceCount = file_browser_places();   // not every frame: it looks at the disks
}

void os_browse_choose(const char * path) {
    const char * name = path_last_separator(path);

    for (int i = 0; (name != NULL) && (i < gFiles.count); i++) {
        if (strcmp(gFiles.row[i].name, name + 1) == 0) {
            gFiles.chosen = i;
            gFiles.scroll = fmax(0.0, i - 5.0);
        }
    }
}

static void go_up(void) {
    char   folder[2048];
    char * slash;

    snprintf(folder, sizeof(folder), "%s", gFolder);
    slash                                                                          = path_last_separator(folder);

    if ((slash == NULL) || (slash[1] == '\0')) {
        return;
    }
    slash[((slash == folder) || ((slash > folder) && (slash[-1] == ':'))) ? 1 : 0] = '\0';   // "/" and "C:\" keep theirs
    os_browse_go(folder);
}

// ---- drawing ------------------------------------------------------------------------------------------------

static int rows_shown(const tList * list) {
    return (int)(list->area.size.h / ROW_H);
}

static double most_scroll(const tList * list) {
    return fmax(0.0, (double)(list->count - rows_shown(list)));
}

static tRectangle row_rect(tRectangle area, double row) {
    return (tRectangle){{
                            area.coord.x, area.coord.y + (row * ROW_H)
                        }, {
                            area.size.w, ROW_H
                        }
    };
}

static void text_in(tRectangle row, const char * text, double room, tRgb colour) {
    char fitted[600];

    snprintf(fitted, sizeof(fitted), "%s", text);

    while ((fitted[0] != '\0') && (get_text_width(fitted, TEXT_H, eNoCache) > room)) {
        fitted[strlen(fitted) - 1] = '\0';
    }
    set_rgb_colour(colour);
    render_text(mainArea, (tRectangle){{row.coord.x + 5.0, row.coord.y + 2.0}, {0.0, TEXT_H}}, fitted);
}

static bool overflows(const tList * list) {
    return list->count > rows_shown(list);
}

static void draw_list(tList * list, tRectangle area, tCoord pointer, const char * nothing) {
    double wide = area.size.w - (overflows(list) ? LIST_SCROLLBAR_WIDTH : 0.0);

    list->area   = area;
    list->scroll = fmin(fmax(0.0, list->scroll), most_scroll(list));
    set_rgb_colour((tRgb)LIST_COLOUR);
    render_rectangle(mainArea, area);

    if (list->count == 0) {
        text_in(area, nothing, wide - 10.0, (tRgb)RGB_GREY_5);
    }

    for (int i = 0; (i < rows_shown(list)) && ((i + (int)list->scroll) < list->count); i++) {
        int        at       = i + (int)list->scroll;
        tRectangle row      = row_rect(area, i);
        char       size[32] = "";

        row.size.w = wide;

        if ((at == list->chosen) || (!gDragging && within_rectangle(pointer, row))) {
            set_rgb_colour((at == list->chosen) ? (tRgb)CHOSEN_COLOUR : (tRgb)OVER_COLOUR);
            render_rectangle(mainArea, row);
        }

        if (list == &gFiles) {
            double bytes = (double)list->row[at].bytes;

            snprintf(size, sizeof(size), (bytes < 1.0e6) ? "%.0f KB" : "%.1f MB", (bytes < 1.0e6) ? ceil(bytes / 1000.0) : bytes / 1.0e6);
        }
        double     w        = get_text_width(size, TEXT_H, eNoCache);

        text_in(row, list->row[at].name, wide - w - 24.0, (at == list->chosen) ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7);

        if (size[0] != '\0') {
            set_rgb_colour((at == list->chosen) ? (tRgb)RGB_GREY_7 : (tRgb)RGB_GREY_5);
            render_text(mainArea, (tRectangle){{area.coord.x + wide - w - 8.0, row.coord.y + 2.0}, {0.0, TEXT_H}}, size);
        }
    }

    if (overflows(list)) {
        render_list_scrollbar(area, list->count, rows_shown(list), list->scroll);
    }
}

static void draw_places(tRectangle area, tCoord pointer) {
    gPlaces = area;
    set_rgb_colour((tRgb)LIST_COLOUR);
    render_rectangle(mainArea, area);

    for (int i = 0; (i < gPlaceCount) && (i < (int)(area.size.h / ROW_H)); i++) {
        const char * path  = NULL;
        const char * name  = file_browser_place(i, &path);
        tRectangle   row   = row_rect(area, i);
        bool         shown = (path != NULL) && (strcmp(path, gFolder) == 0);

        if (shown || (!gDragging && (path != NULL) && within_rectangle(pointer, row))) {
            set_rgb_colour(shown ? (tRgb)CHOSEN_COLOUR : (tRgb)OVER_COLOUR);
            render_rectangle(mainArea, row);
        }
        text_in(row, name, area.size.w - 10.0, (path == NULL) ? (tRgb)RGB_GREY_5 : (shown ? (tRgb)RGB_WHITE : (tRgb)RGB_GREY_7));
    }
}

static void draw_button_at(tRectangle * at, double x, double y, double w, const char * text, bool can, tRgb colour) {
    *at = (tRectangle){{
                           x, y
                       }, {
                           w, BUTTON_H
                       }
    };
    draw_button(mainArea, *at, text, synthlib_button_held(at) ? synthlib_button_held_colour(colour) : (can ? colour : (tRgb)RGB_GREY_3));
}

// notes §1
void os_browse_draw(tRectangle area) {
    tCoord       pointer = synthlib_panel_ui_pointed();
    double       top = area.coord.y + HEAD_H, height = floor((area.size.h - HEAD_H - 6.0) / ROW_H) * ROW_H;
    double       x       = area.coord.x + 6.0;
    double       foldersX = x + PLACES_W + GAP, filesX = foldersX + FOLDERS_W + GAP;
    double       filesW  = area.coord.x + area.size.w - 6.0 - filesX;
    bool         playing = gDo->previewing();

    synthlib_panel_ui_draw_card(area, NULL, (tRgb)CARD_COLOUR);

    set_rgb_colour((tRgb)CARD_COLOUR);
    render_text(mainArea, (tRectangle){{x, area.coord.y + 5.0}, {0.0, 12.0}}, "BROWSE");
    draw_places((tRectangle){{x, top}, {PLACES_W, height}}, pointer);
    draw_list(&gFolders, (tRectangle){{foldersX, top}, {FOLDERS_W, height}}, pointer, "No folders in here");
    draw_list(&gFiles, (tRectangle){{filesX, top}, {filesW, height}}, pointer, "No sounds in here");

    draw_button_at(&gUp, foldersX, area.coord.y + 3.0, 30.0, "Up", true, (tRgb)RGB_GREY_7);
    draw_button_at(&gLoad, filesX + filesW - 44.0, area.coord.y + 3.0, 40.0, "Load", gFiles.chosen >= 0, (tRgb)RGB_GREY_7);
    draw_button_at(&gStop, filesX + filesW - 96.0, area.coord.y + 3.0, 40.0, playing ? "Stop" : "Play", playing || (gFiles.chosen >= 0), (tRgb)RGB_GREEN_ON);

    const char * name    = path_last_separator(gFolder);

    text_in((tRectangle){{foldersX + 40.0, area.coord.y + 3.0}, {0.0, 0.0}}, ((name != NULL) && (name[1] != '\0')) ? name + 1 : gFolder, FOLDERS_W - 50.0, (tRgb)RGB_WHITE);
    text_in((tRectangle){{filesX - 5.0, area.coord.y + 3.0}, {0.0, 0.0}},
            gDo->unreadable() ? "That file could not be read" : "Click to play, double-click or drag to a layer to load", filesW - 110.0, (tRgb)RGB_GREY_5);

    tooltip_at(draw_button_bounds(gUp), "Up\nShows the folder this one is in.");
    tooltip_at(draw_button_bounds(gStop), "Play / Stop\nPlays the chosen sound as it is in its file, without the layer's controls. The space bar does the same.");
    tooltip_at(draw_button_bounds(gLoad), "Load\nLoads the chosen sound into the layer shown, as a double-click on it does.");
    tooltip_at(gPlaces, "Places\nYour own folders and the drives connected to this computer.");
    tooltip_at(gFolders.area, "Folders\nThe folders inside the one shown. Click one to open it.");
    tooltip_at(gFiles.area, "Sounds\nClick one to hear it. Double-click to load it into the layer shown, or drag it to any layer's tab.");
}

void os_browse_draw_held(tCoord pointer) {
    if (!gDragging || (gDragRow < 0)) {
        return;
    }
    const char * name = gFiles.row[gDragRow].name;
    double       w    = get_text_width(name, TEXT_H, eNoCache) + 10.0;
    tRectangle   tag  = {{pointer.x + 10.0, pointer.y + 6.0}, {w, ROW_H}};

    set_rgb_colour((tRgb)CHOSEN_COLOUR);
    render_rectangle(mainArea, tag);
    text_in(tag, name, w, (tRgb)RGB_WHITE);
}

// ---- the mouse and the keys ---------------------------------------------------------------------------------

void os_browse_set_actions(const tOsBrowseActions * actions) {
    gDo = actions;
}

static int row_at(const tList * list, tCoord at) {
    int row = (int)((at.y - list->area.coord.y) / ROW_H) + (int)list->scroll;

    return (within_rectangle(at, list->area) && (row < list->count) && (row >= 0)) ? row : -1;
}

static void play_chosen(void) {
    char path[4200];

    if (gFiles.chosen >= 0) {
        path_in_folder(gFiles.row[gFiles.chosen].name, path, sizeof(path));
        gDo->preview(path);
    }
}

static void play_or_stop(void) {
    if (gDo->previewing()) {
        gDo->preview(NULL);
    } else {
        play_chosen();
    }
}

static void load_chosen(void) {
    char path[4200];

    if (gFiles.chosen >= 0) {
        path_in_folder(gFiles.row[gFiles.chosen].name, path, sizeof(path));
        gDo->preview(NULL);
        gDo->load(path);
    }
}

static bool press_bar(tList * list, tCoord at) {
    if (overflows(list) && list_scrollbar_mouse_down(list->area, list->count, rows_shown(list), list->scroll, at)) {
        gBar = list;
        return true;
    }
    return false;
}

static void press_place(tCoord at) {
    int          row  = (int)((at.y - gPlaces.coord.y) / ROW_H);
    const char * path = NULL;

    if (row < gPlaceCount) {
        (void)file_browser_place(row, &path);
        os_browse_go(path);
    }
}

static void press_file(tCoord at) {
    double now   = get_time_ms();
    int    row   = row_at(&gFiles, at);
    bool   twice = (row >= 0) && (row == gPressedRow) && ((now - gPressedMs) < DOUBLE_CLICK_MS);

    gPressedRow   = twice ? -1 : row;
    gPressedMs    = now;
    gFiles.chosen = (row >= 0) ? row : gFiles.chosen;

    if (twice) {
        load_chosen();
    } else if (row >= 0) {
        gDragRow = row;
        play_chosen();
    }
}

bool os_browse_press(tCoord at) {
    tRectangle * button[] = {&gUp, &gStop, &gLoad};

    gHeld      = true;
    gBar       = NULL;
    gDragRow   = -1;
    gDragging  = false;
    gPressedAt = at;

    for (size_t i = 0; i < sizeof(button) / sizeof(button[0]); i++) {
        if (within_rectangle(at, draw_button_bounds(*button[i]))) {
            synthlib_button_press(button[i]);
            return true;
        }
    }

    if (press_bar(&gFolders, at) || press_bar(&gFiles, at)) {
        return true;
    }

    if (within_rectangle(at, gPlaces)) {
        press_place(at);
        return true;
    }

    if (within_rectangle(at, gFolders.area)) {
        int row = row_at(&gFolders, at);

        if (row >= 0) {
            char path[4200];

            path_in_folder(gFolders.row[row].name, path, sizeof(path));
            os_browse_go(path);
            gPressedRow = -1;
        }
        return true;
    }

    if (within_rectangle(at, gFiles.area)) {
        press_file(at);
        return true;
    }
    gHeld = false;
    return false;
}

bool os_browse_held(void) {
    return gHeld;
}

void os_browse_drag_to(tCoord at) {
    if (gBar != NULL) {
        gBar->scroll = list_scrollbar_mouse_drag(at);
    } else if (gDragRow >= 0) {
        gDragging = gDragging || (hypot(at.x - gPressedAt.x, at.y - gPressedAt.y) > DRAG_STARTS);

        if (gDragging) {
            (void)gDo->over(at, gFiles.row[gDragRow].name);
        }
    }
}

void os_browse_release(tCoord at) {
    const void * held = synthlib_button_held(&gUp) ? &gUp : (synthlib_button_held(&gStop) ? &gStop : (synthlib_button_held(&gLoad) ? &gLoad : NULL));

    if (gBar != NULL) {
        list_scrollbar_mouse_up();
    } else if (gDragging) {
        char path[4200];

        path_in_folder(gFiles.row[gDragRow].name, path, sizeof(path));
        bool taken = gDo->over(at, path);

        (void)gDo->over(at, NULL);

        if (taken) {
            gDo->preview(NULL);
            gDo->drop(at, path);
        }
    } else if (synthlib_button_clicked(held, &gUp, draw_button_bounds(gUp), at)) {
        go_up();
    } else if (synthlib_button_clicked(held, &gStop, draw_button_bounds(gStop), at)) {
        play_or_stop();
    } else if (synthlib_button_clicked(held, &gLoad, draw_button_bounds(gLoad), at)) {
        load_chosen();
    }
    gHeld     = false;
    gBar      = NULL;
    gDragRow  = -1;
    gDragging = false;
}

bool os_browse_scroll(tCoord at, double rows) {
    tList * list = within_rectangle(at, gFolders.area) ? &gFolders : (within_rectangle(at, gFiles.area) ? &gFiles : NULL);

    if (list == NULL) {
        return false;
    }
    list->scroll = fmin(fmax(0.0, list->scroll + rows), most_scroll(list));
    return true;
}

static void step(int by) {
    int to = gFiles.chosen + by;

    if ((gFiles.count == 0) || (to < 0) || (to >= gFiles.count)) {
        return;
    }
    gFiles.chosen = to;
    gFiles.scroll = fmin(gFiles.scroll, (double)to);
    gFiles.scroll = fmax(gFiles.scroll, (double)(to - rows_shown(&gFiles) + 1));
    play_chosen();
}

bool os_browse_key(int glfwKey, unsigned int codepoint) {
    if (glfwKey == GLFW_KEY_DOWN) {
        step(1);
    } else if (glfwKey == GLFW_KEY_UP) {
        step(-1);
    } else if ((glfwKey == GLFW_KEY_ENTER) || (glfwKey == GLFW_KEY_KP_ENTER)) {
        load_chosen();
    } else if ((glfwKey == GLFW_KEY_SPACE) || ((glfwKey == GLFW_KEY_UNKNOWN) && (codepoint == ' '))) {
        play_or_stop();
    } else {
        return false;
    }
    return true;
}
