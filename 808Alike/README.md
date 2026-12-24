# 808Alike

A drum machine inspired by the Roland TR-808, every voice simulated from the TR-808's service notes: its schematics
and parts list run as circuits, sample by sample, by SynthLib's circuit solver. A VST3 and Audio Unit instrument for
macOS (and Windows). Not affiliated with or endorsed by Roland.

**Alpha.** Every voice plays: bass drum, snare, the three toms and their congas, rim shot and claves, hand clap and
maracas, cowbell, cymbal, open and closed hats. A sequencer and randomizer of its own; no factory kits yet. See
`Docs/todo.md`.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).

## Playing it

- **Keys** follow the General MIDI drum map: 36 bass drum, 38 snare, 37 rim shot, 39 clap, 41/45/48 the toms,
  64/63/62 the low, mid and high congas, 75 claves, 70 maracas, 42 and 46 the hats, 49 cymbal, 56 cowbell.
- **Velocity** is each hit's level up to 100, a normal step; above 100 the hit is accented, by as much as MASTER's
  Accent says at 127.
- **808 tab**: each drum's own knobs (0 to 10, as the TR-808 marks them; BD Tune is an addition), then its Gain,
  Level and Pan; MASTER's Accent and Volume last. The snare's Board flips between its two boards, REV 2 and REV 1. The
  darker knobs are additions: Tune on the snare, rim shot, clap, hats and cowbell (an octave either way) and Decay on
  the closed hat and toms.
- **Gain** drives a drum into a soft ceiling before its Level, a drive of our own: 0.0 dB, the middle, leaves a normal
  hit as it is; turned up, the hit grows louder until it meets the ceiling, then rounds and flattens. The dial reads
  the drive's own scale, -inf to +19.8 dB; the gain is twice that.
- **GLOBAL tab**: OUTPUTS sends a drum to its own stereo output in place of the main mix; Headroom lowers every
  output; Sample Sets (below).

## The sequencer (SEQ tab)

A step sequencer of its own: a row for each drum, sixteen steps to a variation, eight variations A-H played in turn
as chosen. It follows the host's transport and puts every step on its exact sample at any tempo and sample rate, loops
included; with Sync Off, or the host stopped, START (or MIDI keys 22 and 23) runs it on its own. Keys 12-19 play a
variation alone.

- **Steps**: normal, soft, accented, flammed, or divided into 2, 3 or 4 hits; a total-accent row over them all.
- **Each row**: its own last step (so drums loop their own lengths), its own scale (1/16, 1/32, 1/8T, 1/16T) and
  shuffle, mute and solo.
- **Editing**: view 1, 2, 4 or 8 variations side by side; select a run of steps, rotate it; cut, copy, paste or clear
  a variation.
- **DRAG MIDI** drags the pattern onto a host's track as a MIDI clip.
- **Randomizer**: GEN writes a new pattern, MOD varies the one there, UNDO takes either back. Density, Variation,
  Accents, Soft and Rolls steer it, and it writes only the drums chosen (a lamp beside each name; ALL and NONE).
  Each drum writes like itself: the kick on the beats, the snare on two and four, the hats on the eighths.

## Presets

The preset bar keeps two lists, Kits (the sound) and Patterns, in `~/Library/Application Support/808Alike/`. A host's
program change loads a kit. No factory presets yet.

**Tails** on **GLOBAL** (off by default) lets drums still ringing when the kit changes end in their old sound. Off, a
ringing drum turns into the new kit's.

## CIRCUIT tab

The parts behind each drum's pitch and decay, named and valued as in the service notes, each from a quarter to four
times the board's value. Each drum's BOARD lights while its parts are the board's and puts them back on a click. The
snare can be either of its two boards, REV 1 or REV 2, flipped here or on the 808 tab.

## Sample Sets

A circuit costs a good deal to run: every voice live takes about a quarter of a core in a busy pattern. With Sample
Sets On (the default) each drum's hits are also rendered in the background, from the same circuit, and kept in
memory: up to eight of each drum, setting and velocity. A hit then plays one of those, picked at random and never the
one just played, so a pattern still varies as the circuits do; the same pattern takes under 3 % of a core. Until a
drum's renders are ready, and for a moment after its knobs or Accent move, the circuit itself plays while fresh renders
are made. The renders take memory, some tens of megabytes in a busy pattern. Off runs every hit live.

## Building

`./do-plugin` builds and installs `808Alike.vst3` and `808Alike.component` (`aumu A808 CPur`); see
`../SynthLib/Docs/build.md`. The circuits' notes are in `Docs/code-notes/`.

GPLv3. See [LICENSE](../LICENSE).
