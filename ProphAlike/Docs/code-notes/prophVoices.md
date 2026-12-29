# prophVoices.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §2 Lowering the voice limit
Voices above the new limit are released, not cut.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4 Sub-blocks
Cutoff, resonance and the LFOs' positions move once every 32 samples, the same for every voice; keyfollow and the
envelopes are added in each voice.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8 When the oscillators restart
The Prophecy's Standard oscillators and its Sub never restart: they run on through silence, so a note comes in at
whatever phase they have reached (2026-12-21, on the reference: OSC 1 alone, then the Sub alone, six notes from digital
silence at irregular gaps; each note's phase fits one oscillator running on at coherence 1.000, against 0.42 and 0.64
for a restart at each note; A21 0.94 against 0.34). The instrument has no setting for it: none of a program's 562 fields restarts an oscillator (Common Trigger Mode retriggers the envelopes). Osc Trigger ENSEMBLE, the default since then, is that (owner 2026-12-21: the default is whatever the instrument does). PERCUSS,
the default before, starts them afresh on a silent voice (§45), as Osc Reset (§49) does on every note. The A21
reading below, three notes from silence at one phase, was its notes' spacing, not a restart.
The MOD and VPM oscillators run free as well. A note-on sets each model's increments, levels and
shape and never a phase (checked in OSC Sets 1, 3 and 7, three notes each). Their level glides
carry on from where they were too. With PERCUSS a note on a silent voice starts the Standard, Sub, MOD and VPM
oscillators from zero; whichever the setting, the Reed and Pluck reset (§48 strikes them). A note on a voice still sounding - a retrigger,
or a new note in a release - leaves every oscillator running where it is. Measured on the reference 2026-12-16 with
A21 (two sines): three notes from silence start at the same phase (0.99), and notes into a sounding release do not
(-0.38, -0.85), while the amp still dips as its A.EG restarts from Start Level. Restarting a sounding voice's
oscillators was the skeleton's rule and jumped the wave mid-cycle, a thump on every such note.

Two sources at one pitch (OSC 1 and the Sub in many basses) add or cancel by the phase between them, which on the
instrument is whatever loading left: the same program after five different ones came out over a 12 dB range. Here they
start together, the loudest case.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

The skeleton's own key tracking (Filter Tracking, default 127: a Cutoff step a key from C4) was removed 2026-12-15.
It was added on top of the instrument's key tracking (§23), so every program tracked twice: A36 Club Bass, Lower
Intensity -50 below key 60, was silent at C2 where the reference plays at -35 dB. The reference's cutoff at keys 36-72
is §23's law alone, with the resonance's lift. The parameter stays, unused, for its id.

## §10 Velocity
Template law: at 64 velocity does nothing; above it a cubic curve comes in, below it the same curve turned over.

## §11 The noise (2026-12-22)
Every OSC Set's program opens with the same generator, x = 5 x + 1 in 32 bits, once a sample; the Noise LPF (§32)
follows it. It is not white: neighbouring samples agree by a fifth, so it has 1.8 dB more at the bottom and 1.8 dB less at
the top. The mixer, the Comb, the Reed and the Pluck read the one sequence. It runs on through silence: a voice from
silence takes the place the count of samples since the start gives it (`noise_at()`, 32 steps for any count), unison
voices far apart. Until then each oscillator started it afresh, so every plucked note was the same burst; now the level
varies from strike to strike as much as the instrument's (+-2.0 dB against +-2.2 on a muted bass).

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12a Where a glide starts (fixed 2026-12-16)
A glide starts from the pitch the voice had reached, mid-glide or not, so it must be read before the voice takes the
new note. Both note paths used to set the note first, which made every glide start from where it was going: once a
voice had played, neither the Glide section nor the program's portamento glided at all. Sn2Alike and Nl3Alike had
already been put in this order.

## §13 Mono
The one voice moves to the new note. The envelopes restart when it was silent, or when the trigger says so; otherwise
only the pitch moves, by the glide (§12a).

## §14 Output Level
The program's Output Level (0-127) scales the voice linearly, Level / 76.14 against the level that plays at unity
(83.2 until 2026-12-22, which left everything 0.77 dB low: the same on bare oscillators and across 450 programs).
Measured on the reference 2026-12-15 (A58, OSC 1 alone): 127, 126, 120, 100, 84 and 64 give -37.4, -37.4, -37.9,
-39.5, -41.0 and -43.3 dB - 20 log10 of the ratio to within 0.1 dB. The skeleton had made 127 play as 84, 3.6 dB
down, which left every program at 127 that much quiet.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §17

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §17a The low-pass's sum (2026-12-13)
The history is a ring of 48, summed from its oldest sample. Indexing every tap with `% 48` cost an integer divide a
tap; the sum now reads the ring as two straight runs, the oldest to the end and then the start, in the same order, so
the output is byte-identical (40 random settings as four-note chords, Anti-alias On and Off). About 14% faster with
Anti-alias On.

## §18

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §19

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §20

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §21

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §22 Releasing every note
For Tails (prophPlugin notes §18): every sounding voice goes into its release, whatever holds it - the sustain pedal, the keys
still down, a mono voice's held notes - so the old sound plays out and starts nothing new.

## §21
The mixer's Output1 (Filter 1's input), as in filter notes §9: OSC 1 and OSC 2 at their levels times a half, the sub
oscillator at its own level - an eighth of full scale at 99 where the others are a quarter.
OSC 2's program level adds to the skeleton's Osc 2 Level, which a program leaves at zero. Noise, the feedback bus,
the level modulations and Output2 (Filter 2) were not here yet; see §24, §31 and, for the levels' glide, §53.

## §22
EG 1-4 and LFO 1-4 (modulators notes) start with each note and release with it, and move every 32-sample sub-block.
Mod sources 1-4 and 7-10 read them, so every model's EG and source selectors now follow the instrument's own
modulators. OSC 1 and OSC 2 pitch: the chosen LFO times the intensity of LFO Intensity plus CC#1 Control times the
wheel, plus the Mod.Source times the intensity of Mod.Intensity (modulators notes §5). Checked on program A000: OSC
2's pitch follows the instrument's within 0.1 semitone over a three-second note and its release. Aftertouch is
not passed to the voices yet, so LFO Int.AT Control does nothing.

## §23
Filter 1's cutoff modulation, in Cutoff steps (filter notes §11): 0.972 steps per unit of intensity times source,
for each of Mod.EG with its Int., Mod.LFO with its Int. and Mod.Source with its Intensity, all measured with the
source at full; and key tracking - above High Key, (note - High Key) times f(Higher Intensity), below Low Key,
(Low Key - note) times f(Lower Intensity), nothing between, where f(i) is i/50 up to 50 and 1 + (i - 50)/98 above
(1.5 at 99), sign kept. The note here is the pitch as played: on its way from the last key while the portamento runs,
and moved by the bender and After Touch bend (2026-12-22; 2 semitones of bend at 99 move the reference's cutoff 3.0
steps). The Amps' key tracking (§24) follows the portamento but not the bends. The cutoff is set again every 195 samples, as the instrument does, so its glide (filter
notes §2) runs the same way. Resonance modulation is not here yet.

## §24
Filter 2, the routing and Amp 1/2, checked against the instrument. The mixer's Output2 is
Filter 2's input in PARA. The routing only changes which signal each stage takes: SERI1 is Output1 -> Filter 1 ->
Filter 2 -> Amp 1 with Output2 straight to Amp 2; SERI2 is the same but Amp 2 takes Filter 1's output; PARA is
Output1 -> Filter 1 -> Amp 1 beside Output2 -> Filter 2 -> Amp 2. The two amps are summed.

Each Amp's gain is the square of a product, clamped to 0..1, of:
- Amplitude as a fraction (a setting over 99, except that 50 is exactly a half - the instrument's level law);
- its Mod.EG's value times its Int. (zero for a negative Int.);
- for Mod.Source, 1 - c(1 - s) for c >= 0, 1 - |c| s for c < 0;
- key tracking, 1 + i k / 64 for k keys above High Key (or below Low Key) at intensity i as a fraction.
The A.EG is an EG like the others (modulators notes §1-§8) with no release level. The gain target is set every 195
samples with the cutoff, and the gain reaches it in a straight line over 128 samples. The voice ends when the A.EG is
done and both gains are at zero. The instrument starts a voice about 38 ms after its note-on, everything together;
that latency is not reproduced.

## §25 OSC 1 Wave Form modulation (2026-12-15)
The Standard oscillator's Wave Form moves by LFO Intensity times the selected LFO plus Intensity times the source,
in 99ths, rounded to a whole step and clipped at +-99 with the rest - the reference takes exactly those steps (A000: 47
+ 81 x a Step Triangle LFO 4 gives 74, 99, 74, 20, -34, 20 per cycle). It is worked out with the
other modulation, every millisecond.

## §26
An LFO's Amplitude Mod (2026-12-15) scales the LFO by the source term the instrument uses for an Amp and for EG
velocity level: with c the intensity's word (modulators notes §6) and s the source, `s c + 0x7FFF - max(c, 0)` in 16
bits (so 1 - c(1 - s) for a positive intensity and 1 - |c| s for a negative one), then the LFO x that / 32768 - not
clamped, and a sum past 16 bits wraps as the instrument's does (2026-12-16). Found on A36 Club Bass (LFO3 by CC#3 at
+99): with the controllers at rest the reference's cutoff does not move with LFO3. Frequency Mod: modulators
notes §3a.

## §27
The voices' sum passes a DC-blocking highpass, y = x - x[n-1] + (1 - 2^-11) y[n-1] at 48 kHz: a corner of 3.7 Hz, a
time constant of 42 ms. Found 2026-12-15 on A36 Club Bass at keys 24 and 30, where tracking closes both filters
(filter notes §11): a closed state-variable filter holds its last state, so ours held a DC offset (0.027, -31 dB)
for as long as the key was down; the reference's offset falls by 0.703 every 15 ms - this pole to four figures -
and is gone in 0.3 s. Where in the instrument it sits is not known; after the Amps it changes nothing audible but
this.

## §28 Controllers as mod sources
A program names its controllers as mod sources: After Touch, Pitch Bender and CC#0-95. On the instrument the panel's
own controllers reach them through the program's Controller Assignment (Wheel 2 sends CC#1, Wheel 3 up and down CC#2
and CC#3, Ribbon X and Z CC#16 and CC#17, Foot Pedal CC#18 in every factory program), and a CC received over MIDI
takes the same place. Every one is unipolar - 0 adds nothing, 127 the full intensity - and only Pitch Bender is
bipolar about its centre (measured on the reference 2026-12-15: Filter 1 cutoff at Mod.Intensity +99 against CC#1,
#2, #3, #4, #16, #17, #18 and After Touch at 0, 64 and 127, all the same law; bend 0 closes the filter, 64 leaves
it). So each reads the host's controller of the same number, 0 until the host sends one. Aftertouch and 26 CCs are
hidden parameters a host's MIDI drives (CC#1 is the Mod Wheel's): 2-5, 8, 9 and 12-31, leaving out 6 Data Entry,
7 Volume, 10 Pan and 11 Expression; a source naming another CC reads 0. Until 2026-12-15 only CC#1 and the bend
were read.

## §29 The wave shapers (2026-12-15)
OSC 1 and OSC 2 each pass a wave shaper before the mixer. Per sample, with every
word a fraction of full scale and `last` the shapers' outputs a sample before:

- in = clip(Offset + Input Gain x OSC + Feedback x last(this) + Cross Loop x last(the other)), clipped to +-1;
- x = 16 x Shape x in;
- CLIP: out = clip(x). RESO: x wraps into -1..1 (the program turns saturation off for this step), then
  out = 4x(1 - |x|), the parabolic sine the sub oscillator uses: a sine of the scaled input;
- what the mixer gets is clip(Thru x OSC + Output x last(this)), so the shaped copy lands a sample late.

The words: Input Gain and Offset follow the level law (v/99, 50 exactly a half), Offset a quarter of full scale
at +-99; Feedback, Cross Loop, Thru and Output are v/99 of a 31-bit fraction, Thru halved and Output quartered;
Shape is F + L(v)(32767 - F) over 32768 with F = 4272 for CLIP and 1792 for RESO, so Shape 0 already drives CLIP
at 2.09 and RESO at 0.875. Input Gain and Shape each add their Mod.Intensity (the level law, signed) times their
source; that sum is carried over from the instrument's other modulation and not measured here.

Checked against the reference on A58 (OSC 1 alone, Thru 0, Output 99, key 48): CLIP and RESO at Shape 0, 15, 30,
60 and 99 land within 0.7 dB of its level and a few dB of its first eight harmonics; the thru and the clipped peaks
stand in the same ratio on both sides, so the oscillator reaches the shaper at the right scale. On A52 and B42,
switching each shaper's Output or Feedback off moves both sides by the same amount to 0.4 dB. The Shape floor
depends on the table, and the word is only recalculated when Shape or its modulation changes, which hid that for
a while. The anti-alias setting does not oversample the shapers; FIXED and FLOAT share this code.

## §30 The mixer's Feedback (2026-12-15)
The Feedback level feeds the voice's own last output sample (after the Amps, before the effects) back into the
mixer, Output1 into Filter 1's input and Output2 into Filter 2's. Its word is the level itself, x = v x 32767/99,
where an oscillator's is x/4, so at 99 it is four times as loud as an oscillator at 99. It is the output of
a sample earlier. Checked on A58 (OSC 1 alone, Filter 1 LPF and THRU, Feedback 0, 50, 99): every step
moves both sides by the same amount, the harmonics within a few dB. Its level modulation: §31.

Where it saturates (the mixer and output stages, 2026-12-21): each of the mixer's two outputs is
summed wide and stored saturated, so a filter, and SERI1's Amp 2, hears a word clipped at full scale; each filter's
output is stored saturated; the two Amps' products are then summed wide and stored saturated once, and that one word
is both the voice's output and the Feedback tap. Ours clamps the mixer outputs ahead of both filter paths (the
fixed-point filter used to be the only one that did) and clamps the summed Amps once.

## §31 The mixer's levels and their modulation (2026-12-15)
Five inputs (OSC 1, OSC 2, Sub, Noise, Feedback) each reach Output1 and Output2 through a level of its own with a
source and an intensity. Measured (OSC 1 Output1 under CC#2): the level is
clamp(L(level) + L(|intensity|) x sign x source, 0, 1) of the level at 99, L(v) = v/99 (50 is exactly 0.5),
the source unipolar 0..1 for a controller. So a level of 0 with intensity +99 follows its source to full, and a
negative intensity pulls a level down to nothing at full source. Each input then has its own scale (the
oscillators x/4, the Sub x/8, Feedback x, §21 and §30). Seven factory programs rest every Output1 level at 0
and are heard only through this (A05 A10 A12 A50 B35 B45 B61). The older per-slot wheel/EG/LFO level routes
are no longer applied to OSC 1, OSC 2 or Noise; the instrument has no such routes.

## §32 The Noise and its filter (2026-12-15)
White noise through a one-pole low-pass, y += c (x - y):
c = L(Frequency) + L(|Key Track|) x sign x (note - 63) x 2/127, a Key Track of 0 acting as +1. Measured
key 36-84 at Frequency 5-99 and Key Track -99..+99, within 0.0005 of the word. Its level words are an
oscillator's (x/4). Against the reference (A58, Noise alone, Filter 1 THRU): level within 0.2 dB at 99, 1 dB at
50, 2.4 dB low at 3; the reference has 1-2 dB more below 2 kHz and 1 dB less above 8 kHz than white noise, so
its generator is not quite white.

## §33 OSC 2 Standard (2026-12-16)
OSC 2 on a Standard oscillator (OSC Sets with Std in slot 2) is a second Standard oscillator of its own (`std2`),
with its own Wave, Edge, Wave Level, Ramp Level and Wave Form and its own Wave Form modulation (§25's law), at OSC 2's
pitch. It used to borrow the simple saw; 123 of the presets set it.

## §34 The Pitch EG (2026-12-16)
The Pitch EG is EG 1-4's model (prophModulators §1, §2) with its sustain held at 0: checked on OSC 1's pitch to 0.005 of
its range, and identical to EG 1 given the same settings. Full level at Mod Intensity
99 is 24 semitones, through the pitch intensity table (prophModulators §5). Velocity Level follows prophModulators
§7; its one Velocity Time and one KBD TRK Time serve all four segments (§8, §8a). KBD TRK Level scales the whole EG
by the key: `clamp(1 + (k/99)(key - 60)/12, 0, 1)`, so at 99 it is gone an octave down and held at full above C4.

## §35 Resonance modulation (2026-12-16)
Filter 1's and Filter 2's Resonance move by their source: `res + f(i) x 99 x s`, held to 0..99, f(i) the intensity's
fraction and s the source (velocity / 127, a controller / 127). Measured at three settings.

## §36 The bender and After Touch (2026-12-16)
Bend up gives `bend x (+X)` semitones and bend down `|bend| x (-X)`, straight lines (the instrument's -60..+12 ranges,
so a negative +X bends down). Each side then holds to its Step: OFF (continuous), 1/8, 1/4, 1/2, 1, 2 ... 12
semitones, rounding half up - measured at ten bender positions for all fifteen steps. After Touch
Bending adds `AT x range` semitones (-12..+12), straight.

## §37 Frequency Offset (2026-12-16)
OSC 1's and OSC 2's Frequency Offset add a fixed 0.1 Hz a unit (99 is 9.9 Hz) after the pitch, at every key, so a
detune that beats at the same rate up the keyboard.

## §38 Pitch Slope and the limits (2026-12-16)
Between Low Key and High Key the oscillator follows the keys. Below Low Key it moves `Lower Slope / 50` semitones a key
(50 is normal, 0 holds the pitch, negative turns the keyboard round), and above High Key `Higher Slope / 50`. The
instrument's pitch stops at 60 semitones below and 68 above C4, which the plug-in keeps (8.2 Hz to 13.3 kHz).

## §39 Scales (2026-12-16, named 2026-12-22)
Scale Type 0 is equal temperament. 1-8 are twelve-note tables measured at key C, each turned to the Scale Key, which was
confirmed: Pure Major, Pure Minor, Arabic (quarter tones on E and B), Pythagorean,
Werckmeister, Kirnberger, Slendro and Pelog. 9 and 10 are the instrument's two user scales, flat until somebody edits
them. Those are the instrument's own setting and not a program's, so here User Scale 1 is the plug-in's: twelve dials on
GLOBAL, -100 to +100 cents a note, turned to the Scale Key as the others are (taken, not checked). User Scale 2, a value for
each key of the keyboard, has no editor and plays in equal temperament. The program's four bits can hold 11-15 too, which
the instrument never offers; they load as 10. Random Pitch is §41.

## §40 The program's portamento (2026-12-16)
With the program's Portamento SW on, a new note glides from the pitch reached in a straight line in semitones taking
the same time whatever the interval - measured at 24 and 12 semitones. Time 0 is instant; 4 ms a
unit to 25 (100 ms), 20 ms a unit to 70 (1 s), 140 ms a unit to 99 (5.1 s), measured from a settled start at every fifth
Time. Fingered
Mode glides only between held notes. Velocity Control moves the Time down by `(|c|/99) x 49.5 x w`, w = 1 - v^2 for
c >= 0 (soft keys glide faster) and v^2 for c < 0 (hard keys faster), measured at five velocities for four settings.
A note played while an earlier glide is still moving jumps part of the way at once before gliding (§40a). Without the
switch, the plug-in's own Glide section applies as before.

## §40a The glide countdown and the Portamento source (2026-12-16)
The instrument keeps one countdown for the glide, full at the start and empty on arrival, falling by the same amount
each tick, and plays `new + (from - new) x countdown`, `from` being the pitch it had reached. A note landing while the
countdown still runs does not restart it full: at half or more it goes on from where it was, below half from its
mirror (full - countdown), so the pitch jumps part of the way at once and the rest of the glide is that much shorter.
On the reference a 48 -> 72 glide (Time 60) interrupted by 60 at 0.1-0.7 s jumped as this predicts to within the 30 ms
it then glided, and arrived 0.72 / 0.62 / 0.52 / 0.32 / 0.49 / 0.60 / 0.70 s later against 0.82 s from rest.
Mod source 11, Portamento, is that countdown signed by the direction: + full falling to 0 on a downward glide, - full
rising to 0 on an upward one, whatever the interval (OSC 1's pitch at Intensity 99 showed -23.6 semitones 20 ms into a
two-octave upward glide and the same full swing on a two-semitone one). Here the voice's `glide / |glideSpan|`.

## §41 Random Pitch (2026-12-16)
Every change of note steps a 16-bit shift register (the LFOs' RANDOM register's law, modulators notes §4, but a
register of its own) and offsets the note's pitch by its top byte scaled by the Intensity word:
`((r x word(i) x 2) >> 16) >> 8` 256ths of a semitone, so +-0.50 semitone at 99 and +-0.25 at 50, held for the note.
The register never leaves zero if it starts there, and on the instrument it does not start there; seeded, 16 notes at 99
gave offsets up to +-0.42
semitone in 1/256 steps, each byte the previous one shifted right with a new top bit.

## §42 Key Priority, Trigger Mode and Hold (2026-12-16, mono)
Key Priority picks the held key the one voice plays: 0 Last (the newest), 1 High, 2 Low - the stored values, checked,
which the panel's list now names in that order. A key pressed or let go that leaves the choice where it
was changes nothing; the first key always starts the envelopes. A new key the voice moves to restarts the envelopes
under Multi, never under Single, and under Velocity only at or above Threshold Velocity (at or below it with
Above/Below set to Below). Going back to a held key on release restarts them only under Multi, at the velocity of the
last note played. Hold (stored 1 = on; the list was the wrong way round) keeps the last note sounding after its key
is let go, until the next note. All of it was played on the reference with the Pitch EG on OSC 1's pitch to show each
restart, and the voice code repeats every case. The panel's Trigger "Legato" still forces no restart over the
program's mode; Poly mode is left as it was.

## §43 Smooth Bending (2026-12-16)
Brass and Reed have their own bend, by a controller (any mod source), an Intensity of 0-12 semitones and a
Direction. Up adds Intensity x the source, Down takes it away. Both leaves a two-sided source (the bender, an LFO,
an EG that goes negative) as it is, and makes a one-sided one (velocity, aftertouch, CC#0-95) two-sided, so its
middle is no bend: (2x - 1). The bender itself moves only the filters; what it moves is in reedOsc notes §8 and
brassOsc notes §7.

## §44 OSC 2 in a one-oscillator set (2026-12-16)
With Brass, Reed or Pluck there is no second oscillator, and OSC 2's output is zero. OSC 2's mixer levels, shaper and
Thru still act on that silence, so OSC 2's channel carries
only what its shaper's Cross Loop brings over from OSC 1 (§29): Airworks' Cross Loop 30 puts a copy of the reed 7.8 dB
under OSC 1's own path, in phase with it. Before this the voice fell through to a Standard oscillator in that slot, a
bright saw at OSC 2's level under every such program that left OSC 2's levels up (Airworks: +10 to +23 dB above 800 Hz).

## §45 A voice starting from silence
A note decides whether its voice starts from silence - its filters cleared, its amp gains from zero, a Pluck string
or a Comb started afresh - by the program's own amp: the A.EG finished and both Amp gains at zero, the test that
ends a voice (§24). It is taken before the note restarts anything. Until 2026-12-16 it read the old amp EG after the
note had already restarted it, so it said "silent" at almost every note-on: a voice still sounding had its gain
dropped to zero in one sample and its filters cleared, a click on every new note over a sounding one (A21 The Sine,
two sines, made it plain).

## §46 Carrying a set's state
A voice set is its 32 voices followed by what the set holds for all of them: smoothing, the voice limit, the clock,
the held keys and pedal, the free LFOs' phases, the noise's place, the edge table, Anti-alias and Arithmetic and the
amp shape. The DC blocker starts empty: carried over (until 2026-12-22), it played the old sound's offset back as a step
wherever that sound had one. `proph_voices_carry()` copies that second part, from `cutoff` to the end, so the voices array must stay the
first member, with the Brass's rest and the priming budget, which are each set's own, before `cutoff`. The plug-in uses it when it swaps its live set for the tail's (plugin notes §18).

## §47 Amp Start (GLOBAL)
The instrument restarts the amp EG from its Start Level at every note, so a note into a sounding release dips: on A21
with Amp Release 63 the reference falls about 19 dB in 3 ms and recovers over about 25 ms. Amp Start ZERO (the
instrument) keeps that. CURRENT (the default, 2026-12-16, owner: as every other Alike does it) goes on from
what the EG gives now (level x gain, the new note's velocity gain divided out), but never from below Start Level, and
takes only the share of the attack time still to go - the way the other Alikes' rate-based envelopes run an attack
from a raised level, so a retrigger is never quieter than a fresh note. The first version started from the current
level whatever it was and took the whole attack time: on A01 (Start Level 78, a slow attack) a quick note in the
release started below where ZERO starts it and crept up, short of the level it reaches with ZERO. A silent voice
starts from Start Level either way. It is a plug-in setting, not part of a sound, and touches only the amp EG: EG 1-4, the pitch EG and key-synced
LFOs restart as the program says. A21's remaining dip under CURRENT is its chorus, swept by LFO4 with Key Sync on, so
the chorus delay jumps at each note.


## §48 A note's start, mono and poly alike (2026-12-19)
A voice that starts a note does three things, in this order, whether it is a poly voice or the mono voice restarting:
from silence it starts its models afresh (`models_from_silence()`: the Standard oscillators unless free-running (§8),
the Mod, Sub, VPM, Reed and Pluck states); once its pitch is set it strikes them (`models_strike()`: the Pluck's
strike, an emptied and primed Comb from silence, the Brass bore at the new pitch); and it gates its envelopes and LFOs
(`voice_gate_on()`). Until 2026-12-19 the mono path did only the last: a mono Pluck program never struck its string,
a Comb was never primed, the Brass bore never took the new pitch, and the other models carried their state over from
whatever played last. A legato note that does not restart (§42) still strikes nothing. Found by Z1Alike, whose voice
code is this one's, where the same gap was closed the same day.

## §49 Osc Reset (GLOBAL, 2026-12-19)
A plug-in setting, OFF by default. OFF is §8 exactly: a voice from silence restarts its oscillators (unless Osc
Trigger is ENSEMBLE), a sounding voice runs on, as the Prophecy does; OFF renders byte-identical to the code before
the switch (40 renders: 10 OSC Sets, Anti-alias On and Off, FLOAT and FIXED, repeated notes into tails and a chord).
ON (the owner, for bass that starts the same every time): every note that restarts a voice - a poly note, a Same Note
PIANO restrike, a stolen voice, a mono retrigger, but not a legato note (§42) - starts its oscillators' phases where a
voice from silence starts them, sounding or not, and whatever Osc Trigger says.

What it restarts (`oscs_restart()`): the Standard oscillators' phases (`proph_std_osc_restart()`, Wave Form's glide runs
on), the skeleton oscillators' `phase[]`, the MOD oscillator's Sync, Cross and Ring phases and Sync's last master sample
(so Sync follows OSC 1 from its new start; the depth glides on), the sub, both VPM oscillators' carrier and modulator
phases and their feedback's last sample, with OSC 2's sample OSC 1 hears, and a Comb's input wave, set to where a primed
comb leaves it (combOsc notes §7). What it leaves: every level and glide (`form`, the VPM levels and shape, MOD depth,
their `started` flags), the Comb's delay lines, the Reed, Pluck and Brass (their strike is §48's either way), the
filters, the envelopes and the low-pass's history (§17): clearing that history on a sounding voice cuts its output
off, so it is cleared from silence only, as before.

The restart is a jump mid-cycle, so each oscillator's output runs through SynthLib's declick (`synthlibDeclick.h`),
marked only by a restart this switch made: at four times the rate before the low-pass for the oversampled Standard and
skeleton oscillators (Anti-alias On), at the engine's rate for the rest, and on the sub. The physical models are never
marked. Every declick runs on every sample, the unused one too, so none holds a stale last sample.

Measured 2026-12-19 on the Init Program (OSC 1 a saw, Amp Release 70, effects bypassed), the same key struck every
0.35 s for 0.25 s, so each note lands in the last one's release at 50-85% of a held note's level, Anti-alias On, at
48 kHz; ON-without-declick is a build with the marks removed. Key 24 with Osc 1 Octave -2 (about 262 Hz):

| | largest step within 2 ms of the note | energy above 8 kHz in the 2 ms after it, against a steady 2 ms |
|---|---|---|
| OFF | 0.031 | +3.9 dB |
| ON | 0.031 | -2.2 dB |
| ON without the declick | 0.049 | +15.0 dB |

The wave's own largest step is 0.045-0.063 (its edge), its median 0.0008. At key 12 (about 135 Hz) the same order:
+2.6, -5.0 and +4.4 dB. The step to phase 0 lands the saw at its middle, so it is never more than half the wave's own
edge, and with Anti-alias On the low-pass softens it too: what is left is a broadband tick 13-17 dB above the wave,
which the declick takes out. The same note into a tail at 0.550 s and at 0.587 s: its first 50 ms correlate 0.81 ON
against -0.11 OFF at 262 Hz (0.97 against -0.26 at 135 Hz); with the level matched they differ by -4.7 dB ON against
0.0 dB OFF (-8.4 against -0.5). What still differs ON is the old note's tail under the new one and the amp, which
starts from wherever the release had reached (§47).

## §50 LFOs between notes and across programs (2026-12-21)
LFO 1-4 with Key Sync off run on whether a voice sounds or not: a silent voice's LFOs advance with the rest while
the engine renders, and `proph_voices_idle()` advances them while the plug-in sleeps (plugin notes §21). Until
2026-12-21 only a sounding voice's LFOs moved, so a note after a rest took up the LFO where the last one had left it.
On the reference (one voice, a TRI LFO on OSC 1's pitch, Frequency 60, a period of 0.49 s) a note after 0.37 s and
after 0.81 s of silence came in on the free-running phase, within 1 and 10 ms.
A program arriving restarts every LFO that Key Sync does not, at the start a Key Sync note gives, and holds it there
until the program's first note (`proph_voices_program_arrived()`, called as a load clears the old sound; the note's
turn is `free_lfos_restart()`, since 2026-12-22: the reference's LFO stands still from the load to the first note). The same reference sound sent back to it
as a current-program dump in the middle of a rest moved the LFO's phase by a third of a period. On the reference the
restart lands 0.07-0.2 s after the dump begins, within the 0.2 s a 619-byte dump takes over MIDI; a plug-in's program
arrives at once, so the restart is at the load. (The Z1 does the same, Z1Alike voices notes §58.)
Checked on a render of ours (the same sound, the LFO read off the pitch): a note after 0.37 s and after 3 s of
silence, the second with the plug-in asleep, came in within 8 and 18 ms of the free-running phase, and a program change
in the middle of a rest put the next note's LFO 0.22 s, nearly half a period, off it, its first peak a quarter period
after the load. A program change to the program already playing loads nothing, so it moves nothing.

## §51 Master Tune (GLOBAL, 2026-12-22)
A4 at 420 to 460 Hz in whole hertz, held by the host and not in the sound. It is added in semitones, 12 log2(A4 / 440),
where every oscillator's increment is made; the filters do not follow it. Measured at 420 and 460: -80.65 and +77.33
cents (-80.5 and +77.0 wanted); at 440 the output is exactly as without it.

## §52 Models cleared only when they have run (2026-12-24)
What a physical model holds - delay lines, up to 260 kB an oscillator - is cleared at a voice's start from silence only if
the model has run since it was last cleared (`modelsRan`, a bit each), and `proph_voices_init()` is handed zeroed memory and
no longer writes over it. Before, every note cleared every model, so a voice's whole 0.6 MB was written, and
stayed in memory, whatever the program used. The sound is the same to the sample.

## §53 The mixer's levels glide (2026-12-29)
Each of the mixer's ten levels (five inputs into each of its two outputs) covers 1/128 of what is left to its setting
every sample, about 2.7 ms at 48 kHz, as the filter's damping does. Until this a modulated level went to its new value
in one sample each sub-block, so a level on a square or random LFO clicked. Z1Alike has the same (its z1Voices notes §76).

Timed on the reference with OSC 1's level switched between 0 and 99 under a held note: from 80% to 20% of the way takes 165
to 196 samples over twelve switches, median 174, both up and down; the law gives 177.

A voice starting from silence takes its levels at once, so an attack is as it was. Over the 128 factory programs in both
arithmetics, 200 of 256 renders are the same to better than -100 dB, and the mean distance from the reference stays where it
was (FLOAT: level 1.08 to 1.09 dB, spectrum 2.28 both, envelope 2.04 to 2.03).
