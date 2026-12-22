# z1BrassOsc.c

The Brass oscillator (OSC Set BRASS, OSC 1): the instrument's own DSP program, run instruction by instruction, with
the words its host computes from the controls and the pitch.

## §1 The program
`z1BrassProgram.inc` is the program itself, one line per instruction, generated from the program and checked
frame by frame against it: every output word and every delay-memory write agree, except in frames where the host
writes a word part-way through, which no per-sample model can see. It runs on the signal processor of
`z1Dsp.h` (z1Dsp notes), and keeps its state in that processor's words, so a voice carries a whole
`tZ1Dsp` and 16384 words of delay memory.

What it computes, in order:

- the shared prologue: a noise generator and the sub oscillator, as the other oscillator programs have;
- the lip: the pressure (c4C, smoothed) and its noise, through a two-pole filter tuned by c54 with damping c55,
  then the nonlinearity x - x|x|/2 scaled by the lip character (c76, smoothed);
- the flow through three all-pass sections (c5A-c5C, by instrument type);
- the bore: two delay lines of length c41 (smoothed by c42, whole samples and a fraction), read with
  interpolation and crossfaded by c43 (smoothed), so the length can jump to another partial without a click;
- the bore's two-pole low-pass (c70, damping c71), fed back by c65;
- the bell: a two-pole filter (c66 tone, c67 resonance) whose high-pass or band-pass output (c6C) is the
  oscillator's output.

The constants it reads are set once at reset, by address.

## §2 The words
`z1_brass_osc_words()` computes, once a sub-block, the words the host writes while a note plays. The
oscillator writes them all again each sample before the frame runs, as the host's writes land between frames.
Fractions are of 2^31; a 0..99 dial is v/99, with 50 exactly a half, as everywhere in the host.

## §3 Length and tuning
The bore holds a whole number of the note's periods and a little less, `length = (N + f) x period`. N changes in zones
of a few keys (`kPeriods`), one list for Brass1 and one for the other five types; f is a curve of the key for each
type (`fraction`, a fifth-order polynomial in (key - 60) / 36, held beyond keys 24 and 96). The curves were solved
2026-12-22 so that each type, on its own values (§8), sounds in tune at every key from 24 to 96: within 2 cents, and
8 at worst. N itself hardly shows: any near number of periods with the same f gives the same note.

The lip and bore filters are each a number of cycles a period, so 2 sin(pi M / period) is the word (§8a). The key is
the sounding pitch, from the note's increment, so transposition moves along the curves.

The length is chosen when a note starts and held while it plays. When it jumps by more than 8 % from the last note's,
c43 flips, so the new length plays from the other line while the old one fades; within a zone the length glides on
the same line. The first note always flips.

## §3a The pressure's trim
A softer note is played on a shorter pipe: the length and both filters move up together by 0.74 semitones x (1 - p).
Without it the model goes 25 cents flat between pressure 99 and 60, where the Z1 stays on its note; with it, within
6 cents at 45 and 60, and the shape's error falls from 3-4 dB to 1.5-2. At 30 the Z1 itself is 36 cents flat.

## §4 Pressure
p = EG x EG Int/99 + LFO x Int/99 + Source x Int/99 + Source2 x Int2/99 (the Z1's Pressure Mod2, z1Params notes §37),
clamped to 0..1, where the EG Int is itself modulated by its
own source. The Pressure EG selector is a modulation source number (0 Off, 1-4 EG1-EG4, 5 Pitch EG), checked one
value at a time against the host. What the type makes of p is §4a.

## §5 The other controls
Lip character c76 is the dial itself; at 0 the Z1 is silent, and so is this. At Lip 25 on Brass1 the level is within
3 dB from key 36 to 72 but the pitch 14-28 cents flat, and key 84 does not speak where the Z1's does.

Noise c52 is half of full scale at 99, linear in the dial, and scaled with the pressure (§4a) in the program. The
noise between the harmonics, at Noise 50 and 99 and keys 48 and 72, is within 1 dB of the Z1's from 1 kHz to 14 kHz.
It was 28 dB short before 2026-12-22.

The bell type picks the tap: 0x69 the high-pass for the open bell, 0x6A the other for the mute; the Z1 has no bell
type and plays the open bell.

The open bell is the Z1's, measured 2026-12-18 (Tone at 0, 10, 25, 50, 75 and 99 and Resonance at 0, 25, 50, 75 and
99 on Brass1, keys 36-84): a resonant two-pole high-pass whose frequency word c66 is `1.07 x (Tone/99)^3` - about
130 Hz at Tone 25, 1.05 kHz at 50 and 3.6 kHz at 75, with 0 and 10 alike - and whose damping c67 is
`-0.885 x (1 - 0.96875 x Resonance/99)`, so Q runs from 1.1 at 0 to about 38 at 99, linear in 1/Q. Fitted as a
high-pass to the takes' harmonics within 2.5 dB RMS. The law before it, 0.1 x the dial (764 Hz at the top) and a
damping of -1 at Resonance 0, put the Z1's Brass 8-12 dB hot with its fundamental 20-30 dB too strong; with it the
harmonic shape is within 3-4 dB RMS at every key and the level within +3 to +7 dB. Checked again 2026-12-22 on the types' own
values, each Tone take against the Tone 50 one: the law's word is the best fit at every setting.
The word never goes below 0.001, about where the dial has it at 10: at 0 it let the bore's offset through, and a
program with its Strength up then clipped one side, 5.6 dB quiet against the Z1, which plays Tone 0 and 9 alike.
The mute keeps the earlier line from 0x02800000 to 0x0CCC0000.

## §6 Between notes
The bore starts empty: no breath is left standing in it while nothing plays. Notes from rest at keys 36-72 on
Brass1, Brass3, Horn1 and Reed Brass build up from the first lap as the Z1's do, reaching full level within 10 ms of
its time; a breath left in the bore starts them with a thump and 20-100 ms of near silence, and locks the top keys
onto the wrong partial. So a voice that becomes a Brass is reset, and after that keeps its bore from note to note.

## §7 Smooth Bending

The bender moves only the filters' tuning; the bore's length stays on the note (it is chosen as the note starts,
§3, and follows the unbent pitch). Smooth Bending moves the length and the filters together by `s` semitones
(voices notes §43) while the tables stay on the unbent key: on Trumpet the filter words moved exactly by 2^(s/12).
Against the reference under the bender and CC#16, in all three directions, the three words agree within 0.03
semitones.

## §4a The type's pressure and its key
A type has a pressure of its own and a slope up the keyboard: `full = (pressure + slope x max(0, key - 28 - from) /
63.5) / 99`, held to 0..1, and the bore is blown at p x full (c4C and c4F alike). The slope was found from the upper
keys' level: at half of it types 1-3 come out 4 dB apart from the Z1 over the keyboard, at this 2.

## §8 The Z1's instrument types
The Z1 has six Brass types (Brass1, Brass2, Brass3, Horn1, Horn2, Reed Brass). A program's type is a template:
choosing it copies that type's physical values into the program, and the voice plays those values, so every program
of a type carries the same ones. `kTypes` holds them, in the program's own 0..99 and -99..99 units. Each value's law
was read off the Z1 on 2026-12-22 by sending a program with that one value moved and fitting the word it sets in §1's
program. Until then the six types played on four borrowed bores with fitted levels.

The three sections (c5A-c5C), the pressure into the lip filter (c53) and the feedback (c65) are value / 99; the bore's
damping c71 is value / 99 - 1. Two further values in the template made no difference that could be measured.

### §8a The lip
- Its gain c46 is `0.14 + 0.667 x gain + 0.65 x blown - 0.2 x (key - 60) / 127`, blown being §4a's, held to 0..1.
- Its damping c55 is `-0.1 x (1 - damping)`.
- Its filter c54 stands `-0.17 + 4 x tune + 0.5 x keyTune x 2^((key - 60) / 12)` semitones from the note, before the
  pressure's trim (§3a).
- The bore's filter c70 stands `-octaves` octaves from the note.

### §8b Level
Horn2 and Reed Brass are three times as loud as the rest whatever their values: it goes with the type's number.

### Where it stands
FIXED and FLOAT play the same path. At keys 36, 48, 60, 72 and 84 every type is within 2-6 cents of the Z1 (they were
up to 54 out), within 5 dB of level, 2 dB in the median, and its first sixteen harmonics are mostly within 5 dB; the lowest keys'
fundamental, then 6-9 dB strong, is the voice's low cut (z1Voices notes §60), and above 9 kHz the top keys fall 8-18 dB short. A Reed or Brass note soon
after another is quieter on the Z1 (reedOsc notes §11), which is not modelled. Brass2 is
slow to start: on the Z1 it is up within 100 ms, here in 200-500 below key 60, whichever of its values is moved by 10;
no factory program uses it.
