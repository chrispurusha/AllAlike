/*
 * TempestAlike - the main output's distortion and compressor.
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
// Notes: Docs/code-notes/tpListPage.md - "// notes §k" refers there.

#include <stdio.h>

#include "synthlibDefs.h"
#include "synthlibHold.h"
#include "synthlibPanelUi.h"
#include "tooltip.h"
#include "tpDraw.h"
#include "tpEditor.h"
#include "tpListPage.h"
#include "tpSynth.h"

#define LEFT       (30.0)
#define LABEL      (96.0)
#define HEAD       (300.0)   // notes §1: below the page's controls
#define BUTTON     (22.0)
#define EDIT       (334.0)
#define GRID       (376.0)
#define COLUMNS    (20)
#define CELL_H     (32.0)

enum {
    eRecord,
    eInsert,
    eDelete,
    eClear,
    eUndo,
    eStop,
    eLoop,
    eRevert,
    eActions
};

static const struct {
    const char * name;
    double       x, w;
}                        kActions[eActions]    = {
    {"REC LIST", 330.0, 72.0}, {"INSERT", 418.0, 62.0}, {"DELETE", 484.0, 62.0}, {"CLEAR", 550.0, 58.0}, {"UNDO", 612.0, 58.0}, {"STOP", 730.0, 58.0}, {"LOOP TO STEP", 792.0, 100.0}, {"REVERT BEAT FX", 1124.0, 126.0}
};
static const char *const kActionTips[eActions] = {
    "REC LIST\nWrites down the beats you choose while it runs, and for how many bars, as a new list. It starts the sequencer if it stands.",
    "INSERT\nPuts a new step before the one chosen.",
    "DELETE\nTakes the chosen step out of the list.",
    "CLEAR\nEmpties this list.",
    "UNDO\nTakes back the last change to the list. Pressed again, it puts it back.",
    "STOP\nAt the end of the list the sequencer stops.",
    "LOOP TO STEP\nAt the end of the list it goes back to the step chosen now, and on from there.",
    "REVERT BEAT FX\nPuts the WHOLE BEAT knobs back to the middle."
};

// the process's: what the editor shows
static int               gList, gStep;
static tTsqList          gKept;
static int               gKeptList             = -1;
static void *            gKeptOf;
static tSlHold           gHold;

static int step_of(uint32_t id) {
    return tp_step(id, synthlib_panel_ui_values());
}

static tTsqList look(void * user) {
    gList = (step_of(kPlayList) > 0) ? step_of(kPlayList) - 1 : gList;
    tTsqList l = tsq_lock_song(tp_seq(user))->lists[gList];

    tsq_unlock(tp_seq(user), false);
    gStep = (gStep > l.count) ? l.count : ((gStep >= TSQ_STEPS) ? TSQ_STEPS - 1 : gStep);
    return l;
}

// ---- Where things are ------------------------------------------------------------------------------------------

static tRectangle list_rect(int i) {   // 0: Off
    return (i == 0) ? tpd_rect(LEFT + LABEL, HEAD, 40.0, BUTTON) : tpd_rect(LEFT + LABEL + 16.0 + (i * 28.0), HEAD, 25.0, BUTTON);
}

static tRectangle action_rect(int i) {
    return tpd_rect(kActions[i].x, HEAD, kActions[i].w, BUTTON);
}

static tRectangle beat_rect(int i) {
    return tpd_rect(LEFT + LABEL + (i * 28.0), EDIT, 25.0, BUTTON);
}

static tRectangle bars_rect(int i) {   // - 4 +
    return tpd_rect(LEFT + LABEL + 526.0 + (i * 30.0), EDIT, 27.0, BUTTON);
}

static tRectangle step_rect(int i) {
    double w = (TP_CANVAS_W - (2.0 * LEFT)) / COLUMNS;

    return tpd_rect(LEFT + ((i % COLUMNS) * w), GRID + ((i / COLUMNS) * (CELL_H + 4.0)), w - 4.0, CELL_H);
}

// ---- Drawing - notes §1 ----------------------------------------------------------------------------------------

static void draw_step(const tTsqList * l, int i, int playing) {
    tRectangle r = step_rect(i);
    char       text[16];

    if (i > l->count) {
        tpd_slab(r, (tRgb){0.13, 0.13, 0.14});
        return;
    }

    if (i == gStep) {
        tpd_slab(tpd_rect(r.coord.x - 2.0, r.coord.y - 2.0, r.size.w + 4.0, r.size.h + 4.0), TPD_YELLOW);
    }
    tpd_slab(r, (i == playing) ? (tRgb){0.24, 0.42, 0.24}
                                                                                                             : (tRgb){0.19, 0.19, 0.20});

    if (i == l->count) {   // where the next one goes
        tpd_centred(r, "+", 14.0, (tRgb){0.6, 0.6, 0.6});
        return;
    }
    snprintf(text, sizeof(text), "%d", i + 1);
    tpd_centred(tpd_rect(r.coord.x, r.coord.y, 20.0, 13.0), text, 8.0, (tRgb){0.6, 0.6, 0.6});
    snprintf(text, sizeof(text), "%d x%d", l->beat[i] + 1, l->bars[i]);
    tpd_centred(tpd_rect(r.coord.x, r.coord.y + 10.0, r.size.w, 20.0), text, 12.0, (tRgb){0.95, 0.95, 0.95});

    if (i == l->loop) {
        tpd_slab(tpd_rect(r.coord.x + r.size.w - 12.0, r.coord.y + 3.0, 9.0, 5.0), TPD_AMBER);
    }
}

void tplp_draw(void * user) {
    if (synthlib_panel_ui_page() != TP_LIST_PAGE) {
        return;
    }
    tTsqList l       = look(user);
    tTpSeq * s       = tp_seq(user);
    int      playing = (step_of(kPlayList) > 0) ? atomic_load(&s->shownStep) : -1;
    char     text[8];

    tpd_label(LEFT, HEAD, "PLAY LIST");
    tpd_label(LEFT, EDIT, "BEAT");
    tpd_label(bars_rect(0).coord.x - 46.0, EDIT, "BARS");
    tpd_label(kActions[eStop].x - 40.0, HEAD, "END");

    for (int i = 0; i <= TSQ_LISTS; i++) {
        tpd_button(list_rect(i), (i == 0) ? "OFF" : tpListNames[i], i == step_of(kPlayList), TPD_AMBER);
        tooltip_at(list_rect(i), (i == 0) ? "OFF\nPlays the beat chosen, not a list." : "PLAY LIST\nPlays the beats in the order of this list, and shows it here.");
    }

    for (int i = 0; i < eActions; i++) {
        bool lit = (i == eRecord) ? atomic_load(&s->listRecord) : (i == eStop) ? l.loop < 0 : (i == eLoop) && (l.loop >= 0);

        tpd_button(action_rect(i), kActions[i].name, lit, (i == eRecord) ? TPD_RED : TPD_AMBER);
        tooltip_at(action_rect(i), kActionTips[i]);
    }

    for (int i = 0; i < TSQ_BEATS; i++) {
        tpd_button(beat_rect(i), tpBeatNames[i], (gStep < l.count) && (i == l.beat[gStep]), TPD_AMBER);
        tooltip_at(beat_rect(i), "BEAT\nThe beat the chosen step plays. On the + it adds a step.");
    }

    snprintf(text, sizeof(text), "%d", (gStep < l.count) ? l.bars[gStep] : 1);
    tpd_button(bars_rect(0), "-", false, TPD_AMBER);
    tpd_centred(bars_rect(1), text, 12.0, TPD_AMBER);
    tpd_button(bars_rect(2), "+", false, TPD_AMBER);

    for (int i = 0; i < 3; i++) {
        tooltip_at(bars_rect(i), "BARS\nHow many bars the chosen step lasts.");
    }

    for (int i = 0; i < TSQ_STEPS; i++) {
        draw_step(&l, i, playing);

        if (i <= l.count) {
            tooltip_at(step_rect(i), (i < l.count) ? "Step\nA beat and how many bars it plays for. Click to choose it." : "Next step\nClick here, then a beat, to add it to the end of the list.");
        }
    }
}

// ---- Editing - notes §2 ----------------------------------------------------------------------------------------

static tTsqList * begin_change(void * user) {   // with the lock held
    tTsqList * l = &tsq_lock_song(tp_seq(user))->lists[gList];

    gKept     = *l;
    gKeptList = gList;
    gKeptOf   = user;
    return l;
}

static void insert(tTsqList * l, int at, int beat, int bars) {
    if (l->count == TSQ_STEPS) {
        return;
    }

    for (int i = l->count; i > at; i--) {
        l->beat[i] = l->beat[i - 1];
        l->bars[i] = l->bars[i - 1];
    }

    l->beat[at] = (uint8_t)beat;
    l->bars[at] = (uint8_t)bars;
    l->loop    += (l->loop > at) ? 1 : 0;
    l->count++;
}

static void take_out(tTsqList * l, int at) {
    if (at >= l->count) {
        return;
    }
    l->count--;

    for (int i = at; i < l->count; i++) {
        l->beat[i] = l->beat[i + 1];
        l->bars[i] = l->bars[i + 1];
    }

    l->loop -= (l->loop > at) ? 1 : 0;
    l->loop  = (l->loop >= l->count) ? l->count - 1 : l->loop;
}

static void undo(void * user) {
    if ((gKeptList < 0) || (gKeptOf != user)) {
        return;
    }
    tTsqList * l   = &tsq_lock_song(tp_seq(user))->lists[gKeptList];
    tTsqList   was = *l;

    *l    = gKept;
    gKept = was;
    tsq_unlock(tp_seq(user), true);
}

static void record(void * user) {   // and starts, if it stands
    tTpSeq * s  = tp_seq(user);
    bool     on = !atomic_load(&s->listRecord);

    if (on) {
        begin_change(user);
        tsq_unlock(s, false);

        if (step_of(kPlayList) == 0) {
            synthlib_panel_ui_edit(user, kPlayList, (gList + 1) / (double)TSQ_LISTS);
        }
        atomic_store(&s->listRecord, true);

        if (!atomic_load(&s->running)) {
            atomic_store(&s->play, 1);
        }
    } else {
        atomic_store(&s->listRecord, false);
    }
}

static void act(void * user, int action) {
    if (action == eUndo) {
        undo(user);
        return;
    }

    if (action == eRecord) {
        record(user);
        return;
    }

    if (action == eRevert) {
        for (uint32_t i = 0; i < eTpWides; i++) {
            synthlib_panel_ui_edit(user, kWidePitch + i, TP_WIDE_REST / (double)TP_WIDE_TOP);
        }

        return;
    }
    tTsqList * l = begin_change(user);

    switch (action) {
        case eInsert: insert(l, gStep, (gStep < l->count) ? l->beat[gStep] : 0, 1);
            break;

        case eDelete: take_out(l, gStep);
            break;

        case eClear:  l->count = 0;
            break;

        case eStop:   l->loop  = -1;
            break;

        case eLoop:   l->loop  = (gStep < l->count) ? gStep : 0;
            break;

        default:      break;
    }
    tsq_unlock(tp_seq(user), true);
}

static void set_beat(void * user, int beat) {
    tTsqList * l = begin_change(user);

    if (gStep < l->count) {
        l->beat[gStep] = (uint8_t)beat;
    } else {
        insert(l, gStep, beat, 1);
    }
    tsq_unlock(tp_seq(user), true);
}

static void add_bars(void * user, int by) {
    tTsqList * l = begin_change(user);

    if (gStep < l->count) {
        int bars = l->bars[gStep] + by;

        l->bars[gStep] = (uint8_t)((bars < 1) ? 1 : ((bars > TSQ_STEP_BARS) ? TSQ_STEP_BARS : bars));
    }
    tsq_unlock(tp_seq(user), true);
}

static bool hit(tRectangle r, tCoord at, bool * act_now) {
    if (!slhold_inside(r, at)) {
        return false;
    }
    *act_now = slhold_act(&gHold, r, at);
    return true;
}

void tplp_play(void * user) {
    synthlib_panel_ui_edit(user, kPlayList, (step_of(kPlayList) > 0) ? 0.0 : (gList + 1) / (double)TSQ_LISTS);
}

bool tplp_press(void * user, tCoord at) {
    bool     now = false;

    if (synthlib_panel_ui_page() != TP_LIST_PAGE) {
        return false;
    }
    tTsqList l   = look(user);

    for (int i = 0; i <= TSQ_LISTS; i++) {
        if (hit(list_rect(i), at, &now)) {
            if (now) {
                gList = (i > 0) ? i - 1 : gList;
                synthlib_panel_ui_edit(user, kPlayList, i / (double)TSQ_LISTS);
            }
            return true;
        }
    }

    for (int i = 0; i < eActions; i++) {
        if (hit(action_rect(i), at, &now)) {
            if (now) {
                act(user, i);
            }
            return true;
        }
    }

    for (int i = 0; i < TSQ_BEATS; i++) {
        if (hit(beat_rect(i), at, &now)) {
            if (now) {
                set_beat(user, i);
            }
            return true;
        }
    }

    for (int i = 0; i <= 2; i += 2) {
        if (hit(bars_rect(i), at, &now)) {
            if (now) {
                add_bars(user, i - 1);
            }
            return true;
        }
    }

    for (int i = 0; (i <= l.count) && (i < TSQ_STEPS); i++) {
        if (hit(step_rect(i), at, &now)) {
            if (now) {
                gStep = i;
            }
            return true;
        }
    }

    return false;
}

bool tplp_release(void * user, const void * held, tCoord at) {
    tCoord again;

    if (!slhold_release(&gHold, held, at, &again)) {
        return false;
    }
    gHold.acting = true;
    tplp_press(user, again);
    gHold.acting = false;
    return true;
}
