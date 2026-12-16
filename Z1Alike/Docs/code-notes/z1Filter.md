# z1Filter.c

The Prophecy's filter, taken from the instrument's own arithmetic (2026-11-21). One structure gives all five types;
the plug-in has it twice over, in the instrument's fixed point and in floating point.

## §1. Rate
The instrument's voice runs at 48 kHz; so does the engine, whatever the host's rate.

## §2. Cutoff and its glide
The panel sets a target for the working cutoff word f, in its top 16 bits, together with a step. Every sample f moves
by the step (in the same top 16 bits) and stops at the target rather than pass it. The step is set once per change,
from the last target to the new one: the distance divided by 128, towards zero, at least 1 - so a cutoff change
glides over about 128 samples, 2.7 ms. A change during a glide restarts it from the new distance.

## §3. Types
The filter computes every response each sample and the type picks one: 0 THRU (the input), 1 LPF, 2 HPF, 3 BPF,
4 BRF (notch).

## §4. The state-variable filter
With f the working cutoff, q the damping (negative), g the input gain, x the input:
notch = g x + 2 q band; high = notch - low; band += 2 f high; low += 2 f band (the new band).
The order matters: the low-pass integrates the band-pass computed in the same sample.

## §5. Cutoff law
The cutoff target at resonance 0 is a table of the 100 Cutoff steps - about a semitone a step above step 10,
irregular below it. Between steps (modulation) it is interpolated linearly for now; the instrument computes finer
values, not yet known. On the Z1 the table is scaled by 1.893 (§12).

## §6. Resonance
Resonance sets three targets at once: the damping (-1 at 0, falling to about -0.0005 at 99), an input gain that holds
at 1 up to 70 and then falls to 0.06 at 99 (which keeps the level), and a lift of the cutoff target by 1 to 2.41,
the same at every cutoff. All three are known at 0, 10 .. 90 and 99 and interpolated between.

## §7. Gain and damping glide
After each sample the input gain and the damping each glide one pole toward their targets: new = k1 target + k2 old,
with k1 = 0.0044 for the gain (about 5 ms) and 1/128 for the damping (2.7 ms).

## §8. Fixed point
32-bit words with 1.0 at 2^31; a 24-bit input sample. Products go into a 48-bit accumulator: a coefficient times the
24-bit input shifted down 7; a coefficient times a word through the multiplier's A port - the word's low 8 bits
cut - shifted down 15. A word is stored as the accumulator's bits 16 up, saturating past 48 bits; the output is the
selected word's top 24 bits. Checked word for word against the instrument's arithmetic over a cutoff change and at
Resonance 99. The floating-point path is the same structure without the truncations; the two agree to better than
-95 dB away from full scale.

## §9. Level in and out
The filter's program forms each filter's input from the mixer's levels (2026-12-12):
- Filter 1's input is `c40·(½·OSC1 + c19·shaped) + c41·(½·OSC2 + c1B·shaped) + c42·noise + c43·sub + c44·feedback`,
  then times the input gain (§10). The halves are the program's own input weights; the shaped paths are zero in a
  plain program.
- A mixer level v (0..99) is the word `(x >> 2)·0x10002`, with `x = floor(v·32767/99)` and 50 exactly 16384: a
  quarter of full scale at 99. The sub oscillator's level is `x >> 3`; feedback's is x itself. Filter 2's levels are
  the same words.
- So a Standard oscillator at Mixer Level 99 reaches the filter at one eighth of its own word. `FILTER_IN` is the
  quarter every level shares and `DSP_INPUT_HALF` the half OSC 1 is taken in at; the other oscillators are not the
  instrument's yet and keep their balance against OSC 1.
- `FILTER_OUT` stands for the stages after the filter, not decoded yet. Since 2026-12-15 it is 0.585, calibrated so
  that program A000 with Filter 1 at THRU plays at the instrument's own level (at velocity 100). It was 4, which kept
  the plug-in's old loudness but ran the voice 16.7 dB hot, so loud programs clipped at the host ceiling - heard as a
  filter that distorted where the instrument's stays linear.

## §10. Input Trim
Input Trim (0..99) scales the resonance's input gain (§6): the gain's 16-bit part g, and `x = floor(v·32767/99)`
(50 exactly 16384), give `ceil(x·g / 2^31)`, written back as `·0x10002` (32767 as full scale). Checked against every
logged word at resonance 90 and the end points at resonance 0 (2026-12-12).

## §11. Modulation
Modulation scales the Cutoff's own value (§5) in pitch: target = base(Cutoff) x 2^(m/12), m the modulation in steps
(EG, LFO, source and key tracking together), and a result below 37.4 is 0 - the filter closes. Cutoff 0, which is 0
unmodulated, counts as 36.6 once modulated. The target never exceeds 0x236B (9067) before the resonance's lift.
Until 2026-12-15 modulation was read as steps through the table (base(Cutoff + m)), which agrees where the table is a
semitone a step (above step 10, where A000 was checked) but not below it: A36 Club Bass, Cutoff 34 tracked down
-50 below key 60, kept sounding at C1 and C0 where the instrument has closed. Measured on the reference's DSP2 C73
(2026-12-15, resonance 0): Cutoff 10/20/40 tracked down to a product of 46, 41, 38.6 (all exact), 37.5 (26, a
transition) and 36.5 (0); Cutoff 0 tracked up 12/24/36 keys gives 73, 147, 295; Cutoff 2, 4, 10 up 12 keys give
79, 85, 107. With resonance the lift (§6) multiplies the result: Club Bass at keys 31-36 within 1 of the words.

## §12. The Z1's own constants
The structure (§4) is the Prophecy's, but the Z1 sets it differently. Measured on the Z1 itself (2026-12-16): an INIT
program playing a plain saw at key 36 through Filter 1 alone, every tenth Cutoff step at Resonance 0, 50 and 99 as
LPF, HPF, BPF and BRF, and Resonance 0, 10 .. 90, 99 at Cutoff 40 and 60. The cutoff coefficient comes from each
take's LPF/HPF ratio, which is F^2/|1 - z^-1|^2 whatever the damping or the source; the damping and input gain from
fitting the filter's responses against HPF at Cutoff 0 (which passes everything). Every take fits this structure to
within 0.02-0.15 dB, with:
- the cutoff target 1.893 times the table (§5) at every step from 10 to 99, a constant 11 semitones (`CUTOFF_SCALE`);
- the lift its own curve, 1.80 at Resonance 99 against the Prophecy's 2.41, the same at both cutoffs;
- the damping 0.631 of the Prophecy's at every step;
- the input gain the Prophecy's up to 70, then 1.4 dB lower at 80 and 2.5 dB lower at 90; -24.0 dB at 99.
With these the plug-in gives the Z1's coefficients within 1%, its damping within 3% and its level within 1 dB, except
the content above about 15 kHz (HPF/BPF at Cutoff 99, a resonance there), which is the oscillator's and the output's,
not the filter's. Filter 2 runs the same code and was checked the same way (Cutoff 20, 50, 80 at Resonance 0, 50,
90, through PARA and Amp 2): within 0.5% of the Z1's coefficients and its gain.
