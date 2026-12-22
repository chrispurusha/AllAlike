# prophCombOsc - notes

The Comb Filter oscillator: OSC 1 whenever the OSC Set puts a Comb in slot 1 (Sets 5-7: Comb+Comb, Comb+VPM,
Comb+MOD), OSC 2 whenever it puts one in slot 2 (Sets 2 and 5: Std+Comb, Comb+Comb). Written 2026-12-15. The fixed-point half is the instrument's own arithmetic, word for word; the
floating-point half is the same structure in doubles.

## §1 The structure

An input wave and a noise are mixed into the first of **two comb filters in series**. Each comb is a delay line of
8192 24-bit words with:

- a read at the delay's whole samples and one sample further;
- a first-order allpass between those two reads for the fraction of a sample, its coefficient
  `k = (1 - f/2)(1 - f)` for a fraction `f` (an approximation of the textbook `(1 - f)/(1 + f)`);
- a symmetric three-tap low-pass on the allpass's last three outputs (the Loop LPF);
- feedback of that low-pass into the line, with the excitation scaled by the Input Gain.

The second comb is excited by the first's line input plus a little more of its low-pass (§5), and its output is the
oscillator's. A read `d` samples back returns the word written `d` samples earlier; both lines are read before this
sample's words are written. The arithmetic helpers (`times`, `times24`, `high`, `sample24`) are the Standard
oscillator's (prophStdOsc §3), with the accumulator wrapped at 52 bits.

## §2 The words

`v` is a dial 0..99, and `t(v) = v x 32767 / 99`, except that 50 is exactly a half (0x4000).

| Word | Law |
|---|---|
| Feedback | `1 - (1 - t)^2` in 15 bits |
| Input Gain | `0.05 + 0.35 t` in 15 bits, never more than `1 - Feedback` - so a Feedback of 99 lets nothing in |
| Input Wave Level, Noise Level | `0.5 v / 99` |
| Loop LPF | outer taps `0.5 (99 - v) / 99`, centre tap `v / 99`: from `(x[n] + x[n-2]) / 2` at 0 to a plain one-sample delay at 99 |
| Input Wave Form | Saw, Square, Triangle (below) |
| Delay length | one period less one sample, in samples x 2^16: `floor(2^48 / inc) - 2^16` |

A 15-bit fraction `h` is the word `h x 0x10002`, and a whole `0x7FFF` is `0x7FFFFFFF`. The length's last bit can
differ by one from the instrument's own, which derives it from the note by another route: 1/65536 of a sample.
The length is held between 1 and 8190 samples so both reads stay in the line.

The input wave is a 32-bit phase stepped by `inc`: Saw is the phase itself, Triangle `2 (1/2 - |phase|)`, and
Square that triangle times 16, saturated.

## §3 The glides

Feedback and delay length are not taken at once: each moves toward its new word by a fixed share a sample,
0x880000 / 2^31 for the feedback and 0x500000 / 2^31 for the length (about 5 ms and 9 ms at 48 kHz). A note's
pitch change therefore slides the comb a little, as on the instrument.

## §4 The noise

A 32-bit generator, `x = 5x + 1`, through a one-pole low-pass whose coefficient follows the note: 0x7ACC0A66 at
note 60, 0x01BB0C8A more a semitone, capped at 0x7FFE0002 (fully open from about note 63 up).

## §5 Keeping the level with the feedback

With `g = Feedback^6 / 2`: the input wave is scaled by `1 - g` before the combs, the second comb is fed the first's
line input plus `g` times its low-pass, and the second's output (plus `g` times its own low-pass) is multiplied by 16,
saturated, and then by `1/2 + g`. High feedback rings louder; these terms hold the output level roughly steady.

## §6 Floating point

The same structure in doubles, the allpass coefficient from the same polynomial, the line words as floats clipped to
-1..1 where the fixed point saturates. Checked against the fixed point: within 0.7 dB in every band in five settings.

## §7 Starting

The instrument's comb runs all the time, on the program's words between notes; a voice here is rendered only while
it plays. So a voice taken from silence is reset and then run for a tenth of a second (4800 frames) on the
program's words with its modulation at rest, at the note's pitch, before its first sample: its lines are as full
as the instrument's would be. That matters most where a note's modulation drives the Feedback to the top: there the
Input Gain is capped to nothing (§2) and the comb sounds only with what it held. Kentar (OSC 2 Feedback 67 with
EG 1 at +39) was 30 dB under the reference with empty lines and is within 3 dB primed, as is a Feedback of 99.
Its glides then go from the rest words to the note's, as the instrument's do. A note that retriggers a playing
voice keeps both lines and glides.

The run is only as long as the loop needs to come within 60 dB of full, 4800 frames at most, and notes struck together
share a budget (two whole runs, refilled at four frames a sample played; 512 frames each when it is spent), since a
chord's worth in one small block could overrun it (2026-12-22). A single note always has its whole run, and the input
wave starts where a whole run would have left it.

A program whose comb rests at Feedback 99 lets nothing in at rest either; what the instrument plays then is what its
comb kept from the program before, which is not modelled.

## §8 The rates

The Comb runs at the host's rate in both Anti-alias modes: its lines are sized for the instrument's rate, and four
times the rate would need four times the line for the same lowest note. Its input wave aliases as the instrument's
does. The glides and the noise's low-pass are per sample, as at 48 kHz; at other rates they are a little faster or
slower.

## §9 Feedback modulation (2026-12-15)

Feedback Mod EG and Feedback Mod Source move the Feedback dial's 15-bit value before its curve (§2):

`t' = t(Feedback) + floor(t(EG Intensity) x e / 32768) + floor(t(Intensity) x s / 32768)`, held to 0..32767,

where an intensity is `t` of its size with its sign, and `e` and `s` are the EG's and the source's values as 15-bit
signed numbers. The Input Gain's cap follows the moved feedback. Checked against the instrument at 33 points.

The sources' values: Velocity `velocity x 258` (127 is 32766), taken as the note begins; Note No.
`(note - 63) x 516`, so 63 is the centre; an EG at level `L` gives `t(L)`; the wheel (CC#1) `value x 258`; the
others full scale at 32767. The engine has two envelopes and two LFOs so far: EG1 and EG2 are those envelopes, A.EG
the amp envelope, LFO1 and LFO2 those LFOs; EG3, EG4, P.EG, LFO3, LFO4, Portamento, After Touch and the other
controllers give nothing until the engine has them. The words are made once a sub-block, as the instrument's are
made at its control rate.

A Mod.EG selector is stored 1-6, not 0-5 (prophPatch §9).

## §10 Two at once

Both slots run the same program, each with its own lines and glides; in the instrument they share one noise
generator (and its note-following low-pass). Here each Comb has its own, started alike.
