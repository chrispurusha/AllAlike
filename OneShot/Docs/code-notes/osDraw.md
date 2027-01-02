# osDraw.c

Since 2026-12-13 the dials, list buttons, toggles, double-click reset, Shift-drag, value menus, the Controls menu's
shared items and the dial-mode and look prefs are SynthLib's table-driven panel, `synthlibPanelUi` (its notes:
`SynthLib/Docs/code-notes/synthlibPanelUi.md`). What stays here is OneShot's own part, given to it as hooks: the sample
bar, the waveform, the layer tabs, the oversampling button on the SATURATION heading, the
greying and value text from the parameter table, and the keys. A tab shows its layer by moving the panel's parameter
base to the layer's first id. The sections below that describe the dials (Double-click, Toggles, Shift) describe
SynthLib's code now; the numbers are kept so older references still resolve.

## 1. The panel and its instance
The panel is shared by every instance in the process (SynthLib's panel model); `os_draw_set_user()` names the one
being drawn on each sync, and the panel reaches its sample only through `tOsSampleHost`.

## 2. Prev / Next
Step through the audio files in the current sample's folder, sorted case-insensitively, wrapping. A file that will
not load is passed over silently. The folder is listed again only when it changes
(sampleFolder notes §2). With no sample, Prev/Next opens the file browser.

## 3. Waveform
A 512-column min/max of the left and right averaged, over the frames in view (§12) - worked out by the panel when the view
changes, no longer at load. A click on it plays the sample.

## 4. Keys
With no popup open: Left/Up previous, Right/Down next, Space plays. A host may keep some of these for itself.

## 5. The envelope on the waveform
The envelope is stepped over the sample's own length (32 steps a column, so a short attack shows) as though the note
were held throughout. In Gate mode a nominal note off is marked halfway along and the release drawn from it, so the
Release dials show; the real release comes at the real note off. The original sample is drawn dim, the sample
shaped by the envelope over it, and the envelope as a green line. Tune and Keys are not taken into account.

## 6. Start on the waveform
A yellow line where the note starts - snapped as the voice snaps it, through the same `sampler_voices_start_frame()` - with
the part before it dim and the envelope starting there. Gate's nominal note off is halfway from the start to the end.
The controls are 50 units wide so that PITCH, PLAY and OUTPUT (eleven controls) fit one row.

## 7. Reverse on the waveform
The overview is drawn as the sample plays, so with Reverse on it is mirrored, and the envelope and the Start marker
are laid over it in played order.

## 8. Size
860 wide since 2026-11-11, for the third row (STRETCH, FILTER, SATURATION); MAX_PLACED is 64 controls.
760 x 540 since 2026-11-11 (was 640 x 420): the first row of controls takes Reverse, there is room for a third row, and
the file browser lays itself out below the menu bar with all its rows.

## 9. Protect on the waveform
A purple line where the protected part ends, while stretching - snapped, as the copy is built (samplerVoice §11). The waveform and the envelope over it are not redrawn
stretched: the envelope's times stretch with the sample, so the picture is the same.

## 10. Double-click a dial
Two presses on the same dial within 0.4 s put it back to its default (the parameter table's), through the host like
any edit, so it can be undone there. The second press does not grab the dial; the first one does, as any press,
so a little movement between the two is undone by the reset. Added 2026-11-11, when Stretch's x1 proved hard to
find by dragging.

## 11. Toggles
Off / On controls (Keys, Reverse, Snap, Sync) are one button, flipped by the release that lands on it (since 2026-11-14,
as every panel button is - SynthLib buttonPress.h §1; it was the press): lit in the section's colour when On, grey
when Off, and lighter while held. A menu of two entries only got in the way (owner, 2026-11-11). Two-valued controls whose values are
names (Mode, Voices, Type) keep their menu.

## 12. The view: Start to End
The waveform shows what plays - Start to End, snapped as the voice snaps them - with 6% of that span either side,
darker, so what is cut off still shows. The envelope runs from Start and stops at End; Gate's nominal note off is
halfway between. The view's frames go in the text line ("showing ..."). With End at or before Start the whole sample
shows and nothing is lit. End's dial text is a time worked out from the sample here (osParams §7).

## 13. Delay on the waveform
With a Delay, a grey "note on" line where the note is played and a tinted band from it to Start, labelled with the
Delay - the time before anything sounds. The waveform is drawn in the sample's own time, so the Delay (real time) is
turned into the sample's frames and divided by the Stretch multiple; Sync's tempo and Tune are not counted, as for the
envelope (§5). A Delay longer than the sliver before Start widens the view to the left, past the sample's first frame
if need be ("showing" then starts below 0). The band is never thinner than a line, so a microsecond Delay still shows.

## 14. Layer tabs
Four tabs between the sample bar and the waveform: the layer's number, its sample (or "empty") and its keys when not
the whole keyboard; the shown one lit. Everything else on the panel - the sample bar, Load, Prev/Next, the waveform,
every control, Reset - is the shown layer's. The panel keeps every layer's values (`gValues`) and points `gValue` at
the shown one, so the drawing code reads one layer as before; an edit leaves as the shown layer's host id
(osPlugin `edited`). The canvas grew to 566 high for the tab row.

## 15. Mute and Clear row
Under each tab, side by side: Mute, lit orange ("Muted") when on, and Clear, which empties that layer after a
confirm (osPlugin §8) and is greyed on an empty one. A press flips that layer's, whichever is shown, so the edit
names its layer (`tOsEdit.layer`; the plug-in's callers start it at -1, the shown one). The canvas grew to 584 high.

## 16. Oversampling
The instance's, not the shown layer's, so not one of the layer's controls: a "2x Oversample" button on the SATURATION
heading (lit when on; beside it "0.5 ms latency", or "no latency - nothing saturating" while no layer with a sample is
saturating), and Controls > Oversample Saturation 2x - both through the host
interface (`oversampling`, `setOversampling`). Every tab shows the same state.

## 17. Windows paths
A sample's name (the tabs, the sample bar, a load error) and its folder (Prev/Next) are found at the path's last / or
\ (sampleFolder notes §1).

## 18. Shift for fine adjustment
With Shift held, dragging a dial moves it a quarter as far for the same distance - the same on the Mac and Windows
(SynthLib's panel views read the modifiers on every drag event). Rotary mode, where the dial follows the pointer's
angle, is unchanged. Added across the Alikes 2026-11-14.

## 19. Normalise on the waveform
The waveform is drawn at Normalise's gain (samplerSample notes §7), so turning it up grows the sample in the display; the
corner says the gain applied and the most there is ("Normalise +4.2 dB of +8.4"), and says nothing for a sample
already at full scale. Each column shows the extremes of either channel (it was their average), so the zoom matches
what Normalise measures: at 100% the tallest column reaches the top.

## 20. Colours (2026-11-17)
The panel follows `../../Docs/panel-layout.md` (Colours), on SynthLib's defaults (synthlibDefs.h §7). A control that
does nothing in the current mode keeps the grey it had, now SynthLib's `RGB_PANEL_UNAVAILABLE`, and grey means only
that: OUTPUT takes `RGB_SECTION_OUTPUT`, PLAY `RGB_SECTION_PLAY`. An Off button is its section's colour dimmed
(`synthlib_button_off_colour()`) with light text, where it was a light grey that read as unavailable. In a section
table that mixes a shared colour with numbers, the numbers are named (`COLOUR_...`), so uncrustify aligns the table.

## 21. The Global tab (2026-12-15)
A fifth tab, after the four layers'. Its page is osParams §13's sections, with the panel's base at 0 because their ids
are absolute. The sample bar keeps only Play, and the waveform area says what the tab does. A layer's tab reads
"Body" when its Source is Body, and the panel swaps to the Body page (osParams §12) when Source changes, checked on
each draw.

## 22. Preset Prev / Next / Load
At the right of the sample bar: "< Preset" and "Preset >" (named so, beside the sample's own Prev and Next) step through the `.oneshot` files in the folder of the preset last loaded
or saved, sorted as the sample list is and wrapping at either end, followed by that preset's name. With no preset
yet they open the browser. The path is the instance's, saved with the project (osPlugin notes §25); the panel
keeps a copy for the instance it shows and hands every change back. "Load..." beside them opens the browser on presets, as File > Load Preset... does
(CT 2026-12-15); the group sits 26 px further left for it, and the sample's and the preset's names are trimmed to fit.

## 23. Source on the tab
Under each layer's tab are three buttons: Source, Mute and Clear. Source reads Sample, Drum or Body, and is lit
green for a made one (Drum or Body). A click shows that layer and opens the list of the three; with three
choices it is a list, not a flip. Clear on a Drum or Body layer makes it an empty Sample layer.

## 24. One button face
The layer tabs, Global, Source, Mute, Clear and 2x Oversample are drawn with SynthLib's own button
(`synthlib_panel_ui_fitted_button()`), so they take the panel's style: shaded when the dials are, flat otherwise.
They look and light like the panel's own toggles. Each fills the rectangle it is hit-tested on.

## 25. Linear / Min Phase
With 2x Oversample on, a button beside it on the SATURATION heading reads Linear or Min Phase and flips on a click.
Controls > Minimum Phase Oversampling does the same. The note after it gives the latency the host is told: 0.5 ms for
Linear while something saturates, none for Min Phase.

## 26. Wave...
On a Body layer's WAVE heading: Wave... opens the file browser for the layer's Drive wave (osPlugin §19), and the
file's name follows it. With no wave, Drive Mode Wave mixes in a sine. The button is only there while the WAVE
heading is drawn.

## 27. What the browser lists
Each button that opens the file browser sets its filter (SynthLib fileBrowser §7) first. Load... and Wave... list
only audio files OneShot can read (`sampler_sample_is_audio_file()`, the same test as the Sample list). Load Preset and
Save Preset list only `.oneshot` files. Folders always show.

## 28. The tab is the instance's
The tab shown - a layer or Global - belongs to the instance and is saved with the project, in a byte of the
state's flags word that older versions wrote as 0, so an older project opens on layer 1 as it did. The
editor's own variables are shared by every instance in the process, so they only show the tab: picking a tab
stores it in the instance, and whenever the editor opens or is handed another instance it shows that
instance's tab. `os_draw_init` runs before any instance is named, so it shows and never stores - storing
there would write into whichever instance the editor last served, which may be gone (CT 2026-12-15).

## 29. The bars and the levels (CT 2026-12-15)
The top row holds what belongs to the whole instance: the CLIP lamp beside the title (lit for 1.5 s after the
output reaches full scale), the preset's "< Preset", "Preset >" and "Load Preset...", its name, Play (the stack)
and Auto-play, then the oscilloscope and the output's left and right meters at the top right, as the other
Alikes have them (SynthLib's `synthlib_levels_draw`). Auto-play is Play on Load (Controls menu), lit when on:
a sample or preset stepped to or loaded plays once. Under the layer tabs is the shown layer's own row, at the
same x and widths as the preset row so like buttons line up: "< Sample", "Sample >", "Load Sample...", Reset and
the sample's name, labelled with the layer - a Drum or Body layer has no sample, so only Reset shows; on the Global tab it says what Global acts on instead.
A Source button carries a small down arrow: it opens a list.

Every page is laid out in four rows: the page's own sections in the top two, then Pitch with the amp envelope
(and Curve on the Sample page), then Filter, Saturation and Output - so the shared controls are always in the
same place, and Output is last. The canvas grew one row (584 to 718) so the Body page fits.

## 30. Rendering
A Drum or Body layer's sound is made on the loader's thread and kept as a sample in memory, which is what notes
play. While it is being made - after a change to any control it is made from - the layer's row says "rendering to
a sample in memory..." in amber and "Rendering..." shows over the waveform; once installed the row says it is
made from its controls, as a sample in memory (CT 2026-12-15). The plug-in's `making` flag is set around the
render (osPlugin notes §23).

## 31. Init Preset
File > Init Preset... asks, then sets the whole instance as a new one starts (osPlugin notes §24) and shows layer 1.
The preset name becomes "Init", in the folder of the last preset, so < Preset and Preset > still step from there.
The File menu holds only what reads or writes a file, and Init: Init Preset, Load / Save Preset, Load Sample.
Previous / Next in Folder, Play and Reset Controls left it - the panel's buttons, the arrow keys and Space do
those (CT 2026-12-15).

## 32. The playhead (owner 2026-12-15)
A white line on the waveform where the newest note still sounding is, in the sample's frames as played, so a loop
or a Start/End change can be watched working. It is the audio thread's position after its last block (samplerVoice
notes §15), read each frame, and is drawn only while it falls in the view.

## 33. Files dropped on the panel (2027-01-01)

From outside, anywhere on the panel is the layer shown and a tab is its own layer; the tab is outlined while the file is held
there. Several files fill that layer and the ones after it, in one undo step. A preset file loads, and a folder opens in the
browser. From the browser only the tabs, the sample row and the waveform take a drop, so letting go over the list does
nothing.
