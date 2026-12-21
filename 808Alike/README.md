# 808Alike

A drum machine inspired by the Roland TR-808, every voice simulated from the TR-808's service notes: its schematics
and parts list run as circuits, sample by sample, by SynthLib's circuit solver. A VST3 and Audio Unit instrument for
macOS (and Windows).

**Alpha.** Every voice plays: bass drum, snare, the three toms and their congas, rim shot and claves, hand clap and
maracas, cowbell, cymbal, open and closed hats. No sequencer or factory kits yet; play it from the host. See
`Docs/todo.md`.

## Playing it

- **Keys** follow the General MIDI drum map: 36 bass drum, 38 snare, 37 rim shot, 39 clap, 41/45/48 the toms,
  64/63/62 the low, mid and high congas, 75 claves, 70 maracas, 42 and 46 the hats, 49 cymbal, 56 cowbell.
- **Velocity** is each hit's level up to 100, a normal step; above 100 the hit is accented, by as much as MASTER's
  Accent says at 127.
- **808 tab**: each drum's own knobs (0 to 10, as the TR-808 marks them; BD Tune is an addition), then its Level and
  Pan; MASTER's Accent and Volume last.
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

`./do-plugin` builds and installs `808Alike.vst3` and `808Alike.component` (`aumu A808 CPur`); see
`../SynthLib/Docs/build.md`. The circuits' notes are in `Docs/code-notes/`.

GPLv3. See [LICENSE](../LICENSE).
