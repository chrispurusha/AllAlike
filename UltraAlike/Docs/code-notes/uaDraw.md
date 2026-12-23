# uaDraw.c

Since 2026-12-13 the dials, list buttons, toggles, double-click reset, Shift-drag, value menus, the Controls menu's
shared items and the dial-mode and look prefs are SynthLib's table-driven panel, `synthlibPanelUi` (its notes:
`SynthLib/Docs/code-notes/synthlibPanelUi.md`). What stays here is UltraAlike's own part, given to it as hooks: the sample
bar, the waveform, the layer tabs (not shown) and the page tabs, the oversampling button on the SATURATION heading, the
greying and value text from the parameter table, and the keys. A tab shows its layer by moving the panel's parameter
base to the layer's first id. The sections below that describe the dials (Double-click, Toggles, Shift) describe
SynthLib's code now; the numbers are kept so older references still resolve.

## 1. The panel and its instance
The panel is shared by every instance in the process (SynthLib's panel model); `ua_draw_set_user()` names the one
being drawn on each sync, and the panel reaches its sample only through `tUaSampleHost`.

## 2. Prev / Next
Step through the audio files in the current sample's folder, sorted case-insensitively, wrapping. A file that will
not load is passed over silently. The folder is listed again only when it changes. With no sample, Prev/Next opens
the file browser.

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
shows and nothing is lit. End's dial text is a time worked out from the sample here (uaParams §7).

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
(uaPlugin `edited`). The canvas grew to 566 high for the tab row.

## 15. Mute and Clear row
Under each tab, side by side: Mute, lit orange ("Muted") when on, and Clear, which empties that layer after a
confirm (uaPlugin §8) and is greyed on an empty one. A press flips that layer's, whichever is shown, so the edit
names its layer (`tUaEdit.layer`; the plug-in's callers start it at -1, the shown one). The canvas grew to 584 high.

## 16. Oversampling
The instance's, not the shown layer's, so not one of the layer's controls: a "2x Oversample" button on the SATURATION
heading (lit when on; beside it "0.5 ms latency", or "no latency - nothing saturating" while no layer with a sample is
saturating), and Controls > Oversample Saturation 2x - both through the host
interface (`oversampling`, `setOversampling`). Every tab shows the same state.

## 17. Windows paths
A sample's name (the tabs, the sample bar, a load error) and its folder (Prev/Next) are found at the path's last / or
\ - a Windows path from the file browser may use either. Folder listings are joined with /, which Windows takes.

## 18. Bank presets
With a bank in the layer, Prev/Next step its presets (wrapping) rather than the files in its folder, and the
waveform area names the preset - its number, name and zone count - in place of a waveform. Load still opens any
file, so another bank or a sample replaces it.

## 19. Shift for fine adjustment
With Shift held, dragging a dial moves it a quarter as far for the same distance - the same on the Mac and Windows
(SynthLib's panel views read the modifiers on every drag event). Rotary mode, where the dial follows the pointer's
angle, is unchanged. Added across the Alikes 2026-11-14.

## 20. Size, since the tidy
540 high since 2026-11-14 (584 before): with OneShot's third row gone there are two rows of controls, and 540 still
gives the file browser all its rows (§8).

## 21. No tabs
With one layer (uaPlugin §13) the tab row and its Mute and Clear are not drawn - their rectangles stay empty, so no
press reaches them - and the waveform and controls move up 40 into the space. The height stays 540: the file browser
wants it, and the voices' own settings are still to come onto the panel.

## 22. Page tabs
The panel has pages as every Alike does, in their common order - OSC (PITCH, PLAY), AMP (OUTPUT and the amplifier
envelope), GLOBAL (Anti-alias, Polarity, Voice Limit, Steal, Same Note) - one tab each under the waveform, the shown
one lit, acting on the release. FILTER, ENV (the auxiliary envelope), LFO and MOD join as they are built. It was one
page (SAMPLE) with every section on it, OneShot's layout, until 2026-11-16.

## 23. Colours (2026-11-17)
The panel follows `../../Docs/panel-layout.md` (Colours), on SynthLib's defaults (synthlibDefs.h §7). A control that
does nothing in the current mode keeps the grey it had, now SynthLib's `RGB_PANEL_UNAVAILABLE`, and grey means only
that: OUTPUT takes `RGB_SECTION_OUTPUT`, PLAY `RGB_SECTION_PLAY`, the plug-in settings (GLOBAL) `RGB_SECTION_PLUGIN`. An Off button is its section's colour dimmed
(`synthlib_button_off_colour()`) with light text, where it was a light grey that read as unavailable. In a section
table that mixes a shared colour with numbers, the numbers are named (`COLOUR_...`), so uncrustify aligns the table.

## 23. The note played, on the waveform
With a bank preset in the layer, the waveform area shows what the last note played: the line at the top names the
preset, the key (E-mu's names, 60 is C3) and velocity, and how many zones sounded; below it a lane per zone, up to
four, each the zone's whole sample - a column's min and max of left and right averaged, worked out once per sample -
in its voice's colour, the loop tinted between two lines, and a label: voice, sample number, root key, key and
velocity ranges. Until a note is played it shows C1 (key 36) at velocity 100. The audio thread records each note on
a bank layer, and an audition, as one word; the panel reads it on each repaint, so the picture follows the playing.
The zones are chosen by the same test the voices use (uaBankVoice §19). A pop-up for choosing the layers and zones
to look at is to come.

## 24. Zero lines and stereo
Every waveform is drawn about its own zero line: a bank lane's sits in the middle of the lane under its label, where
it used to share one line across the whole display and so sat below every lane's centre. A stereo sample is drawn as
two strips, left over right, each with its own zero line - in a lane and in a loose sample's view - in place of the
two channels averaged, which hid one-sided or out-of-phase material.

## 25. The playhead (owner 2026-12-15)
A white line where the newest note still sounding is - on the waveform for a sample alone (samplerVoice notes §15), and
on each bank lane for the newest note playing that lane's sample (uaBankVoice notes §30) - so a loop can be watched
going round. It is the audio thread's place after its last block, read each frame.

## 26. Stereo pairs in one lane (owner 2026-12-15)
A bank can hold a stereo sound as two mono samples in two zones, one panned each way - most of the library's
Akai-converted banks do (SL n and n+1, panned -0.5/+0.5 or -0.39/+0.39). Such a pair - the same keys and velocities,
equally long, different mono samples, panned at least 0.3 apart each way - is drawn as one lane, left over right,
as a stereo sample is (§24), labelled with both voices and samples; the playhead follows either. A survey of
the owner's library (2026-12-15): of 1,491 random banks, 105 hold such pairs; true stereo samples are in about
four banks of ten; and 397 banks play the SAME sample in two voices (chorus, detune, delay) - those are two zones
and stay two lanes.

## 27. An effect's own settings (2026-12-22)
Picking an algorithm on the EFFECTS page sets its dials to what the instrument gives it (uaEosFx §5). Only a pick from the
list does so: a preset or the host moving the same parameter brings its own values (SynthLib's `chose` hook).
