# prophCombOsc.c / .h notes

The Comb Filter oscillator, on OSC 1 or OSC 2 as the OSC Set has it. Its laws are fitted to a Prophecy.

## §1 The structure
An input wave and a noise go into two comb filters in series. Each is a delay line a period long, read between two samples by an
all-pass, whose output passes a three-tap low-pass (Loop LPF) and is fed back. The second comb is fed the first's
input and a little of its loop, and its own is what is heard. Both lines are read before either is written.

## §2 The controls
- Feedback bends as `1 - (1 - v)^2`.
- Input Gain runs from 0.05 to 0.40 and never past what the Feedback leaves, so at Feedback 99 nothing gets in.
- Loop LPF is the weight of the middle tap: at 99 the loop loses nothing, at 0 it is the mean of a sample's two
  neighbours.
- Input Wave Form is a saw, a square (a hard-driven triangle) or a triangle.

## §3 The glides
The feedback and the length ease to a new value over about 5 and 9 ms, so a change of note slides the comb a little.

## §4 The noise
Through a one-pole low-pass that opens with the pitch and is fully open from about key 63.

## §5 Keeping the level
A high feedback rings louder. A small share of the loop, half the sixth power of the feedback, moves level from the input to
the output and holds the whole roughly steady.

## §7 Starting
A comb on the instrument never stops: between notes it runs on the program's settings. A voice here runs only while it plays. So a voice
from silence first runs its comb at the note's pitch with its modulation at rest, for as long as the loop needs to
come within 60 dB of full, 4800 samples at most. That matters most where a note's modulation takes the Feedback to the top, where
nothing more gets in and the comb sounds only with what it held.

Notes struck together share a budget, two whole runs refilled as the plug-in plays, so that a chord in a small block does
not overrun it. A note that restarts a sounding voice keeps its lines and glides.

A program that rests at Feedback 99 lets nothing in at rest either. What the instrument plays then is what its comb kept
from the program before, which is not modelled.

## §8 The rate
The comb runs at the host's rate with Anti-alias on or off: at four times the rate it would need four times the
line. The glides and the noise's low-pass are per sample, set for 48 kHz.

## §9 Feedback modulation
The EG's and the source's values, each times its intensity, move the dial before its curve (§2). The values are made once a
sub-block. A source's scale is in voices notes §22. A Mod.EG selector is stored 1-6, not 0-5 (prophPatch §9).

## §10 Two at once
Each Comb has its own lines, glides and noise.
