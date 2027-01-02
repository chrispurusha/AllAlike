# x9Engine.c

The engine around the circuits in `src/`: notes in, the mixed and routed voices out. Ours, made for the plug-in
(2026-12-21); nothing in it is the instrument's.

## 1. The rate

The circuits run at twice the host's rate below 80 kHz (88.2 or 96 kHz at 44.1 or 48) and at the host's rate from
88.2 kHz up: the solver wants the higher rate. Each voice goes through SynthLib's half-band low-pass (`halfband.c`)
on its way back down, before its level and pan, so a voice sent to its own output is filtered the same. The filter's
34 host samples are reported as latency; at 88.2 kHz and up there is none. A change of rate rebuilds the circuits and
the sample sets, off the audio thread.

## 2. Keys and velocity

Keys follow the General MIDI drum map: 36 bass drum, 38 snare, 37 rim shot, 39 clap, 41/45/48 the toms, 42 and 46 the hats, 49 crash, 51 ride; 35, 40, 43, 47, 50, 44, 52, 55, 57, 53 and 59 double the nearest. A note off does nothing: every drum runs its own course.

Velocity is our own law: a normal step's gate is 12.25, the accent DAC's code 21 (tr909Circuit.md §3), so velocity v up to 100 gives 12.25 v / 100; from 100 to 127 it rises to 12.25 + 24.25 x Accent, 36.5 (code 63) at full Accent. Accent is a 0..1 knob, default a half.

## 3. Sample sets

SynthLib's `sampleSets.c` (its notes, `SynthLib/Docs/code-notes/sampleSets.c.md`): a worker thread renders each
drum's hits on a second circuit (the shadow), given the knobs the live circuit was given through each voice's
settings row (`tSsetRow`: the three knobs, then Accent), and a hit takes a render whose row signature still matches.
A drum's knobs or Accent moving change its signature, so its hits play live until new renders are made. A render is
made at the internal rate and passes the same half-band filter as a live hit.

The hats are one circuit: a hat played from a set stops the circuit's hats, and either hat cuts the other's set. The
crash and ride share an accent latch on the board (tr909Metal.md §6), which lifts one by 1.6 dB while the other runs; a
cymbal is rendered alone, so one played from a set takes that 1.6 dB while the other sounds, live or from a set.

## 4. The mix

Each voice, after its Gain (§8), is scaled by its Level and Pan and either summed into Main or written to its own
stereo output. Pan is a balance law, 0 dB both sides at the middle. The mix is at the circuits' own scale; GLOBAL's
Headroom, -6 dB by default as in every Alike (owner, 2026-12-21; until then a fixed 6 dB trim here and Headroom at 0 dB), keeps a hit at
full Accent under full scale with every Level at 0 dB.

**Changes glide.** Level, Pan and (in the plug-in) Volume and Headroom reach a new value over 10 ms, evenly in decibels
(`tFxRamp`, SynthLib fxModules.md §S3), as Gain does, so a kit change no longer clicks on a drum still ringing (owner,
2026-12-21: they stepped at the block's edge, up to full scale when a kit moved Level up and Gain down). Gain and Level take the
same time so their product never swells between the two kits. A silent voice takes its level at once.

## 5. The hats' and cymbals' samples

The hats and cymbals read 6-bit codes from three 32 KB mask ROMs (tr909Metal.md §3), which do not ship. A drum
whose samples the user has not given plays a stand-in of ours (§5b). Once a process, the first instance looks in the user's folder (`x9_sample_folder()`: /Users/Shared/ChrisPurusha/909Alike/Samples, on Windows
`C:\Users\Public\ChrisPurusha\909Alike\Samples`):

- Dumps: `hn61256p__c43.ic69` (hats), `hn61256p__c42.ic62` (crash) and `hn61256p__c44.ic54` (ride), then any 32 KB file
  whose name holds c43, c42 or c44. A byte holds the code in its top six bits; the file's order is the counter's.
- Audio files, a WAV or AIFF per drum (2026-12-21), used before a dump. `x9_file_drum()` tells the drum from the name:
  the word ch, oh, cr or rd; a word starting crash or ride; or, its letters run together, closedhat, hatclosed,
  openhat, hatopen and their hihat and hh forms. Of several files for a drum, the first by name.

An audio file is brought to the memory's clock with Tune in the middle, so it plays at its own pitch there: 33.3 kHz
for the hats, 34.4 kHz for the cymbals (measured by playing a sine from the memory). Its loudest sample takes the D/A's
whole range, codes 1 to 63 about 32. It fills the drum's place as p.5's table has it: 24576 codes for the open hat,
8192 for the closed, 32768 each for the crash and ride. A longer file is cut there with a 64-code fade; a shorter one
is followed by code 32. From there it is the machine's sample: the envelope, VCA and filters shape it, and either hat
cuts the other. Checked with sines of 800 to 1500 Hz at 22.05, 44.1, 48 and 96 kHz: each within 1 Hz of its file.

A drum with neither plays our stand-in, and the panel says so (x9Plugin.md §5).

### 5a. On the Akais

The folder is `AllAlike Samples/909Alike` at the top of the drive the plug-in is on. There is no panel to say so, so the
first instance makes it, with a read-me naming the files (2026-12-27; as OneShot does). `./mpc-install <address> samples`
copies this Mac's own there. The files are read once a process: the machine has to be switched off and on.

### 5b. Stand-ins (2026-12-30)

`x9Metal.c` (its notes) fills `gOurs`, the same three memories with all four drums ours, and `gRom` starts as a copy of it before the user's
files go over it. `x9_stand_ins()` points the circuits at one or the other, so the two can be compared; it is in the four drums' settings rows, so
their sample sets are made again. The change is at once, in a ringing hit too.

## 6. Tune, Decay and the CIRCUIT parts (2026-12-21)

The extras and the CIRCUIT tab reach the circuits through three calls, each passing on only a change:

- `x9_tune()`: the rim shot and clap run faster or slower than the engine's clock, ratio 0.5 to 2, as 808Alike's
  (its x8Engine.md §6): stepped `ratio` times a frame on average and read between their last two samples. The hats
  and cymbals are tuned by their sample clock instead (`tr909c_clock()`, tr909Circuit.md §5), which is how their
  pitch is set on the board; the ratio is kept beside the parts so a new circuit gets it back.
- `x9_decay()`: `tr909c_decay()` for the crash and ride (tr909Metal.md §11).
- `x9_parts()`: the CIRCUIT dials as ratios to the board's values, through `tr909c_bd_parts()`, `_sd_parts()`,
  `_tom_parts()` and `_rs_parts()`.

All three go into the voice's settings row, so each changes the voice's signature and its sample sets are made again;
the worker applies them to the shadow circuit before each render. A change of rate re-applies them to the new
circuits. Events are kept in time order as they arrive, since the host's notes and the sequencer's meet in one block.

## 7. Meters

`x9_render()` also writes, when given a buffer, each voice's stereo pair after its Level and Pan, whether it goes to
Main or to its own output. The plug-in meters those pairs (x9Plugin.md §6).

## 8. Gain: a drive per voice (2026-12-21)

Each voice goes through SynthLib's `fxVoiceDrive` (its notes, `SynthLib/Docs/code-notes/fxModules.md`, section
fxVoiceDrive) before its Level and Pan: the plug-in's Gain (x9Plugin.md §12), a gain into a soft ceiling. It runs at the
circuits' rate, on the voice's sum of live circuit and set, before the half-band filter, so the harmonics the ceiling
makes above the host's half rate are filtered on the way down rather than folded back.

**The ceiling** is 2.0 in the voice's own units: what reaches the main output as full scale with the voice's Level at
0 dB, centre pan, Volume at 0 dB and Headroom at its default -6 dB. A normal hit (velocity up to 100) peaks
under 1.2 (the clap 1.12, the others 0.12 to 0.64), under the knee (0.7 of the ceiling), so Gain's middle leaves it alone; turning Gain up
drives it into the ceiling. The ceiling sits after the sets, so moving Gain makes no new renders.

**Not the module's suggested value.** The module's notes give a ceiling that comes out at 0.351 of full scale with
Level at the top; with this mix (Level's top +6 dB, Headroom 0 dB) that is 0.175 in the voice's units, below
the normal peak of every drum but the hats and cymbals (0.51 to 1.12), so Gain's middle would already flatten
them, by 10 dB on the bass drum.

**Its middle.** With Anti-alias on (GLOBAL, `x9_antialias()`; On by default) the stage is level to 0.2 dB up to 20 kHz: the drive
puts back the top its averaging takes (SynthLib fxModules.md §V3; until 2026-12-21 it cost up to 1.4 dB from 15 to
20 kHz). Off is the plain curve: Gain's middle then leaves every hit sample for sample as it was, bar those that
pass the knee, and a hard-driven one folds about 19 dB more.

## 9. A change of kit (2026-12-22)

`x9_hand_over()` leaves what sounds in a second engine, the tail, and starts this one at rest with the same settings, which the
new kit's values then move. The circuits are about 3.9 MB, so they are pointers: the engine's goes to the tail, the spare
comes back as a copy of `rest`, the circuit as it starts (40 to 200 us, on the audio thread, once a change). The tail shares the engine's sample sets and
gives back its hits' references in `x9_tail_end()`.

**A voice is let go of as soon as it is silent** (the owner): one not sounding at the change never enters the tail (`done`), each other leaves it when it
finishes, and with nothing sounding there is no tail at all. "Sounding" is the circuit's `tr909c_sounding()`, not
`awake`: a circuit stays awake for up to half a second of silence, and wakes to settle when a value moves. For the same reason `rest` is
marked settled: when all of them woke at once the 808 cost 800 us more a block of 128 for half a second; now nothing measurable (the
909 about 190 us, its snare settling).

## 10. Renders only, on the MPC (2026-12-25)

`ALIKE_SETS_ONLY=1` (AllAlike's `do-mpc`) builds an engine whose live circuits are never stepped: every hit comes from the sample sets, with
SynthLib's `sset_nearest()` filling in while an exact one is made, and nothing sounding until a drum's first render is ready (each drum is asked
for at velocity 100 at the start, so in the first seconds after loading). On this Mac's M4 the kit went from 60 % of a core at the start to
under 2 %. Four renders a set and 64 MB of them, against 8 and 256 MB on the desktop. The Sample Sets switch does nothing there.
