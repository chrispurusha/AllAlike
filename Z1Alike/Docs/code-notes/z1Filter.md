# z1Filter.c / .h notes

What the Z1's Cutoff, Resonance and modulation ask of the shared filter (pzFilter notes), measured on a Z1.

## §1 Rate
The voices run at 48 kHz, as the instrument's do, whatever the host's rate.

## §2 The shared core
pzFilter notes: the structure, its limits, the glides and the Cutoff dial. Three filters use it here with laws of their own: the voice's
(§12), the noise generator's (§13) and a band of the 2 Band Pass (§14).

## §3 Types
The filter computes every response each sample and the type picks one: 0 THRU (the input), 1 LPF, 2 HPF, 3 BPF,
4 BRF (notch). Type 5, 2BPF, is two band-passes side by side (z1Voices §50). The plug-in reads the type as the
parameter's step (0-5); until 2026-12-18 it read it on a 0-4 scale, so BPF played as HPF, BRF as BPF and 2BPF as BRF,
in 24 of the 256 factory programs. INIT BPF and BRF now match the Z1 within 0.5 dB to key 72, 2BPF within 1-3 dB.

## §9 Level in and out
- Filter 1's input is the mixer's sum: OSC 1 and OSC 2 at half, their shaped paths, the noise, the sub and the feedback, each at its
  mixer level. A full mixer level is a quarter of full scale at the filter (`FILTER_IN`), and the sub's an eighth. Filter 2's are the same.
- `FILTER_OUT` stands for the stages after the filter.

## §10 Input Trim
A plain level on the filter's input, on top of the Resonance's.

## §11 Modulation
Modulation adds Cutoff steps and the sum goes through the dial (pzFilter notes §3): target = base(Cutoff + m), m the modulation in
steps (EG, LFO, source and key tracking together); a sum at or below 0 is closed, and past 99 it rises a semitone a
step to the ceiling before the resonance's lift. Measured on the Z1 (2026-12-19): Filter 1 as HPF at
Resonance 82 fed by noise, the resonant peak read against the same filter's static Cutoff 5-60, its cutoff moved by
Velocity[Soft] at velocity 127 (a full source). Cutoff 0 plus 5, 10, 15, 20, 30 and 45 peaks where static Cutoff 5 ..
45 does; Cutoff 2, 5 and 10 plus 10 where 12, 15 and 20 do; Cutoff 20 minus 5, 10, 15 and Cutoff 30 minus 15 and 25
where 15, 10, 5, 15 and 5 do - all fourteen within 0.36 semitone. The same law gives section §23's closing near the
floor in the voices' notes exactly.

Key tracking alone does not add steps: it scales the cutoff after the dial, in semitones (z1Voices notes §23a).

This is not the Prophecy's law, which scales the Cutoff's own value in pitch (base(Cutoff) x 2^(m/12), Cutoff 0
counting as 36.6 once modulated, closed below 37.4) and which Z1Alike played until 2026-12-19. The two agree above
step 10, where the dial is a semitone a step, and part below it: from Cutoff 0 the Prophecy's law opened 3.5-4.2
semitones further than the Z1 (Res. round Bass 083, Cutoff 0 opened by EG1 and Velocity[Medium] under Resonance 82,
sat 12 dB loud with its peak on the second harmonic instead of between the first two).

## §11a Key tracking scales the ceiling too (2026-12-20)
The ceiling (§11) is reached before key tracking, not after it: a cutoff modulated past the top is held there,
and a key below the Low Key still lowers it from there. Digital Dulcimer (A005) runs Filter 1 as LPF at Cutoff 99 with
EG2 at +62, which takes the sum far past the top, and tracks -14 below key 76; at key 60 that is 4.5 semitones down.
With the tracking applied first and the ceiling last, ours sat at the ceiling whatever the tracking, and A005 was 15-21
dB over the Z1 at 8-16 kHz throughout the note (its takes with the noise off and the loss modulation off, so only the
filter was left); with the ceiling first it is within 3 dB there. No other factory program moves at key 60.

## §12 The Z1's own constants
Measured on the Z1 itself (2026-12-16): an INIT
program playing a plain saw at key 36 through Filter 1 alone, every tenth Cutoff step at Resonance 0, 50 and 99 as
LPF, HPF, BPF and BRF, and Resonance 0, 10 .. 90, 99 at Cutoff 40 and 60. The cutoff coefficient comes from each
take's LPF/HPF ratio, which is F^2/|1 - z^-1|^2 whatever the damping or the source; the damping and input gain from
fitting the filter's responses against HPF at Cutoff 0 (which passes everything). Every take fits this structure to
within 0.02-0.15 dB, with:
- the cutoff target 1.893 times the shared dial at every step from 10 to 99, a constant 11 semitones;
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

## §13 The noise filter's own law
The noise generator's filter (z1Voices notes §51) is the same filter with constants of its own: the cutoff target is 0.8 of the shared dial where the
voice filters take 1.893; the lift at Resonance 99 reaches 2.44 where theirs stops at 1.80; the input gain holds
a little under one up to Resonance 50 and falls from there to 0.06 at 99; the damping is its own curve. The values are
round figures fitted to the noise at Cutoff 99, and are assumed at the other settings. One more
difference is its floor: the voice filters close when modulation takes the sum to step 0 (§11), but the noise filter's
target never quite closes, so modulating its Cutoff down darkens the noise but never shuts it off.

## §14 A 2 Band Pass's bands
Each band of a 2 Band Pass (z1Voices notes §50) is the same filter, but not the BPF at the same settings. Measured on the Z1 (2026-12-20): white noise
through Filter 1, band A alone (band B's Input Trim at 0), band B alone and both, against the plain BPF, at Cutoff
15 to 65 and Resonance 0 to 99, each take fitted with the structure's own response. Against the BPF's law (§12), a band
- has no lift: its cutoff does not rise with Resonance, and at Resonance 0 it sits 1.276 times the BPF's (4.2 semitones);
- damps less at every Resonance, more so as it rises (0.57 of full at 0, 0.11 at 50, 0.016 at 80);
- takes an input gain that falls with Resonance from the first step, to about a tenth at 99; the two bands' sum is
  then raised by `Z1_BAND_LEVEL` (1.2), the level of a band at Resonance 0 against the BPF's;
- does not close: its cutoff bends onto a floor along a fourth-power knee, where the BPF closes at 0. The
  Z1's band peaks at 100, 123 and 185 Hz at Cutoff 15, 22 and 30; a hard stop gave 112, 115 and 184.
The bands, A, B and both, land within about 1 dB of the Z1 in level and shape (rms 0.4-2.2 dB over the passband) from
Cutoff 15 to 65 at Resonance 0 to 99, at Input Trim 45 as at 99.

The damping and gain from Resonance 60 up are from 2026-12-22. Fitted to two seconds of noise they had come out too
sharp and too loud, and the Z1's band at 85 and 99 had looked broader than this structure allows: at those settings the
filter has not settled in the time, so the peak's width in such a take means nothing. Timed by its ring after the noise
stops, band A falls 48, 25.5, 9.6, 5.6 and 2.4 dB a second at Resonance 80, 85, 92, 95 and 99 (Cutoff 30), and in
proportion to the cutoff from 22 to 65; ours within 10%. The gain is set by the skirts, which settle at once.

Over the 15 factory programs using a 2 Band Pass, the summed gap at key 60 falls from 174 to 144 dB.

