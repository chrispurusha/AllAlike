# prophReedOsc - notes

The Reed oscillator (OSC Set 11, OSC 1), in the instrument's fixed point and in floating point. Built 2026-12-15
for A001 "Airworks"; the fixed-point half follows the instrument's own program word for word.

## §1 The structure

A waveguide reed:

- the breath: the pressure word, smoothed toward its target by 1/128 a sample, plus noise from the oscillator's
  own generator scaled by the smoothed pressure (§2 Noise);
- the pressure difference: the wave returning from the bore plus the breath;
- a state-variable filter on that difference, tuned to the note (§2 Filter); its high-pass output, times the
  smoothed reed word and offset, sets the reed's opening `x`;
- the reed's two regions: below a threshold the opening is `x + c98 (1/2 + x/2)`; above it `1 + 16 (c9A + c99 (x - c9B))`,
  saturated;
- the output: the opening times the pressure difference, a 24-bit sample, written into ONE delay line;
- two fractional taps of that line (linear interpolation): the first returns to a scattering junction
  (coefficient c84), the second passes a one-pole low-pass and the bell's reflection (cA7) back into the junction.

The words keep the instrument's addresses (`c[0x8B]` and so on) so the code reads against the program. The
program also writes the junction's other side to a second region of the delay memory that nothing reads; that
write is left out.

## §2 The words

`v` is a dial 0..99 and `t(v) = v x 32767 / 99`, 50 being exactly 0x4000.

| Word | Law |
|---|---|
| Noise (c89) | `t(Noise Level) x 1312` - exact at 0, 25, 50, 75, 99 |
| Filter (c90) | `2 sin(pi f / 48000)`, `f` the pitch with its modulation |
| Noise low-pass (c12) | `22542508 x note - 270677164`, at most 0x7FFE0002 |
| Taps (c9E/c9F, cA1/cA2) | `k x (samples a period) + b`, whole and fraction, k and b per instrument type (§4) |

The taps were fitted against the reference's words over 14 notes: within 0.03 samples.

## §3 Pressure and reed modulation

Pressure (c85) `= 0x7ADCF5B8 x clamp(EG x A / 99 + LFO x Li / 99 + Source x Si / 99, 0, 1)`, where `A` is the EG
Intensity moved by its own modulator, `clamp(EG Int + EG Mod Int x mod, 0, 99)`. Checked at EG intensities 25, 51,
75 and 99 (exact) and with the modulations at their ends.

Reed (c93) `= the type's word + 0.1715 x Reed Mod Int / 99 x source`: linear, both signs. Each modulator is one of
the Prophecy's mod sources; Pressure EG picks EG1-4, P.EG or A.EG (P.EG is not yet a source here).

## §4 The instrument types

Each of the 13 types loads its own words (junction, filter damping, reed offset and gain, the two regions, the
low-pass and the reflection) and its own two tap lengths. They are the reference's own words, read with the
pressure modulation off.

## §5 Starting

The taps are set as a note starts, from the note's pitch without its modulation, and stay: the reference holds
them through the note while its pitch LFO moves only the filter word. A voice from silence starts with an empty
line and its words at zero, as the reference's do.

## §6 The noise

The program's noise generator: a linear congruence (x5 + 1) through a one-pole low-pass, the same as the Comb
oscillator's.

## §7 Floating point

The same structure in doubles, each stage clipped to -1..1 where the fixed point saturates. Over a second of A001's
reed it stays within 0.00024 RMS of the fixed point.
