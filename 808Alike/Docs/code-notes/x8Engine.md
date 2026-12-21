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

Each voice is scaled by its Level and Pan and either summed into Main or written to its own stereo output. Pan is a
balance law, 0 dB both sides at the middle. The mix is 6 dB under the circuits' own scale (`MIX_TRIM`), so that a hit at
full Accent stays under full scale with every Level at 0 dB.
