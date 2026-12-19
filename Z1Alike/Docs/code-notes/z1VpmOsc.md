# z1VpmOsc.c / .h

The VPM oscillator: OSC 1 whenever the OSC Set puts VPM in slot 1 (Sets 8 and 9: VPM+VPM, VPM+MOD), OSC 2 whenever
it puts one in slot 2 (Sets 3, 6 and 8: Std+VPM, Comb+VPM, VPM+VPM). The fixed-point path is the instrument's
arithmetic word for word; the floating-point path is the same algebra in doubles.

## §1 The program

A modulator and a carrier, each a phase accumulator (a cycle is 2^32). A sample:

- The three slow words - carrier level, modulator level and table shape - each move 1/128 of the way to their
  targets (§3).
- The modulator's phase `p` steps; its triangle is `fold(p)` = `2(|p + 1/2| - 1/2)`, wrapped. Its wave is the phase
  (Saw), the triangle (Tri), the triangle's sign (Squ), the sine of the triangle (Sin), or the other oscillator (§6).
- The carrier's phase steps, and the carrier's reading point is that phase plus the modulator's wave times the
  modulator level plus the oscillator's own last output times Feedback, wrapped: phase modulation.
- That point times the table shape times 16, wrapped and not saturated, is the table's input: Table Shape sets how
  many table cycles fit in one carrier cycle, from 1.125 at 0 to 16 at 99.
- The table: the input itself (Saw), its triangle (Tri), the sine of its triangle (Sin), or that sine times 256,
  saturated (Squ).
- The sine is `x + x (a + b x^2 + c x^4)` of the triangle `x`, with a, b, c the instrument's three words - a
  polynomial for sin(pi x / 2).
- The table's output is windowed by `1/2 + 2u(1 - |u|)`, `u` the reading point plus a half: one at the reading
  point's centre and zero at its ends, so the many table cycles end where they begin. Then times the carrier level.

Checked against the instrument's own program on 523 traced samples (Sin into Sin), and the 16 pairs of waves against
an exact interpreter of that program; the C fixed point equals that, sample for sample, over 92,000 samples covering
every pair, the other oscillator, the extremes of every word.

## §2 The words

- Carrier step: the oscillator's own pitch, as the Standard oscillator's.
- Modulator step: the carrier's, moved by Semi Tone, Fine Tune, Keyboard Track and the pitch modulation (all in
  semitones), and held at most 0x46DC06D3 - in pitch, 74.02 semitones above the instrument's note 60.
- Fine Tune is in 128ths of a semitone, `trunc(fine x 128 / 100)`: 1 is 0.78 cents, 50 is 64/128.
- Keyboard Track moves the modulator by `k/99 x (carrierNote - 67)` semitones, held to an octave either way. The
  carrier's note is the key with the oscillator's own transposition; 67 is the pivot whatever Semi Tone is. 99 makes
  the modulator move two semitones a key, -99 holds it still.
- The levels are 15-bit dial words (as the Comb's, 50 exactly a half); Table Shape is `0x09000000 + 60926 t`, `t` its
  15-bit dial value; Feedback is `v/99` of half scale (§7).
- Wave choices: the program picks its waves by address, the host writing the one chosen.

## §3 The glides

Carrier level, modulator level and table shape glide toward their words: `x += (target - x)/128` a sample. The
steps and Feedback are taken as written.

## §4 Modulation

Carrier Level (EG and source), Table Shape (LFO and source) and Modulator Level (EG and source) move their dials'
15-bit values before their laws, as the Comb's feedback does: `t' = t + floor(t(EG Int) e / 32768) + floor(t(Int) s
/ 32768)`, held to 0..32767. The modulator's pitch source gives `128 x t(Int)/32768 x s/32768` semitones: full
velocity at intensity 99 is 128 semitones (to the top, or down to near silence). Checked against the instrument at
five velocities and three intensities for each target.

The selectors hold mod source numbers: an EG selector 1..6 (EG1..EG4, P.EG, A.EG), an LFO selector 7..10
(LFO1..LFO4). Modulator Level's EG Int. KTrk adds to the EG Int by the key: `EG Int + k (key - 67) / 12`, held to
+-99, pivot G4 as for the modulator's pitch tracking (read off the words at five keys and three settings, 2026-12-16). The sources the engine does not have give nothing
(z1CombOsc §9).

### §4b The second modulations (2026-12-19)
Carrier Level, Table Shape, Modulator Pitch and Modulator Level each have a Mod2 as well, a source and intensity of
their own (z1Params notes §37), added the same way: `+ floor(t(Int2) s2 / 32768)` on the 15-bit value of a level or
the shape, and `128 x t(Int2)/32768 x s2/32768` more semitones on the modulator's pitch.

### §4a Modulator Level's EG Int. KTrk
The Modulator Level's EG Int. KTrk (-99..99) moves the EG intensity with the key, pivoting on G4 (key 67): `EG Int + KTrk x
(key - 67) / 12`, the sum held to -99..99, so at KTrk 99 each octave above G4 adds 99 steps. It is worked out per note, before the
level's law in §4. Read off the words at five keys and three settings (2026-12-16), as §4 says.

## §5 Floating point

Phases and words in doubles, wrapped where the fixed point wraps, saturated where it saturates. Without Feedback it
agrees with the fixed point within -40 dB in every pair of waves. With Feedback the loop through a wrapping phase is
chaotic: the two drift apart sample by sample, and their spectra differ by up to 8 dB in a band - less than the fixed
point differs from itself started one step of phase apart (13 dB).

## §6 The other oscillator, and the rate

Modulator wave OSC is the other oscillator: OSC 1's modulator hears OSC 2's previous sample, OSC 2's hears OSC 1's
sample of the same frame, as the program reads them. Like the Comb, VPM runs at the host's rate in both Anti-alias
modes, with the instrument's aliasing.

## §7 The Z1's modulation is frequency modulation (2026-12-16, 2026-12-18)
The Z1's VPM uses the same table as §1, but its modulator moves the carrier's frequency, not its phase: the carrier's
step gains the modulator's output times a deviation in hertz, which rises as the square of Mod Level and is 19,200 Hz
at 99 - 0.4 of a cycle a sample at 48 kHz.

Measured on the Z1 (2026-12-18) with sine into sine, carrier Shape 0, keys 36-84: the best deviation for each
Modulator Level, fitted alone, is the same at every key - a deviation in hertz - and is the square law's at 5, 15,
30, 60 and 99 (50, 433, ~1,850, ~7,000 and ~19,000 Hz). The same holds at ratio 2 and with Type2. Most cases are
now within 1 dB in level and in harmonics; the few 2-6 dB apart sit near a Bessel null, where a small error moves a
harmonic far. 13,576 Hz, √2 less, was fitted before Type1 was built (§8), against the windowed table.

Feedback is half what the other words would suggest: `v/99` of half scale. At Feedback 10 to 99 the Z1's harmonics 1-14
and ours agree within about 1 dB at keys 36, 60 and 84 (2026-12-18), and to 60 the waves agree in shape too
(correlation 0.999-1.000) - a sine skewing into a saw. From Feedback 70 at a low key and 80 at every key the loop's
gain passes 1 where the wave falls, and the output alternates sample by sample over much of each cycle: a tone at
exactly half the rate, 24 kHz, which by 90 holds most of the Z1's energy. This oscillator does the same, in both
arithmetics, and the voice passes it on; what removes it is the plug-in's output resampler, which keeps its lowpass
(0.952 of the Nyquist frequency) even from 48 kHz to 48 kHz. It cannot be heard, but a level meter or a capture
counts it: up to 7 dB more on the Z1 at Feedback 90-99. The factory programs use Feedback 10-50.

## §8 Wave Shape Type (2026-12-18)
The Z1 has two kinds of table reading (the program's Wave Shape Type, bytes 179 and 231). Type2 is §1's: 1.125 table
cycles at Shape 0 to 16 at 99, under the window. Type1 reads 1 cycle at Shape 0 to 16 at 99 (`0x08000000 + 61441 t`,
99 landing within 2^-13 of 16) with no window, so at Shape 0 the carrier is its plain wave: a saw, a square, a
triangle, a sine. A value of 2 (outside the list) plays as Type1 on the Z1, and the program map reads it so.

Measured on the Z1 with the carrier alone, keys 36-84: Saw, Square, Triangle and Sine at Shape 0 within 0.7 dB, every
harmonic within 0.2 dB, and the same shapes (correlation 0.993-1.000); Type1 Shape 25 and 50 within 0.7 dB and 0.1 dB
in harmonics; Shape 99 a lone 16th harmonic as on the Z1; Type2 Shape 50 and 99 within 0.7 dB. The factory programs
that use VPM moved from about 4 dB quiet to within 1-2 dB.

## §9 The modulator's start (2026-12-18)
A note's carrier starts at zero, its modulator at a random phase. The Z1's FM waves are steady through a note, but
which of them a note plays - the modulator's phase against the carrier's - differs from note to note, even at one key:
the best start phase for ours, fitted per note, fell anywhere in the cycle. The voices draw it from their own seed, so
a render repeats.

## §10 The modulator's other inputs (2026-12-19)
The Z1's Modulator Wave has eight values: Saw, Square, Triangle, Sine, OSC (the other oscillator, §6), Sub OSC, Filter1
and Filter2. The last three were read as OSC until 2026-12-19 (the Prophecy's list stops at OSC); five factory programs
use them. The Sub is its sample as the voice makes it; a filter is its last output sample at word scale, held to
+-1, the way MOD's F.B. hears the voice's last filtered sample. These inputs are taken as the OSC input is - the same
path through the modulator - and their levels into it are not measured on the Z1.
