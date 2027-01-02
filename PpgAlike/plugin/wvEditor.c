/*
 * PpgAlike - the panel.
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
// Notes: Docs/code-notes/wvEditor.md - "// notes §k" refers there.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "synthlibDefs.h"
#include "synthlibUpdate.h"
#include "synthlibVersion.h"
#include "alertDialog.h"
#include "buttonPress.h"
#include "contextMenu.h"
#include "fileBrowser.h"
#include "synthlibPanelUi.h"
#include "synthlibPanelView.h"
#include "synthlibPresetBar.h"
#include "tooltip.h"
#include "wvFrontPanel.h"
#include "wvHelp.h"
#include "wvPlugin.h"

#define FONT_PATH    "/System/Library/Fonts/Supplemental/Arial.ttf"
#define COUNT(a)                                    ((uint32_t)(sizeof(a) / sizeof((a)[0])))

#define KNOB(id, label)                             {id, label, eSynthLibControlDial, 127, 0.0, 1.0, "%.0f", NULL, {0, 0, 0}}
#define PICK(id, label, top)                        {id, label, eSynthLibControlChoice, top, 0.0, 1.0, NULL, NULL, {0, 0, 0}}
#define TOGGLE(id, label)                           {id, label, eSynthLibControlToggle, 1, 0.0, 1.0, NULL, wvOffOn, {0, 0, 0}}
#define DIAL(id, label, steps)                      {id, label, eSynthLibControlDial, steps, 0.0, 1.0, "%.0f", NULL, {0, 0, 0}}
#define SECTION(title, colour, controls, newRow)    {title, colour, controls, COUNT(controls), newRow, {0, 0, 0}, NULL}

#define C_LFO      {0.80, 0.75, 0.45}
#define C_WAVES    {0.40, 0.65, 0.95}
#define C_VCF      {0.90, 0.60, 0.30}
#define C_VCA      {0.95, 0.50, 0.40}
#define C_ENV3     {0.75, 0.55, 0.90}

// ---- The pages - notes §1 --------------------------------------------------------------------------------------

static const tSynthLibControl kLfo[]      = {KNOB(eWvLfoRate, "Rate"), KNOB(eWvLfoShape, "Shape"), KNOB(eWvLfoDelay, "Delay"), KNOB(eWvModWheel, "Mod")};
static const tSynthLibControl kEnv3[]     = {KNOB(eWvEnv3Attack, "Attack"), KNOB(eWvEnv3Decay, "Decay"), KNOB(eWvEnv3Amount, "Amount")};
static const tSynthLibControl kWaves[]    = {PICK(kTable, "Table", 29), TOGGLE(eWvUw, "Upper"), KNOB(eWvWavesOsc, "Osc"), KNOB(eWvEnv1Waves, "Env 1"), PICK(eWvKw, "Key", 7)};
static const tSynthLibControl kSub[]      = {PICK(eWvSw, "Mode", 3), KNOB(eWvWavesSub, "Waves"), PICK(eWvDetune, "Detune", 7)};
static const tSynthLibControl kFilter[]   = {KNOB(eWvCutoff, "Cutoff"), KNOB(eWvEmphasis, "Emphasis"), KNOB(eWvEnv1Vcf, "Env 1"), PICK(eWvKf, "Key", 7)};
static const tSynthLibControl kEnv1[]     = {KNOB(eWvAttack1, "Attack"), KNOB(eWvDecay1, "Decay"), KNOB(eWvSustain1, "Sustain"), KNOB(eWvRelease1, "Release")};
static const tSynthLibControl kLoudness[] = {KNOB(eWvEnv2Loud, "Env 2"), PICK(eWvKl, "Key", 7)};
static const tSynthLibControl kEnv2[]     = {KNOB(eWvAttack2, "Attack"), KNOB(eWvDecay2, "Decay"), KNOB(eWvSustain2, "Sustain"), KNOB(eWvRelease2, "Release")};
static const tSynthLibControl kOutput[]   = {KNOB(kVolume, "Volume")};
static const tSynthLibSection kMain[]     = {
    SECTION("WAVES",    C_WAVES, kWaves,    false), SECTION("SUB OSC",    C_WAVES, kSub,  false), SECTION("LFO",        C_LFO,              kLfo,    false),
    SECTION("FILTER",   C_VCF,   kFilter,   true),  SECTION("ENVELOPE 1", C_VCF,   kEnv1, false), SECTION("ENVELOPE 3", C_ENV3,             kEnv3,   false),
    SECTION("LOUDNESS", C_VCA,   kLoudness, true),  SECTION("ENVELOPE 2", C_VCA,   kEnv2, false), SECTION("OUTPUT",     RGB_SECTION_OUTPUT, kOutput, false),
};

static const tSynthLibControl kLfoTo[]    = {TOGGLE(eWvMo, "Pitch"), TOGGLE(eWvMs, "Sub Pitch"), TOGGLE(eWvMw, "Waves"), TOGGLE(eWvMf, "Filter"), TOGGLE(eWvMl, "Loudness")};
static const tSynthLibControl kEnv3To[]   = {TOGGLE(eWvEo, "Pitch"), TOGGLE(eWvEs, "Sub Pitch")};
static const tSynthLibControl kTouchTo[]  = {TOGGLE(eWvTm, "Mod"), TOGGLE(eWvTw, "Waves"), TOGGLE(eWvTf, "Filter"), TOGGLE(eWvTl, "Loudness")};
static const tSynthLibControl kVelTo[]    = {TOGGLE(eWvVf, "Filter"), TOGGLE(eWvVl, "Loudness")};
static const tSynthLibControl kBender[]   = {PICK(eWvBd, "To", 7), PICK(eWvBi, "Interval", 3)};
static const tSynthLibSection kMod[]      = {
    SECTION("LFO TO",   C_LFO,               kLfoTo,   false), SECTION("ENVELOPE 3 TO", C_ENV3,              kEnv3To, false),
    SECTION("TOUCH TO", RGB_SECTION_CONTROL, kTouchTo, true),  SECTION("VELOCITY TO",   RGB_SECTION_CONTROL, kVelTo,  false),
    SECTION("BENDER",   RGB_SECTION_CONTROL, kBender,  false),
};

static const tSynthLibControl kKeys[]     = {PICK(kKeyb, "Voices", 3)};
static const tSynthLibControl kSemis[]    = {
    DIAL(kSemi1,     "Voice 1", 60), DIAL(kSemi1 + 1, "Voice 2", 60), DIAL(kSemi1 + 2, "Voice 3", 60), DIAL(kSemi1 + 3, "Voice 4", 60),
    DIAL(kSemi1 + 4, "Voice 5", 60), DIAL(kSemi1 + 5, "Voice 6", 60), DIAL(kSemi1 + 6, "Voice 7", 60), DIAL(kSemi8,     "Voice 8", 60),
};
static const tSynthLibSection kVoices[]   = {SECTION("KEYBOARD", RGB_SECTION_PLAY, kKeys, false), SECTION("SEMITONES", RGB_SECTION_PLAY, kSemis, false)};

static const tSynthLibControl kPlugin[]   = {TOGGLE(kAntiAlias, "Anti-alias"), {kHeadroom, "Headroom", eSynthLibControlDial, 7, 0.0, 1.0, NULL, NULL, {0, 0, 0}}, TOGGLE(kTails, "Tails"), TOGGLE(kSmoothScan, "Smooth Scan")};
static const tSynthLibControl kTuning[]   = {DIAL(kTune, "Master", 80)};
static const tSynthLibControl kBoard[]    = {DIAL(kOpen, "Filter Open", 52), DIAL(kResTrim, "Res Trim", 100)};
static const tSynthLibSection kGlobal[]   = {
    SECTION("PLUG-IN", RGB_SECTION_PLUGIN, kPlugin, false), SECTION("TUNING", C_WAVES, kTuning, false), SECTION("CALIBRATION", C_VCF, kBoard, false),
};

static const tSynthLibPage    kPages[]    = {
    {"WAVE", kMain, COUNT(kMain)}, {"MOD", kMod, COUNT(kMod)}, {"VOICES", kVoices, COUNT(kVoices)}, {"PANEL", NULL, 0}, {"GLOBAL", kGlobal, COUNT(kGlobal)},
};

// ---- Choosing the ROM - notes §2 -------------------------------------------------------------------------------

static int                    gRomButton; // its address is what the button is armed with

static void rom_chosen(const char * path) {
    const char * why = NULL;

    if ((path != NULL) && (path[0] != '\0') && !wv_choose_rom(path, &why)) {
        show_alert("Load ROM", why);
    }
}

static const char * rom_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s", wv_rom_path());
    char *      slash = strrchr(folder, '/');

    if (slash == NULL) {
        return NULL;
    }
    *slash = '\0';
    return folder;
}

static void load_rom(int index) {
    (void)index;
    set_file_browser_start_directory_provider(rom_folder);
    open_file_browser_read(rom_chosen);
}

static tRectangle rom_rect(void) {
    return (tRectangle){{
                            190.0, 30.0
                        }, {
                            560.0, 18.0
                        }
    };
}

static bool over(tRectangle r, tCoord at) {
    return (at.x >= r.coord.x) && (at.x <= r.coord.x + r.size.w) && (at.y >= r.coord.y) && (at.y <= r.coord.y + r.size.h);
}

static void draw_before(void * user) {
    sllv_draw(wv_levels(user), "PpgAlike", WV_CANVAS_W);

    if (!wv_has_rom()) {   // silent until then
        synthlib_panel_ui_fitted_button(rom_rect(), "NO WAVES YET: CLICK TO CHOOSE YOUR WAVE 2.3 ROM", (tRgb){0.95, 0.70, 0.30}, (tRgb){0.0, 0.0, 0.0});
        tooltip_at(rom_rect(), "Choose your ROM\nThe waves come from a file of your own Wave 2.3's ROM. Without it there is no sound; once chosen it is remembered.");
        return;
    }
    slpb_draw(user);
}

static bool press(void * user, tCoord at) {
    if (!wv_has_rom()) {
        if (over(rom_rect(), at)) {
            synthlib_button_press(&gRomButton);
            return true;
        }
        return false;
    }
    return slpb_press(user, at);
}

static bool release(void * user, const void * held, tCoord at) {
    if (held == &gRomButton) {
        if (over(rom_rect(), at)) {
            load_rom(0);
        }
        return true;
    }
    return slpb_release(user, held, at);
}

// ---- The controls' text ----------------------------------------------------------------------------------------

static const tSynthLibPluginDesc * gDesc;

static const char * const * names(void * user, uint32_t id, const double * values) {
    (void)user;
    (void)values;
    return wv_names(id);
}

static bool units(uint32_t id, const double * values, char * out, size_t len) {
    if (id == eWvCutoff) {
        wv_cutoff_text((int)lround(values[id] * 127.0), values[kOpen], out, len);
        return true;
    }
    return wv_text(id, (int)lround(values[id] * gDesc->params[id].stepCount), out, len);
}

static int step_of(const double * values, uint32_t id) {
    return (int)lround(values[id] * gDesc->params[id].stepCount);
}

static bool lit(void * user, uint32_t id, const double * values) {   // what does nothing now is dim
    (void)user;

    if (id == eWvLfoDelay) {
        return step_of(values, eWvTm) == 0;
    }

    if ((id == eWvWavesSub) || (id == eWvDetune)) {
        return step_of(values, eWvSw) != 3;
    }

    if (id == eWvBi) {
        return step_of(values, eWvBd) != 0;
    }
    return true;
}

// ---- The preset bar --------------------------------------------------------------------------------------------

static const tSlpDesc * bank(void * user, int index, const char ** name) {
    int                 count;
    const char *const * names = wv_bank_names(&count);

    (void)user;

    if (index >= count) {
        return NULL;
    }

    if (name != NULL) {
        *name = names[index];
    }
    return wv_bank_at(index);
}

static void set_current(void * user, const tSlpDesc * d, int slot) {   // the Bank parameter follows, for program changes
    wv_set_preset_slot(user, d, slot);
    synthlib_panel_ui_edit(user, kBank, (double)wv_bank_index(d) / (WV_BANKS - 1));
}

static const tSlpBarHost  kBar   = {.list = wv_bank, .current = wv_preset_slot, .setCurrent = set_current};

static int front_bank(void * user) {
    return wv_bank_index(wv_bank(user));
}

static int front_slot(void * user) {
    return wv_preset_slot(user, wv_bank(user));
}

static const tWvFrontHost kFront = {.bank = front_bank, .slot = front_slot, .load = slpb_load, .store = slpb_open_store, .key = wv_play_key};

// ---- The menus -------------------------------------------------------------------------------------------------

static void open_file_menu(tCoord anchor) {
    static tMenuItem items[2];

    items[0] = (tMenuItem){
        "Load ROM...", (tRgb)RGB_GREY_3, load_rom, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        NULL, (tRgb)RGB_BLACK, NULL, 0, NULL, 0, 0.0, NULL
    };
    open_context_menu(anchor, items, 0, 0.0);
}

static void action_help(int index) {
    (void)index;
    show_alert("The Panel",
               "The waves and the control program's tables come from your own Wave 2.3 V6 ROM: File > Load ROM takes the 64 KB "
               "image, or one of its six 8 KB chip files with the others beside it. It is remembered for every project; "
               "without it the plug-in is silent.\n\n"
               "WAVE: as the signal goes. Table picks one of thirty wavetables, 28 and 29 the ones the instrument "
               "calculates. Osc is the place in it, 0 to 60 with the four plain waves after them, and Env 1 sweeps it; Upper is the "
               "second table, the same for every program. Sub Mode: Offset follows the oscillator, Own stays where Waves "
               "is, Env 3 moves it with envelope 3, Sub Off silences it. An Attack above 96 makes an envelope attack and "
               "release only. The sustain pedal gives a slow release, as the instrument's does.\n\n"
               "MOD: where the LFO (by Mod, the modulation wheel), envelope 3, touch (channel pressure), velocity and "
               "the bender go. Touch to Mod fades the LFO in by pressure, in place of its Delay.\n\n"
               "VOICES: Poly 8, or notes of two, four or eight voices together; SEMITONES tunes each voice, so a "
               "stack can be a chord.\n\n"
               "Presets: Load lists every bank, by letter; Prev and Next go through them in the list's order. A is Starter, ours; the last is "
               "User, for yours, listed once it has something in it. A host's program changes choose within the bank last loaded from, or the one the Bank parameter is set to. For more "
               "banks, make a folder named Banks beside User Presets.txt (in PpgAlike, in ChrisPurusha in your computer's shared folder), and put "
               "preset files of the same kind there; each is a bank, named after its file.\n\n"
               "GLOBAL: Anti-alias, on by default, removes the tones that fold back from above the audio band; off plays them as the "
               "instrument does. Smooth Scan glides and blends between waves as a sound moves through its table; off, the default, "
               "steps from wave to wave as the instrument does. Headroom lowers the output. Tails, on by default, lets the notes of the preset you leave play out in their own sound; off, held notes "
               "carry on in the new one after a very short fade. Presets leave all of these as they are. CALIBRATION is what the circuit diagrams leave open: Filter Open is the "
               "cutoff at the top of its range, Res Trim the emphasis trimmer (lower is more).\n\n"
               "Dials drag; Controls sets how. A double-click returns a dial to its default.");
}

static void update_tick(void) {
    SYNTHLIB_UPDATE_TICK("PpgAlike", "chrispurusha/AllAlike");
}

static void action_check_for_updates(int index) {
    (void)index;
    synthlib_update_check_now();
}

static void action_about(int index) {
    (void)index;
    SYNTHLIB_APP_INIT();
    show_alert("About", synthlib_about_text("PpgAlike"));
}

static void action_panel_tab_help(int index) {
    (void)index;
    show_alert("The PANEL Tab",
               "PANEL is the whole keyboard; drag the small picture under it to slide it along.\n\n"
               "The analogue panel's knobs are the sound. The ten keys at the right choose what the "
               "display shows; < and > move the cursor and the number pad fills in the value.\n\n"
               "A faint control has nothing to do in the plug-in; pressing it says so.");
}

static void open_help_menu(tCoord anchor) {
    static tMenuItem items[5];

    items[0] = (tMenuItem){
        "The Panel...", (tRgb)RGB_GREY_3, action_help, 0, NULL, 0, 0.0, NULL
    };
    items[1] = (tMenuItem){
        "The PANEL Tab...", (tRgb)RGB_GREY_3, action_panel_tab_help, 0, NULL, 0, 0.0, NULL
    };
    items[2] = (tMenuItem){
        "Check for Updates...", (tRgb)RGB_GREY_3, action_check_for_updates, 0, NULL, 0, 0.0, NULL
    };
    items[3] = (tMenuItem){
        "About PpgAlike...", (tRgb)RGB_GREY_3, action_about, 0, NULL, 0, 0.0, NULL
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
    .product     = "PpgAlike",
    .canvasWidth = WV_CANVAS_W,
    .tabsTop     =           58.0,
    .sectionsTop =           90.0,
    .cards       = true,
    .paramCount  = kParamCount,
    .pages       = kPages,
    .pageCount   = COUNT(kPages),
    .menuBar     = kMenuBar,
    .tick        = update_tick,
    .front       = &gWvFrontPanel,
    .frontPage   = WV_FRONT_PAGE,
    .help        = kWvHelp,
    .helpCount   = COUNT(kWvHelp),
    .hooks       = {.drawBefore = draw_before, .press = press, .release = release, .key = slpb_key, .names = names, .units = units, .lit = lit},
};

static void panel_init(void) {
    synthlib_panel_ui_init(&gPanelUi, FONT_PATH);
    slpb_init(&kBar);
    slpb_set_banks(bank);
    slpb_set_around(wv_before_load, wv_after_load);
    wv_front_panel_init(&kFront);

    for (uint32_t i = 0; (gDesc != NULL) && (i < gDesc->numParams); i++) {
        synthlib_panel_ui_set_default(gDesc->params[i].id, gDesc->params[i].defaultNormalized);
    }
}

static const tSynthLibPanel   gPanel = {
    .canvasWidth  = WV_CANVAS_W,
    .init         = panel_init,
    .sync         = synthlib_panel_ui_sync,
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
};

void * wv_editor_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height) {
    synthlib_panel_ui_prefs_init("PpgAlike");
    gDesc = desc;
    return synthlib_panel_view_create(&gPanel, inst, width, height);
}
