# z1StdOsc.c notes

The Standard oscillator, OSC 1, from the instrument's own arithmetic: the fixed point is checked word for word, and every control word against its law at every step (2026-12-12).

## §1 The waveform
The phase P is a wrapping 32-bit word, a cycle being 2^32. Near the wrap a saw is P x (1 - (1 - E)^4), where E is the distance to the wrap times the Edge word times 1024, clipped at 1.
- The second saw runs at P + Wave Form + 1/2 - 1/2 for SAW, or + Wave Form - 1/2 - 1/2 for PULSE, and is weighted by +1/2 or -1/2. The first saw plus the second makes a saw, a double saw or a pulse whose width is Wave Form.
- The ramp is offset - P^2 + (1/2 - |P2|)^2: a triangle for SAW, the pulse's integral for PULSE.
- The sine is (P - 1/2)(1 - |P - 1/2|).
- The output is sine x Q + ramp x R + wave x (saw1/2 + saw2), saturated.
- Wave Form glides one pole toward its word, once a sample (k1 0x00FFFFFF, k2 0x7F000000).

## §2 The words
- Wave Level: v/99 of full scale, halved for SAW.
- Ramp Level: v in 32767ths, written x.x; 50 is exactly a half.
- Wave Form: the same, signed, without the special case.
- Edge: a per-note table h times 662e - 2 below 50, 32768 at 50, 662e - 4 above. Edge 0 counts as 1.
- The note is the pitch to the cent, with the table indexed at its ceiling. The step 16530145 is the table's note 60.
- High up the triangle gives way to a sine, §10.

## §3 Fixed point
The steps follow the program. Products go through the multiplier's A port, with the low 8 bits gone and the result >> 15. The 48-bit accumulator is read out shifted and saturated. Shift 4 applies twice and then shift 2 for E, which is 1024 x Edge x distance.

## §4 Floating point
The same algebra with no truncation. It stays within 2e-3 of the fixed point.

## §5 Anti-alias
With Anti-alias on, the same words run at four times the rate with a quarter of the step, so the waveform is the instrument's sampled finer, then low-passed. Wave Form glides once per output sample.

## §6 The Z1's Standard oscillator (2026-12-16)
The Z1's Standard oscillator is §1's, with two differences measured at note 60:
- **Wave Form** is v/100 of full scale (v x 32767 / 100), not v in 32767ths: with it the Z1's Wave Form +50, +99 and
  a pulse at 50 match harmonic for harmonic (within 0.1 dB).
- **Sine Level** is a third level beside Wave and Triangle (the Ramp Level, which the Z1 calls Triangle Level). Its
  word is a separate one, v/99 x 0.536 in 32767ths (half, so 99 fits the word), added at four times the ramp's sine:
  the Z1's sine at 99 is +2.7 dB
  against its saw at Wave Level 99, at every pitch, where the ramp's own sine share (§2, above note 84) would make
  it at the top only.

Saw, pulse, sine and Wave Form 50 match the Z1's in shape and within 0.3 dB in level at notes 48, 60 and 72. The
triangle has the Z1's shape but is 0.4-0.7 dB quiet, and Wave Form +99 and a pulse at 90 are still off in their
harmonics (rms 31 and 16 dB).

## §7 Triangle Phase Shift (2026-12-18)
The Triangle Phase Shift (-99..99, stored signed after the Sine Level) turns the sine against the saw: 50 is a quarter
cycle (exactly a half of the half cycle, as the Z1's other levels), 99 nearly a half, a positive value backwards.
With no shift the sine sits a quarter cycle behind the saw's fundamental; -50 brings it into phase, so the two add,
and +50 into opposition, so a sine a little weaker than the saw's fundamental all but cancels it. Measured on a
sawtooth with Sine Level 60 at -50, 45 at +50 and a square with 99 at -50, keys 36-96: the fundamental's level and
phase against the second harmonic, and the whole level within 0.3 dB to key 72. Without the shift the first was
2.5 dB quiet and the second 5.5 dB loud. Whether the triangle moves with it is not yet measured, so it is applied
to the sine alone.

## §8 The wave's level against pitch (2026-12-18)
The Z1's saw and pulse grow louder up the keyboard while its sine and triangle do not: against the same wave at note
60, +0.4 dB at 72, +1.0 at 84, +2.3 at 96 and +3.2 at 100, every harmonic alike, so the shape is unchanged and only the
level moves. It is the same at Edge 99, 50 and 20, so it is not the edge. Wave Level's word is scaled by
`(1 - LIFT) / (1 - LIFT x step / middle C's step)`, `LIFT` 0.0328, the denominator held at 0.5 or more (it is near
0.67 at note 100): fitted to a saw at Edges 99, 50 and 20 on keys 74-100 and to the INIT saw, square and pulse
programs on keys 48-96, every one now within 0.2 dB, where they fell up to 3.2 dB short. So that a pulse at Wave
Level 99 still fits its word once lifted, the word is held at half for both waves and a pulse's products are doubled.

Edge 0 is still quiet: a saw at Edge 0 on keys 74-100 sits 3.5-5.7 dB under the Z1, its shape right, as if the Z1's
Edge 0 word were 1.6 (key 80) to 2.0 (key 100) times the one this engine uses (Edge 1's).

## §9 The lowest Edges (2026-12-18)
A full saw at Edge 0 or 1 is duller here than on the Z1, and more so the lower the key: the Z1's harmonics stood
4-17 dB above ours at keys 36-60 and 3-6 dB above at 72-86, and its level 1-4 dB higher, while Edge 5, 10 and 20 agreed
within 1 dB everywhere. The edge word the Z1 needs at Edge 0 follows the per-note table to the power 1.29 at every key
measured (36-84, within 0.1 in the logarithm), so the step has a floor, `EDGE_FLOOR_STEP x (table / 32768)^0.29`:
2320 at key 36 and 1000 at key 84, against Edge 1's 660 and Edge 5's 3308. Above Edge 4 the floor never binds. With it,
Edge 0 lands within 0.5 dB and its harmonics within 2 dB at keys 36-86; Edge 1 within 1-3.5 dB (the Z1's Edge 1 is a
shade brighter than its Edge 0). The Ring, Cross and Sync oscillators share this law above their own Edge 0.

## §10 The triangle's handover to the sine (2026-12-18)
High up the Z1 sets a sine against the triangle. Its fundamental alone moves (the 3rd harmonic falls only 6 dB by
key 100): -29 dB to key 78, -39 at 86, a null of -52 at 90-92, back to -35 at 98 and -33 at 100. Phase Shift moves
none of it (Shift 50 is identical to 0), so the handover's sine is computed unshifted, apart from the Sine Level's.
Above oscillator note 85 (key 79) a share `hand = (note - 85) / 21` grows without limit; the triangle keeps
`1 - 0.7 hand` of its level (nothing from note 115 up) and the sine takes `1.63 hand` of the triangle's scale, in
opposite phase to its fundamental. The sine's word is held at a quarter and read x4, as the Sine Level's is, since it
passes 1. Fitted on the 1st, 3rd and 5th harmonics at keys 74-100, all within 2 dB; the 3rd fixes how much the
triangle gives up (the parabolic sine carries a 3rd of its own), the fundamental the sine. The Prophecy's law
handed the share across 64 semitones from note 84 and left the fundamental near -34 dB.
