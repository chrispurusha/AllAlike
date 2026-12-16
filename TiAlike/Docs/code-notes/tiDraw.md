# tiDraw.c - the editor panel

Since 2026-12-13 the page tabs, the sections of dials, list buttons and Off/On buttons, the envelope drawings, the
value menus, double-click reset, Shift-drag, the Controls menu and the dial-mode and look prefs are SynthLib's
table-driven panel, `synthlibPanelUi` (its notes: `SynthLib/Docs/code-notes/synthlibPanelUi.md`, §9-14). What stays
in `tiDraw.c` is TiAlike's own part, given to the panel as hooks: the CLIP light, the meters and oscilloscope, the patch bar with its name field and presets, the transfers to and from the instrument, the wavetable names and the user table's name, the wavetable Prev/Next buttons, and Osc Volume's drive arc. The sections below that describe the dials,
tabs, menus and envelopes now describe SynthLib's code; their numbers are kept because the code still points at some
of them.

## 1. Where it comes from
Pulse2Alike's panel (`p2Draw.c`): the page tabs, sections of dials and list buttons, the menu bar, SynthLib's
popups, and since 2026-10-27 its patch bar, name field and presets. Not here: its hardware link, backup and
arpeggiator steps. The two are close copies, so a fix in one probably belongs in the other - a SynthLib candidate.

## 2. Dragging a dial
A press on a dial grabs it, and SynthLib's panel view hides the pointer and holds it still. The raw movement turns
the dial at `dial_drag_pixels_for_full_range()` per full range, SynthLib's shared policy, so Shift drags slowly. On
release the pointer reappears where it was. The value runs unrounded while it moves, so a continuous parameter
moves smoothly.

## 3. The opening click's release
A menu item is chosen on the release (§5), and SynthLib moves a menu up when it would run off the bottom of the
panel, so a list low on the panel can open its menu under the pointer. The release of the click that opened it is
ignored when the pointer has moved no more than 4 units; the menu stays open for a click of its own. Dragging from
the control into the menu and letting go still chooses.

## 4. Rotary drag
Controls offers Rotary, Vertical and Horizontal, as the sibling editors do. Vertical and Horizontal hide the pointer
and count its movement; Rotary keeps it visible and the dial takes the pointer's angle about its centre (SynthLib's
`calculate_mouse_angle()` / `angle_to_value()`). The panel view asks at each grab which kind of drag it is.

## 5. Menus and popups
The menu bar (tiMenu.c) sits across the top; everything else is 20 units lower. Menus, the file browser and the
dialogues go through SynthLib's synthlibPopups: a press is offered to them front to back first, and a press anywhere
else while a menu is open only closes it. A menu item is chosen on the release, which is why `ti_draw_release`
returns an edit. Keys come from SynthLib's panel view once a click has given it the keyboard.

## 6. Pages and layout
Page tabs across the top, then the page's sections flowing left to right and wrapping onto a new row when the next
would not fit. Layout is recomputed every frame and every press from the page table (tiParams.c) alone, so a page
needs no coordinates and a new section is one table entry. Value menus open in columns of 8 rows.

## 7. Value menus
A list control opens SynthLib's context menu under itself. While it is open, a click belongs to it, choosing or
dismissing, never to the control underneath.

## 8. A dial shown somewhere other than its value
`ti_draw_set_display()` lets the plug-in draw a dial at another position than its own parameter, with its own text,
for a control that follows another - Filter 2's Cutoff following Filter 1's when Link is on. Only the drawing
changes: a drag still moves the parameter itself, from where it is. Nothing here knows which parameters are linked.


## 9. The patch bar
`< Prev`, `Next >`, `Load...` and the name, as Pulse2Alike's. Prev and Next step through the presets (§11). Load...
opens the Load Preset browser (§11), as Presets > Load Preset... does. Opening a file is the File menu's: SynthLib's
file browser on a `.syx` or `.mid`; one Single loads at once; several open the bank browser on that file, in banks of
128, to choose one. Beside the name: the preset (`A012`, `A012*` once edited), or the file and the Single's place in it
(`My Bank 12/128`), the file's name cut to what fits before the panel's right margin.

The file's Singles are read when it is opened and kept until another file is. The instance's file and place are set
on every frame, so that setter reads nothing: it would replace the Singles the bank browser is choosing from with
the current file's.

Save Patch (over the current file) is offered only for a file holding one Single; saving over a bank would write one
Single in place of it. Save Patch As always writes a one-Single `.syx`.

## 10. The name
Ten characters, edited in place: a click starts it, Return or a click elsewhere keeps it, Escape drops it. Either
case, as a Single's name is.

The field itself is SynthLib's `synthlibNameField` (since 2026-12-15, one copy for every product), and File > Rename
Patch... starts the same edit, for a host where the panel is awkward to click into.

Drawn as a button, grey with black text like the tabs, wide enough for ten W's (the widest capital) - the longest
name a Single holds; it lightens while being edited.

## 11. Presets
A001-W128 and any added banks through SynthLib's bank browser, banks of 128 (tiPatch notes §5, §6a). Prev/Next wrap through all of them in the
order the browser lists them under the Sort menu (SynthLib bankBrowser.cpp notes §11, the same sort as the list); from
no preset, Next is the first in that order and Prev the last. Store always confirms, naming what the slot holds; Revert loads the stored preset again.

## 12. Import and export
Import replaces all the presets after a confirm naming how many were found (tiPatch notes §6). Export writes them all as one
`.syx`, which Import reads back.

## 12a. Adding, moving and removing banks (2026-12-11)
Add Banks and the Banks flyout are SynthLib's presetBanks (its notes §7). The editor gives it the folder to open and
follows a move or a removal with its current preset (`banks_changed`), so Store and Revert still mean the preset it
came from; removing the bank it came from leaves it on no preset.

## 13. Names that follow the model
An oscillator's Wave byte is a wave in the Classic and HyperSaw models and a wavetable in the others, so its control carries both lists and shows the one its model selects. The lists end at their last name, which is what sets the length of the menu.

## 14. The instrument's banks
A read goes through the import's confirm, but replaces only the banks it read: the other presets are kept. A write is
always confirmed, and suggests a read first. A progress box shows over the panel while either runs. The transfer is
driven from the editor's frame, so it pauses while the editor is closed and carries on when it opens.

## 15. Categories in the preset browsers
Load Preset and Store Preset sort by category: each single's Category 1 (page B, byte 123) under the 22 names the
instrument shows (Off, Lead, Bass, Pad, Decay, Pluck, Acid, Classic, Arpeggiator, Effects, Drums, Percussion, Input,
Vocoder, Favourite 1-3, Organ, Piano, String, FM, Digital). Category 2 is not shown. A value past the list (a few
presets hold 127) is shown as Off.

## 16. User wavetables
Beside each oscillator's Wave, Prev above Next step through the folder of its user table: the folder's table files
(tiUserTable notes §1), sorted by name without regard to case, the one before or after the current file, wrapping round;
a file that will not load is passed over, and with no table yet either opens the browser. They are live only while
the oscillator reads a table and its Wave is 100, and greyed otherwise (SynthLib's `RGB_PANEL_UNAVAILABLE`). Like
the panel's other buttons they light while held and step only on a release that lands on the same button (SynthLib
buttonPress.h §1, owner 2026-11-17), each keyed by its oscillator and direction (`gTableStepKey`). The Wavetable menu's Load opens the file
browser in the folder of the current table. A Wave set to 100 shows the table's name in place of "User".

The canvas grew from 780 to 810 units wide for them (2026-11-12), so Osc 1 and Osc 2 still share the first row of
the OSC page and the page keeps three rows.

## 17. Double-click a dial
Two presses on the same dial within 0.4 s put it back to its default (the parameter table's, given to the panel at
start by `ti_draw_set_default()`), through the host like any edit, so it can be undone there. The second press does
not grab the dial. As OneShot's (osDraw notes §10), added across the Alikes 2026-11-14.

## 18. Shift for fine adjustment
With Shift held, dragging a dial moves it a quarter as far for the same distance - the same on the Mac and Windows
(SynthLib's panel views read the modifiers on every drag event). Rotary mode, where the dial follows the pointer's
angle, is unchanged. Added across the Alikes 2026-11-14.

## 19. Colours and Off/On buttons (2026-11-17)
The panel follows `../../Docs/panel-layout.md` (Colours), on SynthLib's defaults (synthlibDefs.h §7). Grey means only
a control that does nothing, so no section is grey: PLUG-IN and HARDWARE take `RGB_SECTION_PLUGIN`, OUTPUT
`RGB_SECTION_OUTPUT`, the play sections `RGB_SECTION_PLAY`, the performance controllers `RGB_SECTION_CONTROL`. A choice
of OFF and ON is a button that flips on the release that lands on it (as Nl3Alike's), lit in its section's colour when
on and that colour dimmed (`synthlib_button_off_colour()`) with light text when off. CLIP is the same when not lit.

## 20. Where Osc Volume starts to drive
Up to 64 Osc Volume sets the oscillators' level; past it the level stays and the rest drives the filter's saturation
(tiVoices §7, §17). Past 64 the dial keeps its colour and a darker arc runs from 64 to where it stands, with
the pointer drawn over it, so the drive is seen at a glance (SynthLib's morph-range dial filled the whole face with
the theme's orange, which the plug-in never sets, so it went black and hid the pointer); its text already reads "+n Drv". The Saturation Curve beside Filter 1
chooses what the drive does; with Filter 1 in an analog mode the drive goes to the analog stage instead.

## 21. Menu buttons as wide as their names
A menu button (a choice of more than two) takes the width its longest name needs at the button's text size, from one
column (58) up to two, and its section widens with it; the pages have the room. The mod slots' and LFO assigns'
destinations are the ones that grow. Worked out once per control from its fixed list (the wavetable names that replace
a list for some models do not move the layout). A name still too wide at two columns shrinks to the smallest readable
size (`LABEL_MIN_H`) and then loses letters from its end, rather than run past the box; the menu shows it whole.

## 22. Envelope drawings (2026-12-12)
A section given an envelope (its `envelope` field in tiParams.c) gains `ENV_COLUMNS` columns at its start for
SynthLib's envelope view (its notes), and its dials move along. All four, in the times the unit text gives (a fall drawn to four halves); the amplifier's sustain on its own curve. Sustain Time's slope is drawn flat for now. With a drawing each envelope takes a row, and the panel has three, so the ENV page became ENV 1-2 (Amp, Filter) and ENV 3-4, as MOD 1-3 and MOD 4-6 are. A press on a point grabs it before any dial,
the pointer stays visible (`ti_draw_keeps_pointer`) and the point follows it, snapping to the dial's steps; one drag
can move two parameters (time and level), so an edit carries a second (`paramId2`). The design, and what is still to
draw, are in `AllAlike/Docs/envelope-editor-design.md`.

The filter envelope's four amounts - to Filter 1 and 2 (FILTER's MOD), to Osc 2's pitch and to FM (OSC's KEY AND MOD) - are also on ENV 1-2 beside it (owner, 2026-12-12: an envelope's amount on its own page and on the page it modulates); one parameter, two dials.

## 23. The meters and the oscilloscope (2026-12-12)

At the top right, beside the patch name: a one-cycle oscilloscope of the voices before the effects, a meter of the
same, then the output's left and right meters (where the voices and output are one tap, as in Pulse2Alike, the
voices meter is left out and the rest move right). Drawn every frame from the plug-in's taps, which the panel sync
hands over; nothing is drawn until it has. The drawing is SynthLib's meterView.c; its notes give the law.
