# z1Voices.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §2 Lowering the voice limit
The limit (1..`Z1_MAX_VOICES`) is the instance's, set from the host. Voices above a lowered limit are not cut: each
gets a key-up, so the amp envelope releases and the note ends in its own release time; only the voices below the limit
take new notes. The voice's own gate is cleared with the envelope's, so a voice let go this way is also released by
the modulators' amp envelope (z1Voices `modulators_advance`) even though no note-off arrives for it.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §4 The sub-block
The voices render in blocks of `SUB_BLOCK` (32) samples. The filters' coefficients, the smoothed cutoff and resonance,
the modulators and the amp's gains are worked out once per sub-block rather than per sample, the same for all
voices that share the block's panel values; per-voice modulation then moves them at the same rate. The cutoff and the amp's gain
also glide towards their targets (§24, and §2 of the filter notes), so a coefficient changes in steps of 32 samples.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8 When the oscillators restart
A note on a silent voice (§46) starts its oscillators afresh - except the Standard oscillators and the Sub, which
run on through the silence (§71) - and the Mod, VPM and Reed oscillators reset. A note on a voice still sounding - a
retrigger, or a new note in a release - leaves every oscillator running where it is, so the wave does not jump
mid-cycle. Restarting a sounding voice's oscillators was the skeleton's rule and thumped on every such note.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

The skeleton's own key tracking (Filter Tracking, default 127: a Cutoff step a key from C4) was removed 2026-12-15.
It was added on top of the instrument's key tracking (§23), so every program tracked twice: A36 Club Bass, Lower
Intensity -50 below key 60, was silent at C2 where the reference plays at -35 dB. The reference's cutoff at keys 36-72
is §23's law alone, with the resonance's lift. The parameter stays, unused, for its id.

## §10 Velocity to level
The level a note's velocity gives (0..1 in, the velocity-sensitivity amount 0..127 as the second input) goes through a
cubic curve, `0.0157 + 0.98 v^3`, so a soft key is nearly silent at full sensitivity and a hard one is full. An amount of 64 is
no sensitivity at all (the level stays 1). Above 64 the level is `1 - a + a x curve` with `a = (amount - 64) / 63`, taking
the level down at low velocity the further the amount goes; below 64 the curve is turned round, `1 - ((64 - amount) / 64) x curve`,
which makes the louder notes quieter instead. Which curve (Soft, Medium or Hard) turns a controller into a source is §63's.

## §11 The noise
White noise is a 32-bit xorshift (shifts of 13, 17 and 5) over a per-voice seed, scaled to -1..1. The seed is taken
from the voice clock the first time a voice is started, so two notes never play the same noise. The generator's colour and level are the noise filter's and the mixer's (§32, §51).

The voices of one unison note do share it, in pairs (measured on the Z1 2026-12-22, Noise alone): the second voice
plays the first's noise 2 samples late at 48 kHz, the fourth the third's, the sixth the fifth's. So two voices are 6 dB
over one low down and cancel at 12 kHz, three are such a pair and a voice of its own, six are three pairs; Detune
changes nothing. `share_noise()` hands a voice the state of the one before it, and `whiteLag` is the delay. The level
against one voice is within 0.5 dB of the Z1's in every band to 18 kHz. X Out There (009, 018), two voices of noise
through a resonant Low Pass, was 6 dB quiet until then; one voice of the same noise always matched.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12a Where a glide starts (fixed 2026-12-16)
A glide starts from the pitch the voice had reached, mid-glide or not, so it must be read before the voice takes the
new note. Both note paths used to set the note first, which made every glide start from where it was going: once a
voice had played, neither the Glide section nor the program's portamento glided at all. Sn2Alike and Nl3Alike had
already been put in this order.

## §13 A mono voice moves to a note
Mono (and each unison voice, §59) is one voice that is handed a new note. It keeps the envelopes running when a key
was already down and the trigger mode says not to retrigger (legato); it restarts them when the voice was silent or the
mode retriggers. The glide starts from the note the voice was on (§12a) before it takes the new one, the Random Pitch
is drawn once for the note and shared by the unison voices, and the oscillators' phases restart only when the voice was
silent and the program does not leave them free (§8).

## §14 Output Level
The program's Output Level (0-127) scales the voice linearly, Level / 83.2 against the level that plays at unity.
Measured on the reference 2026-12-15 (A58, OSC 1 alone): 127, 126, 120, 100, 84 and 64 give -37.4, -37.4, -37.9,
-39.5, -41.0 and -43.3 dB - 20 log10 of the ratio to within 0.1 dB. The Z1 agrees (2026-12-20, a plain sawtooth at
Level 127, 100, 80, 60, 40 and 20): ours within 0.05 dB at every one. The skeleton had made 127 play as 84, 3.6 dB
down, which left every program at 127 that much quiet.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §16 The effects' pan
The effects section pans the sound across the two outputs as `place` in 0..1: 0.5 plus the Pan setting's offset from its
centre, 64 (so a lower Pan is left), plus an auto-pan swing, a sine whose size is `0.5 x depth / 127` and whose phase
advances `speed^2 / 642.5` of a cycle a second. The place is held to 0..1 and the left and right gains are `2 x place`
and `2 x (1 - place)`, which are 1 each at the centre, so panning at the centre does not change the level. The dry sound
is always panned; the effects' wet signal is panned only when Pan Effects is on, and otherwise goes to both sides as it is.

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
The mixer's Output1 (Filter 1's input), as in filter notes §9: OSC 1 and OSC 2 at their levels times a half, the sub
oscillator at its own level - an eighth of full scale at 99 where the others are a quarter.
OSC 2's program level adds to the skeleton's Osc 2 Level, which a program leaves at zero. Noise, the feedback bus,
the level modulations and Output2 (Filter 2) were not here yet; see §24, §31 and, for the levels' glide, §76.

## §22
EG 1-4 and LFO 1-4 (modulators notes) start with each note and release with it, and move every 32-sample sub-block.
Mod sources 1-4 and 7-10 read them, so every model's EG and source selectors now follow the instrument's own
modulators. OSC 1 and OSC 2 pitch: the chosen LFO times the intensity of LFO Intensity plus CC#1 Control times the
wheel, plus the Mod.Source times the intensity of Mod.Intensity (modulators notes §5). Checked on program A000: OSC
2's pitch follows the instrument's within 0.1 semitone over a three-second note and its release. Aftertouch is
not passed to the voices yet, so LFO Int.AT Control does nothing.

## §23
Filter 1's cutoff modulation, in Cutoff steps (filter notes §11): 1.000 steps per unit of intensity times source,
for each of Mod.EG with its Int., Mod.LFO with its Int. and Mod.Source with its Intensity, all at full source; and key
tracking - above High Key, (note - High Key) times f(Higher Intensity), below Low Key, (Low Key - note) times
f(Lower Intensity), nothing between, where f(i) is i/50 up to 50 and 1 + (i - 50) x 0.1017 above (5.98 at 99), sign
kept: a positive Lower Intensity raises the cutoff going down. Measured on the Z1 (2026-12-16) from an INIT saw at
Cutoff 50, the cutoff read from each note's LPF/HPF ratio (filter notes §12): key tracking at 0, +-25, +-50 and
55 .. 99, 1 to 24 keys from the pivot, within 0.02 steps a key; the EG (the Amp EG, a flat gate) at +-10, +-25, +50
and -35 within 0.01 step a unit. The Prophecy's values were 0.972 and 1 + (i - 50)/100. The EG stops at the same
ceiling as here (+49 steps above Cutoff 50); near the floor the Z1 closes a little more softly (-39.3 steps at -40,
-42.5 at -45), which is the table's own shape below step 10 (filter notes §11, played since 2026-12-19), and an EG at
+99 drives the cutoff past the ceiling (HPF silent), not modelled yet. Only the EG was
measured: the LFO and Mod.Source take the same unit on trust. The cutoff is set again every 195 samples, as the instrument does, so its glide (filter
notes §2) runs the same way. Resonance modulation is not here yet.

## §23a Key tracking moves the cutoff in semitones (2026-12-20)
§23's key tracking was measured at Cutoff 50, where the table (filter notes §5) climbs a semitone a step, so adding
it as Cutoff steps and adding it as semitones were the same there. Near the table's floor they are not. Touch
FingerBass runs its filters in parallel, Filter 2 a low-pass at Cutoff 3 and Resonance 47 tracking from key 48 at
Higher Intensity 51 (13.2 a key at key 60), placed so its peak carries the fundamental. On the Z1 (flat amp, Filter 1
open) the program sounds as it does with the tracking off and Filter 2 at a fixed Cutoff 19, and not as at Cutoff 16:
the fundamental -20 dB at 19 and with the tracking, -30 at 16, -28 at 3. Cutoff 3 through the table is 0x29;
2^(13.2/12) times that lands between steps 18 and 19, where 3 + 13.2 steps lands at 16.2. So the tracking scales the
cutoff after the table (`filter_keys()`), while the EG, the LFO and the sources still add steps before it (filter
notes §11, measured near the floor). The fundamental went from 10 dB under the Z1's to within 1 dB of the program with
its filters open.

Over the bank (key 60) three programs move: DigiDitty (138)'s 4th-6th harmonics from +4..+6 dB to +2..+3, 072 and 242
by under 0.5 dB at their own pitch.

## §23b Key tracking follows the glide and the bends (2026-12-22)
What the filters' tracking follows is the pitch as played, not the key: noise through a resonant low-pass tracking a
semitone a key from key 60, key 72 held, moved its peak from 1625 to 3285 Hz with the bender at 12 semitones, and with
the program's portamento on the peak slid with the note. After Touch's bend is taken as the bender's. The Amps' key
tracking still reads the key.

## §24
Filter 2, the routing and Amp 1/2, checked against the instrument. The mixer's Output2 is
Filter 2's input in PARA. The routing only changes which signal each stage takes: SERI1 is Output1 -> Filter 1 ->
Filter 2 -> Amp 1 with Output2 straight to Amp 2; SERI2 is the same but Amp 2 takes Filter 1's output; PARA is
Output1 -> Filter 1 -> Amp 1 beside Output2 -> Filter 2 -> Amp 2. The two amps are summed. Checked on the Z1 (2026-12-16): OSC 1 on both
outputs, Filter 1 LPF at Cutoff 60, Filter 2 HPF at 50, each routing heard through each amp alone - every spectrum
within 0.2 dB of the Z1's at every harmonic, and the levels between the paths the same.
Output2 alone (2026-12-19, OSC 1 on Output2 only, Filter 1 LPF at 60, Filter 2 HPF at 50, each amp alone): heard
straight through Amp 2 in SERI1, through Filter 2 and Amp 2 in PARA, and nowhere in SERI2, on the Z1 as here.

Each Amp's gain is the square of a product, clamped to 0..1, of:
- Amplitude as a fraction (a setting over 99, except that 50 is exactly a half - the instrument's level law);
- its Mod.EG's value times its Int. (zero for a negative Int.);
- for Mod.Source, 1 - c(1 - s) for c >= 0, 1 - |c| s for c < 0;
- key tracking, 1 + i k / 10.7 for k keys above High Key (or below Low Key) at intensity i as a fraction.

A negative key tracking bends off that line as it nears zero (2026-12-20): a plain saw, Amp 1 High Key 60 at Higher
Int. -8, -15 and -30, keys 60-127. The loss depends on u = |i| k / 10.7 alone, as before, and is (1 - u / 1.1335)^1.06
of the gain (`AMP_FOOT`, `AMP_BEND`): within 0.33 dB of all nineteen takes, where the straight line was 3.9 dB rms and
6-12 dB too deep from u = 0.8, and silent at u = 1 where the Z1 is 42 dB down. It also gives the earlier -99 points
(12.3 dB down at 6 keys, silent from 12). Frozen Planet, X Out There and the VPM leads, faded early or silenced at
the top keys, were this.

A Mod.Source of Off leaves the gain alone whatever its Int. (2026-12-20): a plain saw with Amp 1's Mod.Source Off at
Int. 99 plays at full level on the Z1, the same as a full source, where it was read as a source at 0 and played
40 dB down. Note Linear, Note Exp and Note Split High and Low through the same Amp at Int. 99 matched the sources'
laws here (§55, §66) within 1.5 dB at keys 0-120.

The key tracking was read as 1 + i k / 64 until 2026-12-18 and is six times steeper on the Z1. A noise-fed Resonance band
through Amp 1 alone at key 60, High Key 60 - k: at -99 the Z1 is 12.3 dB down at 6 keys and silent from 12; at -50 silent
at 24; -25 over 12 keys -6.2 dB, -15 over 21 -6.8, -10 over 12 and 48, -7 over 12, -5 over 24 and -4 over 60 all within
about 1 dB of 1 + i k / 10.7 (squared, with the rest of the gain), and Low Key the same. A positive intensity is held at
full by the clamp. Over the whole dry bank it moves 3 more programs within 3 dB and the median from 1.6 to 1.5 dB.
The A.EG is an EG like the others (modulators notes §1-§8) with no release level. The gain target is set every 195
samples with the cutoff, and the gain reaches it in a straight line over 128 samples. The voice ends when the A.EG is
done and both gains are at zero. The instrument starts a voice about 38 ms after its note-on, everything together;
that latency is not reproduced. A voice from silence takes its first gain at once rather than gliding up from zero
(2026-12-17): the Z1 at Attack 0 is at full level within its first half-period, and a Comb's Impulse or Pulse Noise
a few samples long (z1CombOsc §13) is otherwise lost under the glide.

## §25 OSC 1 Wave Form modulation (2026-12-15)
The Standard oscillator's Wave Form moves by LFO Intensity times the selected LFO plus Intensity times the source,
in 99ths, rounded to a whole step and clipped at +-99 with the rest - the reference takes exactly those steps (A000: 47
+ 81 x a Step Triangle LFO 4 gives 74, 99, 74, 20, -34, 20 per cycle). It is worked out with the
other modulation, every millisecond.
On the Z1 (2026-12-20, a sawtooth's Wave Form moved by a key-synced triangle LFO at Intensity 99): the level swings
between -30.4 and -36.5 dB, ours with it to 0.5 dB at every fifth of a second over three seconds, slow and fast.

## §26
An LFO's Amplitude Mod (2026-12-15) scales the LFO by the source term the instrument uses for an Amp and for EG
velocity level: with c the intensity's word (modulators notes §6) and s the source, `s c + 0x7FFF - max(c, 0)` in 16
bits (so 1 - c(1 - s) for a positive intensity and 1 - |c| s for a negative one), then the LFO x that / 32768 - not
clamped, and a sum past 16 bits wraps as the instrument's does (2026-12-16). Found on A36 Club Bass (LFO3 by CC#3 at
+99): with the controllers at rest the reference's cutoff does not move with LFO3. Frequency Mod: modulators
notes §3a.

Confirmed on the Z1 (2026-12-19): a saw's vibrato depth by a 1 Hz triangle with its Amplitude Mod by Velocity[Soft]
at -99, -50 and +99, velocities 1, 64 and 127, within 2 cents of this law on all nine (depth 1, 0.5, 0 at -99; 1,
0.75, 0.5 at -50). The LFO's Frequency Mod by the same source at +99, +50 and -99 gave the Z1's vibrato rate on all
nine: to 0.005 Hz, and at -99 with velocity 127 both stop dead (the step times 1 + m truncates to 0) and the pitch
holds where it stood.

## §27
The voices' sum passes a DC-blocking highpass, y = x - x[n-1] + (1 - 2^-11) y[n-1] at 48 kHz: a corner of 3.7 Hz, a
time constant of 42 ms. Found 2026-12-15 on A36 Club Bass at keys 24 and 30, where tracking closes both filters
(filter notes §11): a closed state-variable filter holds its last state, so ours held a DC offset (0.027, -31 dB)
for as long as the key was down; the reference's offset falls by 0.703 every 15 ms - this pole to four figures -
and is gone in 0.3 s. Since 2026-12-18 it sits after the effects (z1Effect notes §22), not here: before them it
tilted the sawtooth the Distortion clips and gave it a 2nd harmonic the Z1 does not have.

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

The Z1's RESO table (2026-12-17). Its Shape runs a shade shorter than the Prophecy's: F = 600 and the top 30644
rather than 32767, so Shape 0 drives at 0.29 and 99 at 15.0. A sweep of one sawtooth through RESO at Shape 0, 10,
25, 40, 60, 75 and 90 (keys 48/60/72) settled it: rendering ours at every Shape from 0 to 99 and asking which matched
each take put the Z1's v at our 0.975 v - 4.3, and with the new words the waveforms agree at 0.999 on key 60 and
0.95-0.999 on the other two, the level with the plain sawtooth's to 0.3 dB. Before, from Shape 10 up the folds fell
in the wrong places (0.66-0.85). Above Shape 40 the outer keys pull apart a little in opposite directions - the fit
wants a slightly lower drive on key 48 and a higher one on key 72, as if the oscillator reached the shaper a few
per cent louder up the keyboard; not modelled. CLIP is unchanged: its takes already matched.

The Z1's CLIP table (2026-12-20). Its Shape 0 word is 2048, the same as the Reed's shaper (§60), not
4272: Shape 0 drives CLIP at 1.0, so a sawtooth at Input 99 (half scale) passes unclipped. The takes that had matched
were all at Shape 25 and above, where the drive saturates whichever floor it starts from. A plain sawtooth through
the shaper at Input 99, Balance 99 in thirteen programs whose leftover Shape was 0, 13, 25, 34, 50 or 99 had ours
loud by 6.2-7.0 dB at Shape 0, 1.2 at 13 and under 1 dB above; with 2048 every one is within 0.3 dB (one at 1.0),
the fit over all six Shapes 0.24 dB rms. The top stays at full scale. A sawtooth through it at Shape 0, 5, 10, 20 and
35 then lands within 0.2 dB at each (4272 had 6.2 dB loud at 0, 2.4 at 10).

## §30 The mixer's Feedback (2026-12-15)
The Feedback level feeds the voice's own last output sample (after the Amps, before the effects) back into the
mixer, Output1 into Filter 1's input and Output2 into Filter 2's. Its word is the level SQUARED,
x = (v/99)^2 x 32767 (50 exactly a quarter), where an oscillator's is x/4, so at 99 it is four times as loud as an
oscillator at 99 and at 50 the same as one. Until 2026-12-17 it was linear, v x 32767/99, which matched at 0 and 99
but put a sawtooth +3.4 dB too loud at 50 and +4.7 dB at 75. The sweep that settled it (one sawtooth, Filter 1 LPF
and THRU, Feedback 0, 25, 50, 75, 99, keys 48/60/72, and 0/50/99 with the cutoff at 60) now agrees within 0.1 dB
at every level up to 75 and with the filter closed, waveform correlation 0.999 or better; at 99 with the filter open
ours is up to 1.8 dB short, where the loop is close to its limit. The same sweep through Output2 (Amp 2 on, the
sawtooth sent to Output2 alone) gives the same law to 0.1 dB, and so do both Feedbacks together at 50. With both at
99 (PARA) the loop runs into the rail and the Z1 goes silent: the word is pinned at full scale and the output's
coupling takes the DC away. Ours only reached the rail with the sawtooth's troughs still leaking through, 12 dB loud,
until the tap became each Amp's word saturated on its own and the two summed wide -
in PARA with both Amps the tap can reach 2. Below the rail the two are the same. It is the output of
a sample earlier. Checked on A58 (OSC 1 alone, Filter 1 LPF and THRU, Feedback 0, 50, 99): every step
moves both sides by the same amount, the harmonics within a few dB.The tap is both Amps' sum (2026-12-19): a sawtooth through Output1, Filter 1 LPF 50 and Amp 1 alone, PARA, with
Feedback into Output2 only and Filter 2 HPF 50, gives the Z1's -18 dB burst at the attack at Feedback 99 (-39 at 0)
and the same held level, here as there; with Amp 1 off both are silent. Its level modulation: §31.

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
The Pitch EG is EG 1-4's model (z1Modulators §1, §2) with its sustain held at 0: checked on OSC 1's pitch to 0.005 of
its range, and identical to EG 1 given the same settings. Full level at Mod Intensity
99 is 24 semitones, through the pitch intensity table (z1Modulators §5). Velocity Level follows z1Modulators
§7; its one Velocity Time and one KBD TRK Time serve all four segments (§8, §8a). KBD TRK Level scales the whole EG
by the key: `clamp(1 + (k/99)(key - 60)/12, 0, 1)`, so at 99 it is gone an octave down and held at full above C4.

## §35 Resonance modulation (2026-12-16)
Filter 1's and Filter 2's Resonance move by their source: `res + f(i) x 99 x s`, held to 0..99, f(i) the intensity's
fraction and s the source (velocity / 127, a controller / 127). Measured at three settings.

## §36 The bender and After Touch (2026-12-16)
Bend up gives `bend x (+X)` semitones and bend down `|bend| x (-X)`, straight lines (the instrument's -60..+24 ranges - +12 until 2026-12-19, the Prophecy's, which held six factory programs' +24 to +12;
so a negative +X bends down). Each side then holds to its Step: OFF (continuous), 1/8, 1/4, 1/2, 1, 2 ... 12
semitones, rounding half up - measured at ten bender positions for all fifteen steps. After Touch
Bending adds `AT x range` semitones (-12..+12), straight.

## §36a Octave and Semitone come before the key slope (2026-12-19)
An oscillator's Octave and Semi Tone move the key the Pitch Slope is applied to, not the pitch after it; Fine Tune,
the bender, the glide and the modulations come after. With both slopes at 0 the oscillator plays its Center Key's own
pitch whatever its Octave and Semi Tone: on the Z1, key 60 at 16' gave 6650, 2090 and 260 Hz with Center Key 116, 96
and 60 (a Cross carrier), 2090 Hz at 4' and +7 semitones, 2093 Hz for a Standard saw at 16' and 2098 Hz for the Sub
at 16' and +7, all with Center Key 96; Fine +50 moved the Standard to 2154 Hz. They were played an octave or more
away here before. At slope 50, the keyboard at unity, the order makes no difference. Radio Tuning's OSC 1 (Center Key
116, slopes 0, 16') was the program that showed it.

## §37 Frequency Offset (2026-12-16)
OSC 1's and OSC 2's Frequency Offset add a fixed 0.1 Hz a unit (99 is 9.9 Hz) after the pitch, at every key, so a
detune that beats at the same rate up the keyboard.

## §38 Pitch Slope and the limits (2026-12-16)
Between Low Key and High Key the oscillator follows the keys. Below Low Key it moves `Lower Slope / 50` semitones a key
(50 is normal, 0 holds the pitch, negative turns the keyboard round), and above High Key `Higher Slope / 50`. The
instrument's pitch was taken to stop at 60 semitones below and 68 above C4 (8.2 Hz to 13.3 kHz). Neither is a
stop. There is no bottom above 1 Hz (§72). Past 13283.6 Hz a pitch drops an octave and plays exactly as the octave
below does (2026-12-20): a plain saw at 4' over keys 112-127 holds its pitch to 12546 Hz (key 115) and plays 6646 Hz at
key 116, rising again to 12546 at 127; Semi Tone +1 to +12 on key 127 at 8' the same. The levels with the fold land
within 1 dB of all twenty-one takes; held at the top they were a semitone off and up to 4 dB quiet (`pitch_in_range()`).
The top is key 127 itself, 12544 Hz (`PITCH_TOP_HZ` half a cent above it), not 13.3 kHz: on key 127 Analog Lead's OSC 2, a
cent and its Frequency Offset above OSC 1, plays 6281 Hz, and Comb Flute Pad's upper Unison voice drops the same way
(Unison off, it is gone). With the top there both land within 1 dB at key 127, partial by partial, where they were
12-13 dB quiet.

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

## §40b The Z1's portamento Time, and its Time Mod (2026-12-19)
Measured on the Z1 on a plain saw, Portamento SW on, key 48 then 72, the glide straight in semitones: Time 10 takes
0.11 s, 20 0.33, 35 0.62, 45 0.81, 60 1.47, 75 2.84, 89 4.3 and 99 4.95 (0 is instant), read between those points by a
straight line. The table §40 gave, 100 ms at 25, 1 s at 70, 5.1 s at 99, was the model this port started from, and
played Time 60 in 0.8 s.
The Time Mod (a source and an intensity, bytes 152-153) moves the Time toward 0 or toward 99 by the fraction
`a = Int / 99 x source`: `Time + a x (99 - Time)` for a positive a, `Time + a x Time` for a negative one. At Time 60 by
Velocity Soft: -99 at velocity 127 glides at once, -50 at 127 in 0.51 s (Time 30 is 0.52), -50 at 64 in 0.78 s (Time
45, 0.81), +30 at 127 in 2.43 s (Time 72, 2.57); a step law, `Time + Int x source`, would give Time 10 (0.11 s) for -50.
The Prophecy's Velocity Control (§40) has no Z1 field and stays at its default.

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

## §42a The Retrigger Controller (2026-12-19)
The Z1's program names a mod source as its Retrigger Controller (byte 19, 0 none) and a Threshold (byte 20, 1-127),
read into two parameters added at the end. With the controller at or past the threshold (its value as 0-127, a
velocity source reading the new note's velocity), a new key the mono voice moves to restarts the envelopes under
Single and not under Multi - the trigger mode turned round; going back to a held key on release restarts them only
under Multi with the controller below the threshold. Measured on the Z1 with Mod.SW2 (CC#81) at threshold 64, Mono-Single
and Mono-Multi, 48 held and 60 played over it and let go, the switch at 0 and at 127: every 50 ms frame within 1 dB in
all four cases. On a held poly note crossing the threshold restarts nothing (neither the Amp EG nor a by-Voice LFO).
The 17 factory programs that set it all use Mod.SW2, and are all poly, where it has no effect.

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

## §45 The Z1's wave shaper and VPM levels (2026-12-16)
The Z1's wave shaper has no Feedback and no Cross Loop, so both are held at zero, and its Clip output sits a fixed
+6.7 dB above the shaper's Output Gain word: Clip 50 and 99 then match the Z1 within 0.1 dB. The VPM oscillator's
output is 3 dB below the Prophecy-shaped one, which brings its level to the Z1's (vpmOsc notes §7).

The Z1's Offset is the level law at full scale (v/99, 50 a half), where the Prophecy's is a quarter of it: with Clip
50 and Offset +50 the Z1's cycle sits on the ceiling but for a dip after each edge, and this law matches it at keys
48, 60 and 72 (cycle correlation 0.95-0.98; a quarter gave 0.4, twice it clips the whole cycle). Wave Shape and the shaper's Balance were not read for the Standard oscillator before
2026-12-17 (z1Params notes §28), so every Standard program played its oscillator straight past the shaper.

The shaper's full scale is 1.07 of an oscillator's here (`SHAPER_FULL`, 2026-12-22): Offset 99 reaches it, and Offset plus
the input clips at it. RESO's folds move by half a turn for 13 steps of Offset at Shape 50, so they fix it closely.
Twenty takes at Shape 0-99, Offset -57 to 99 and Balance 12, 50 and 99, CLIP and RESO, subtracted from ours over fifteen
harmonics: 20-42 dB down in every one, where RESO with an Offset had nothing left to subtract (-2 to -8 dB) at 1.0.
Offset 99 needs the clip there as well as the scale.

Balance's modulation adds in the dial's units and is held to 0..99: Balance + Intensity x source, Output Gain that and
Thru Gain 99 less (z1Params notes §36). Measured on the Z1 2026-12-18 with Wave Shape Input Level 0, so that only the
through part sounds: Balance 33 and 65 alone gave -3.7 and -9.5 dB against 0 (a straight line, -3.5 and -9.3); Balance
99 with Velocity Soft at -50 left 0.50, 0.39, 0.26 and 0.11 through at velocity 127, 100, 64 and 25 (the sum gives
0.51, 0.40, 0.25, 0.10), and at -99 it stops at 0. 55 oscillators in the factory bank modulate it; Morph 303 Saw
(A078, A022) sits at Balance 65 with LFO4 taking it to 0 and was 8 dB quiet without it.

## §46 Silent, the test for a fresh start
A voice is silent when it is not active, or when the program's amp EG has finished and both amp gains have reached
zero. Note-on takes the test before the note wakes the voice, and everything that starts only from silence - the
oscillators (§8), the Pluck string, the Comb's priming, the filters and the amp gains - follows it. The skeleton read
the old amp EG after the note had restarted it, so it saw silence at almost every note, zeroed the amp gain in one
sample and reset the filters: a click on every new note over a sounding one.

## §47 Carrying a set's state
A voice set is its voices followed by what the set holds for all of them: smoothing, the voice limit, the clock, the
held keys and pedal, the free LFOs' phases, the edge table, Anti-alias and Arithmetic and the amp shape (the DC
blocker moved to the effects, effect notes §22). `z1_voices_carry()` copies that second part, from `cutoff` to the end, so the voices array must stay the first
member. The plug-in uses it when it swaps its live set for the tail's (plugin notes §18).

## §48 Amp Start (GLOBAL)
ZERO restarts the amp EG from its Start Level at every note, so a note into a sounding release dips. CURRENT (the
default, as the other Alikes do it) goes on from what the EG gives now (level x gain, the new note's velocity gain
divided out), never from below Start Level, and takes only the share of the attack time still to go - the way a
rate-based envelope runs an attack from a raised level, so a retrigger is never quieter than a fresh note. A silent
voice starts from Start Level either way. A plug-in setting, not part of a sound; it touches only the amp EG.

## §49 The cutoff's second source
Each filter's cutoff takes a second modulation source and intensity (Cutoff Mod2) beside its EG, LFO and first
source. All four are summed in Cutoff steps (§23), each its source as a fraction of full scale times its intensity.

## §50 2 Band Pass (2BPF)
Filter type 5 runs a second band-pass beside the filter's own, on the same input, and adds the two. The filter
itself plays a BPF; the second band has its own Input Trim, Cutoff, Resonance, key tracking and intensities (the
"B" fields), and takes them on the first band's sources: its EG and Mod1/Mod2 intensities act on the sources Filter's
own cutoff modulation names, with no LFO of its own. INIT 2BPF and -24dB 2BPF land within 1-3 dB of the Z1
(2026-12-18, once the type was read right, z1Filter §3); TALK-4BPF, both filters 2BPF, sits 3-7 dB loud. Each band plays on its own law, not the BPF's (z1Filter notes §14,
2026-12-20).

Filter 2's is at half the level, both bands, unless Filter 1 is a 2 Band Pass as well (2026-12-22): Aboriginist's Sub
OSC through one and the same setting, on Filter 1 with Filter 2 at each type, and on Filter 2 with Filter 1 at each
type, plays at one level but for Filter 2 with Filter 1 at LPF, HPF, BPF or BRF, 6.0 dB down on every harmonic.
Filter 1 does not change with Filter 2's type, and the two together add in full.

## §51 The noise generator's filter
The noise generator passes its own filter (Type, Cutoff with two modulation sources in Cutoff steps, Resonance, Input
Trim) before the mixer. At Type THRU it reaches the mixer at a quarter (`NOISE_THRU`) of what passes the filter at
its other types.

Its cutoff is the Prophecy's at the same setting, held below 7000 before the resonance's lift (`NOISE_CEILING`,
2026-12-18): the table's 8851 at Cutoff 99 is the main filter's, and the Z1's noise filter at 99 sits where the table
would put about 95. Measured on the Z1 with the noise alone through Filter 1 open, each type at several cutoffs against
THRU: Low Pass at 50, 65, 75, 85, 91 and 99, with Resonance 0, 50, 74 and 90; Band Pass at 40 and 60; High Pass at 30,
60, 80 and 91. With these, every response lands within about 1 dB of the Z1's in each octave band from 63 Hz to 16 kHz,
the resonant peaks in the same band within 1 dB. A first fit at Cutoff 99 alone (0.8 of the Prophecy's everywhere) left
the lower cutoffs a third of an octave dark. Through the filter the noise is 12 dB above THRU on the Z1 and about 1 dB
less here. The physical models' noise colour (§32) is this filter's word too, so it moves with it.

The generator and its filter run on between notes on the Z1. A voice starting from silence used to begin with the filter
empty, which a Comb's Pulse Noise, over in a few samples, was too short to survive under a low cutoff: 20 dB quiet at Low
Pass 30. `noise_filter_fill()` passes 1024 samples through it first.

A High Pass at a high cutoff with the Noise's mixer level at 99 drives Filter 1 past its words here (todo: Filter 1
headroom), which the Z1 does not; the responses above were taken with the Noise at 50.
## §52 A route that moves an intensity
A pitch modulation's depth can itself be moved by a source, its Int.Controller: the oscillators' Mod1 (`control`) and
the sub oscillator's (§57). The two are added as depths, each through the pitch curve: `P(Int) + P(Ctrl Int) x c`
semitones (`route_semitones()`, c the controller -1..1), then times Mod1's source; no ceiling was found. Measured
2026-12-19 on a plain saw, Mod1 +40 by a 1 Hz key-synced triangle, the controller Velocity[Soft] at +99 and -99,
velocities 1, 64 and 127: +379 and +1561 cents at +99, +341, -842 and -2011 at -99, ours within 8 cents (+99 at 127
is past what the take could read). Until then the controller was added in intensity units before the curve
(40 - 99 x 0.5 = -9.5, -43 cents, where the Z1 gives -842). The common pitch route
(`commonPitch`) is plainer: one source and intensity that shifts every oscillator and the sub together by the same
number of semitones. `portaMod` carries the Portamento Time's source and intensity in the same form.

## §53 The mixer's switches
Mixer Switch OSC 1, OSC 2, Sub and Noise turn each source's Output1 and Output2 levels on or off together; a source
switched off is silent at both outputs whatever its levels.

## §54 Unison's voice counts
Unison Type 0-3 gives 1, 2, 3 or 6 voices with Unison on; with it off a note plays one voice. How they sound is §59.

## §55 The modulation sources past the controllers (2026-12-17)

Past CC#95 come the Z1's own sources: Note Linear and Exp (§66), Note Split High and Low, Velocity Soft, Medium and Hard,
the two aftertouch-and-wheel sums, the X/Y pad, the knobs and the switches (read since 2026-12-17, §59a).
Note Split High is Note Linear above C4 and 0 below; Split Low is its mirror, rising as notes go down. Both are 0 at
C4, not a step: read through OSC 1's pitch at seven keys, all three sources land within 0.02 semitone of the Z1's.
Steel Drum, whose Amp EG times shorten by Split High, rang 35 ms here while it was a step and rings as the Z1's now.

OSC 1's and OSC 2's pitch Mod1 Source and the Wah sweep source took their range from the Prophecy's list, which ends
at CC#95, so any of these sources clamped there and did nothing; 24 factory programs set one on an oscillator's
pitch (Quantum Sync X/Y, Deep Sync Lead, Whale Cries, Velocity Sync among them). They run to the Foot Switch now, as
every other source does.

## §56 Resonance, Ring and Comb headroom

The shapers hold each oscillator to a word (±1, a full-scale saw), which suits every oscillator but the Resonance,
the Ring and the Comb: all go past a full saw on the Z1 without clipping (z1ResonOsc §5, z1ModOsc §7, z1CombOsc §11,
§15); the Comb's `COMB_HEADROOM` is above its whole output range. The Bowed's `Z1_BOWED_HEADROOM` lets its peaking band
lift it past a word as the Z1 does (z1BowedOsc §10), and the Pluck's `Z1_PLUCK_HEADROOM` keeps its unclipped string
whole (z1PluckOsc §17b). Their output enters
the shapers divided by `RESON_HEADROOM` or `Z1_MOD_RING_HEADROOM` and is multiplied back after them, so it passes
unclipped; a shaper working on it sees it that much smaller.

An oscillator that takes the other as its input hears it at its own level, the headroom undone (`other_osc()`): the
MOD, VPM and Comb inputs as the Resonance's already did. Until 2026-12-19 those three heard a Ring, Comb or Resonance
a quarter as loud or less. Ring Streamer (012 and 060, two Rings each hearing the other, the second 1.5 Hz up) then
played OSC 1 as its carrier alone, flat and 7 dB quiet late, where the Z1's swells and falls 10 dB at the 1.5 Hz
between them; with its input at level ours beats at the same rate, and the two programs went from -7 to -2 dB late
and from 22 dB short in harmonics to 3. Program 180 moved the same way (20 dB to 5); 200, a Comb fed by a Resonance,
from 29 dB short to 3 over, its level now 7.6 dB high late (z1ResonOsc §6).

## §57 The sub oscillator's own pitch (2026-12-17)
The sub oscillator's step is worked out on its own, as an oscillator's is: the key through its own Center Key and
slopes (50 the keyboard at unity), its octave (32' to 4'), semitone and fine tune, then the bender, aftertouch bend,
random pitch and the Common Pitch Mod, which every oscillator hears, and its own Mod1 (its intensity moved by Mod1's
controller, as an oscillator's is) and Mod2, at the pitch-modulation law. Its frequency offset is added in hertz
last, 0.1 Hz a step, as for OSC 1 and 2. OSC 1's own pitch modulation no longer reaches it.

What it changed, against the Z1's takes of the factory bank: in Syndicate Lead the sub is the sync master, at 8' while
OSC 1 sweeps; the pitch now matches the Z1's (262 Hz against 889 Hz before), the wave score went from 0.12 to 0.99 and
the level is 22 dB closer. Dank Sync and Velocity Sync now hold the Z1's 131 Hz.

## §58 LFO Key Sync in a poly voice (2026-12-17)
Each voice has its own four LFOs. Key Sync decides when they restart:
- by Voice: each note restarts its own voice's LFOs, as before.
- by Timbre: a note played while no key is held restarts every voice's LFOs, sounding or not, so a chord's voices
  move together.
- Off: nothing restarts them. A voice's LFOs run on while it is silent, so all voices stay in step, apart from what
  the frequency modulation of each voice (key track, its own EGs) moves.
Until 2026-12-17 Off and by Timbre restarted per voice like by Voice, and a silent voice's LFOs stood still, so a voice
came back at whatever phase it had stopped at. 890 of the factory bank's 1024 LFOs are Off or by Timbre.
The Z1 stores the setting in two bits, 0 Off, 1 by Timbre, 2 by Voice; until 2026-12-19 the parameter had two entries
and by Voice (134 of the bank's LFOs) read as by Timbre. Checked on the Z1 then: a TRI LFO on OSC 1's pitch, 48 held,
60 played over it and 48 let go, then 55 alone - by Voice restarts 60's LFO, by Timbre carries it on from 48's start
and restarts it for 55, Off runs on through all three in step; ours within 5 cents of every 20 ms frame in by Voice
and by Timbre, and in Off the same apart from the phase the program's arrival left.

A program arriving restarts every LFO at phase 0, and with no key held they run on until a note comes (measured on the
Z1 2026-12-18: a TRI LFO at Frequency 25 on the pitch, the note played 0.2, 1.0 and 2.0 s after the program was sent,
stood at phases 0.850, 0.254 and 0.760 - 0.504 to 0.509 cycles a second between them, and all three point back to
phase 0 as the program landed). So an Off LFO is not at a random place when a program is played straight after it is
chosen: Digi Morphious (A130, B040), whose LFO2 sweeps both filters over 7.7 s, is silent for its first 1.7 s on the
Z1 when the note comes 5.9 s after the program, and our engine, starting the LFO at the note, was 13 dB quiet. Here
`z1_voices_program_arrived()` runs with every program load, and the plug-in keeps ticking the idle voices' LFOs while
it sleeps (z1Plugin notes §21); A130 and B040 then come within 0-6 dB.

An LFO with MIDI Sync on is the exception (measured on the Z1 2026-12-19, Deep Sync Lead A036, whose LFO 1 at Base 4 x
Time 8 sweeps both filters shut once a cycle): nothing restarts it - not a program arriving, not a second write of
the same program, not a note, not a MIDI Start. It counts clock ticks from wherever it was. On its internal clock the
cycle took 13.125 s (the instrument's tempo at about 146 BPM); on an external clock it took 16.0 s at 120 BPM and
10.67 s at 180, which is Base x (Time + 1) = 32 beats, as modulators notes §11 has it, and when the clock stopped for
half a second it stopped with it and carried on. So `z1_voices_program_arrived()` leaves the synced LFOs where they
are, and they run on at the host's tempo.

## §59 Unison (2026-12-17)
A note plays on the program's Unison voices (2, 3 or 6, with Unison on), in poly and mono alike. Measured on the Z1
with a Standard saw, note 48, Detune 0 to 99:
- Pitch: the first voice is on the note, the others above it - the top one by Detune in cents, each below it by half
  as much: 6 voices at Detune 20 sit at 0, 1.25, 2.5, 5, 10 and 20 cents; 3 voices at 0, 10, 20; 2 at 0, 20. The Z1's
  smaller offsets read up to a cent lower (0.7, 1.5 for 1.25, 2.5 at Detune 20); the same at keys 48, 55 and 72, so
  in cents, not hertz. The voices share the note's Random Pitch.
- Level: every voice at full level, the sum's power rising by the voice count (+2.9, +4.9, +9.0 dB for 2, 3, 6 at
  Detune 20). Their start phases are random - the same note twice does not repeat (correlation 0.1), and at Detune 0
  the harmonics of 2 and 6 voices sit anywhere from -29 to +14 dB of one voice's. Here voices past the first start
  their Standard oscillators and their sub oscillator at a random phase from silence. The sub's was left at
  zero until 2026-12-17, so two subs a few cents apart always began at the top of their beat: A068 and B088 (2
  voices, Detune 6, the sub alone) fell 7 dB over the first second where the Z1's rose.
- Voices: each takes its own, a free one or else the oldest, so Fixed 6-voice chords past three notes steal from the
  oldest notes as on the Z1. Dynamic and the stealing order are §59b.
- Piano keeps a key's own voices, up to the count; Stack lets them go and takes others, as for one voice (§65).

## §59b Unison voices in a chord (2026-12-19)
Counted on the Z1 with a sine, 6-voice unison at Detune 99 (its voices 0, 6, 12, 25, 50 and 99 cents up, each one a
line of its own), chords of 1 to 6 of keys 72-81 struck together:
- Dynamic takes as many voices as are free, up to the program's count, and one when none is: the first three keys
  get six each (all 18), and the fourth, fifth and sixth one each, taken from the first key, which plays 5, 4 and
  then 3 voices.
- A voice is taken from the oldest key, its most detuned voice first, and a key's last voice is kept while another
  key has more than one: Fixed, four keys left the first with its 0-cent voice alone and took the second's 99.
Both are reproduced voice for voice in every chord but one: six Fixed keys leave the fourth key three voices on
both, its 0, 24 and 49-cent voices on the Z1 and 0, 6 and 12 here. A voice let go is taken before any held one.
The first reading, the voice limit shared among the keys down, gave the fourth key four voices.

## §59a The X-Y pad, the knobs and the switches (2026-12-17)

The pad sends CC#16 (X) and CC#17 (Y), the five knobs CC#19-23, Mod SW1 and SW2 CC#80 and 81, the foot switch
CC#82. A pad axis is (CC - 64) / 63, held to -1..1, so 64 is its centre and rest: X +/- and Y +/- are that, X + and
Y + its positive half, X - and Y - its negative half turned positive. The knobs are their CC / 127, the switches 0 or 1.
Read on the Z1 through OSC 1's pitch on a dry one-oscillator program (Mod1 at +50), CC#16 and 17 stepped from 0 to 127: all six
sources land within 0.04 semitone of this at every step (X+ at 127 5.71 against 5.75, X- at 0 5.74, X +/- at 0 -5.77), so the law is linear
over (CC - 64) / 63, whatever the program's effects (2026-12-18).

The pad is read as a whole CC, and its two parameters rest at 64 (2026-12-19). They rested at 0.5, CC 63.5, an axis of
-0.008: small, but a time modulation reads it through the EG's time steps, and an added preset (Wind Chimes, Amp EG
Time by Y +/- at +37) decayed at 44 dB a second instead of 35 (the Z1's 32).

## §60 The Reed's and Brass's stages after the model (2026-12-17)

Each model has stages of its own between the model and the mixer (z1Params notes §29). They were measured from single
changes against a clean base - the stage's control at its rest and everything else still - as the ratio of each
partial to the same partial of the base, at keys 48, 60 and 72, so the model's own sound drops out.

**The Reed's high-pass** is a two-pole state-variable (Chamberlin) high-pass. Its coefficient at 48 kHz is the
setting cubed, (Fc / 99)^3, so Fc 99 is a coefficient of 1 (8 kHz) and Fc 50 0.126 (960 Hz); the fitted exponent was
3.03 and its factor 1.008. Fc 0 passes everything. Its damping is 1 at Resonance 0 (Q 1) and falls as the cube too,
1 - 0.91 (Res / 99)^3: 0.97 at 40, 0.52 at 80, 0.09 at 99. At another host rate the coefficient is turned back into a
frequency and out again, so the corner stays put. Against the Z1 the ratios agree to a median 0.02 dB at Fc 25,
0.3 at 50, 0.5 at 99, and 0.6-0.7 dB with the resonance up.

**The peaking band** (the Reed's and the Brass's) sits on the effects' frequency table, 50 Hz x 2^(n/6) (byte 31 is
1.8 kHz, 46 is 10.2 kHz), its gain the byte in dB, and its Q 1 + n/5: 1 at 0, 3 at 10, 5 at 20, 6.8 at 29. It is the
usual peaking biquad except that the bandwidth term is w / 2Q, not sin(w) / 2Q: at 1.8 kHz the two are the same, at
10 kHz only w fits (0.2 dB against 2.2). Ours matches the Z1's to 0.0-0.15 dB at Q 0, 20 and 29.

**The Reed's wave shaper** passes the reed untouched at Shape 0, whichever table. Above that it is OSC 1's shaper
(§29) with three differences, found by putting the Z1's own clean reed through the law and fitting each take's input
scale and output gain. Its word is the setting SQUARED, floor + f^2 (top - floor), as the Feedback level is (§30);
the CLIP table's floor is 2048, not 4272, and the RESO table's floor and top are OSC 1's. And it works on the Z1's
reed word, which is half of ours: the output gain came out at 0.0905 in capture units at every key and setting of
both tables, and the offset takes - a pure offset in word units - put the Z1's reed at half our scale, where that
gain is 1 and the drive at 99 is the shaper's 16. Ours halves the reed, shapes it, and doubles it back. Its small-
signal gain matches the Z1's exactly in the linear range (CLIP 10, 20, 39: +1.2, +4.1, +10.4 dB at every key).

Our reed was also the other way up from the Z1's (its large peak positive where the Z1's is negative, correlation
-0.83 against +0.65), which no level shows but the offset does: on the Z1 Offset +50 leaks and -50 is silent. The
reed is turned over before its stages. Where the reed is saturated ours still differs by several dB, because our
Reed is brighter and peakier than the Z1's on the same program (its second and third partials -5 and -9 dB against
-8 and -30); that is the Reed model's own, not the stage's.

**The Brass's Strength** is a gain into a hard clip on the same half-scale word, with the same output scale as the
Reed's shaper (0.090), hard clipping fitting better than tanh, a cubic or a parabola. Its gain is a straight line,
1 + 8.6 (S / 99): 1.90 at 10, 3.22 at 25, 5.42 at 50, 7.53 at 75, 9.57 at 99, so Strength 0 is unity. Against the
Z1 the level changes agree within 1.5 dB; the rest is our Brass running 4-6 dB hot on that program, which moves
where the clipping starts.

The order of the stages is assumed - the shaper or the Strength first, then the high-pass and the band; no take
combines them. One Brass band take (Freq 30, Q 0, +12 dB) disagrees by 2.8 dB where its neighbours agree to 0.1;
not understood.

**The Pluck's stages.** With the pickup on at position 0 the Pluck goes through a fixed difference,
1.82 (x - x delayed 0.144 ms), |sin(pi f tau)| at +11.2 dB - a velocity pickup (0.05 dB across three keys; ours
0.03). A position above 0 adds a comb fixed in samples, (1 + 0.95 z^-d) / 1.95 with d = 1 + 384 x position / 99 at
48 kHz (pluckOsc notes §16); it looked like no one delay because the three keys' harmonics alias d with the period
minus d. The
Low EQ is a first-order low shelf, the gain byte in dB, its corner 50 Hz x 2^(n/12) - a semitone a step, unlike the
peaking bands' half-octave (89, 211 and 502 Hz measured at 10, 25 and 40; ours 0.00-0.01 dB). The Low Boost is the
Pluck fed back through a one-pole low-pass at 8.2 kHz, 0.49 (B / 99) of it: 1 / (1 - k) below a few kHz, +1.1, +2.3,
+3.9 and +5.9 dB at 25, 50, 75 and 99, a little less above 2 kHz (ours 0.08-0.12 dB). All three are linear, so
their order does not matter. Harmonics has no amount of its own: it acts only through its modulation, and is not
played yet (pluckOsc notes §15).

Every Reed also passes a first-order high-pass at 168.6 Hz (`REED_LOW_CUT`) after its shaper, whatever its HPF is set
to (2026-12-20). On the Z1 a Reed falls toward the low keys, by frequency and not by key: Wind Evolves' reed alone, its
filters open, was 19 dB under ours at 16 Hz, 14 at 33, 8 at 65, 3 at 131 and level at 262, whichever harmonic sat
there, at Pressure EG 70 to 99 and with its LFO, PEQ, shaper and noise each switched off. Fitted on the fundamentals of
those takes (keys 12-84), within 1.5 dB rms; the 2nd-order fit was twice as far out. With it, and the types' levels of
reedOsc notes §10, the reed alone lands within 1 dB from key 12 to 84, where it was 7-17 dB loud below key 48 and 37 at
key 0.

The Brass passes the same kind of high-pass, at 180 Hz (`BRASS_LOW_CUT`, 2026-12-22): over the types at keys 24-96 ours
stood 11 dB strong at 60 Hz, 7.6 at 90, 5 at 130, 3 at 270 and 1 at 1 kHz, by frequency and not by key, and with it
within 2 dB. It comes after the Strength's clip; before it, a Strength of 91 came out 4 dB loud. Aboriginist, which
plays its Brass two octaves down, was 10 dB loud and is within 0.3 dB, both channels summed (its panning swings each by
25 dB).

## §61 The master's phase when the other oscillator is Sync, Cross or Ring (2026-12-17)

A Sync oscillator follows the other oscillator's phase (z1ModOsc notes §4). When that other oscillator is itself a
Sync, Cross or Ring oscillator, the phase handed over was the Standard oscillator's in that slot, which does not run
when the slot holds a MOD type: it sat at 0, and every sample read as a reset. The phase is now the MOD
oscillator's own - the slave's for Sync, the carrier's for Cross and Ring. A007 has OSC 2 synced to OSC 1, itself
synced to the Sub. There OSC 2's Square, at 87 Hz under a 444 Hz master, is reset five times a cycle and never
reaches its low half, so it is close to DC on the Z1 too (49 dB under OSC 1).

## §62 The mixer's level law (2026-12-18)
A mixer level - each oscillator's, the Sub's and the Noise's, at Output1 and Output2 - is the square of its setting:
its 15-bit word (50 exactly a half) times itself. Measured on the Z1 with the plain Standard saw on OSC 1's Output1
at 99, 75, 50, 35, 20 and 10, keys 48 and 72: -4.8, -12.0, -18.0, -27.8 and -39.6 dB against 99, within 0.2 dB of
the square at every level and key. The Prophecy's law, kept until then, was the word itself, so a mixer at 35 played
9 dB loud and one at 10 20 dB loud. MIDI Piano Pad's Output2, OSC 2 at 35 and the Sub at 55 each alone, read +9.2
and +4.6 dB, as the square predicts (+9.0, +5.1).
The Noise's, measured alone (2026-12-19; Output1 at 99, 80, 60, 40, 20, its filter a Low Pass at 99): -3.8, -8.7,
-15.8 and -27.8 dB against 99, the square to 0.1 dB at every level, as here.
A level's modulation (2026-12-19): OSC 1's Output1 at 76 moved by a key-synced triangle LFO at +83, +40, -40 and -83,
40 at +83 and 99 at -99, follow the Z1's 100 ms levels within 1 dB over whole cycles, the clamp at 0 included.

## §63 The velocity curves (2026-12-18)
Velocity Soft is the note's velocity v (velocity / 127), Medium v squared and Hard v cubed. Read on the Z1 through
OSC 1's pitch (Pitch Mod2 at +99, which is 24 semitones at a full source) at key 60, velocities 1 to 127: Soft gives
12.09 semitones at 64 and 18.14 at 96 (v: 12.09, 18.14), Medium 6.09 and 13.71 (v squared: 6.10, 13.71), Hard 3.07
and 10.36 (v cubed: 3.07, 10.37), every velocity within 0.03 semitone. Velocity Sync (factory 126, pitch Mod1 from Velocity Medium) at velocity 100, dry, now folds onto the Z1's
wave at a correlation of 0.92. All three played as v until then; 78, 83 and
19 factory programs use them, most on the Amp EG level, Filter 1's cutoff and EG3's times.

The Amp EG's Level Mod was checked by the same takes and already matched: a level (1 - |I| s) squared for a negative
intensity I and (1 - I + I s) squared for a positive one, s the source; Soft at -99 is -12.2 dB at velocity 64 and
-37.1 at 112 on both, Medium at +50 -12.0 dB at velocity 1.

## §64 Releasing every note
For Tails (z1Plugin notes §18): every sounding voice goes into its release, whatever holds it - the sustain pedal, the keys
still down, a mono voice's held notes - so the old sound plays out and starts nothing new.

## §65 Same Note: Stack or Piano
In a poly set, a key that goes down while voices still hold that same note is Same Note's case. Piano keeps those voices
(up to the note's unison count, at most the voice limit) and restarts them on the new key; Stack lets them go with a
key-up and takes other voices. Every voice the note still needs after that is a free one, else the oldest by start
time, which is stolen. A mono set has one voice, so the setting makes no difference there (§13). The note's unison count is
§59's.

## §66 Note Exp, and the split key (2026-12-18)
Note Exp is the key squared, 2 (key / 127)^2 - 1: -1 at key 0, -0.554 at C4, +1 at 127, in the units Note Linear's
(key - 60) / 60 is in. Read through OSC 1's pitch (Mod1 at +50, a full unit 5.75 semitones) at ten keys from 24 to 108,
the Z1 gives -5.40 -4.88 -4.08 -3.65 -3.21 -2.64 -2.06 -0.72 +0.82 +2.56 semitones and this gives -5.35 -4.83 -4.11
-3.67 -3.18 -2.65 -2.05 -0.72 +0.82 +2.57, every key within 0.05 (a pitch read from the spectrum resolves 0.025). A
quadratic fitted to the ten points has the same shape (1.20e-4 k^2 + 6e-4 k - 1.02, against 1.24e-4 k^2 - 1). Note Linear and
Note Split High and Low were read in the same takes and agree with §55 to 0.08.
The split is at key 60 whatever OSC 1's Center Key is: with it at 72 the Split, Linear and Exp takes were identical to
those at 60, so the key is the instrument's and not a setting.

## §67 Where the Sub starts (2026-12-19)
OSC 1 and OSC 2 start a note together, at one phase: the same saw on both plays 6 dB over one, on every note. The Sub
does not start with them. Against OSC 1 at its pitch, a saw with a Sine, Saw, Square or Triangle Sub, the Z1 holds
one offset for every note and every key (48, 60, 72, two notes each, a fit of the waves within 5 degrees), but a
different one each time the program arrives: the Sine Sub came 87, 306, 56 and 274 degrees from where ours started
it on four arrivals, the Saw 117, 38, 52 and 206, and the sum's level moved by up to 5 dB with it. Ours started the
Sub with OSC 1 at 0, so the two always added at their loudest (a Sine or Saw Sub with a saw OSC 1 2.5-5 dB over the
Z1's on these takes). Now each arrival draws the Sub's start phase from the voices' own sequence (an instance
draws one before any arrives), and every voice starts its Sub there from silence, poly and mono alike (a mono voice
never restarted its Sub before), so a program sounds the same until it arrives again, as on the Z1, and a render
repeats. A unison voice past the first still draws its own (§59).


It decides some programs' fundamental: Gamut and Glowing Nights put the Sub at OSC 2's pitch, and over eight draws
the 262 Hz band runs from -27 dB (the first draw after start-up, the bank renders' own) to -5 against the Z1's
take (2026-12-19). Compare such programs over several draws, not one. Over twelve draws (2026-12-20) the early
level of either runs from -13 to -2 dB against the Z1's take, median -3, and the late from -7 to -1, median -2.

## §68 A note's start, mono and poly alike (2026-12-19)
A voice that starts a note does three things, in this order, whether it is a poly voice or the mono voice restarting:
from silence it starts its models afresh (`models_from_silence()`: the Sub at §67's phase, the Standard oscillators
unless free-running (§8), the Mod, Resonance, Organ, E.Piano, VPM, Reed, Pluck, Bowed and Comb states); once its pitch
is set it strikes them (`models_strike()`: the Pluck and Comb triggers, the Organ's and E.Piano's strikes, the Brass
bore at the new pitch); and it gates its envelopes and LFOs (`voice_gate_on()`, with the amp's first gain taken at
once from silence, §24). Until 2026-12-19 the mono path did only the last and the Sub: a mono or legato Pluck, Comb,
Organ, E.Piano or Brass program never struck its model, and a mono voice's Reed, VPM and Mod states carried over from
whatever played last. A legato note that does not restart (§42) still strikes nothing.

## §69 LFO1's Fade In (2026-12-19)
LFO1's Fade In is program byte 107, which the Z1's own parameter list leaves unnamed between LFO1's Frequency Mod2
and Amplitude Mod; the other three LFOs' sit at the same place (118, 129, 140). It was not read until 2026-12-19, so
LFO1 always started at full depth; 48 factory programs set it (6 to 73).

## §70 Osc Reset (GLOBAL, 2026-12-19)
A plug-in setting, OFF by default; the same as ProphAlike's. OFF is §8 exactly: a voice from silence restarts its
oscillators (unless Osc Trigger is set to run them free), and a sounding voice runs on, as the Z1 does. OFF renders
byte-identical to a build without the declicks (52 renders: all 13 OSC1 types, with Anti-alias On and Off, FLOAT and
FIXED, repeated notes into tails and a chord).

ON (the owner, for a bass that starts the same every time): every note that restarts a voice starts its oscillators'
phases where a voice from silence would start them, sounding or not. That covers a poly note, a
Same Note Piano restrike, a stolen voice and a mono retrigger, but not a legato note.

What `oscs_restart()` restarts:
- both Standard oscillators' phases (`z1_std_osc_restart()`; Wave Form's glide runs on);
- the other waves' `phase[]`;
- the sub, at `subStart` (§67);
- the unison voices' random starts, drawn again (§59);
- both MOD oscillators' Sync, Ring and Cross phases and Sync's last master sample, with Cross at its start (modOsc
  notes §8);
- the organ bars' phases, the random starts drawn again (z1OrganOsc notes §1);
- both VPM oscillators' carrier phase, a modulator phase drawn again (vpmOsc notes §9), and their last output sample.

It leaves every level and glide alone, as well as the percussion, the Resonance, E.Piano, Comb, Brass, Reed, Pluck
and Bowed oscillators (whose strike is §68's either way), the filters, the envelopes and the low-pass's history
(§17). Clearing that history on a sounding voice would cut its output off, so it is cleared from silence only, as
before. `phase_restarts()` says which oscillators move, in `render_sub_block()`'s order.

The restart is a jump mid-cycle, so each oscillator that moved runs through SynthLib's declick (`synthlibDeclick.h`),
marked only by a restart this switch made (`oscRestart`, read once a sub-block):
- at four times the rate before the low-pass for the oversampled oscillators (Anti-alias On, `declickFast`);
- at the engine's rate for the rest (`declick`);
- on the sub (`subDeclick`).

Every declick runs on every sample, the unused one too, so none holds a stale last sample.

Measured 2026-12-19 on the plug-in's starting program (OSC1 STANDARD, Amp EG Release 70, effects bypassed). Key 40
was struck every 0.35 s for 0.25 s, so each note landed in the last one's release, at 48 kHz. "ON undeclicked" is a
build with the marks removed. The HF column is the energy above 8 kHz in the 2 ms after the note, against a steady
2 ms:

| | largest step within 2 ms | HF |
|---|---|---|
| OFF | 0.069 | +2.6 dB |
| ON | 0.039 | -17.3 dB |
| ON undeclicked | 0.114 | -5.4 dB |

The wave's own largest step is 0.066. With Anti-alias Off: +3.8, -17.1 and +11.6 dB. Struck again in a tail, the same
note's first 50 ms correlate 0.75 ON against -0.09 OFF. What still differs ON is the old note's tail under the new one
and the amp, which by default starts from where the release had reached (§48).

On VPM, Sync and Organ at their defaults, the undeclicked restart leaves a step of 0.08-0.11 and +15 to +19 dB of HF.
The declick takes it to 0.003 and -4 to -5 dB, and the same note correlates 0.61-0.68 ON against -0.6 to -0.7 OFF.
CROSS MOD changes least, correlating 0.23 ON, because its depth's glide and OSC 2's input run on.

## §71 The Standard oscillators run on through silence (2026-12-20)
On the Z1 a note does not restart OSC 1 and OSC 2 when they are Standard oscillators: they run on, voice by voice,
from the program's arrival, and a note takes them wherever they have got to. Two saws 8 cents apart (Fine +3 and -5,
flat amp, key 60, three 3 s notes 3.8 s apart) beat at 1.19 Hz and dip at 0.32, 0.76 and 0.36 s into the three notes:
the second is 0.52 of a beat later than the first and the third 9.04 beats later, as they would be had the two never
stopped (0.43 s and 0.04 s predicted). The Sub runs on with them, which is why its offset from OSC 1 is one for a
program's arrival at every key (§67). Fine Tune is in cents, as here: 50 cents beat at 7.50 Hz, 8 cents at 1.16-1.21.

`oscs_run_on()`: a voice starting from silence moves both Standard oscillators' phases and the Sub's on by its step
times the engine samples since it last ran (`ranTo`), or since the program arrived (`arrivedAt`) for a voice not run
since, starting then from 0 for the oscillators and §67's start for the Sub; the unison voices keep their own draws
(§59). The step is the new note's, which is the instrument's only for a repeated key: what an idle voice's pitch is
between two different notes has not been measured. The engine clock (`now`) counts samples rendered and idle alike, so
the bank renders, which play LEAD seconds after the arrival as the captures did, start each note where the Z1 did.
Osc Reset (§70) still restarts them every time.

Until then every note began both at phase 0, at the top of their beat. Pad of Warmth (Fine +3/-5) dipped 11 dB at
0.35 s where the Z1 rises through its attack; now within 5 dB throughout. The Prophecy's Osc Trigger (Percussive /
Ensemble), which no Z1 program sets and which left every program at Percussive, is no longer read or shown.

The 40 ms silences every 0.204 s in the first takes of two saws at 70 each were not the mixer: a retake of the same
program bytes with the instrument's arpeggiator off has none (dt-same against dt-same-arpoff, 2026-12-22).


## §72 The bottom of the pitch range (2026-12-20)
The oscillators that have no delay line - Standard, Sub, VPM and the rest - keep falling with the key to the bottom
of the MIDI range on the Z1: a Standard saw at Octave -1 repeats at the key's own period at keys 6 and 12, 2.9 and
4.1 Hz. Until now every pitch was held at 8.177 Hz (key 0's pitch), so a program an octave down played its lowest
twelve keys on one pitch. The floor is now 1 Hz (`PITCH_BOTTOM_HZ`), below anything measured.

The models built on delay lines each end differently, read from takes of each model alone (OSC 2, the Sub and the
Noise switched off) at keys 0, 6, 12, 18 and 24:
- the Pluck folds up an octave below 8.1775 Hz (`MODEL_BOTTOM_HZ`, its `PERIOD_TOP` of 5869.757 words at 48 kHz,
  `model_fold()`): on the Z1 key 0 of Digital Dulcimer sounds the same partials as key 12, and key 6 as key 18;
- the Comb holds its period at 4096 words, 11.72 Hz (`COMB_BOTTOM_HZ`): ACID Rain plays 11.72 Hz at keys 0-18 and
  16.35 Hz at key 24;
- the Reed follows the key down to 11.56 Hz and is silent at 8.18 Hz (Wind Evolves); it is not folded or held here;
- the Brass is folded like the Pluck, which comes closer than following the key (the Z1 near 12.5 Hz at keys 6 and
  18, ours 11.75); its takes are uneven and it is not settled;
- the Bowed takes show no clear period at these keys and it follows the key as before.

## §73 Master Tune (GLOBAL, 2026-12-22)
As the other plug-ins have it: A4 at 420 to 460 Hz, held by the host and not in the program. Added in semitones to the
oscillators' and the sub oscillator's pitch, whatever the oscillator type; the filters do not follow it. Measured on
three steady programs at 420 and 460: within 1 cent of -80.5 and +77.0; at 440 bit for bit as without it.

## §74 What an oscillator hands to the other (2026-12-22)
An oscillator reaches the other's input (Input Select OSC, or VPM's modulator) at a scale of its own, which is not how
loud it sounds. Read by playing each type as OSC 2, a fifth up, once straight out and once through OSC 1's Ring at
depth 99 (Captures/Z1/handed-2026-12-22), against a Standard oscillator:

| type | handed |
|---|---|
| Standard, Ring, Sync | 1 |
| Cross | 2 |
| VPM | 1.49 |
| Organ | 0.5 |
| E.Piano | 0.335 |
| Comb | 0.30 |
| Resonance | 0.22 |

Two settings of the Comb, the VPM and the Resonance agree within 1 dB. Ring and Cross as the receiver both give Cross
its 2 exactly; the Organ's half is what a Resonance oscillator's input had already shown. `osc_handed()`. The models
that take the whole voice (Brass, Reed, Plucked, Bowed) leave no other oscillator to feed.

Two Cross oscillators fed by each other each hear the other a sample late (`crossOther`). At equal depths they then
stay identical, and either stop dead (depth 15 and 20 at key 36, 0 Hz) or hunt over their saw's steep edge at a
quarter or a third of the sample rate (12 and 16 kHz), both as on the Z1. With OSC 2 hearing OSC 1 at once neither
happened. Where the Z1's pair starts out unequal it runs on in the audio range instead; ours starts equal.

Bank, this and the Cross law (z1ModOsc §8): Sunflower (200) 15 dB loud late to 3, its shape 9.2 to 6.2 dB; Radio Tuning
(247) shape 12.2 to 5.9; VPM Bass 1 (081) 6.5 to 1.7; Bird Ambience (211) 9.9 to 5.2; Glassy Pad (185) 5.6 to 2.1. Digi
Glass Vibe (143), a Comb into a Resonance inside a feedback loop, went from 2 dB loud late to 7 quiet.


## §75 Models cleared only when they have run (2026-12-24)
What a physical model holds - delay lines, up to 260 kB an oscillator - is cleared at a voice's start from silence only if
the model has run since it was last cleared (`modelsRan`, a bit each), and `z1_voices_init()` is handed zeroed memory and
no longer writes over it. Before, every note cleared every model, so a voice's whole 0.94 MB was written, and
stayed in memory, whatever the program used. The sound is the same to the sample.

## §76 The mixer's levels glide (2026-12-29)
Each of the mixer's ten levels (five inputs into each of its two outputs) covers 1/128 of what is left to its setting
every sample, about 2.7 ms at 48 kHz, as the filter's damping does (z1Filter §7). A modulated level is worked out once
a sub-block, and until this it was used as it came: a level on a square or random LFO went from one value to the next
in a single sample, and the jump was a click. Frozen Planet (A000, B116) has its Sub on LFO 4, RANDOM: about 115 clicks in
a note of 4 s, now none. Zoop 8, Dream Bell and TREXvsHELICOPTER clicked for the same reason.

A voice starting from silence takes its levels at once, so an attack is as it was; `mix_levels_glide()` leaves the loop
alone while nothing moves. The mixer's switches glide too.

Over the factory bank (a note and a chord, 512 renders in both arithmetics), 406 are the same to better than -100 dB.
The level over 100 ms moves by more than 1.5 dB in three programs: Wave Seq-OrgXY (044, -1.6) and Rhythmic Seq1 (208,
-3.4), whose levels are stepped by LFOs, and Ana+VPM (127, -4.5 for the first 200 ms of the chord, in FIXED only).
The glide is the one ProphAlike's reference shows (its prophVoices notes §53). Timed on a Z1 (2026-12-29, a Sub switched by a square LFO): 20 to 80% of the way in 187 samples up and 181 down, against the law's 177.
