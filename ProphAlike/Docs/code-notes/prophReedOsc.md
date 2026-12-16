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
| Filter (c90) | `2 sin(pi f x tune / 48000)`, `f` the pitch with its modulation, `tune` per instrument type (§4) |
| Noise low-pass (c12) | the mixer's Noise filter word (voices notes §32), the same coefficient |
| Taps (c9E/c9F, cA1/cA2) | `k x (samples a period) + b`, whole and fraction, k and b per instrument type (§4) |

The taps were fitted per type against the reference's words at keys 48, 60 and 72 with every pitch modulation
off: exact for ten types, within 0.03 samples for types 1, 8 and 9. An earlier fit taken from programs that
moved their pitch was 1-2 % out. The noise low-pass was a straight line in the key fitted on one program; the
reference writes the mixer's own word there (A01 0x2175BD14 against our 0x2176A4E2).

## §3 Pressure and reed modulation

Pressure (c85) `= P(type) x clamp(EG x A / 99 + LFO x Li / 99 + Source x Si / 99, 0, 1)`, where `A` is the EG
Intensity moved by its own modulator, `clamp(EG Int + EG Mod Int x mod, 0, 99)`, and `P(type)` the type's full
pressure (§4): 0x7ADCF5B8 for type 10, from 0.36 (type 4) to 1.04 (type 11) of that for the others. Checked at EG
intensities 25, 51, 75 and 99 (exact), with the modulations at their ends, with the EG Intensity's modulator at
both ends (additive), at velocities 127, 100 and 64 (no effect of its own), and with the sum over 1 (clamped
before the scale).

Reed (c93) `= the type's word + R(type) x f(Reed Mod Int) x source` (§3a). Each modulator is one of
the Prophecy's mod sources; the Pressure EG selector is a source number (0 Off, 1-4 EG1-EG4, 5 P.EG), checked one
value at a time against the reference.

### §3a The reed modulation's scale

`R(type)`, the reed word's move at full intensity and a full source, is the type's own: 0.39394, 0.35352, 0.35854,
0.20198, 0.49996, 0.49996, 0.25252, 0.63632, 0.13130, 0.20198, 0.19190, 0.14136 and 0.79794 for types 0 to 12 (very
nearly n/99 for whole or half n: 39, 35, 35.5, 20, 49.5...). One constant, 0.1715, stood in for all of them before
2026-12-16, so types far from type 10 had a fraction or a multiple of their reed movement. `f(i)` is `i / 99`, both
signs, for every intensity checked (1, 2, 5, 10 ... 98, 99) except 50, which gives exactly one half where 49 and 51 sit
on `i / 99`.

## §4 The instrument types

Each of the 13 types loads its own words (junction, filter damping, reed offset and gain, the two regions, the
low-pass and the reflection), its own two tap laws, the filter's tuning and the full pressure. The words are the
reference's own, read with the pressure modulation off. The filter's `tune` is the ratio of the reference's c90 to
`2 sin(pi f / 48000)` at the nominal pitch, constant across keys: 0.84 (type 11) to 1.03 (type 2), so on types 6, 7,
9 and 11 the filter sits 2.5-3 semitones below the note. The full pressure is the reference's c85 with a Pressure EG
at 99 and Intensity 50, against type 10's.

## §5 The taps follow the note

The reference rewrites the taps every few milliseconds from the note's own pitch: its key, transposition and
glide. Neither the bender, the pitch LFO nor the pitch modulation source moves them; on Airworks a Pitch EG swinging
the filter word by 19 semitones left the taps where they were. They move only the filter word. On AltoSax's onset
the taps and the filter moved together by half a semitone and settled together, which a glide fits; that case is
not settled. A voice from silence starts with an empty line and its words at zero, as the reference's do.

Airworks's taps and filter both sit 0.05 semitones above the law of §4. Copying AltoSax's bytes into it a block at a
time moves that by about 0.01 per block (its LFO and EG block, its Reed block) and no single byte does it; not
traced further.

## §6 The noise

The program's noise generator: a linear congruence (x5 + 1) through a one-pole low-pass, the same as the Comb
oscillator's.

## §7 Floating point

The same structure in doubles, each stage clipped to -1..1 where the fixed point saturates. Over a second of A001's
reed it stays within 0.00024 RMS of the fixed point.

## §8 Smooth Bending

Smooth Bending moves the taps as well as the filter, by `s` semitones: the bender reaches only the filter (§5), so
Smooth Bending is what lets a Reed bend without the breath breaking. `s` is in voices notes §43. Against the
reference on AltoSax with the bender, CC#16 and aftertouch as sources, in all three directions and at Intensity 0,
1, 2, 6 and 12, the sounding pitch agrees within 0.02 semitones (0.08 at the bender's extremes).

## §9 The words land every 195 samples

The instrument writes the Reed's words (pressure, filter, taps, reed, noise) on its control tick, about every 194
samples, as it does the filter cutoff (voices notes §23), and the DSP holds each until the next. The voice does the same:
it works the words out as the note starts and then every 195 samples, and holds them between.

This decides the reed's regime, not just its timing. A fast pressure attack lands in one write, a step the DSP's own
smoothing (c86) rounds only a little, and a strongly blown type such as 10 is kicked into its full, bright oscillation.
The same attack followed every 32 samples is a ramp over 2 ms, which settles the same reed into a weak, nearly sine
oscillation 15 dB short in its upper harmonics - the "dark Airworks" that the words themselves never explained. Shown by
driving the FIXED program with the reference's own word stream (exact, 0.1 dB) and then with only the pressure replaced
by the ramp (the dark result).
