/*
 * TempestAlike - the SEQ page's steps, drawn and edited.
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
// Notes: Docs/code-notes/tpSeqPage.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "midiFileWrite.h"
#include "synthlibDefs.h"
#include "synthlibHold.h"
#include "synthlibPanelUi.h"
#include "tooltip.h"
#include "tpDraw.h"
#include "tpEditor.h"
#include "tpSeqPage.h"
#include "tpSynth.h"
#include "utilsGraphics.h"

#define LEFT        (30.0)
#define LABEL       (96.0)
#define HEAD        (300.0)   // notes §1: below the page's controls
#define BUTTON      (22.0)
#define NUMBERS     (366.0)
#define STEPS       (382.0)
#define STEPS_H     (30.0)
#define LANE        (420.0)
#define LANE_H      (162.0)
#define LANE_ROW    (18.0)

enum {
    eVelocity,
    eDuration,
    eTuning,
    eFx1,
    eShift = eFx1 + TP_FX,
    eReverse,
    eLanes
};

static const struct {
    const char * name;
    int          low, high, rest;
}                        kLanes[eLanes]        = {
    {"Velocity",   1, 127, TSQ_VELOCITY}, {"Duration",   1, 255, TSQ_LENGTH}, {"Tuning",      -TSQ_TUNE, TSQ_TUNE,  0}, {"FX 1",    -64, 63, 0}, {"FX 2", -64, 63, 0},
    {"FX 3",     -64,  63,            0}, {"FX 4",     -64,  63,          0}, {"Time Shift", -TSQ_SHIFT, TSQ_SHIFT, 0}, {"Reverse",   0,  1, 0}
};

enum {
    eStart,
    eRecord,
    eErase,
    eUndo,
    eCopy,
    eClear,
    eActions
};

static const char *const kActions[eActions]    = {"START", "REC", "ERASE", "UNDO", "COPY", "CLEAR"};
static const char *const kActionTips[eActions] = {
    "START / STOP\nStarts and stops the sequencer.",
    "REC\nWrites what you play into the beat. It starts the sequencer if it stands.",
    "ERASE\nWhile the beat runs, takes out the hits as they pass. Standing, it clears the whole beat.",
    "UNDO\nTakes back the last change to the beat.",
    "COPY\nTakes a copy of this beat. The next beat number pressed is where it goes.",
    "CLEAR\nTakes every hit out of this beat."
};
static const char *const kTimeTips[]           = {
    "TIME\nTakes one count off each bar.",
    "TIME\nHow many counts there are in each bar of this beat.",
    "TIME\nAdds one count to each bar.",
    "TIME\nThe length of each count in the bar."
};
static const char *const kLaneTips[eLanes]     = {
    "Velocity\nShows how hard each hit is struck.",
    "Duration\nShows how long the key is held for each hit.",
    "Tuning\nShows how far each hit is tuned up or down.",
    "FX 1\nShows how far each hit is moved by NOTE FX 1.",
    "FX 2\nShows how far each hit is moved by NOTE FX 2.",
    "FX 3\nShows how far each hit is moved by NOTE FX 3.",
    "FX 4\nShows how far each hit is moved by NOTE FX 4.",
    "Time Shift\nShows how far each hit comes before or after its step.",
    "Reverse\nShows which hits play turned round."
};

// shared by every instance in the process: an editor's own standing, not the beat's
static int               gLane, gBar;
static int               gIn                   = TSQ_CELLS; // a bar's cells, in the beat last looked at
static bool              gCopying;
static tTsqBeat          gClip;
static tSlHold           gHold;
static bool              gGrabbed;                   // the lane, by the pointer
static int               gTouched              = -1; // the column whose value shows

static int step_of(uint32_t id) {
    return tp_step(id, synthlib_panel_ui_values());
}

static int beat_now(void) {
    return step_of(kBeat);
}

static tTsqBeat look(void * user) {
    tTpSeq * s = tp_seq(user);
    tTsqBeat b = *tsq_lock(s, beat_now());

    tsq_unlock(s, false);
    gIn = tsq_bar_cells(&b);

    if (gBar >= b.bars) {
        gBar = b.bars - 1;
    }
    return b;
}

// ---- Which hit a column shows - notes §1 ------------------------------------------------------------------------

static int columns_shown(void) {   // the last may be cut short by the bar's end
    return ((tsq_columns(step_of(kQuantize)) * gIn) + TSQ_CELLS - 1) / TSQ_CELLS;
}

static int cell_at(int column, bool * half) {
    int shift;

    return (gBar * gIn) + tsq_cell(tsq_column_tick(step_of(kQuantize), column), half, &shift);
}

static int hit_in(const tTsqBeat * b, int column) {   // the first between this column's place and the next, -1 none
    int columns = tsq_columns(step_of(kQuantize)), wide = (4 * TSQ_TICKS) / columns;
    int from = tsq_column_tick(step_of(kQuantize), column);
    int best = -1;

    for (int c = gBar * gIn; c < (gBar + 1) * gIn; c++) {
        tTsqHit h  = b->hit[c];

        h.shift = 0;
        int     at = tsq_tick(&h, c - (gBar * gIn), 0);

        if ((h.velocity > 0) && (at >= from) && (at < from + wide) && (best < 0)) {
            best = c;
        }
    }

    return best;
}

static int value_of(const tTsqHit * h) {
    switch (gLane) {
        case eVelocity: return h->velocity;

        case eDuration: return h->length;

        case eTuning:   return h->tune;

        case eShift:    return h->shift;

        case eReverse:  return h->touch.reverse ? 1 : 0;

        default:        return h->touch.fx[gLane - eFx1];
    }
}

static void set_value(tTsqHit * h, int v) {
    switch (gLane) {
        case eVelocity: h->velocity               = (uint8_t)v;
            break;

        case eDuration: h->length                 = (uint8_t)v;
            break;

        case eTuning:   h->tune                   = (int8_t)v;
            break;

        case eShift:    h->shift                  = (int8_t)v;
            break;

        case eReverse:  h->touch.reverse          = v > 0;
            break;

        default:        h->touch.fx[gLane - eFx1] = (int8_t)v;
            break;
    }
}

static void value_text(int v, char * out, size_t len) {
    if (gLane == eDuration) {
        snprintf(out, len, "%.2f", v / 24.0);   // quarters
    } else if (gLane == eTuning) {
        snprintf(out, len, (v == 0) ? "%d st" : "%+d st", v);
    } else if (gLane == eReverse) {
        snprintf(out, len, "%s", tpOffOn[v]);
    } else if (gLane == eShift) {
        snprintf(out, len, (v == 0) ? "%d" : "%+d", v);
    } else {
        snprintf(out, len, "%.0f%%", (gLane == eVelocity) ? v / 1.27 : v / 0.64);
    }
}

// ---- Where things are -------------------------------------------------------------------------------------------

static tRectangle action_rect(int i) {
    return tpd_rect(LEFT + (i * 62.0), HEAD, 58.0, BUTTON);
}

static tRectangle beat_rect(int i) {
    return tpd_rect(LEFT + LABEL + (i * 28.0), HEAD + BUTTON + 10.0, 25.0, BUTTON);
}

static tRectangle bars_rect(int i) {
    return tpd_rect(LEFT + LABEL + 526.0 + (i * 28.0), HEAD + BUTTON + 10.0, 25.0, BUTTON);
}

static tRectangle bar_rect(int i) {
    return tpd_rect(LEFT + LABEL + 720.0 + (i * 28.0), HEAD + BUTTON + 10.0, 25.0, BUTTON);
}

static tRectangle clip_rect(void) {
    return tpd_rect(LEFT + (eActions * 62.0) + 16.0, HEAD, 92.0, BUTTON);
}

enum {                    // the time signature: - 7 + 4 8 16
    eTimeLess,
    eTimeTop,
    eTimeMore,
    eTime4,
    eTime8,
    eTime16,
    eTimes
};

static tRectangle time_rect(int i) {
    return tpd_rect(LEFT + LABEL + 526.0 + (i * 28.0) + ((i >= eTime4) ? 14.0 : 0.0), HEAD, 25.0, BUTTON);
}

static double wide(void) {
    return (TP_CANVAS_W - (2.0 * LEFT) - LABEL) / columns_shown();
}

static tRectangle step_rect(int column) {
    return tpd_rect(LEFT + LABEL + (column * wide()), STEPS, wide() - 2.0, STEPS_H);
}

static tRectangle lane_rect(int column) {
    return tpd_rect(LEFT + LABEL + (column * wide()), LANE, wide() - 2.0, LANE_H);
}

static tRectangle name_rect(int lane) {
    return tpd_rect(LEFT, LANE + (lane * LANE_ROW), LABEL - 10.0, LANE_ROW - 2.0);
}

// ---- Drawing - notes §1 -----------------------------------------------------------------------------------------

static void draw_head(void * user, const tTsqBeat * b) {
    tTpSeq * s       = tp_seq(user);
    bool     running = atomic_load(&s->running);
    char     text[8];

    for (int i = 0; i < eActions; i++) {
        bool lit = (i == eStart) ? running : (i == eRecord) ? atomic_load(&s->record) : (i == eErase) ? atomic_load(&s->erase) : (i == eCopy) && gCopying;

        tpd_button(action_rect(i), ((i == eStart) && running) ? "STOP" : kActions[i], lit, (i == eStart) ? TPD_GREEN : (i == eCopy) ? TPD_YELLOW : TPD_RED);
        tooltip_at(action_rect(i), kActionTips[i]);
    }

    tpd_button(clip_rect(), "DRAG MIDI", false, TPD_AMBER);
    tooltip_at(clip_rect(), "DRAG MIDI\nDrag from here to a track in the host to put this beat there as a MIDI clip.");
    tpd_label(time_rect(0).coord.x - 46.0, HEAD, "TIME");

    for (int i = 0; i < eTimes; i++) {
        snprintf(text, sizeof(text), "%d", (i == eTimeTop) ? b->top : 4 << (i - ((i >= eTime4) ? eTime4 : i)));

        if (i == eTimeTop) {
            tpd_centred(time_rect(i), text, 12.0, TPD_AMBER);
        } else {
            tpd_button(time_rect(i), (i == eTimeLess) ? "-" : (i == eTimeMore) ? "+" : text, (i >= eTime4) && (b->unit == 4 << (i - eTime4)), TPD_AMBER);
        }
        tooltip_at(time_rect(i), kTimeTips[(i == eTimeLess) ? 0 : (i == eTimeTop) ? 1 : (i == eTimeMore) ? 2 : 3]);
    }

    tpd_centred(tpd_rect(time_rect(eTimeMore).coord.x + 25.0, HEAD, 17.0, BUTTON), "/", 13.0, (tRgb)RGB_GREY_7);
    tpd_label(LEFT, beat_rect(0).coord.y, gCopying ? "COPY TO" : "BEAT");
    tpd_label(bars_rect(0).coord.x - 46.0, bars_rect(0).coord.y, "BARS");
    tpd_label(bar_rect(0).coord.x - 50.0, bar_rect(0).coord.y, "SHOW");

    for (int i = 0; i < TSQ_BEATS; i++) {
        tpd_button(beat_rect(i), tpBeatNames[i], i == beat_now(), TPD_AMBER);
        tooltip_at(beat_rect(i), gCopying ? "COPY TO\nPuts the copy here, in place of what this beat holds." : "BEAT\nChooses which of the sixteen beats plays and is shown here.");
    }

    for (int i = 0; i < TSQ_BARS; i++) {
        snprintf(text, sizeof(text), "%d", i + 1);
        tpd_button(bars_rect(i), text, i == b->bars - 1, TPD_AMBER);
        tpd_button(bar_rect(i), text, (i == gBar) && (i < b->bars), TPD_YELLOW);
        tooltip_at(bars_rect(i), "BARS\nHow many bars long this beat is.");
        tooltip_at(bar_rect(i), "SHOW\nWhich bar of the beat the steps below show.");
    }
}

static void draw_value(tRectangle r, int v, bool shown) {
    double low = kLanes[gLane].low, span = kLanes[gLane].high - low;
    double zero = (low < 0.0) ? -low / span : 0.0, at = (v - low) / span;
    double top = fmax(at, zero), under = fmin(at, zero);
    char   text[16];

    tpd_slab(tpd_rect(r.coord.x, r.coord.y + (r.size.h * (1.0 - top)) - 1.0, r.size.w, fmax(3.0, r.size.h * (top - under))), TPD_AMBER);

    if (shown || (r.size.w > 38.0)) {
        value_text(v, text, sizeof(text));
        double w = fmax(r.size.w, get_text_width(text, 10.0, eNoCache) + 6.0);

        if (r.size.w < w) {
            tpd_slab(tpd_rect(r.coord.x, r.coord.y + 2.0, w, 14.0), (tRgb){0.05, 0.05, 0.05});
        }
        tpd_centred(tpd_rect(r.coord.x, r.coord.y + 4.0, w, 14.0), text, 10.0, ((top > 0.88) && (r.size.w >= w)) ? (tRgb){0.08, 0.08, 0.08}
                                                                                                                                    : (tRgb){0.95, 0.95, 0.95});
    }
}

void tpsp_draw(void * user) {
    if (synthlib_panel_ui_page() != TP_SEQ_PAGE) {
        return;
    }
    tTpSeq * s       = tp_seq(user);
    tTsqBeat b       = look(user);
    int      quant = step_of(kQuantize), columns = columns_shown(), quarter = tsq_columns(quant) / 4;
    int      now     = atomic_load(&s->shownCell);
    int      playing = ((now >= 0) && (atomic_load(&s->shownBeat) == beat_now()) && (now / gIn == gBar)) ? (now % gIn) * tsq_columns(quant) / TSQ_CELLS : -1;
    char     text[8];

    draw_head(user, &b);
    tpd_label(LEFT, STEPS + 4.0, "STEPS");

    for (int i = 0; i < eLanes; i++) {
        tpd_button(name_rect(i), kLanes[i].name, i == gLane, TPD_AMBER);
        tooltip_at(name_rect(i), kLaneTips[i]);
    }

    for (int c = 0; c < columns; c++) {
        int        cell = hit_in(&b, c);
        tRectangle r = step_rect(c), l = lane_rect(c);
        tRgb       back = ((c / quarter) % 2 == 0) ? (tRgb){
            0.17, 0.17, 0.18
        }
                                                                              : (tRgb){
            0.13, 0.13, 0.14
        };

        if (c % quarter == 0) {
            snprintf(text, sizeof(text), "%d", (c / quarter) + 1);
            tpd_centred(tpd_rect(r.coord.x, NUMBERS, r.size.w, 14.0), text, 11.0, (tRgb){0.8, 0.8, 0.8});
        }
        tpd_slab(r, back);
        tpd_slab(l, back);
        tooltip_at(r, "Step\nClick to put a hit here or take it out.");
        tooltip_at(l, "Value\nDrag up or down to set the value shown, for the hit on this step.");

        if (kLanes[gLane].low < 0) {
            tpd_slab(tpd_rect(l.coord.x, l.coord.y + (l.size.h * kLanes[gLane].high / (double)(kLanes[gLane].high - kLanes[gLane].low)), l.size.w, 1.0), (tRgb){0.3, 0.3, 0.3});
        }

        if (cell >= 0) {
            bool half, placed = cell_at(c, &half) == cell;

            tpd_slab(placed ? r : tpd_rect(r.coord.x + (r.size.w * 0.5), r.coord.y, r.size.w * 0.5, r.size.h), TPD_AMBER);   // half a button: between this grid's steps
            draw_value(l, value_of(&b.hit[cell]), c == gTouched);
        }

        if (c == playing) {
            tpd_slab(tpd_rect(r.coord.x, r.coord.y + r.size.h + 2.0, r.size.w, 3.0), (tRgb){1.0, 1.0, 1.0});
        }
    }
}

// ---- Editing - notes §2 -----------------------------------------------------------------------------------------

static bool inside(tRectangle r, tCoord at) {
    return slhold_inside(r, at);
}

static void change_step(void * user, int cell, int found, bool half) {
    tTpSeq *   s = tp_seq(user);
    tTsqBeat * b = tsq_lock(s, beat_now());

    tsq_keep(s, beat_now());

    if (found >= 0) {
        b->hit[found] = (tTsqHit){
            0
        };
    } else {
        tsq_put(&b->hit[cell], half);
    }
    tsq_unlock(s, true);
}

bool tpsp_step_on(void * user, int step) {
    tTsqBeat b = look(user);

    return (step * 3 < gIn) && (b.hit[(gBar * gIn) + (step * 3)].velocity > 0);
}

int tpsp_step_playing(void * user) {
    tTpSeq * s   = tp_seq(user);
    int      now = atomic_load(&s->shownCell);

    (void)look(user);   // the bar's length
    return ((now >= 0) && (atomic_load(&s->shownBeat) == beat_now()) && (now / gIn == gBar)) ? (now % gIn) / 3 : -1;
}

void tpsp_step_press(void * user, int step) {
    bool on   = tpsp_step_on(user, step);
    int  cell = (gBar * gIn) + (step * 3);

    if (step * 3 < gIn) {
        change_step(user, cell, on ? cell : -1, false);
    }
}

void tpsp_choose_beat(void * user, int beat) {
    if (gCopying) {
        tTpSeq *   s = tp_seq(user);
        tTsqBeat * b = tsq_lock(s, beat);

        tsq_keep(s, beat);
        *b       = gClip;
        gCopying = false;
        tsq_unlock(s, true);
    }
    synthlib_panel_ui_edit(user, kBeat, beat / (double)(TSQ_BEATS - 1));
}

bool tpsp_copying(void) {
    return gCopying;
}

void tpsp_copy(void * user) {
    gCopying = !gCopying;
    gClip    = look(user);
}

void tpsp_play(void * user, bool start) {
    if (!start) {
        atomic_store(&tp_seq(user)->record, false);
        atomic_store(&tp_seq(user)->erase, false);
    }
    atomic_store(&tp_seq(user)->play, start ? 1 : 2);
}

static void clear(void * user) {
    tTpSeq *   s = tp_seq(user);
    tTsqBeat * b = tsq_lock(s, beat_now());

    tsq_keep(s, beat_now());
    tsq_clear(b);
    tsq_unlock(s, true);
}

void tpsp_record(void * user) {   // and starts, if it stands
    tTpSeq * s  = tp_seq(user);
    bool     on = !atomic_load(&s->record);

    if (on) {
        tsq_lock(s, beat_now());
        tsq_keep(s, beat_now());
        tsq_unlock(s, false);
        atomic_store(&s->erase, false);

        if (!atomic_load(&s->running)) {
            atomic_store(&s->play, 1);
        }
    }
    atomic_store(&s->record, on);
}

void tpsp_erase(void * user) {
    tTpSeq * s  = tp_seq(user);
    bool     on = !atomic_load(&s->erase);

    if (!atomic_load(&s->running)) {
        clear(user);
        return;
    }

    if (on) {
        tsq_lock(s, beat_now());
        tsq_keep(s, beat_now());
        tsq_unlock(s, false);
        atomic_store(&s->record, false);
    }
    atomic_store(&s->erase, on);
}

static void act(void * user, int action) {
    switch (action) {
        case eStart:  tpsp_play(user, !atomic_load(&tp_seq(user)->running));
            break;

        case eRecord: tpsp_record(user);
            break;

        case eErase:  tpsp_erase(user);
            break;

        case eUndo:   tsq_undo(tp_seq(user));
            break;

        case eCopy:   tpsp_copy(user);
            break;

        default:      clear(user);
            break;
    }
}

static void set_signature(void * user, int top, int unit, int bars) {
    tTpSeq *   s = tp_seq(user);
    tTsqBeat * b = tsq_lock(s, beat_now());

    tsq_keep(s, beat_now());
    tsq_set_signature(b, top, unit, bars);
    tsq_unlock(s, true);
}

static int top_after(const tTsqBeat * b, int by) {   // the next that fits
    int top = b->top + by;

    return ((top >= 2) && (top <= 64) && (tsq_bars_max(top, b->unit) > 0)) ? top : b->top;
}

static bool press_time(void * user, tCoord at, const tTsqBeat * b) {
    for (int i = 0; i < eTimes; i++) {
        if (!slhold_inside(time_rect(i), at)) {
            continue;
        }

        if ((i != eTimeTop) && slhold_act(&gHold, time_rect(i), at)) {
            if (i == eTimeLess) {
                set_signature(user, top_after(b, -1), b->unit, b->bars);
            } else if (i == eTimeMore) {
                set_signature(user, top_after(b, 1), b->unit, b->bars);
            } else if (tsq_bars_max(b->top, 4 << (i - eTime4)) > 0) {
                set_signature(user, b->top, 4 << (i - eTime4), b->bars);
            }
        }
        return true;
    }

    return false;
}

static bool press_head(void * user, tCoord at) {
    tTsqBeat now = look(user);

    if (press_time(user, at, &now)) {
        return true;
    }

    for (int i = 0; i < eActions; i++) {
        if (inside(action_rect(i), at)) {
            if (slhold_act(&gHold, action_rect(i), at)) {
                act(user, i);
            }
            return true;
        }
    }

    for (int i = 0; i < TSQ_BEATS; i++) {
        if (inside(beat_rect(i), at)) {
            if (slhold_act(&gHold, beat_rect(i), at)) {
                tpsp_choose_beat(user, i);
            }
            return true;
        }
    }

    for (int i = 0; i < TSQ_BARS; i++) {
        if (inside(bars_rect(i), at)) {
            if (slhold_act(&gHold, bars_rect(i), at)) {
                tTsqBeat b = look(user);

                set_signature(user, b.top, b.unit, i + 1);
            }
            return true;
        }

        if (inside(bar_rect(i), at)) {
            if (slhold_act(&gHold, bar_rect(i), at)) {
                gBar = (i < look(user).bars) ? i : gBar;
            }
            return true;
        }
    }

    return inside(clip_rect(), at);   // the drag itself is the view's
}

static void set_from(void * user, tCoord at) {   // the lane's value under the pointer
    int        column = (int)floor((at.x - lane_rect(0).coord.x) / wide());

    if ((column < 0) || (column >= columns_shown())) {
        return;
    }
    tTpSeq *   s      = tp_seq(user);
    double     part   = fmin(1.0, fmax(0.0, 1.0 - ((at.y - LANE) / LANE_H)));
    tTsqBeat * b      = tsq_lock(s, beat_now());
    int        cell   = hit_in(b, column);

    if (cell >= 0) {
        set_value(&b->hit[cell], (int)lround(kLanes[gLane].low + (part * (kLanes[gLane].high - kLanes[gLane].low))));
        gTouched = column;
    }
    tsq_unlock(s, cell >= 0);
}

bool tpsp_press(void * user, tCoord at) {
    if (synthlib_panel_ui_page() != TP_SEQ_PAGE) {
        return false;
    }
    tTsqBeat b = look(user);

    if (press_head(user, at)) {
        return true;
    }

    for (int i = 0; i < eLanes; i++) {
        if (inside(name_rect(i), at)) {
            if (slhold_act(&gHold, name_rect(i), at)) {
                gLane = i;
            }
            return true;
        }
    }

    for (int c = 0; c < columns_shown(); c++) {
        if (inside(step_rect(c), at)) {
            if (slhold_act(&gHold, step_rect(c), at)) {
                bool half;
                int  cell = cell_at(c, &half);

                change_step(user, cell, hit_in(&b, c), half);
            }
            return true;
        }

        if (inside(lane_rect(c), at) && !gHold.acting) {
            tsq_lock(tp_seq(user), beat_now());
            tsq_keep(tp_seq(user), beat_now());
            tsq_unlock(tp_seq(user), false);
            gGrabbed = true;
            set_from(user, at);
            return true;
        }
    }

    return false;
}

bool tpsp_release(void * user, const void * held, tCoord at) {
    tCoord again;

    if (!slhold_release(&gHold, held, at, &again)) {
        return false;
    }
    gHold.acting = true;
    tpsp_press(user, again);
    gHold.acting = false;
    return true;
}

bool tpsp_dragging(void) {
    return gGrabbed;
}

void tpsp_drag_to(void * user, tCoord at) {
    set_from(user, at);
}

void tpsp_let_go(void) {
    gGrabbed = false;
    gTouched = -1;
}

bool tpsp_drag_out(void * user, tCoord at, char * path, size_t len) {
    char name[64];

    if ((synthlib_panel_ui_page() != TP_SEQ_PAGE) || !inside(clip_rect(), at)) {
        return false;
    }
    snprintf(name, sizeof(name), "TempestAlike Beat %d", beat_now() + 1);
    return mfw_temp_path("TempestAlike", name, path, len) && tp_write_clip(user, path, name);
}
