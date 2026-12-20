# p2Dco.c / p2Dco.h - notes

## 1. The pitch origin
Pitch 0 is MIDI note −36, so a MIDI note is `n·256 + 36·256`. The range is 196 semitones (`0..0xC400`).

## 2. The base periods
The period of each semitone of the bottom octave, in two-tick units, is `floor(24 MHz / f)`, with `f` the
equal-tempered frequency of MIDI note `i − 36`. `tools/dcocheck` checks the law against the frequencies captured
from the instrument (design §2.1).

## 3. The period law
`(base − slope·frac/256) >> (octave + 1)`. The period, not the frequency, is interpolated between semitones,
which is design §2.1's 0.7 cent. Integer arithmetic throughout, so the reproduction lands on whole-tick periods,
which is what the captured pitches agree with.

## 4. The pulse width
design §2.2: the pulse is high for ((W + 512)·W >> 15) / 65536 of the cycle, W = PW << 8 (at most `0x7E00`, 49.2%),
the same at every pitch - measured to ±0.001 at PW 40-127 on C4 and F#4 (findings, "pulse width", 2026-10-23).
Osc 3's SQR (`P2_WIDTH_SQUARE`) is an exact half cycle, measured to ±0.0003: its even harmonics sit 62-87 dB down
on the instrument, which a 49.2% pulse could not do.

## 5. polyBLEP
Two-sample polynomial band-limited step, the usual one. A stand-in until the captures say what the edges look
like. The real edges are analogue and slower than a step.

## 6. The wave shapes
An ideal saw, triangle and pulse with polyBLEP edges. The phase resets at the main edge. The pulse leaves the DCO
low for its last `pulseFraction` of the cycle, so that after the mix's inversion (p2Plugin notes §39) it is high
for that fraction, as the instrument's is; the saw comes out of the mix falling and jumping up, as the
instrument's does. Both checked against captures through the same chain (findings, "pulse width").

## 7. APW
Played the other way up from `apw()`'s shape: the instrument's APW is inverted against the plain pulse (polarity
audit, p2Plugin notes §39).

Measured (findings, "APW, corrected"): over a two-cycle period, the first cycle is a plain 50% square whatever the
width, and the second is high on [½ − w, ½] and [½ + w, 1], w from the PW law. At PW 127 (w = ½) that is an
ordinary square; as the width falls it becomes a square an octave down, which is APW's character. The first
model (the width alternating w / 1 − w) matched harmonic levels in places but not this shape, and missed a patch
built on the octave below (P011) by 15 dB. Every edge is band-limited across the two-cycle period.
## 8. Sync
Measured (findings, "sync"): with OSC3 SYNC>OSC2, osc 3 is the master, and every one of its cycles starts osc 2
afresh. Osc 2 holds when it is told to (`syncHold`, set by the plug-in each sample: p2Plugin notes §22) - a saw
at the end of its ramp, a pulse just past its edge, low, as the instrument's - until the next restart. A slave tuned
below the master is cut short by the next restart.

## 9. The gate
`p2_dco_gate()` reads the DCO's current phase as a 50 % square, high for the first half of each cycle - or, at half
rate, for the whole first of each pair of cycles (the cycle counter's parity) - with polyBLEP steps at its edges.
It is X1-/X3-PWM's other input (p2Plugin notes §8): the instrument gates osc 2 with the other oscillator's timing,
whatever that oscillator's shape.

## 10. The read offset
`readOffset` reads the wave that far round the cycle from where its timing is (its edges for sync's first-edge rule,
its wrap and its hold stay where they were). The plug-in sets it to 0.88 on a synced osc 2 (p2Plugin notes §22): a
restart that moved the phase itself put a second pulse into osc 2 at 7 semitones over osc 3, where the instrument
plays one.

## 11. The pulse's edge
A pulse's edges are softer on the instrument than the saw's reset: against a saw that matches to 0.4 dB from 1 to
16 kHz, osc 1's pulse came out 1.4 dB bright at 8 kHz and 3 dB at 16 kHz. Pulse and APW go through a one-pole at
16 kHz (PULSE_EDGE_HZ). On a loud pulse the filter's saturation sharpens the edge again, even open, so normal-mode
pulses at full Level keep about +2.4 dB at 16 kHz (2026-10-25); the paraphonic voices, 11 dB quieter, take it whole.

## 12. The toggle flip (2026-11-06, an anomaly)
On the instrument a pulse can come up complemented - high for 1 - w of the cycle instead of w - and stay so. Its
period decides it: below about 183 Hz (a period over 0x10000 ticks of the 12 MHz clock) the oscillator is counted out
in steps with its pin set explicitly, and the pulse is always the right way up; on the change from there into the
ordinary range a toggle can be lost (findings 2026-11-06, "what flips the pulse"). Measured from note 48 up, 41 of
60 changes came up complemented (5/6 just above the threshold, 3/6 at notes 72-84); a change between two notes
above the threshold keeps the state; any note below it rights it. The odds also depend on the note it came from
(from 36 or 43: 0/7 to 55-60, 5/5 to 67-72), which is the timer's phase at the change - not modelled.
p2_dco_set does the same with Anomalies on: entering the ordinary range from the long one, `flipped` is drawn at
0.68; in the long range, or with Anomalies off, it is false. A flipped pulse is the pulse negated (the same after
the AC-coupled mix). Only the plain pulse: APW, osc 3's square and its triangle (seen stepped when flipped) are not
yet done.


## 13. A reset (Osc Reset, 2026-12-19)
`p2_dco_reset()` puts an oscillator one sample past a given phase, as a new note's first cycle. One sample past,
because phase 0 is the main edge: started exactly there, the first sample is poly_blep's half-made edge (§5), and a
declick taking its jump from that half value lets the other half through as a step and then drags a full step's
offset after it (a 5 ms dip on PARA-8, 2026-12-19); a sample on, the edge is made and the whole jump is the reset's.
The APW and half-rate gate count (`cycle`) goes back to 0, so the first cycle is the plain one, and a synced slave is
neither held nor about to hold (`held`, `syncHold`, `wrapped` cleared; the caller works `syncHold` out again before
the slave's next sample). It leaves the pulse's edge filter (`edgeState`, §11) to carry on, so the edge stays soft
across the jump, and the toggle flip (`flipped`, §12), which is the period's business, not the note's. Only
p2Plugin's Osc Reset calls it (p2Plugin notes §76).
