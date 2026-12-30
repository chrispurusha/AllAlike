# x9Plugin.c, x9Editor.c

The plug-in and its panel, on SynthLib's wrappers and drawn panel.

## 1. The panel

The drums left to right in the TR-909's panel order, each drum's own knobs first, then its Gain (§12), Level and Pan, as the
signal goes; MASTER's Accent and Volume last. Four rows: the bass drum; the snare and the low and mid toms; the high
tom, rim shot, clap and closed hat; the open hat, crash, ride and MASTER. Four tabs: 909 (the drums), SEQ (the sequencer and randomizer, §8, §9),
CIRCUIT (§11) and GLOBAL (each drum's output and the plug-in's own settings). The preset bar and the main meters sit
above the tabs on every page. The extras (§10) are darker than the knobs the instrument has.

## 2. Dials

Every dial has 256 steps. A drum's own knobs read 0 to 10, as the TR-909's panel marks them, and go to the circuit as
0..1 pot travel. Level and Volume are (step / 180) squared: 0 dB at 180, +6 dB at the top, off at 0; Pan reads L50 to
R50 with C at 128. Accent reads in per cent. Volume and Headroom glide (x9Engine.md §4).

## 3. Outputs

Main, then a stereo pair per drum. OWN sends a drum to its pair in place of Main, after its Level and Pan and before
Volume and Headroom; with a host that does not read that pair the drum stays in Main.

## 4. Sample Sets

GLOBAL's Sample Sets, On by default, switches x9Engine.md §3 on; Help > The Panel explains it to the user.

## 5. The samples notice

While any hat or cymbal has none of the user's samples (x9Engine.md §5) the panel says in blue, right of the preset bar, that they are
generated (the owner, 2026-12-30: it must be clear), and Help > Hat and Cymbal Samples says where the user's own files go.

**Hat Samples** (`kHatSamples`, GLOBAL, 2026-12-30, the owner's wish): YOURS, the default, plays the user's where there are any; GENERATED plays
ours in all four, to compare. The notice shows for that
too, and with none of the user's the button reads GENERATED either way. Saved with the project, not in a kit. Not on the MPC's pages, whose GLOBAL page is full.

## 6. Meters

SynthLib's levels (`sllv_*`): the main output's meters, scope and CLIP lamp top right, written after Volume and
Headroom; and, on GLOBAL, a pair of meters under each drum's MAIN/OWN, from x9Engine.md §7 scaled by the same gain. The
ROM notice (§5) moved right of the preset bar to make room.

Those pairs are 220 points tall since 2026-12-30 (28 before; owner): `draw_top()` draws a deeper card behind the OUTPUTS section's.

## 7. Presets

As 808Alike's (its x8Plugin.md §7), in `~/Library/Application Support/909Alike/`: Kits (`Kit Presets.txt`: the 909
tab with its Gains, the extras and the CIRCUIT tab) and Patterns (`Pattern Presets.txt`: Scale, Shuffle, Flam, Accent and the
pattern). No factory presets. The hidden Program parameter loads a kit slot on a host's program change.

## 8. The sequencer

`drumSeq` (SynthLib's `drumSeq.c.md`), as 808Alike's: eleven tracks in the engine's voice order on their own keys (`X9_TRACK_KEYS`: 36, 38, 41, 45,
48, 37, 39, 42, 46, 49, 51), Sync, Scale, Shuffle, Flam and Accent, and a Mute and Solo parameter for each track.

## 9. The randomizer

`drumRand` (SynthLib's `drumRand.c.md`), as 808Alike's. The roles: kick; snare; three toms; rim; clap;
closed hat; open hat; crash; ride. The targets are the hidden Random Targets, a bit a track and bit 11 the total-accent
row.

## 10. The extras

Darker knobs in the drums' own sections, 0 at the middle, an octave (or a factor of four) either way at the ends:

- Tune on the rim shot, clap and both hats: 2^x, in semitones. The hats' clock is shared by the closed and open hat on
  the board, but each keeps its own trim here (tr909Circuit.md §5). The crash and ride already have Tune.
- Decay on the crash and ride: 4^x, a factor on the envelope's length (tr909Metal.md §11).

## 11. The CIRCUIT tab

The parts behind each drum's pitch and decay, named as in the service notes and shown in their units; a dial moves its
part from a quarter to four times the board's value (4^x).

| Section | Parts (board value) |
|---|---|
| BASS DRUM: VCO, ENVELOPES | C14 0.033u, R59 47k, C9 0.33u, C8 0.33u |
| SNARE: VCOS | C69 0.01u, C71 6800p |
| RIM SHOT: BRIDGED-T | C112 0.01u, C115 0.027u, C117 0.0047u |
| LOW TOM: VCOS | C18 22n, C19 33n, C20 12n |
| MID TOM: VCOS | C32 18n, C33 27n, C34 10n |
| HI TOM: VCOS | C97 15n, C102 22n, C103 8.2n |

Every part goes into the voice's settings row, so a change makes its sample sets again.

**BOARD (2026-12-21).** Each section's first place is a custom control (`draw_reset`, `release_reset` in x9Editor.c), a
button the tabs' height and text size: lit while every part of that drum sits at its dial's middle, the board's value,
and a click (on the release, SynthLib synthlibPanelUi.md §19) puts them all back through `synthlib_panel_ui_edit()`, so
the host records each. The buttons are drawn for `kCircuitReset`, a hidden parameter that is never saved, and name their
drum in the control's second name.

## 12. Gain (2026-12-21)

Each drum's section has Gain between its own knobs and its Level: the drive into the mixer, x9Engine.md §8.
`kBdGain`..`kRdGain`, eleven parameters at the end of the list in the engine's voice order, 0..255, default 128.
The dial reads in dB: 0.0 dB at 128, (v - 128) x 20/64 below (-39.7 dB at 1, -inf dB at 0) and x 10/64 above (+19.8 dB at
255), the scale `fx_voice_drive_display_db()` gives; the gain applied is twice what it shows (+39.7 dB at the top).
Gain is in a kit. It acts after the sample sets, so it is not in a voice's settings row and moving it makes no new
renders. GLOBAL's Anti-alias (`kAntiAlias`, at the enum's end, On by default, not in a kit) is its anti-alias form.
Help > Gain, Circuit, Presets, Meters explains it: The Panel was at SynthLib's 32-line alert already.

## 13. Opening on the first preset (2026-12-21)

A new instance opens on each list's first preset (owner): the plug-in has no factory presets, so the first is slot 1
of the user's own file, when there is one (SynthLib `synthlibPresets.c.md` §5). At load, `slp_opening` writes the
sound's (or kit's) values into the defaults of a copy of the parameter table, which the wrapper is given, so a host's
generic panel and a reset agree with what the instance opens on; at create it loads that pattern into the
sequencer. The slot shown starts at 1 then, else none. A host restoring a saved project replaces it all, as before.
With no presets stored, nothing changes.

## 14. Tails: a change of kit (2026-12-22)

Off, a kit change moves the values under ringing drums: no click, but the ring turns into the new kit's, by up to its own level. The owner had
not heard it as a fault and asked for protection as an option, so **Tails is Off by default**. On, what rings goes to `tail`
(x9Engine.md §9) through SynthLib's `synthlibTails`, and plays out with its own Volume and Headroom, on the outputs it was on.
Checks: six changes, live and from Sample Sets, each ringing hit identical to the same hit with no change; the new kit's hits
match a fresh instance's within its own variation. The meters show the tail in the main output, not per drum.
