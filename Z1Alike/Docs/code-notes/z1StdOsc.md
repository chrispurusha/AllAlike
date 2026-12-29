# z1StdOsc.c / .h notes

The Standard oscillator, on OSC 1 or OSC 2: a saw or pulse with a triangle and a sine beside it. Every law was measured on a Z1.

## §1 The waveform
- A saw is the phase with its corner softened: near the jump it eases to nothing, by `pz_ease()` of the distance to the jump times a slope (§13).
- A second saw runs beside it, Wave Form away. Added, the two make a saw or a double saw; subtracted, a pulse whose
  width is Wave Form.
- The triangle is the difference of two parabolas, the sine a round sine (pzParts notes §1). Both enter upside down (§7).
- The sum is held to full scale.

## §2 The controls
Wave and Triangle Level are plain levels, the wave's lifted with the pitch (§8). Wave Form is §6, the Edge §13, and
high up the triangle gives way to a sine (§10). Wave Form glides, once an engine sample.

## §5 Anti-alias
With Anti-alias on, the wave is worked out at four times the rate with a quarter of the step, then low-passed. Wave Form glides once per output sample.

## §6 The Z1's Standard oscillator (2026-12-16)
The Z1's Standard oscillator is §1's, with two differences measured at note 60:
- **Wave Form** is v/100 of full scale not v / 99: with it the Z1's Wave Form +50, +99 and
  a pulse at 50 match harmonic for harmonic (within 0.1 dB).
- **Sine Level** is a third level beside Wave and Triangle (the Ramp Level, which the Z1 calls Triangle Level). It is
  a level of its own: the Z1's sine at 99 is +2.7 dB
  against its saw at Wave Level 99, at every pitch, where the ramp's own sine share (§2, above note 84) would make
  it at the top only.

The Triangle Level has the same extra gain, 1.07 (2026-12-22): at v/99 it was
0.6 dB quiet at every harmonic.

Saw, pulse, sine and Wave Form 50 match the Z1's in shape and within 0.3 dB in level at notes 48, 60 and 72. Wave Form +99 and a pulse at 90 are still off in their
harmonics (rms 31 and 16 dB).

Wave Form +-99 is full scale (2026-12-20). A sawtooth and a pulse through the shaper's thru at Wave Form -99 to +99
on the Z1: at +-99 its saw is an exact octave (odd harmonics at -110 dB) and its pulse silent, a width of nothing,
where v/100 left the odd harmonics 40 dB up and the pulse at -61 dB. In between v/100 stays: v/99 throughout put a
pulse at 90 0.8 dB further off. With 99 at full scale every setting from -75 to +90 is within 0.3 dB of the Z1, the
waveform folded on its period at 0.993-0.999; the saw at +-99 is 1.0 dB quiet. At Edge 0 the thru is 0.5-0.7 dB
quiet at every Wave Form (at Edge 99 it is exact), not modelled.

## §7 The sine and the triangle against the wave (2026-12-22)
The Sine and the Triangle enter the sum inverted against the saw or pulse. At Wave Form 0 both sit a quarter cycle from
the wave's fundamental, so their sign cannot be heard in the levels there, and until 2026-12-22 they were added. With
Wave Form at +61 and -61 it can: a saw at 60 with a sine at 60 had its fundamental at -25.6 and -30.4 dB on the Z1 and at
-30.3 and -25.6 here, exactly the wrong way round.

The Triangle Phase Shift (-99..99, stored signed after the Sine Level) turns the sine and the triangle together against
the wave: 50 is a quarter cycle (exactly a half of the half cycle, as the Z1's other levels), 99 nearly a half; a positive
value moves them forwards. -50 brings the sine into phase with the saw's fundamental, so the two add, and +50 into
opposition. It moved only the sine until 2026-12-22; a saw with a triangle at Shift 50 has its third harmonic 6 dB down.

Checked on twenty takes at key 60 (Captures/Z1/worst-2026-12-22, x067-std): saw and pulse, Wave Form -61, 0 and +61, sine
and triangle at 48-99, each lined up in time on the Z1's and subtracted over fifteen harmonics: the rest is 24-44 dB
down in every one, where the mixed ones had nothing left to subtract (-1 to -8 dB) before.

## §8 The wave's level against pitch (2026-12-18)
The Z1's saw and pulse grow louder up the keyboard while its sine and triangle do not: against the same wave at note
60, +0.4 dB at 72, +1.0 at 84, +2.3 at 96 and +3.2 at 100, every harmonic alike, so the shape is unchanged and only the
level moves. It is the same at Edge 99, 50 and 20, so it is not the edge. Wave Level is scaled by
`(1 - LIFT) / (1 - LIFT x step / middle C's step)`, `LIFT` 0.0328, the denominator held at 0.5 or more (it is near
0.67 at note 100): fitted to a saw at Edges 99, 50 and 20 on keys 74-100 and to the INIT saw, square and pulse
programs on keys 48-96, every one now within 0.2 dB, where they fell up to 3.2 dB short.

Above key 100 the rise eases off (2026-12-22): with y the `LIFT x step` above, the denominator is
`1 - y / (1 + 0.65 y^2)` (`LIFT_BEND`), +3.8 dB at key 105 and +4.9 at 108 against key 60, as on the Z1.

## §10 The triangle's handover to the sine (2026-12-18)
High up the Z1 sets a sine against the triangle. Its fundamental alone moves (the 3rd harmonic falls only 6 dB by
key 100): -29 dB to key 78, -39 at 86, a null of -52 at 90-92, back to -35 at 98 and -33 at 100. Phase Shift moves
none of it (Shift 50 is identical to 0): the triangle and this sine turn together (§7).
Above key 79 a share `hand = (key - 78.97) / 21` grows without limit; the triangle keeps
`1 - 0.7 hand` of its level (nothing from key 109 up) and the sine takes `1.63 hand` of the triangle's scale, in
opposite phase to its fundamental. Fitted on the 1st, 3rd and 5th harmonics at keys 74-100, all within 2 dB; the 3rd fixes how much the
triangle gives up (the parabolic sine carries a 3rd of its own), the fundamental the sine. The Prophecy's law
handed the share across 64 semitones from note 84 and left the fundamental near -34 dB.

## §13 The Standard oscillator's edge (2026-12-22)
Read from a plain saw at Edge 0, 1, 3, 5, 10, 20, 30, 50, 75 and 99 on eight keys, and at one Edge on every key from 30
to 115 (Captures/Z1/modedge-2026-12-22). The Z1's saw is

    p (1 - (1 - min(1, v (1 - |p|)))^2)        v = (Edge + 2) h(key)

The square is exact: folded cycles fit it within 0.1%, where the Prophecy's fourth power left 1-3%. So is Edge + 2, at
every key. `h` is 9.97 to key 34, then 605.6 Hz over the pitch to key 48, drops a fifth there and falls in small steps
until about key 70, and smoothly from there. Up from key 49 this engine draws
`exp(0.514 - 0.9494 o - 0.0443 o^2)`, `o` octaves above middle C, through the steps: rms 2.9% of the width, at most 7% to key 113.
At the very top it is held at 62 Hz over the pitch. Every harmonic then lands within about 0.3 dB of a constant
level to key 96 (the key 60 takes at Edge 0 within 0.9), where Edge 0 and 5 were up to 5 dB off.
The Z1's own output droops by 0.7 dB at 4 kHz and 2.2 at 10 kHz and is back at 0 by 17 kHz; this engine's output does
the same, so it is not part of the oscillator.
