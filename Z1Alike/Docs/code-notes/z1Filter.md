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
4 BRF (notch). Type 5, 2BPF, is two band-passes side by side (z1Voices §50). The plug-in reads the type as the
parameter's step (0-5); until 2026-12-18 it read it on a 0-4 scale, so BPF played as HPF, BRF as BPF and 2BPF as BRF,
in 24 of the 256 factory programs. INIT BPF and BRF now match the Z1 within 0.5 dB to key 72, 2BPF within 1-3 dB.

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

The floating-point path saturates each stored value at +/-1.0 as the words do (2026-12-17). Without it, a high
Cutoff and Resonance on loud input ran the floating-point states to 8-15 times full scale - a screech that clipped
(P006 with Filter 1 turned up) and a 7.7 kHz whistle on Frozen Planet 13 dB above the fixed path's - where the
fixed path held at 1.0. Below full scale the two still agree as before.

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
Modulation adds Cutoff steps and the sum goes through the table (§5): target = base(Cutoff + m), m the modulation in
steps (EG, LFO, source and key tracking together); a sum at or below 0 is closed, and past 99 it rises a semitone a
step to the ceiling, 0x236B (9067) before the resonance's lift. Measured on the Z1 (2026-12-19): Filter 1 as HPF at
Resonance 82 fed by noise, the resonant peak read against the same filter's static Cutoff 5-60, its cutoff moved by
Velocity[Soft] at velocity 127 (a full source). Cutoff 0 plus 5, 10, 15, 20, 30 and 45 peaks where static Cutoff 5 ..
45 does; Cutoff 2, 5 and 10 plus 10 where 12, 15 and 20 do; Cutoff 20 minus 5, 10, 15 and Cutoff 30 minus 15 and 25
where 15, 10, 5, 15 and 5 do - all fourteen within 0.36 semitone. The same law gives section §23's closing near the
floor in the voices' notes exactly (Cutoff 50 at -40 and -45 is step 10 and 5 of the table, 53 and 44 words).

Key tracking alone does not add steps: it scales the cutoff after the table, in semitones (z1Voices notes §23a).

This is not the Prophecy's law, which scales the Cutoff's own value in pitch (base(Cutoff) x 2^(m/12), Cutoff 0
counting as 36.6 once modulated, closed below 37.4) and which Z1Alike played until 2026-12-19. The two agree above
step 10, where the table is a semitone a step, and part below it: from Cutoff 0 the Prophecy's law opened 3.5-4.2
semitones further than the Z1 (Res. round Bass 083, Cutoff 0 opened by EG1 and Velocity[Medium] under Resonance 82,
sat 12 dB loud with its peak on the second harmonic instead of between the first two).

## §11a. Key tracking scales the ceiling too (2026-12-20)
The ceiling (§11) is reached before key tracking, not after it: a cutoff modulated past the top is held at 0x236B,
and a key below the Low Key still lowers it from there. Digital Dulcimer (A005) runs Filter 1 as LPF at Cutoff 99 with
EG2 at +62, which takes the sum far past the top, and tracks -14 below key 76; at key 60 that is 4.5 semitones down.
With the tracking applied first and the ceiling last, ours sat at the ceiling whatever the tracking, and A005 was 15-21
dB over the Z1 at 8-16 kHz throughout the note (its takes with the noise off and the loss modulation off, so only the
filter was left); with the ceiling first it is within 3 dB there. No other factory program moves at key 60.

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
not the filter's.

The damping between those points runs in even steps of ratio, and its value at 99 is 1.80 times the one those fits gave
(2026-12-22): a saw's harmonics hardly show how sharp the top is, so the ring was timed instead, noise cut off at once
and the filter left sounding. At Cutoff 30 and Resonance 90, 95 and 99 the Z1 falls 78, 21 and 7.4 dB a second; ours
fell 73, 35 and 4.1, now 73, 20.5 and 7.4. LPF, HPF and BPF ring alike.

Filter 2 runs the same code and was checked the same way (Cutoff 20, 50, 80 at Resonance 0, 50,
90, through PARA and Amp 2): within 0.5% of the Z1's coefficients and its gain.

## §13. The noise filter's own law
The noise generator's filter (z1Voices notes §51) is the same structure and arithmetic as the others (§4-§8) with its
own constants, a second `tResonanceLaw` beside the Z1's (§12): the cutoff target is 0.8 of the table (§5) where the
voice filters take 1.893; the lift at Resonance 99 reaches 2.44 where theirs stops at 1.80; the input gain holds
a little under one up to Resonance 50 and falls from there to 0.06 at 99; the damping is its own curve. The values are
round figures fitted to the noise at Cutoff 99, not read off words, and are assumed at the other settings. One more
difference is its floor: the voice filters close when modulation takes the sum to step 0 (§11), but the noise filter's
target never goes below 14, so modulating its Cutoff down darkens the noise but never shuts it off.

## §14. A 2 Band Pass's bands
Each band of a 2 Band Pass (z1Voices notes §50) is the same structure and arithmetic as the others (§4-§8), but not
the BPF at the same settings: a third tResonanceLaw (`kBandLaw`). Measured on the Z1 (2026-12-20): white noise
through Filter 1, band A alone (band B's Input Trim at 0), band B alone and both, against the plain BPF, at Cutoff
15 to 65 and Resonance 0 to 99, each take fitted with the structure's own response. Against the BPF's law (§12), a band
- has no lift: its cutoff does not rise with Resonance, and at Resonance 0 it sits 1.276 times the BPF's (`kBandLaw`'s
  scale, 4.2 semitones);
- damps less at every Resonance, more so as it rises (0.57 of full at 0, 0.11 at 50, 0.016 at 80);
- takes an input gain that falls with Resonance from the first step, to about a tenth at 99; the two bands' sum is
  then raised by `Z1_BAND_LEVEL` (1.2), the level of a band at Resonance 0 against the BPF's;
- does not close: its cutoff bends onto a floor of 80 of the table, (c^4 + 80^4)^(1/4), where the BPF closes at 0. The
  Z1's band peaks at 100, 123 and 185 Hz at Cutoff 15, 22 and 30; a hard stop at 90 gave 112, 115 and 184.
The bands, A, B and both, land within about 1 dB of the Z1 in level and shape (rms 0.4-2.2 dB over the passband) from
Cutoff 15 to 65 at Resonance 0 to 99, at Input Trim 45 as at 99.

The damping and gain from Resonance 60 up are from 2026-12-22. Fitted to two seconds of noise they had come out too
sharp and too loud, and the Z1's band at 85 and 99 had looked broader than this structure allows: at those settings the
filter has not settled in the time, so the peak's width in such a take means nothing. Timed by its ring after the noise
stops, band A falls 48, 25.5, 9.6, 5.6 and 2.4 dB a second at Resonance 80, 85, 92, 95 and 99 (Cutoff 30), and in
proportion to the cutoff from 22 to 65; ours within 10%. The gain is set by the skirts, which settle at once.

Over the 15 factory programs using a 2 Band Pass, the summed gap at key 60 falls from 174 to 144 dB.

