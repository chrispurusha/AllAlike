# prophVoices.h notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §3

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §5

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §6

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §8

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §12

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §14

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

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
The mixer's Output1 (Filter 1's input), as filter notes §9 decodes it: OSC 1 and OSC 2 at their level words times
the program's half, the sub oscillator at its own word - an eighth of full scale at 99 where the others are a quarter.
OSC 2's program level adds to the skeleton's Osc 2 Level, which a program leaves at zero. Noise, the feedback bus,
the level modulations, the levels' glide and Output2 (Filter 2) are not here yet.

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
(Low Key - note) times f(Lower Intensity), nothing between, where f(i) is i/50 up to 50 and 1 + (i - 50)/100 above
(1.49 at 99), sign kept. The cutoff is set again every 195 samples, as the instrument does, so its glide (filter
notes §2) runs the same way. Resonance modulation is not here yet.

## §24
Filter 2, the routing and Amp 1/2, read from the instrument's filter program and its words. The mixer's Output2 is
Filter 2's input in PARA. The routing only changes which signal each stage takes: SERI1 is Output1 -> Filter 1 ->
Filter 2 -> Amp 1 with Output2 straight to Amp 2; SERI2 is the same but Amp 2 takes Filter 1's output; PARA is
Output1 -> Filter 1 -> Amp 1 beside Output2 -> Filter 2 -> Amp 2. The two amps are summed.

Each Amp's gain is the square of a product, clamped to 0..1, of:
- Amplitude as a fraction (a setting over 99, except that 50 is exactly a half - the instrument's level law);
- its Mod.EG's value times its Int. (zero for a negative Int.);
- for Mod.Source, 1 - c(1 - s) for c >= 0, 1 - |c| s for c < 0;
- key tracking, 1 + i k / 64 for k keys above High Key (or below Low Key) at intensity i as a fraction.
The A.EG is an EG like the others (modulators notes §1-§8) with no release level. The gain target is set every 195
samples with the cutoff, and the DSP reaches it in a straight line over 128 samples. The voice ends when the A.EG is
done and both gains are at zero. The instrument starts a voice about 38 ms after its note-on, everything together;
that latency is not reproduced.

## §25 OSC 1 Wave Form modulation (2026-12-15)
The Standard oscillator's Wave Form moves by LFO Intensity times the selected LFO plus Intensity times the source,
in 99ths, rounded to a whole step and clipped at +-99 with the rest - the reference's form word holds exactly those
steps (A000: 47 + 81 x a Step Triangle LFO 4 gives 74, 99, 74, 20, -34, 20 per cycle). It is worked out with the
other modulation, every millisecond.
