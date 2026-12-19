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
The bore's length is the note's period times a ratio that depends on the instrument type and the key, in irregular
steps: the bore overblows to another partial in zones of a few keys. The ratio, and the lip and bore filters'
frequencies (each a number of cycles a period, so 2 sin(pi M / period) is the word), are tabulated by type for keys
24-108 from the host's own values, and held at the ends. The key is the sounding pitch, from the note's
increment, so transposition moves along the tables.

The ratio is chosen when a note starts and held while it plays. When it jumps by more than 8 % from the last
note's, the host flips c43, so the new length plays from the other line while the old one fades; within a zone the
length glides on the same line. The first note always flips.

## §3a The pitch trim

For types 0-2 the reference plays the length and both filters a little below the note, by a trim that depends on
the type and the key, in whole 1/128 semitones: type 0 50/128 at key 24 falling to 0 at key 83, type 1 55/128 to 0
at key 84, type 2 -71/128 at key 24 rising to +42/128 at key 48 and settling at 16/128 above key 80. Type 3 has none.
`kTrim` holds it, read from the reference at every key from 24 to 108 with the pitch modulation off; with it the three
words agree within 0.008 semitones at every key. It follows the key the tables do.

## §4 Pressure
p = EG x EG Int/99 + LFO x Int/99 + Source x Int/99 + Source2 x Int2/99 (the Z1's Pressure Mod2, z1Params notes §37),
clamped to 0..1, where the EG Int is itself modulated by its
own source. The Pressure EG selector is a modulation source number (0 Off, 1-4 EG1-EG4, 5 Pitch EG), checked one
value at a time against the host. c4C is p; c46 (the lip's gain) and c4F (the breath) are p times a fixed factor
by instrument type.

## §5 The other controls
Lip character c76 is the dial to the power 1.4, the Z1's (Lip at 0, 25, 50, 75 and 99 on Brass1, keys 36-84: the
Z1 is silent at 0 and barely speaks below key 60 at 25, where the dial itself played fully); with it the Lip 25 take
is within 3 dB but at key 84 (+15). Noise c52 is 0x02900000 x the dial. The bell type picks the tap: 0x69 the
high-pass for the open bell, 0x6A the other for the mute; the Z1 has no bell type and plays the open bell.

The open bell is the Z1's, measured 2026-12-18 (Tone at 0, 10, 25, 50, 75 and 99 and Resonance at 0, 25, 50, 75 and
99 on Brass1, keys 36-84): a resonant two-pole high-pass whose frequency word c66 is `1.07 x (Tone/99)^3` - about
130 Hz at Tone 25, 1.05 kHz at 50 and 3.6 kHz at 75, with 0 and 10 alike - and whose damping c67 is
`-0.885 x (1 - 0.96875 x Resonance/99)`, so Q runs from 1.1 at 0 to about 38 at 99, linear in 1/Q. Fitted as a
high-pass to the takes' harmonics within 2.5 dB RMS. The law before it, 0.1 x the dial (764 Hz at the top) and a
damping of -1 at Resonance 0, put the Z1's Brass 8-12 dB hot with its fundamental 20-30 dB too strong; with it the
harmonic shape is within 3-4 dB RMS at every key and the level within +3 to +7 dB. With the Lip law and the types'
levels (§8) on top, the Tone takes are within 2 dB from Tone 50 up (+4 at key 84 at 99); at Tone 0-25 ours is 3-7 dB over at keys 36-48. The mute keeps the earlier line from 0x02800000 to 0x0CCC0000.

## §6 Between notes
A bore that starts from silence does not speak: below about 0.6 pressure it settles at rest, and it needs a
blown state to start from. The host gives it one. On every program load it writes a rest image (length 0x0133CE06,
breath 0x3445B242, lip gain 0, pressure 0, the tuning of a middle key) and the program runs on it until the first
note. After a note-off every pressure word goes to 0, and what the bore keeps is enough for the next note, however
long after.

So the oscillator primes itself once whenever a voice becomes a Brass: it resets, writes the program's words and
the rest image, and runs 1024 frames (300 are enough). From then on it keeps its state from note to note and is
never reset at note-on. The host's rest lip gain varies by program (0.136 for one, 0 for another); 0 starts every
program tried, and a non-zero value stopped one, so it is 0 here.

That holds where the note blows hard. Where it blows softly it does not: Trumpbone and Piggy Horn (type 3, pressure
from EG 2 at a low intensity) speak on the instrument only because it rested the bore, for the whole time since
the program loaded, on the note's own length and a lip gain of 0.26 and 0.53 times the type's. Primed that way for
a second, the same words give the instrument's level within 3 dB; primed as here they are 20 dB quiet. The rule
that sets that rest lip gain has not been found, so it is not modelled yet.

## §7 Smooth Bending

The bender moves only the filters' tuning; the bore's length stays on the note (it is chosen as the note starts,
§3, and follows the unbent pitch). Smooth Bending moves the length and the filters together by `s` semitones
(voices notes §43) while the tables stay on the unbent key: on Trumpet the filter words moved exactly by 2^(s/12).
Against the reference under the bender and CC#16, in all three directions, the three words agree within 0.03
semitones.

## §4a The breath follows the key
c4F over c4C is not fixed per type: for types 1-3 it falls in a straight line with the sounding key (the key the
tables use), and type 0's is constant. Per key: type 1 -0.0015899, type 2 -0.0007955, type 3 -0.00029813, from
0.11461, 0.08573 and 0.04623 at key 60. Types 1 and 2 stop rising at 0.18935 and 0.11362 at the bottom of the
keyboard. Read from the reference at every key from 24 to 108, one type at a time; c46 over c4C stays fixed.

## §8 The Z1's instrument types

The Z1 has six Brass types (Brass1, Brass2, Brass3, Horn1, Horn2, Reed Brass) where the bore models here are four. A
Z1 program's type is a template: choosing it copies that type's physical values into the program, and the voice
plays those values; a dump written to the Z1 keeps the values already loaded, so every program of a type carries the
same ones. Each Z1 type is played on the bore model whose harmonic shape is nearest the Z1's at keys 36, 48, 60, 72
and 84 (Brass1 and Horn1 on model 0, Brass2 and Brass3 on 3, Horn2 and Reed Brass on 1; model 2 is 13-19 dB RMS off at
the low keys for every type and plays none), with that model's tables. What is left is a level that depends on the
type and the key: `kZ1Types` holds how far the model sits over the Z1 at those five keys, measured with Tone,
Resonance and Lip at 50, and the output is scaled down by it, in dB, along the key between them and held beyond.

Brass3 fits models 1 and 3 alike at Tone 50 (4.6 and 4.3 dB RMS); it is on 3, which also keeps a dark Tone dark
(Aboriginist below). On those takes the shapes are within 2-5 dB RMS for Brass1, Brass2 and Brass3, 6-8 for Horn2 and
Reed Brass, and
3-9 for Horn1, whose upper keys are brighter than the model's. Reading the Z1's template values into the model's words
one by one is not done: the values cannot be set apart from the type, as a dump does not load them, so there is
nothing to measure one value at a time.

Where it stands (one path, FIXED and FLOAT alike): the types' own takes within 2.5 dB of level; INIT BRASS1 within
-3.5 to +4.4 dB at keys 36-96 and BRASS2 within -5 to +4 (they were +1 to +9 and +5 to +19), both -6 and -10 at key
48. That dip is not one of the program's settings: INIT BRASS1 with Pressure 99, Resonance 50, Tone 50, Noise 0, PEQ
Gain 0 or Lip 50 put back one at a time is 6.2-7.0 dB under at key 48 and within 0.6 at key 60 every time. It is the
note's history (reedOsc notes §11): the Brass1 takes the type levels were set on played key 48 0.5 s after key 36,
which on the Z1 is 4.2 dB quieter than the same note from rest, as INIT BRASS1's key 48 is. The Lip law holds: on
INIT BRASS1 with Lip set directly from 40 to 99, or from EG2 at 85 and 99, ours is within 2.5 dB at keys 36, 42, 48,
54, 60 and 72 (but 4.9 under at Lip 40, key 36); the 8 dB that Lip 25 to 99 seemed to lose at key 48 is Lip 25 at the
lip's threshold, where one dial step moves the level 20-40 dB. One period of BRASS1
now correlates 0.50, 0.64 and 0.81 with the Z1's at keys 48, 60 and 72 (0.26, 0.36, 0.82 before). Aboriginist (B084,
Brass3, Tone 9, Strength 91) is at level and its brightness is the bore's, not the Strength's clip: at Strength 0
ours is still 20 dB too bright from h1 to h6. On model 1 its harmonics stood 5.9 dB over the Z1's (median, spread
6.4); on model 3 2.5 dB (spread 4.5), level -1.4 dB at key 60.

