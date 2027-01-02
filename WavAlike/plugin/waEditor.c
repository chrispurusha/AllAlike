/*
 * WavAlike - the editor: its pages, its preset bar and its menus.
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
// Notes: Docs/code-notes/waEditor.md - "// notes §k" refers there.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "synthlibDefs.h"
#include "synthlibVersion.h"
#include "alertDialog.h"
#include "buttonPress.h"
#include "contextMenu.h"
#include "fileBrowser.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "synthlibPresetBar.h"
#include "tooltip.h"
#include "waFrontPanel.h"
#include "waHelp.h"
#include "waLibrary.h"
#include "waPlugin.h"

#define FONT_PATH    "/System/Library/Fonts/Supplemental/Arial.ttf"
#define COUNT(a)                                    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

#define DIAL(id, label)                             {id, label, eSynthLibControlDial, 1, 0.0, 1.0, "%.0f", NULL, {0, 0, 0}}
#define PICK(id, label, top)                        {id, label, eSynthLibControlChoice, top, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define SECTION(title, colour, controls, newRow)    {title, colour, controls, COUNT(controls), newRow, {0, 0, 0}, NULL}

#define C_OSC       {0.90, 0.60, 0.30}
#define C_FILTER    {0.40, 0.70, 0.85}
#define C_ENV       {0.55, 0.80, 0.45}
#define C_MOD       {0.75, 0.55, 0.90}
#define C_EFFECT    {0.95, 0.50, 0.40}
#define C_PLAY      {0.80, 0.75, 0.45}

// ---- The pages - notes §1 --------------------------------------------------------------------------------------

static const tSynthLibControl      kOsc1[]     = {PICK(kOsc1Wave, "Wave", 5), PICK(kOsc1Table, "Table", 61), PICK(kOsc1Fm, "FM", 36), PICK(kOsc1Misc, "Misc", 6), PICK(kOsc1Sync, "Sync", 1), DIAL(kOsc1Shape, "Shape")};
static const tSynthLibControl      kOscMod[]   = {PICK(kOscModType, "Type", 2), DIAL(kOscModAmount, "Amount")};
static const tSynthLibControl      kOsc2[]     = {
    PICK(kOsc2Wave,  "Wave",                5), PICK(kOsc2Inst, "Sample",          199), PICK(kOsc2Swave, "S.Wave", 21), PICK(kOsc2Fm, "FM", 36), PICK(kOsc2Skip, "Skip Attack", 1),
    DIAL(kOsc2Shape, "Shape"), DIAL(kOsc2Decay, "Decay"),       DIAL(kOsc2Semi, "Semi"), DIAL(kOsc2Fine,  "Fine"),
};
static const tSynthLibControl      kMix[]      = {DIAL(kOscMix, "Mix")};
static const tSynthLibControl      kPlaying[]  = {PICK(kMono, "Mono", 2), DIAL(kGlide, "Glide"), PICK(kVibrato, "Vibrato", 5), PICK(kOctave, "Octave", 4), PICK(kChord, "Chord", 1)};
static const tSynthLibSection      kOscPage[]  = {
    SECTION("OSC 1",   C_OSC,  kOsc1,    false), SECTION("OSC MOD", C_MOD, kOscMod, false), SECTION("OSC 2", C_OSC, kOsc2, true), SECTION("OSC MIX", C_OSC, kMix, false),
    SECTION("PLAYING", C_PLAY, kPlaying, true),
};
static const tSynthLibControl      kFilter[]   = {
    PICK(kFiltType, "Type", 5), PICK(kFiltSlope, "Slope", 1), DIAL(kFreq, "Freq"), DIAL(kRes, "Res/Vocal"), PICK(kFiltTrack, "KB Track", 3), DIAL(kEnvAmount, "Env Amt"), PICK(kFiltVel, "Velocity", 1),
};
static const tSynthLibControl      kFiltEnv[]  = {DIAL(kFiltAttack, "Attack"), DIAL(kFiltDecay, "Decay"), DIAL(kFiltSustain, "Sustain"), DIAL(kFiltRelease, "Release")};
static const tSynthLibControl      kAmpEnv[]   = {DIAL(kAmpAttack, "Attack"), DIAL(kAmpDecay, "Decay"), DIAL(kAmpSustain, "Sustain"), DIAL(kAmpRelease, "Release")};
static const tSynthLibControl      kSlotOut[]  = {DIAL(kLevel, "Level")};
static const tSynthLibSection      kFiltPage[] = {
    SECTION("FILTER", C_FILTER, kFilter, false), SECTION("FILTER ENVELOPE", C_ENV, kFiltEnv, true), SECTION("AMP ENVELOPE", C_ENV, kAmpEnv, true), SECTION("SLOT OUT", RGB_SECTION_OUTPUT, kSlotOut, false),
};
static const tSynthLibControl      kLfo1[]     = {DIAL(kLfo1Rate, "Rate"), PICK(kLfo1Wave, "Wave", 4), PICK(kLfo1Dest, "Dest", 6), DIAL(kLfo1Amount, "Amount"), PICK(kLfo1Poly, "Poly", 1)};
static const tSynthLibControl      kLfo2[]     = {DIAL(kLfo2Rate, "Rate"), PICK(kLfo2Wave, "Wave", 4), PICK(kLfo2Dest, "Dest", 6), DIAL(kLfo2Amount, "Amount"), PICK(kLfo2Single, "Single", 1)};
static const tSynthLibControl      kModEnv[]   = {DIAL(kModAttack, "Attack"), DIAL(kModDecay, "Dec/Rel"), PICK(kModAr, "AR", 1), PICK(kModDest, "Dest", 6), DIAL(kModAmount, "Amount")};
static const tSynthLibSection      kModPage[]  = {SECTION("LFO 1", C_MOD, kLfo1, false), SECTION("LFO 2", C_MOD, kLfo2, true), SECTION("MOD ENVELOPE", C_ENV, kModEnv, true)};
static const tSynthLibControl      kEq[]       = {DIAL(kTreble, "Treble"), DIAL(kBass, "Bass")};
static const tSynthLibControl      kChorusOf[] = {PICK(kChorus, "Chorus", 3)};
static const tSynthLibControl      kAmp[]      = {PICK(kAmpOn, "On", 1), DIAL(kDrive, "Drive")};
static const tSynthLibControl      kDelay[]    = {PICK(kDelayOn, "On", 1), DIAL(kDelayTempo, "Tempo"), PICK(kDelayFeedback, "Feedback", 3), PICK(kDelayStereo, "Stereo", 1), DIAL(kDelayAmount, "Amount")};
static const tSynthLibControl      kReverb[]   = {PICK(kReverbOn, "On", 1), PICK(kReverbType, "Type", 4), DIAL(kReverbMix, "Dry/Wet")};
static const tSynthLibControl      kMaster[]   = {DIAL(kVolume, "Volume")};
static const tSynthLibSection      kFxPage[]   = {
    SECTION("CHORUS", C_EFFECT, kChorusOf, false), SECTION("EQ",     C_EFFECT,           kEq,     false), SECTION("TUBE AMP", C_EFFECT, kAmp, true), SECTION("DELAY", C_EFFECT, kDelay, true),
    SECTION("REVERB", C_EFFECT, kReverb,   true),  SECTION("OUTPUT", RGB_SECTION_OUTPUT, kMaster, false),
};
static const tSynthLibControl      kPlugin[]   = {DIAL(kTune, "Tune"), DIAL(kVoices, "Voices"), PICK(kAntiAlias, "Anti-alias", 1), {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, NULL, {0, 0, 0}}, PICK(kTails, "Tails", 1)};
static const tSynthLibControl      kTuning[]   = {DIAL(kTranspose, "Transpose"), DIAL(kBendRange, "Bend Range"), DIAL(kVibratoRate, "Vibrato")};
static const tSynthLibSection      kGlobal[]   = {
    SECTION("PLUG-IN", RGB_SECTION_PLUGIN, kPlugin, false), SECTION("TUNING", C_PLAY, kTuning, false),
};

#define PAGE(title, sections)    {title, sections, COUNT(sections)}
#define SLOT_PAGES    (4)
#define MOST          (10)
static const tSynthLibPage         kPages[]    = {PAGE("OSC", kOscPage), PAGE("FILTER", kFiltPage), PAGE("MOD", kModPage), PAGE("EFFECTS", kFxPage), {"PANEL", NULL, 0}, PAGE("GLOBAL", kGlobal)};
#define FRONT_PAGE    (4)

static tSynthLibControl            gControls[WA_SLOTS][SLOT_PAGES][MOST][MOST]; // notes §1: the pages with the slot's own ids
static tSynthLibSection            gSections[WA_SLOTS][SLOT_PAGES][MOST];
static tSynthLibControl            gGlobalControls[COUNT(kGlobal)][MOST];
static tSynthLibSection            gGlobal[COUNT(kGlobal)];
static tSynthLibPage               gPages[COUNT(kPages)];
static int                         gShown      = -1;
static const tSynthLibPluginDesc * gDesc;

static void build_pages(void) {
    memcpy(gPages, kPages, sizeof(gPages));

    for (uint32_t s = 0; s < COUNT(kGlobal); s++) {
        gGlobal[s]          = kGlobal[s];
        gGlobal[s].controls = gGlobalControls[s];

        for (uint32_t c = 0; c < kGlobal[s].count; c++) {
            gGlobalControls[s][c]       = kGlobal[s].controls[c];
            gGlobalControls[s][c].names = wa_names(gGlobalControls[s][c].paramId);
        }
    }

    gPages[FRONT_PAGE + 1].sections = gGlobal;

    for (uint32_t slot = 0; slot < WA_SLOTS; slot++) {
        for (uint32_t p = 0; p < SLOT_PAGES; p++) {
            for (uint32_t s = 0; s < kPages[p].count; s++) {
                gSections[slot][p][s]          = kPages[p].sections[s];
                gSections[slot][p][s].controls = gControls[slot][p][s];

                for (uint32_t c = 0; c < kPages[p].sections[s].count; c++) {
                    tSynthLibControl * to = &gControls[slot][p][s][c];

                    *to          = kPages[p].sections[s].controls[c];
                    to->paramId += (to->paramId < kSlotStride) ? (slot * kSlotStride) : 0;
                    to->names    = wa_names(to->paramId);
                }
            }
        }
    }
}

static void show_slot(void * user) {
    int slot = wa_focus(user);

    if (slot == gShown) {
        return;
    }
    gShown = slot;

    for (uint32_t p = 0; p < SLOT_PAGES; p++) {
        gPages[p].sections = gSections[slot][p];
    }

    if (synthlib_panel_ui_page() < SLOT_PAGES) {
        synthlib_panel_ui_set_sections(gSections[slot][synthlib_panel_ui_page()], kPages[synthlib_panel_ui_page()].count);
    }
}

// ---- The slots' buttons, over the page - notes §2 ----------------------------------------------------------------

static int gButton[4];                     // A, B: which is shown; their On beside them

static tRectangle button_rect(int b) {
    return (tRectangle){{
                            560.0 + (b * 58.0) + ((b >= 2) ? 24.0 : 0.0), 58.0
                        }, {
                            54.0, 16.0
                        }
    };
}

static bool over(tRectangle r, tCoord at) {
    return (at.x >= r.coord.x) && (at.x <= r.coord.x + r.size.w) && (at.y >= r.coord.y) && (at.y <= r.coord.y + r.size.h);
}

static uint32_t on_of(int slot) {
    return ((uint32_t)slot * kSlotStride) + kSlotOn;
}

static void draw_before(void * user) {
    static const char *const kText[4] = {"Edit A", "Edit B", "A", "B"};

    sllv_draw(wa_levels(user), "WavAlike", WA_CANVAS_W);
    slpb_draw(user);

    for (int b = 0; b < 4; b++) {
        bool lit = (b < 2) ? (wa_focus(user) == b) : (wa_step(synthlib_panel_ui_values(), on_of(b - 2)) != 0);
        char text[16];

        snprintf(text, sizeof(text), "%s%s", kText[b], (b < 2) ? "" : (lit ? " On" : " Off"));
        synthlib_panel_ui_fitted_button(button_rect(b), text, lit ? (tRgb)RGB_GREEN_ON : (tRgb)RGB_GREY_7, (tRgb)RGB_BLACK);
        tooltip_at(button_rect(b), (b < 2) ? "Edit Slot\nShows this slot's controls on the tabs. A program is two whole sounds, A and B."
                                           : "Slot On\nPlays this slot, or silences it. With both on they sound together.");
    }
}

static bool press(void * user, tCoord at) {
    for (int b = 0; b < 4; b++) {
        if (over(button_rect(b), at)) {
            synthlib_button_press(&gButton[b]);
            return true;
        }
    }

    return slpb_press(user, at);
}

static bool release(void * user, const void * held, tCoord at) {
    for (int b = 0; b < 4; b++) {
        if (held == &gButton[b]) {
            if (over(button_rect(b), at) && (b < 2)) {
                wa_set_focus(user, b);
            } else if (over(button_rect(b), at)) {
                synthlib_panel_ui_edit(user, on_of(b - 2), (wa_step(synthlib_panel_ui_values(), on_of(b - 2)) != 0) ? 0.0 : 1.0);
            }
            return true;
        }
    }

    return slpb_release(user, held, at);
}

// ---- The controls ----------------------------------------------------------------------------------------------

static const char * const * names(void * user, uint32_t id, const double * values) {
    (void)user;
    (void)values;
    return wa_names(id);
}

static bool lit(void * user, uint32_t id, const double * values) {   // what does nothing now is dim
    uint32_t slot = (id < (WA_SLOTS * kSlotStride)) ? (id - (id % kSlotStride)) : 0;
    int      one = wa_step(values, slot + kOsc1Wave), two = wa_step(values, slot + kOsc2Wave);

    (void)user;

    switch (id - slot) {
        case kOsc1Table:    return one == 3;

        case kOsc1Fm:       return one == 4;

        case kOsc1Misc:     return one == 5;

        case kOsc1Sync:     return one < 3;

        case kOsc1Shape:    return one != 3;

        case kOsc2Inst:
        case kOsc2Skip:     return two == 3;

        case kOsc2Fm:       return two == 4;

        case kOsc2Swave:    return two == 5;

        case kOsc2Shape:    return (two != 3) && (two != 5);

        case kOsc2Decay:    return (two == 3) || (two == 5);

        case kOscModAmount: return wa_step(values, slot + kOscModType) != 0;

        case kDrive:        return wa_step(values, kAmpOn) != 0;

        case kDelayTempo:
        case kDelayFeedback:
        case kDelayStereo:
        case kDelayAmount:  return wa_step(values, kDelayOn) != 0;

        case kReverbType:
        case kReverbMix:    return wa_step(values, kReverbOn) != 0;

        default:            return true;
    }
}

// ---- The preset bar --------------------------------------------------------------------------------------------

static void set_current(void * user, const tSlpDesc * d, int slot) {
    wa_set_program_slot(user, d, slot);
}

static void before_load(void * user, const tSlpDesc * d) {
    (void)d;
    wa_before_load(user);
}

static void after_load(void * user, const tSlpDesc * d) {
    (void)d;
    wa_after_load(user);
}

static const tSlpBarHost kBar = {.list = wa_programs, .current = wa_program_slot, .setCurrent = set_current};

static int front_slots(void * user) {   // the last that holds a program, looked for once a second
    static int        last = 1;
    static double     next = 0.0;
    static int        bank = -1;
    static tSlpPreset preset;

    if ((synthlib_front_panel_time() >= next) || (bank != wa_program_bank(user))) {
        bank = wa_program_bank(user);
        next = synthlib_front_panel_time() + 1.0;

        for (last = SLP_SLOTS; (last > 1) && (slp_get(wa_programs(user), last - 1, true, &preset, NULL) == eSlpEmpty); last--) {
        }
    }
    return last;
}

static void next_bank(void * user, int by) {   // the same place in it, or its first
    int               to = wa_program_bank(user) + by;
    const tSlpDesc *  d  = wa_bank(user, to, NULL);
    static tSlpPreset preset;

    if (d != NULL) {
        int slot = wa_program_slot(user, NULL);

        slpb_load(user, to, ((slot > 0) && (slp_get(d, slot - 1, true, &preset, NULL) != eSlpEmpty)) ? slot : 1);
    }
}

static void front_load(void * user, int slot) {
    slpb_load(user, wa_program_bank(user), slot);
}

static void front_name(void * user, char * out, size_t len) {
    static tSlpPreset preset;
    int               slot = wa_program_slot(user, NULL);

    snprintf(out, len, "%s", ((slot > 0) && (slp_get(wa_programs(user), slot - 1, true, &preset, NULL) != eSlpEmpty)) ? preset.name : "");
}

static void front_init(void * user, int slot) {   // all but the waveforms, the mix and whether the slot plays
    wa_before_load(user);

    for (uint32_t i = 0; i < kSlotStride; i++) {
        if ((i != kOsc1Wave) && (i != kOsc2Wave) && (i != kOsc1Table) && (i != kOsc1Fm) && (i != kOsc1Misc) && (i != kOsc2Inst) && (i != kOsc2Fm) && (i != kOsc2Swave) && (i != kOscMix) && (i != kSlotOn)) {
            synthlib_panel_ui_edit(user, ((uint32_t)slot * kSlotStride) + i, gWaParams[i].defaultNormalized);
        }
    }

    wa_after_load(user);
}

static int front_slot(void * user) {
    return wa_program_slot(user, NULL);
}

static void take_chord(void * user) {   // the keys held, from the lowest; one alone or none leaves the chord as it is
    int  low = -1, mask[WA_CHORDS] = {0};
    bool any = false;

    for (int n = 0; n < 128; n++) {
        if (wa_key_down(user, n)) {
            low = (low < 0) ? n : low;

            if ((n > low) && (n - low <= 48)) {
                mask[(n - low - 1) / 12] |= 1 << ((n - low - 1) % 12);
                any                       = true;
            }
        }
    }

    for (uint32_t i = 0; any && (i < WA_CHORDS); i++) {
        synthlib_panel_ui_edit(user, kChord1 + i, mask[i] / 4095.0);
    }
}

static void chose(void * user, uint32_t id, int32_t step) {
    if ((id == kChord) && (step != 0)) {
        take_chord(user);
    }
}

static const tWaFrontHost kFront = {
    .slot     = front_slot,   .slots = front_slots, .bank  = wa_program_bank, .nextBank  = next_bank,  .load = front_load, .store = slpb_open_store, .name = front_name, .init = front_init, .focus = wa_focus,
    .setFocus = wa_set_focus, .key   = wa_play_key, .panic = wa_panic,        .takeChord = take_chord, .lfo  = wa_lfo_now
};

// ---- The menus -------------------------------------------------------------------------------------------------

static const char * home(void) {
    return getenv("HOME");
}

static bool wanted(const char * name) {
    static const char *const kEnds[] = {".nwb", ".nwp", ".nwi", ".nsmp", ".nsmp3", ".nsmp4"};
    size_t                   n       = strlen(name);

    for (uint32_t i = 0; i < COUNT(kEnds); i++) {
        if ((n > strlen(kEnds[i])) && (strcasecmp(name + n - strlen(kEnds[i]), kEnds[i]) == 0)) {
            return true;
        }
    }

    return false;
}

static void on_import(const char * path) {
    static char message[256];
    tWaLibCount n;

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }

    if (wa_lib_import(path, &n)) {
        snprintf(message, sizeof(message), "%d program%s and %d sample%s brought in.%s", n.programs, (n.programs == 1) ? "" : "s", n.samples, (n.samples == 1) ? "" : "s",
                 (n.failed > 0) ? " Some files could not be read." : "");
    } else {
        snprintf(message, sizeof(message), "Nothing there that could be read.");
    }
    show_alert("Import", message);
}

static bool update_wanted(const char * name) {
    size_t n = strlen(name);

    return (n > 4) && (strcasecmp(name + n - 4, ".cab") == 0);
}

static void on_update(const char * path) {
    static char  message[300];
    const char * why = NULL;

    if ((path == NULL) || (path[0] == '\0')) {
        return;
    }

    if (wa_lib_update(path, &why)) {
        snprintf(message, sizeof(message), "The instrument's own wavetables and sampled waves are in use. %s", wa_lib_waves());
    } else {
        snprintf(message, sizeof(message), "No waves were taken: %s.", (why != NULL) ? why : "the file could not be read");
    }
    show_alert("Waves from OS Update", message);
}

static void action_update(int index) {
    if (index == 2) {
        wa_lib_forget();
        show_alert("Waves from OS Update", "WavAlike plays the waves it makes itself again. Its copy of the update is gone; your own file is untouched.");
        return;
    }
    set_file_browser_start_directory_provider(home);
    set_file_browser_filter(update_wanted);

    if (index == 0) {
        open_file_browser_read(on_update);
    } else {
        open_file_browser_folder(on_update, "The OS Update, or the Folder It Is In");
    }
}

static void action_import(int index) {
    set_file_browser_start_directory_provider(home);
    set_file_browser_filter(wanted);

    if (index == 0) {
        open_file_browser_read(on_import);
    } else {
        open_file_browser_folder(on_import, "Import Programs and Samples from Folder");
    }
}

static void open_file_menu(tCoord anchor) {
    static tMenuItem items[6];
    int              n = 4;

    items[0] = (tMenuItem){
        "Import Backup, Program or Sample...", (tRgb)RGB_GREY_3, action_import, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "Import Folder...", (tRgb)RGB_GREY_3, action_import, 1, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Load Waves from OS Update (os.cab)...", (tRgb)RGB_GREY_3, action_update, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "Load Waves from OS Update Folder...", (tRgb)RGB_GREY_3, action_update, 1, NULL, 0, 0.0, NULL
    };

    if (wa_lib_has_update()) {
        items[n++] = (tMenuItem){
            "Forget the OS Update's Waves", (tRgb)RGB_GREY_3, action_update, 2, NULL, 0, 0.0, NULL
        };
    }
    items[n] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static void action_sounds_help(int index) {
    (void)index;
    show_alert("Programs and Samples",
               "File > Import takes a whole backup (.nwb), a program (.nwp), a sample (.nwi, .nsmp, .nsmp4) or a folder of them. "
               "Each backup's banks join the program list, and its samples the Osc 2 Sample list.\n\n"
               "A program names its sample by number, so a set's own samples keep the places they had.\n\n"
               "A program with two sounds plays both at once: Edit A and Edit B choose which one the pages show.\n\n"
               "Tails on Global lets the notes of the program you leave end in their own sound; off, they fade as the program changes.");
}

static void action_waves_help(int index) {
    static char message[900];

    (void)index;
    snprintf(message, sizeof(message),
             "WavAlike makes its own wavetables and sampled waves: in the style of the instrument's, under the same numbers.\n\n"
             "If you have the instrument's OS update, File > Load Waves from OS Update takes the real ones out of it. Choose the update "
             "itself, or the file os.cab inside it (Contents/Resources). Every part is checked before it is used, and a copy is kept in "
             "WavAlike's folder, so that it is asked for once.\n\nNow: %s", wa_lib_waves());
    show_alert("The Instrument's Own Waves", message);
}

static void action_panel_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the instrument's own front. Shift holds until pressed again and gives a button its second use.\n\n"
               "Hold a morph button (velocity, wheel, keyboard) and turn a knob to set how far it moves.\n\n"
               "Chord Memory takes the keys held as it is switched on.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("WavAlike"));
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[5];

    items[0] = (tMenuItem){
        "Programs and Samples...", (tRgb)RGB_GREY_3, action_sounds_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The Instrument's Own Waves...", (tRgb)RGB_GREY_3, action_waves_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "The PANEL Tab...", (tRgb)RGB_GREY_3, action_panel_help, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "About WavAlike...", (tRgb)RGB_GREY_3, action_about, 0, NULL, 0, 0.0, NULL
    };
    items[4] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static const tMenuBarItem     kMenuBar[] = {
    {"File", open_file_menu}, {"Presets", slpb_open_menu}, {"Controls", synthlib_panel_ui_open_controls_menu}, {"Help", open_help_menu}, {NULL, NULL},
};

// ---- The view --------------------------------------------------------------------------------------------------

static const tSynthLibPanelUi gPanelUi   = {
    .product      = "WavAlike",
    .canvasWidth  = WA_CANVAS_W,
    .tabsTop      =           58.0,
    .sectionsTop  =           88.0,
    .cards        = true,
    .tabsAsTitled = true,
    .fitChoices   = true,
    .paramCount   = kParamCount,
    .pages        = gPages,
    .pageCount    = COUNT(gPages),
    .menuBar      = kMenuBar,
    .front        = &gWaFrontPanel,
    .frontPage    = FRONT_PAGE,
    .help         = kWaHelp,
    .helpCount    = COUNT(kWaHelp),
    .hooks        = {.drawBefore = draw_before, .press = press, .release = release, .key = slpb_key, .names = names, .units = wa_text, .lit = lit, .chose = chose},
};

static void panel_init(void) {
    build_pages();
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);
    synthlib_panel_ui_show_page(0);
    slpb_init(&kBar);
    slpb_set_banks(wa_bank);
    slpb_set_around(before_load, after_load);
    wa_front_panel_init(&kFront);

    for (uint32_t i = 0; (gDesc != NULL) && (i < gDesc->numParams); i++) {
        synthlib_panel_ui_set_default(i, gWaParams[i].defaultNormalized);
        synthlib_panel_ui_set_steps(i, gDesc->params[i].stepCount);
    }
}

static void panel_frame(void * user, int w, int h) {
    show_slot(user);
    synthlib_panel_ui_frame(user, w, h);
}

static bool panel_press(void * user, double x, double y) {
    show_slot(user);
    return synthlib_panel_ui_press(user, x, y);
}

static const tSynthLibPanel gPanel = {
    .canvasWidth  = WA_CANVAS_W,
    .init         = panel_init,
    .sync         = synthlib_panel_ui_sync,
    .frame        = panel_frame,
    .press        = panel_press,
    .dragBy       = synthlib_panel_ui_drag_by,
    .keepsPointer = synthlib_panel_ui_keeps_pointer,
    .dragTo       = synthlib_panel_ui_drag_to,
    .release      = synthlib_panel_ui_release,
    .scroll       = synthlib_panel_ui_scroll,
    .key          = synthlib_panel_ui_key,
    .pointer      = synthlib_panel_ui_pointer,
    .menuActive   = synthlib_panel_ui_menu_active,
};

void * wa_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    synthlib_panel_ui_prefs_init("WavAlike");
    gDesc = desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
