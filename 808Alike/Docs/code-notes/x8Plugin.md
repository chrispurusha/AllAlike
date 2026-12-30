# x8Plugin.c, x8Editor.c

The plug-in and its panel, on SynthLib's wrappers and drawn panel.

## 1. The panel

The drums left to right in the voices' order (bass drum, snare, the toms, rim shot, clap, closed and open hat,
cymbal, cowbell), each drum's own knobs first, then its Gain (§13), Level and Pan, as the signal goes; MASTER's Accent and Volume
last. The bass drum's knobs go Tune, Decay, Tone: the bridged-T and its decay, then the filter after it. The snare
opens with its Board (§12). GLOBAL's OUTPUTS follow the same order. Four tabs: 808 (the drums), SEQ (the sequencer and randomizer, §8, §9),
CIRCUIT (§11) and GLOBAL (each drum's output and the plug-in's own settings). The preset bar and the main meters sit
above the tabs on every page. The extras (§10) are darker than the knobs the instrument has.

## 2. Dials

Every dial has 256 steps. A drum's own knobs read 0 to 10, as the TR-808's panel marks them, and go to the circuit as
0..1 pot travel. Level and Volume are (step / 180) squared: 0 dB at 180, +6 dB at the top, off at 0; Pan reads L50 to
R50 with C at 128. Accent reads in per cent. Volume and Headroom glide (x8Engine.md §4).

## 3. Outputs

Main, then a stereo pair per drum. OWN sends a drum to its pair in place of Main, after its Level and Pan and before
Volume and Headroom; with a host that does not read that pair the drum stays in Main.

## 4. Sample Sets

GLOBAL's Sample Sets, On by default, switches x8Engine.md §3 on; Help > The Panel explains it to the user.

## 5. Meters

SynthLib's levels (`sllv_*`): the main output's meters, scope and CLIP lamp top right, written after Volume and
Headroom; and, on GLOBAL, a pair of meters under each drum's MAIN/OWN, from x8Engine.md §5 scaled by the same gain, so
a drum shows the same whichever way it goes.

Those pairs are 220 points tall since 2026-12-30 (28 before; owner): `draw_levels()` draws a deeper card behind the OUTPUTS section's.

## 6. Help

Help has The Panel; Gain, Circuit, Presets, Meters; The Sequencer, Editing a Pattern, The Randomizer and About. The three
sequencer topics come from `dsg_help()` (SynthLib drumSeqGrid.c.md §9), shared with 909Alike. SynthLib's alert shows 32 lines,
so a topic stays under that.

## 7. Presets

SynthLib's presets (`slp_*`) and preset bar (`slpb_*`), two lists in `~/Library/Application Support/808Alike/`:

- **Kits** (`Kit Presets.txt`): the sound. The 808 tab's knobs, Gains, Accent and Volume, the extras and the CIRCUIT tab;
  not GLOBAL's outputs, Headroom or Sample Sets, not the sequencer's.
- **Patterns** (`Pattern Presets.txt`): Scale, Shuffle, Flam and Accent, and the pattern itself as text lines
  (SynthLib drumSeq.c.md §10).

There are no factory presets. The hidden Program parameter is a host's program change: a new value loads that kit
slot, on the audio thread at the start of the next block, through the wrapper's own parameter path so the host and
panel follow. A re-send of the same value does nothing. Loading a saved project looks for the kit and the pattern
that are exactly what it brought (SynthLib `synthlibPresets.c.md` §6), and the bar shows none where there is no such preset.

## 8. The sequencer

`drumSeq` (SynthLib drumSeq.c.md), one `tDsPlug` an instance, eleven tracks in the engine's voice order, each played on its
voice's own key (`X8_TRACK_KEYS`), the key a clip uses too. SEQUENCER's dials are Sync (On: follows the host), Scale,
Shuffle (50-75 %), Flam (5-50 ms) and Accent (0-100 %, default 100 %). Mute and Solo for each track are parameters at the
end of the list (`kMute0`, `kSolo0`), saved and automatable; the grid shows them as M and S. The plug-in's own state is
the pattern (SynthLib drumSeq.c.md §11). The sequencer's notes go to the engine before the host's in each block, both sorted by
offset (x8Engine.md §6).

## 9. The randomizer

`drumRand` (SynthLib drumRand.c.md), one an instance, owned by the editor's thread. The roles: kick; snare; three toms; rim; clap;
closed hat; open hat; crash for the cymbal; cowbell. RANDOMIZE's dials are parameters (Density 50 %, Variation 30 %,
Accents 30 %, Soft 25 %, Rolls 15 % by default), and the targets are the hidden Random Targets, a bit a track and bit 11
the total-accent row.

## 10. The extras

Darker knobs in the drums' own sections, each 0 at its middle, an octave (or a factor of four) either way at its ends:

- Tune on the snare, rim shot, clap, both hats and the cowbell: 2^x, shown in semitones (x8Engine.md §6). The
  cowbell's (`kCbTune`, 2026-12-21) runs both its oscillators and its filters together, as a tape would.
- Decay on the closed hat and the three toms: 4^x, shown as a factor.

The middle is the circuit as drawn.

## 11. The CIRCUIT tab

The parts behind each drum's pitch and decay, named as in the service notes and shown in their units at the board's
value in the middle. A dial moves its part from a quarter to four times the board's value (4^x), except the snare's
R200, which the REV 1 board adds and REV 2 lacks: it moves by up to 47k either way from its board's value, never below
nought.

| Section | Parts (board value) |
|---|---|
| SNARE: LOWER RESONATOR | C58 0.056u, C59 0.027u, R197 820k, R196 680 |
| SNARE: UPPER RESONATOR | C60 0.0068u, C61 0.015u, R198 1M, R195 2.2k |
| SNARE: TRIGGER AND TONE | the board and BOARD, R191 10k, R200 none, and the 808 tab's Tone |
| BASS DRUM: BRIDGED-T | C41 0.015u, C42 0.015u, R167 1M, R166 6.8k |
| RIM SHOT: BRIDGED-T | C116 0.0047u, C115 0.0047u, R316 1M, R315 5.6k |
| COWBELL: OSCILLATORS | C6 0.022u, R44 150k, C5 0.018u, R45 100k |
| LOW TOM: BRIDGED-T | C76 0.056u, C78 0.012u, R228 820k |
| MID TOM: BRIDGED-T | C90 0.027u, C92 0.012u, R257 820k |
| HIGH TOM: BRIDGED-T | C103 0.027u, C105 0.0056u, R284 820k |

Three rows: the snare's three sections; the bass drum, rim shot and cowbell; the toms.

The snare's REV 1 board differs in C58 (0.027u), C61 (0.0068u), R191 (8.2k) and R200 (47k); the board swaps the whole
set, and the dials then move from the chosen board's values. Every part goes into the voice's settings row, so a change
makes its sample sets again.

**BOARD (2026-12-21).** Each section's first place is a custom control (`draw_reset`, `release_reset` in x8Editor.c)
drawn as buttons the tabs' height and text size. BOARD is lit while every part of that drum sits at its dial's middle,
the board's value, and a click puts them all back. The snare's place holds two, one above the other: the board in use,
REV 2 or REV 1, which a click flips (the parts keep their dials, each a multiple of the new board's value), and BOARD
under it. Both act on the release (SynthLib synthlibPanelUi.md §19) and write through `synthlib_panel_ui_edit()`, so the
host records every change. The other drums' buttons are drawn for `kCircuitReset`, a hidden parameter that is never
saved, and name their drum in the control's second name; the snare's is drawn for `kSdBoard` itself.

## 12. The snare's board on the 808 tab (2026-12-21)

The SNARE DRUM section opens with Board, REV 2 or REV 1, the same parameter as CIRCUIT's, ahead of the knobs because
the board decides what they act on. Two options, so a click flips it (SynthLib's two-entry choice).

## 13. Gain (2026-12-21)

Each drum's section has Gain between its own knobs and its Level: the drive into the mixer, x8Engine.md §7.
`kBdGain`..`kCbGain`, eleven parameters at the end of the list in the engine's voice order, 0..255, default 128.
The dial reads in dB: 0.0 dB at 128, (v - 128) x 20/64 below (-39.7 dB at 1, -inf dB at 0) and x 10/64 above (+19.8 dB at
255), the scale `fx_voice_drive_display_db()` gives; the gain applied is twice what it shows (+39.7 dB at the top).
Gain is in a kit. It acts after the sample sets, so it is not in a voice's settings row and moving it makes no new
renders. GLOBAL's Anti-alias (`kAntiAlias`, at the enum's end, On by default, not in a kit) is its anti-alias form.
Help > Gain, Circuit, Presets, Meters explains it: The Panel was at SynthLib's 32-line alert already.

## 14. Opening on the first preset (2026-12-21)

A new instance opens on each list's first preset (owner): the plug-in has no factory presets, so the first is slot 1
of the user's own file, when there is one (SynthLib `synthlibPresets.c.md` §5). At load, `slp_opening` writes the
sound's (or kit's) values into the defaults of a copy of the parameter table, which the wrapper is given, so a host's
generic panel and a reset agree with what the instance opens on; at create it loads that pattern into the
sequencer. The slot shown starts at 1 then, else none. A host restoring a saved project replaces it all, as before.
With no presets stored, nothing changes.

## 15. Tails: a change of kit (2026-12-22)

Off, a kit change moves the values under ringing drums: no click, but the ring turns into the new kit's, by up to its own level. The owner had
not heard it as a fault and asked for protection as an option, so **Tails is Off by default**. On, what rings goes to `tail`
(x8Engine.md §8) through SynthLib's `synthlibTails`, and plays out with its own Volume and Headroom, on the outputs it was on.
Checks: six changes, live and from Sample Sets, each ringing hit identical to the same hit with no change; the new kit's hits
match a fresh instance's within its own variation. The meters show the tail in the main output, not per drum.

## 16. Which of its two sounds a track plays (2026-12-22)

Three toms, the rim shot and the clap share a circuit with the congas, claves and maracas. Five parameters, saved with the
kit, choose; `track_key()` turns a track of the sequencer into the key of the sound chosen (64, 63, 62, 75, 70). A key played
from MIDI always has its own sound, and a dragged clip still has the first sound's keys.
