# 909Alike

A drum machine inspired by the Roland TR-909, its voices simulated from the TR-909's service notes: its schematics and
parts list run as circuits, sample by sample, by SynthLib's circuit solver. A VST3 and Audio Unit instrument for macOS
(and Windows). Not affiliated with or endorsed by Roland.

**Alpha.** Every voice plays: bass drum, snare, low, mid and high toms, rim shot, hand clap, closed and open hats,
crash and ride. A sequencer and randomizer of its own; no factory kits yet. See `Docs/todo.md`.

It is also an application for the Mac, to play without a DAW: see [The applications](../Docs/applications.md).

## The hats and cymbals need your own samples

On the TR-909 the hats and cymbals are 6-bit samples, read from three mask ROMs (HN61256P) and played through their
own circuits: D/A, envelope, VCA and filters. 909Alike simulates those circuits but does not include the samples, which
are not ours to give. Put your own in

    ~/Library/Application Support/909Alike/Samples/

(on Windows, `%APPDATA%\909Alike\Samples`; on an Akai MPC or Force, `AllAlike Samples/909Alike` at the top of the
drive - step by step in [mpc.md](../Docs/mpc.md)), as either or both of:

- **Audio files**, a WAV or AIFF for each drum, named for it: `Closed Hat.wav`, `Open Hat.wav`, `Crash.wav`, `Ride.wav`,
  or `CH`, `OH`, `CR`, `RD`. Any sample rate, 8 to 32 bits, mono or stereo. Each becomes the 909's own 6-bit samples, so
  Tune, Decay and the rest work on it; with Tune in the middle it plays at its own pitch. There is room for 0.25 s of
  the closed hat, 0.74 s of the open hat and 0.95 s of the crash and ride.
- **Dumps of the ROMs**, the three 32 KB files named as dumps usually are: `hn61256p__c43.ic69` (hats),
  `hn61256p__c42.ic62` (crash) and `hn61256p__c44.ic54` (ride), or any 32 KB file whose name holds c43, c42 or c44.

A drum's audio file is used before a dump. The files are read when the host first loads 909Alike, so restart the host
after a change. A drum with neither is silent, and the panel says so in amber under its title.

## Playing it

- **Keys** follow the General MIDI drum map: 36 and 35 bass drum, 38 and 40 snare, 37 rim shot, 39 clap, 41/43,
  45/47 and 48/50 the toms, 42 and 44 the closed hat, 46 the open hat, 49 crash (52, 55, 57 too), 51 ride (53, 59 too).
- **Velocity** is each hit's level up to 100, a normal step; above 100 the hit is accented, by as much as MASTER's
  Accent says at 127.
- **909 tab**: each drum's own knobs (0 to 10, as the TR-909 marks them), then its Gain, Level and Pan; MASTER's
  Accent and Volume last. The hats are one circuit, as on the TR-909: either hat cuts the other, and both Decay knobs reach both.
  The darker knobs are additions: Tune on the rim shot, clap and hats (an octave either way) and Decay on the crash
  and ride.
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

The preset bar keeps two lists, Kits (the sound) and Patterns, in `~/Library/Application Support/909Alike/`. A host's
program change loads a kit. No factory presets yet.

**Tails** on **GLOBAL** (off by default) lets drums still ringing when the kit changes end in their old sound. Off, a
ringing drum turns into the new kit's.

## CIRCUIT tab

The parts behind each drum's pitch and decay, named and valued as in the service notes, each from a quarter to four
times the board's value. Each drum's BOARD lights while its parts are the board's and puts them back on a click.

## Sample Sets

A circuit costs a good deal to run: every voice live takes about a quarter of a core in a busy pattern. With Sample
Sets On (the default) each drum's hits are also rendered in the background, from the same circuit, and kept in
memory: up to eight of each drum, setting and velocity. A hit then plays one of those, picked at random and never the
one just played, so a pattern still varies as the circuits do; the same pattern takes under 3 % of a core. Until a
drum's renders are ready, and for a moment after its knobs or Accent move, the circuit itself plays while fresh renders
are made. The renders take memory, some tens of megabytes in a busy pattern. Off runs every hit live.

## Building

`./do-plugin` builds and installs `909Alike.vst3` and `909Alike.component` (`aumu A909 CPur`); see
`../SynthLib/Docs/build.md`. The circuits' notes are in `Docs/code-notes/`.

GPLv3. See [LICENSE](../LICENSE).
