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

Each voice is scaled by its Level and Pan and either summed into Main or written to its own stereo output. Pan is a
balance law, 0 dB both sides at the middle. The mix is 6 dB under the circuits' own scale (`MIX_TRIM`), so that a hit at
full Accent stays under full scale with every Level at 0 dB.

## 5. The sample ROMs

The hats and cymbals read 6-bit codes from three 32 KB mask ROMs (tr909Metal.md §3), which do not ship. Once a process,
the first instance looks in `~/Library/Application Support/909Alike/Samples/` for `hn61256p__c43.ic69` (hats),
`hn61256p__c42.ic62` (crash) and `hn61256p__c44.ic54` (ride), then for any 32 KB file whose name holds c43, c42 or c44.
A dump's byte holds the code in its top six bits; the file's order is the counter's. A missing ROM leaves its voice
silent, and the panel says so (x9Plugin.md §5).
