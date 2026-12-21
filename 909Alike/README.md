# 909Alike

A drum machine inspired by the Roland TR-909, its voices simulated from the TR-909's service notes: its schematics and
parts list run as circuits, sample by sample, by SynthLib's circuit solver. A VST3 and Audio Unit instrument for macOS
(and Windows).

**Alpha.** Every voice plays: bass drum, snare, low, mid and high toms, rim shot, hand clap, closed and open hats,
crash and ride. No sequencer or factory kits yet; play it from the host. See `Docs/todo.md`.

## The hats and cymbals need your own sample ROMs

On the TR-909 the hats and cymbals are 6-bit samples, read from three mask ROMs (HN61256P) and played through their
own circuits: D/A, envelope, VCA and filters. 909Alike simulates those circuits but does not include the ROMs, which
are not ours to give. With dumps of your own, put the three 32 KB files in

    ~/Library/Application Support/909Alike/Samples/

named as dumps usually are: `hn61256p__c43.ic69` (hats), `hn61256p__c42.ic62` (crash) and `hn61256p__c44.ic54`
(ride); any 32 KB file whose name holds c43, c42 or c44 is taken too. Then reload the plug-in. Without them those four
drums are silent, and the panel says so in amber under its title.

## Playing it

- **Keys** follow the General MIDI drum map: 36 bass drum, 38 snare, 37 rim shot, 39 clap, 41/45/48 the toms, 42 and
  46 the hats, 49 crash, 51 ride.
- **Velocity** is each hit's level up to 100, a normal step; above 100 the hit is accented, by as much as MASTER's
  Accent says at 127.
- **909 tab**: each drum's own knobs (0 to 10, as the TR-909 marks them), then its Level and Pan; MASTER's Accent and
  Volume last. The hats are one circuit, as on the TR-909: either hat cuts the other, and both Decay knobs reach both.
- **GLOBAL tab**: OUTPUTS sends a drum to its own stereo output in place of the main mix; Headroom lowers every
  output; Sample Sets (below).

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
