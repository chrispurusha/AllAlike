# vyDco.c / vyDco.h - notes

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
Osc 3's SQR (`VY_WIDTH_SQUARE`) is an exact half cycle, measured to ±0.0003: its even harmonics sit 62-87 dB down
on the instrument, which a 49.2% pulse could not do.

## 5. polyBLEP
Two-sample polynomial band-limited step, the usual one. A stand-in until the captures say what the edges look
like. The real edges are analogue and slower than a step.

## 6. The wave shapes
An ideal saw, triangle and pulse with polyBLEP edges. The phase resets at the main edge. The pulse leaves the DCO
low for its last `pulseFraction` of the cycle, so that after the mix's inversion (vyPlugin notes §39) it is high
for that fraction, as the instrument's is; the saw comes out of the mix falling and jumping up, as the
instrument's does. Both checked against captures through the same chain (findings, "pulse width").

## 7. APW
Played the other way up from `apw()`'s shape: the instrument's APW is inverted against the plain pulse (polarity
audit, vyPlugin notes §39).

Measured (findings, "APW, corrected"): over a two-cycle period, the first cycle is a plain 50% square whatever the
width, and the second is high on [½ − w, ½] and [½ + w, 1], w from the PW law. At PW 127 (w = ½) that is an
ordinary square; as the width falls it becomes a square an octave down, which is APW's character. The first
model (the width alternating w / 1 − w) matched harmonic levels in places but not this shape, and missed a patch
built on the octave below (P011) by 15 dB. Every edge is band-limited across the two-cycle period.
## 8. Sync
Measured (findings, "sync"): with OSC3 SYNC>OSC2, osc 3 is the master, and every one of its cycles starts osc 2
afresh. Osc 2 holds when it is told to (`syncHold`, set by the plug-in each sample: vyPlugin notes §22) - a saw
at the end of its ramp, a pulse just past its edge, low, as the instrument's - until the next restart. A slave tuned
below the master is cut short by the next restart.

## 9. The gate
`vy_dco_gate()` reads the DCO's current phase as a 50 % square, high for the first half of each cycle - or, at half
rate, for the whole first of each pair of cycles (the cycle counter's parity) - with polyBLEP steps at its edges.
It is X1-/X3-PWM's other input (vyPlugin notes §8): the instrument gates osc 2 with the other oscillator's timing,
whatever that oscillator's shape.

## 10. The read offset
`readOffset` reads the wave that far round the cycle from where its timing is (its edges for sync's first-edge rule,
its wrap and its hold stay where they were). The plug-in sets it to 0.88 on a synced osc 2 (vyPlugin notes §22): a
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
vy_dco_set does the same with Anomalies on: entering the ordinary range from the long one, `flipped` is drawn at
0.68; in the long range, or with Anomalies off, it is false. A flipped pulse is the pulse negated (the same after
the AC-coupled mix). Only the plain pulse: APW, osc 3's square and its triangle (seen stepped when flipped) are not
yet done.


## 13. The Voyager's Wave
With `voyager` set, the DCO plays vyVco's cycle (vyVco notes §1-4) in place of its own shape, and skips its own edge
filter. `vco` holds the cycle, worked out from the Wave each control block. Osc 1 and 2 use their Wave dial plus its
modulation. Osc 3 uses a fixed Wave for each of its shapes (vyPlugin notes §76). Unison, para and the gated pulses
still play the inherited shapes.

## 14. The Voyager's rate (2026-12-17)
A Voyager oscillator (`voyager` set) takes its rate straight from the pitch, 440 Hz at note 69, with no period
counted in clock ticks: the Voyager's are VCOs, and the DCO's lowest pitch (note -36, the clamp in
vy_dco_period_ticks) held osc 3's LO range an octave too high at its bottom - 32' LO played 1.02 Hz where the
Voyager plays 0.51-0.55 (vyPlugin notes §87). The long-period and flip anomalies stay the Pulse 2's.

## 15. A reset (Osc Reset, 2026-12-19)
`vy_dco_reset()` puts an oscillator one sample past a given phase, as a new note's first cycle; the same as
Pulse2Alike's. One sample past, because phase 0 is the main edge: started exactly there, the first sample is the
edge half made, and a declick taking its jump from that half value lets the other half through as a step; a sample
on, the edge is made and the whole jump is the reset's. The cycle count goes back to 0 and a synced slave is neither
held nor about to hold (`held`, `syncHold`, `wrapped` cleared). It leaves the toggle flip (§12), which belongs to the
period and not the note, and the Voyager's Wave state (§13). Only vyPlugin's Osc Reset calls it (vyPlugin notes §126).

## 16. 1-2 Sync's restart (2026-12-22)
`vy_dco_sync()` is called before osc 2's next sample when osc 1's edge falls between that sample and the one after,
`since` samples before the latter. The oscillator then gives the two samples with the edge corrected (vyVco notes §7) and
goes on from the start of its cycle. It used to jump one sample early, uncorrected, and to place the edge by osc 1's rate
without 3-1 FM. Only the Voyager's oscillator has it; OSC3 SYNC keeps §8.
