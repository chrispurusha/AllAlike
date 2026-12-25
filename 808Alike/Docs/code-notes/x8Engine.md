# x8Engine.c

The engine around the circuits in `src/`: notes in, the mixed and routed voices out. Ours, made for the plug-in
(2026-12-21); nothing in it is the instrument's.

## 1. The rate

The circuits run at twice the host's rate below 80 kHz (88.2 or 96 kHz at 44.1 or 48) and at the host's rate from
88.2 kHz up: the solver wants the higher rate. Each voice goes through SynthLib's half-band low-pass (`halfband.c`)
on its way back down, before its level and pan, so a voice sent to its own output is filtered the same. The filter's
34 host samples are reported as latency; at 88.2 kHz and up there is none. A change of rate rebuilds the circuits and
the sample sets, off the audio thread.

## 2. Keys and velocity

Keys follow the General MIDI drum map: 36 bass drum, 38 snare, 37 rim shot, 39 clap, 41/45/48 the toms, 64/63/62 the congas (the toms' alternates), 75 claves and 70 maracas (the rim shot's and clap's), 42 and 46 the hats, 49 cymbal, 56 cowbell; 35, 40, 43, 47, 50, 44, 51, 52, 55 and 57 double the nearest. A note off does nothing: every drum runs its own course.

Velocity is our own law: a normal step's trigger is 4 V (`tr808c_hit()`, tr808Circuit.md §3), so velocity v up to 100 gives 4 v / 100 V, which the circuit plays softer (its own law); from 100 to 127 it rises to 4 + 10 x Accent V. Accent is a 0..1 knob, default a half.

## 3. Sample sets

SynthLib's `sampleSets.c` (its notes, `SynthLib/Docs/code-notes/sampleSets.c.md`): a worker thread renders each
drum's hits on a second circuit (the shadow), given the knobs the live circuit was given through each voice's
settings row (`tSsetRow`: the three knobs, then Accent), and a hit takes a render whose row signature still matches.
A drum's knobs or Accent moving change its signature, so its hits play live until new renders are made. A render is
made at the internal rate and passes the same half-band filter as a live hit.

The claves and maracas sound beside the rim shot and clap, so each of those two drums has a pair of playing sounds,
one per key. The closed hat chokes an open hat played from a set over 150 ms to -60 dB, as the circuit's own choke
does; while the circuit's open hat rings, a closed hat plays live so that the circuit chokes it.

## 4. The mix

Each voice, after its Gain (§7), is scaled by its Level and Pan and either summed into Main or written to its own
stereo output. Pan is a balance law, 0 dB both sides at the middle. The mix is at the circuits' own scale; GLOBAL's
Headroom, -6 dB by default as in every Alike (owner, 2026-12-21; until then a fixed 6 dB trim here and Headroom at 0 dB), keeps a hit at
full Accent under full scale with every Level at 0 dB.

**Changes glide.** Level, Pan and (in the plug-in) Volume and Headroom reach a new value over 10 ms, evenly in decibels
(`tFxRamp`, SynthLib fxModules.md §S3), as Gain does, so a kit change no longer clicks on a drum still ringing (owner,
2026-12-21: they stepped at the block's edge, up to full scale when a kit moved Level up and Gain down). Gain and Level take the
same time so their product never swells between the two kits. A silent voice takes its level at once.

## 5. Meters

`x8_render()` also writes, when given a buffer, each voice's stereo pair after its Level and Pan, whether it goes to
Main or to its own output. The plug-in meters those pairs (x8Plugin.md §5); nothing else reads them.

## 6. Tune, Decay and the CIRCUIT parts (2026-12-21)

The extras and the CIRCUIT tab reach the circuits through three calls, each passing on only a change:

- `x8_tune()`: a voice run faster or slower than the engine's clock, ratio 0.5 to 2 (an octave either way). The voice's
  circuit is stepped `ratio` times a frame on average, and the frame reads between its last two samples (linear
  interpolation). Pitch and length move together, as a tape's would; the circuit's own laws are untouched. The noise
  the circuit hears is stepped once a frame, so a voice run faster hears it held for its extra samples.
- `x8_decay()`: `tr808c_decay()`, a factor on the parts that set a voice's decay (tr808Circuit.md §13 and the hats').
- `x8_parts()`: the CIRCUIT dials, through `tr808c_part()` as ratios to the board's values, or for the snare through
  `tr808c_snare()` as its whole set of values (its board is chosen in the plug-in).

All three go into the voice's settings row (`ROW_TUNE`, `ROW_DECAY`, `ROW_PARTS`), so each changes the voice's
signature and its sample sets are made again; the worker applies them to the shadow circuit before each render, and a
render is made at the same ratio through the same interpolation as a live hit. A change of rate re-applies them to the
new circuits.

Events are kept in time order as they arrive, since the host's notes and the sequencer's meet in one block.

## 7. Gain: a drive per voice (2026-12-21)

Each voice goes through SynthLib's `fxVoiceDrive` (its notes, `SynthLib/Docs/code-notes/fxModules.md`, section
fxVoiceDrive) before its Level and Pan: the plug-in's Gain (x8Plugin.md §13), a gain into a soft ceiling. It runs at the
circuits' rate, on the voice's sum of live circuit and set, before the half-band filter, so the harmonics the ceiling
makes above the host's half rate are filtered on the way down rather than folded back.

**The ceiling** is 2.0 in the voice's own units: what reaches the main output as full scale with the voice's Level at
0 dB, centre pan, Volume at 0 dB and Headroom at its default -6 dB. A normal hit (velocity up to 100) peaks
under 0.9 (the rim shot 0.84, the others 0.13 to 0.50), under the knee (0.7 of the ceiling), so Gain's middle leaves it alone; turning Gain up
drives it into the ceiling. The ceiling sits after the sets, so moving Gain makes no new renders.

**Not the module's suggested value.** The module's notes give a ceiling that comes out at 0.351 of full scale with
Level at the top; with this mix (Level's top +6 dB, Headroom 0 dB) that is 0.175 in the voice's units, below
the normal peak of every drum but the hats (0.36 to 0.84), so Gain's middle would already flatten them, by
6 dB on the bass drum.

**Its middle.** With Anti-alias on (GLOBAL, `x8_antialias()`; On by default) the stage is level to 0.2 dB up to 20 kHz: the drive
puts back the top its averaging takes (SynthLib fxModules.md §V3; until 2026-12-21 it cost up to 1.4 dB from 15 to
20 kHz). Off is the plain curve: Gain's middle then leaves every hit sample for sample as it was, bar those that
pass the knee, and a hard-driven one folds about 19 dB more.

## 8. A change of kit (2026-12-22)

`x8_hand_over()` leaves what sounds in a second engine, the tail, and starts this one at rest with the same settings, which the
new kit's values then move. The circuits are about 3.2 MB, so they are pointers: the engine's goes to the tail, the spare
comes back as a copy of `rest`, the circuit as it starts (40 to 200 us, on the audio thread, once a change). The tail shares the engine's sample sets and
gives back its hits' references in `x8_tail_end()`.

**A voice is let go of as soon as it is silent** (the owner): one not sounding at the change never enters the tail (`done`), each other leaves it when it
finishes, and with nothing sounding there is no tail at all. "Sounding" is the circuit's `tr808c_sounding()`, not
`awake`: a circuit stays awake for up to half a second of silence, and wakes to settle when a value moves. For the same reason `rest` is
marked settled: when all of them woke at once the 808 cost 800 us more a block of 128 for half a second; now nothing measurable.

## 9. Renders only, on the MPC (2026-12-25)

`ALIKE_SETS_ONLY=1` (AllAlike's `do-mpc`) builds an engine whose live circuits are never stepped: every hit comes from the sample sets, with
SynthLib's `sset_nearest()` filling in while an exact one is made, and nothing sounding until a drum's first render is ready (each drum is asked
for at velocity 100 at the start, so in the first seconds after loading). On this Mac's M4 the kit went from 60 % of a core at the start to
under 2 %. Four renders a set and 64 MB of them, against 8 and 256 MB on the desktop. The Sample Sets switch does nothing there.
