# z1VpmOsc.c / .h

The VPM oscillator: OSC 1 whenever the OSC Set puts VPM in slot 1 (Sets 8 and 9: VPM+VPM, VPM+MOD), OSC 2 whenever
it puts one in slot 2 (Sets 3, 6 and 8: Std+VPM, Comb+VPM, VPM+VPM). Its laws were measured on a Z1.

## §1 A sample
- The modulator is a phase of its own, read as a saw, triangle, square or sine, or it is another signal (§6, §10). It moves
  the carrier's step (§7).
- The carrier's reading point is its phase plus the oscillator's own last output times Feedback, wrapped.
- Table Shape folds the cycle: the reading point is multiplied by `folds` and wrapped, so that several cycles of the carrier's
  wave fit into one of the note's.
- With Wave Shape Type2 a window, full over the middle of the cycle and nothing at its ends, joins one folded cycle to the next (§8).

## §2 The controls
- The modulator's pitch is the carrier's moved by Semi Tone, Fine Tune, Keyboard Track and its modulation, up to a top note.
- Keyboard Track turns about key 67 and moves the modulator an octave at most either way: at 99 it goes two semitones a key, at -99 it
  stands still.
- Table Shape is §8, Feedback §7. The Carrier Level is a plain level.

## §3 The glides
Carrier level, modulator level and folds glide (pzParts notes §3).

## §4 Modulation
Carrier Level (EG and source), Table Shape (LFO and source) and Modulator Level (EG and source) are each moved by their modulators times
their intensities, before the dial becomes a level. The pitch source moves the modulator by 128 semitones at full.
The selectors hold mod source numbers: an EG selector 1..6 (EG1..EG4, P.EG, A.EG), an LFO selector 7..10.

### §4b The second modulations (2026-12-19)
Carrier Level, Table Shape, Modulator Pitch and Modulator Level each have a Mod2 as well, a source and intensity of
their own (z1Params notes §37), added the same way.

### §4a Modulator Level's EG Int. KTrk
The Modulator Level's EG Int. KTrk (-99..99) moves the EG intensity with the key, pivoting on G4 (key 67): `EG Int + KTrk x
(key - 67) / 12`, the sum held to -99..99, so at KTrk 99 each octave above G4 adds 99 steps. Measured at five keys and three settings (2026-12-16).

## §6 The other oscillator, and the rate

Modulator wave OSC is the other oscillator: OSC 1's modulator hears OSC 2's previous sample, OSC 2's hears OSC 1's
sample of the same frame. Like the Comb, VPM runs at the host's rate in both Anti-alias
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

Feedback is `v/99` of half scale. At Feedback 10 to 99 the Z1's harmonics 1-14
and ours agree within about 1 dB at keys 36, 60 and 84 (2026-12-18), and to 60 the waves agree in shape too
(correlation 0.999-1.000) - a sine skewing into a saw. From Feedback 70 at a low key and 80 at every key the loop's
gain passes 1 where the wave falls, and the output alternates sample by sample over much of each cycle: a tone at
exactly half the rate, 24 kHz, which by 90 holds most of the Z1's energy. This oscillator does the same, and the voice passes it on; what removes it is the plug-in's output resampler, which keeps its lowpass
(0.952 of the Nyquist frequency) even from 48 kHz to 48 kHz. It cannot be heard, but a level meter or a capture
counts it: up to 7 dB more on the Z1 at Feedback 90-99. The factory programs use Feedback 10-50.

## §8 Wave Shape Type (2026-12-18)
The Z1 has two kinds of table reading (the program's Wave Shape Type, bytes 179 and 231). Type2 is §1's: 1.125 table
cycles at Shape 0 to 16 at 99, under the window. Type1 reads 1 cycle at Shape 0 to 16 at 99 with no window, so at Shape 0 the carrier is its plain wave: a saw, a square, a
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
use them. The Sub is its sample as the voice makes it; a filter is its last output sample, held to
+-1, the way MOD's F.B. hears the voice's last filtered sample. These inputs are taken as the OSC input is - the same
path through the modulator - and their levels into it are not measured on the Z1.
