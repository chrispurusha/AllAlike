# Panel layout, every Alike

The same option sits in the same place, under the same name, in every plug-in (CT 2026-11-17). When a plug-in gains an
option another already has, it goes where this says; when this changes, every plug-in follows.

## Cards on one grid (2026-12-22)

Every panel sets `cards` (SynthLib's `synthlibPanelUi.md` §21). When adding controls:

- One section, one job, one card. Related sections share a row; a drum machine's rows are its families (kick and snare,
  toms, hats, cymbals).
- A section too long for its row goes on in a second one with an empty title and `newRow`, never under a made-up name.
- Nothing may fall below the window. Look at every tab after adding a section: until 2026-12-22 Sn2Alike's sync dials,
  TiAlike's LFO ASSIGN, ProphAlike's EQ, OUTPUT and PERFORMANCE and Z1Alike's SUB PITCH, AMP EG and PERFORMANCE did.
- A grid or pad the plug-in draws stands on a card too.

## Tabs, and the opening sound

The sound's pages in the signal's order, then PANEL, then GLOBAL last. A new instance opens on the first preset, not on
Init; Init is a command in the menus, or the last of the plug-in's own sounds (2026-12-24).

## Left to right is the signal's order

Within a row, controls follow the signal: what acts first on the left. A sample's own gain (Normalise) before the
note's (Velocity), placement (Pan) after, and the main Volume last.

## Colours

Defaults in SynthLib's `synthlibDefs.h` (its notes §7); a plug-in may override any by defining it first.

- **Grey means unavailable, and only that.** A control that does nothing at the moment is drawn in
  `RGB_PANEL_UNAVAILABLE` with a grey label (OneShot, UltraAlike). Nothing usable is grey, so no section is grey.
  The patch bar's buttons and the tabs are furniture, a light grey with black text, and stay as they are.
- **Off is dimmed, not grey.** An Off button keeps `PANEL_OFF_DIM` (35%) of its section's colour, with light text
  (`RGB_PANEL_OFF_TEXT`); On is the full colour with black text. `synthlib_button_off_colour()` in `buttonPress.h`.
  The same for an indicator such as CLIP, which is `PANEL_CLIP_W` x `PANEL_CLIP_H` (25 x 10) beside the title.
- **Shared sections share a colour:** PLUG-IN and HARDWARE `RGB_SECTION_PLUGIN` (steel blue); OUTPUT
  `RGB_SECTION_OUTPUT` (sage); PLAY, VOICE, GLIDE, VIBRATO, UNISON, ARP `RGB_SECTION_PLAY` (rose). Use the
  `SECTION_RGB()` form with these names rather than copying the numbers.

Done in every Alike (2026-11-17). Off/On choices are flip buttons in Nl3Alike, Sn2Alike, Pulse2Alike, TiAlike and
ModAlike (OneShot and UltraAlike had them already). Shared colours also: `RGB_SECTION_CONTROL` (wheat) for the
performance controllers - BEND / WHEEL, VELOCITY, CONTROL, PERFORMANCE. In a table that mixes a shared colour with
numbers, name the numbers (`#define COLOUR_X {r, g, b}`): uncrustify cannot align a table of mixed shapes.

## The PANEL page

The tab before GLOBAL (2026-12-22), never the first: a window opens on the first page of the sound. It is the instrument's own front panel, drawn, on SynthLib's `synthlibFrontPanel` and a
table of the product's (`*FrontPanel.c`). In every Alike that reproduces an instrument, but not UltraAlike. The rules:
- the rack, desktop or keyboard version (owner, per instrument), its layout, true proportions (never stretched to the window; blanking plates fill the rest) and colours; no maker's name or logo
- one look for every knob on a panel, at the hardware's different sizes; lettering shrinks to stay inside its own space
- buttons visibly press, rockers show their throw; lamps, legends and what a knob turns follow the instrument
- the display has the instrument's own menus, names and order, but only what the plug-in has
- a control with no counterpart stays, dimmed, and says so when pressed
- each instrument's knobs are drawn as its own; the plug-in's extra controls in the same style (101Alike)
- presses are shallow
- a pad's X and Y have dials of their own beside it or on a tab, so that a host can map one alone
- a keyboard too wide to read slides under the page (Z1Alike, PpgAlike)
- everything on it is on the other tabs too

## The GLOBAL page

The last tab. Its sections, in this order:

1. **PLUG-IN** - the instance's own settings, never part of a sound, in this order:

   | Control | Choices | What it is |
   |---|---|---|
   | Tune | 420-460 Hz | A4, where it sits here (Sn2Alike, TiAlike, ProphAlike, Z1Alike) |
   | Voices | 1-32 (or the plug-in's most) | how many voices the instance plays |
   | Same Note | STACK / PIANO | a key struck again: a new voice beside the last, or its own voice back (Sn2Alike adds PROGRAM between them, its default: as the program says) |
   | Anti-alias | OFF / ON | ON, the default, clean oscillators; OFF the instrument's own aliasing |
   | Maths | FLOAT / FIXED | where a fixed-point version is built |
   | Headroom | a dial: 0, -3, -6, -9, -12, -18, -24, -30 DB | -6 DB, the default; 0 DB at the instrument's level, to compare directly (a -6 / 0 DB switch 2026-12-02, a dial 2026-12-13) |
   | Pressure | CHANNEL / POLY / MPE | what a sound's pressure reads: one for all notes (the default), each key's polyphonic pressure, or each MPE note's own channel (pressure and bend) - TiAlike so far (2026-12-08) |
   | Aftertouch | OFF / ON | ON, the default, as the instrument; OFF ignores every pressure, for controllers whose pads press at a touch (the MPC) - only in a plug-in that takes pressure: TiAlike, Pulse2Alike, Nl3Alike (2026-12-08) |
   | Osc Reset | OFF / ON | ON starts every new note's oscillators at the same phase, a voice still sounding too (declicked, SynthLib's `synthlibDeclick.h`); OFF, the default, as the instrument - ProphAlike, Z1Alike, Pulse2Alike, VoyAlike (2026-12-19), Sn2Alike, TiAlike, Nl3Alike (2026-12-22) |
   | Tails | OFF / ON | ON lets the sound you leave play out, its echoes too; OFF cuts it. On by default, but Off in 101Alike, 303Alike, 808Alike and 909Alike |
   | then the plug-in's own | | e.g. Oversample, Anomalies, Hiss, Thump, Drive Fade (Pulse2Alike); Delay, Reverb (TiAlike); Amp Start (ProphAlike, Z1Alike); Smooth Scan (PpgAlike); Sample Sets (808Alike, 909Alike) |

   A plug-in without Anti-alias leaves its place empty, so Maths and the rest stay where they are elsewhere
   (Pulse2Alike: its Oversample does that job). Headroom follows Maths, or Anti-alias's place where there is no Maths
   (Pulse2Alike, ProphAlike, Z1Alike), and then the plug-in's own.

2. **HARDWARE** - only in a plug-in that can follow its instrument: Link, Channel, CC In (Receive CCs in a host), and SysEx ID, a list (not the MIDI port, which is the MIDI menu's; the instrument's SysEx
   device id) where it is a setting of its own (Nl3Alike; on the Supernova II it is the Global MIDI channel). Link is here and nowhere else - no Link HW button in the patch bar (CT 2026-11-17). When Link is on
   but cannot work, its button turns amber and says why: NO PORT (no MIDI output chosen), BUSY (another instance
   holds the instrument).

3. Then the instrument's own global settings (performance, effects, play modes and so on), in the plug-in's order.

A sound's own settings (poly/mono, envelope trigger, unison) never go in PLUG-IN.

## Buttons

A choice of two is a button that flips on the release, everywhere (CT 2026-11-22, thinking first of the arpeggiator pages);
a list opens only for three or more. Where one of the two says the thing is not happening (OFF, REST, BYPASS) the button dims on
it; any other two (POLY / MONO, FLOAT / FIXED) keep their colour.

## In the code

Each section's and page's count comes from `sizeof` of its table (Nl3Alike's `SECTION()` and `PAGE()`, `COUNT()` in
the others), never a number written by hand: a control added past a written count is silently not drawn, which is how Same Note first went missing in
Sn2Alike and TiAlike.

Pulse2Alike's empty place is a control of kind `eP2ControlGap`: it keeps its width and is never drawn or clicked.

## Where each plug-in stands (2026-12-22)

| | PLUG-IN | HARDWARE |
|---|---|---|
| Nl3Alike | Tune, Voices, Same Note, Anti-alias, Maths, Headroom, Aftertouch, Osc Reset, Tails | Link, Channel, SysEx ID, CC In |
| Sn2Alike | Tune, Voices, Same Note, Anti-alias, Maths, Headroom, Osc Reset, Tails | Link, Channel, CC In |
| TiAlike | Tune, Voices, Same Note, Anti-alias, Maths, Headroom, Pressure, Aftertouch, Osc Reset, Tails, Delay, Reverb | Link, CC In |
| ProphAlike | Tune, Voices, Same Note, Anti-alias, Headroom, Osc Reset, Tails, Amp Start | Link, Channel, CC In |
| Z1Alike | the same | Link, Channel |
| Pulse2Alike | Voices, Same Note, (empty), Headroom, Aftertouch, Osc Reset, OvrSmp, Anomalies, Hiss, Thump, Drive Fade | Link, Channel, CC In |
| VoyAlike | Voices, Same Note, Headroom, Aftertouch, Osc Reset, OvrSmp, Anomalies, Thump | Link, Channel, CC In |
| PpgAlike | Anti-alias, Headroom, Tails, Smooth Scan | - |
| WavAlike | Tune, Voices, Anti-alias, Headroom, Tails | - |
| 101Alike | Headroom, Osc Reset, Tails, Effects | - |
| 303Alike | Headroom, Tails, Smooth, Effects | - |
| 808Alike, 909Alike | Anti-alias, Headroom, Tails, Sample Sets; 909Alike also Hat Samples | - |
| ModAlike | Anti-alias, Maths, Rate, Stage (an effect) | - |

VoyAlike's Headroom starts at -12 DB, the others' at -6.

UltraAlike waits for its GUI overhaul (its `Docs/todo.md`: plug-in settings are a section called GLOBAL). OneShot checked 2026-11-17: one page, no plug-in settings or hardware, so no GLOBAL page. Saved projects from
before 2026-11-17 load the moved parameters wrongly - say so in the release notes.
