# tiFilter.c - the filter

## 1. Cutoff
A biquad whose cutoff runs over 32 points, the third-octave centres f(p) = 1000 Hz x 2^((p - 17)/3) (1 kHz at point
17), the last fixed at 22968.75 Hz. The cutoff in hertz does not depend on the sample rate (§1a). The Cutoff dial maps linearly onto points 1 to about 30.8: p = 1 + 30 x cutoff/128, so one
dial step is 0.234 points, 0.078 octave. Between points, cos(w) and the pole radius are interpolated linearly in the
point (not in frequency), as the instrument does.

## 1a. The rate
The table itself never changes with the sample rate: its cosines and pole radii are laid out for 46875 Hz. To keep the
cutoff in hertz, the rate moves the control instead, by log2(46875/rate)/10 (three points an octave, 30 points to the
whole control): +0.265 points at 44.1 kHz, -0.103 at 48 kHz. The control is then held between 0 and 1, so it stops on
the last point. In the middle of the range this is the same cutoff as before; at the top it is not. At 44.1 kHz Cutoff
127 lands exactly on the last point (22968.75 Hz on the table, 21609 Hz heard), where a table laid out at the running
rate interpolated between the last two points at 0.77 and left a band pass there 5 dB louder than the reference's.
At 48 kHz the top of the dial reaches 0.66 of the way to the last point (23520 Hz heard).

## 2. Resonance
Nine rows, the dial's 0..127 spread over them as row = 8 x resonance/128 and interpolated. Each row is one Q at every
cutoff, in dB: -3.0 (exactly -3 dB, not 1/sqrt 2: the instrument's own table, §7), -1, 4, 9, 14, 19, 24, 40, 48. Each row also carries an output gain: for low and high
pass 1, 7/8, 7/8, 3/4, 5/8, 0.515625, 0.40625, 0.34375, 1/4 - the level falls as the peak rises; for band pass 1,
1.125, 2, 3, 4, 8, 12, 28, 64 - it rises.

## 3. The coefficients
With C = cos(w) and r^2 = (1 - a)/(1 + a), a = sin(w)/(2Q), both interpolated as above, the denominator is
1 - C(1 + r^2) z^-1 + r^2 z^-2, and the numerators are the cookbook ones, scaled by the row's gain:
low pass g(1 + r^2)(1 - C)/4 x (1, 2, 1); high pass g(1 + r^2)(1 + C)/4 x (1, -2, 1); band pass g(1 - r^2)/2 x
(1, 0, -1); band stop (1 + r^2)/2 x (1, -2C, 1) - the notch, with no gain row (its gain is 1 at every
resonance). Checked against reference renders through Filter 1 alone (saw at C1, harmonics against the open filter):
Cutoff 60 at Resonance 0, 64 and 100 within 0.2 dB from 200 Hz to 5 kHz, the resonant peak included; band stop
at Resonance 0, 64 and 120 within 0.6 dB, the notch included (it narrows to nothing as the resonance rises).

## 4. Elsewhere
Filter 2, the routings, the four-pole forms, keyfollow, the envelope and the Saturation curves are in tiVoices.c
(tiVoices notes §6 and on).

## 5. The analog modes: a four-stage ladder
Analog 1 to 4 Pole are one filter, four one-pole stages in series with feedback from the fourth into the first,
tapped after the first, second, third or fourth stage. The feedback is always taken from the fourth, so the 1-pole
tap is a resonant ladder's first stage, which is what gives it a notch beside its peak.

It runs at twice the sample rate, two passes per output sample: the first fed the mean of this input and the last,
the second this input, the output taken from the second. One pass, with g each stage's coefficient and F the
fourth stage from the pass before (plus a little noise, about -84 dB, on the first pass, which is what lets a silent
filter start to self-oscillate):
  s1 = (1-g) s1 + g (in x u - k F)
  t  = sat(pre x s1),  sat(x) = 2x - x|x| with x held to +-1
  s2 = (1-g) s2 + g post t;  s3 = (1-g) s3 + g s2;  s4 = (1-g) s4 + g s3
The 1-pole tap is t itself, scaled by post x 0.707.

**Cutoff.** g is chosen so that the loop resonates at the digital filter's cutoff (§1): each stage turns the phase
by (pi - w)/4 at w = 2 pi f / (2 x rate), the -w being the loop's one-pass delay. That has a closed form:
1 - g = tan(phi) / (sin w + tan(phi) cos w), phi = (pi - w)/4.
The instrument's coefficient sits a shade above that exact value, by a constant factor 2^((32/3) x 9/8192) = 1.00817
(`LADDER_G_LIFT`), so its self-oscillation is 0.8% above the third-octave cutoff. With it, self-oscillation matches
reference renders within 0.05% (under a cent) from Cutoff 30 to 70 at Resonance 100 and 127; 0.17% at 20, 0.33% at
90 and 0.5% at 105 (without it, 0.8% flat throughout).

**Resonance.** The loop gain k x pre x 2 x post (the saturator's slope at zero is 2) runs over 16 steps of the dial,
interpolated: 0.5 at 0, rising evenly to 3.75 at 64, then 4 (where it starts to self-oscillate), 4.25, 4.5, 5, 6, 8,
16 and 32. Above a cutoff of about 60 the dial is held back: the step used is 16 x min(res/128, 1 - (7/17)(c - 15/32))
with c = 0.9375 cutoff/128 - 5/256, so the resonance cannot run away at the top.

**Drive.** d = the Osc Volume above its centre, 0..1: in = 2^(2d-4), pre = 2^(d+7), post = 2^(-3-d). The loop gain does
not depend on d; the small-signal gain through the ladder is 2^(2d+1)/(1+K), K the loop gain.

Checked against reference renders (Init, Filter 1 alone, a saw at C1, harmonics against the open filter): 1 to 4
Pole at Cutoff 60, Resonance 0 and 64, within about 0.5 dB from 100 Hz to 3 kHz (the 1-pole notch included); at
Resonance 100 and 127 the filter self-oscillates at 637.8 / 634.4 Hz against the reference's 636.7 / 640.0, its tone
the same 28-30 dB above the note.

## 6. The ladder's input level
The saturator works on the instrument's own signal level, which the panel does not show, so the oscillator is scaled
into the ladder by LADDER_SCALE and back out after it. the voice's level on full scale (§9); it was first fitted to the renders of §5: the error at
Resonance 0 and 64, all four pole counts, is 0.1-0.7 dB rms there and grows either side (0.9 dB at 0.10 and 0.13). It
belongs to the oscillator's level rather than the filter, and is to be revisited when the oscillator and Osc Volume
are measured (todo.md).

## 7. The digital filter as words
The instrument builds a digital low or high pass's five coefficients in 24-bit words, and the words, not the values
they stand for, decide how the filter behaves at the bottom of the range (§8). With the cutoff point and the resonance
row each held to 8 fractional bits (point x 256, row x 256):

- The tables are words: cos(w) at each point, and r^2/2 for each row and point, laid out as §1-§2 except that the
  points sit 13.5 parts per million below the third-octave centres (`POINT_TUNE`; the last point stays 22968.75 Hz)
  and the first row is -3.0 dB. Rounded to words these closed forms give the instrument's tables to within one word.
- r^2/2 is interpolated along the point in each of the two rows, then between the rows; cos(w) along the point. Each
  interpolation keeps the accumulator's 48 bits, and moving a result out to a word truncates it (towards minus).
- -a2/2 = the word of -r^2/2. -a1/2 = the word of C x word(1/2 + r^2/2), C the interpolated cosine as a word.
- The numerator's base, from the unrounded product: low pass 1/4 + r^2/4 - (C (1+r^2)/2)/2, i.e. (1 + a1 + a2)/4;
  high pass -(1/4 + r^2/4 + (C (1+r^2)/2)/2), with the halvings done as arithmetic shifts of the accumulator.
- The gain (the row gain of §2 times whatever the routing puts on that filter) is truncated to a word, at most
  1 - 2^-22, then b1 = word(gain x base) and b0 = b2 = word(gain x base / 2), the halving again in the accumulator.
  The high pass's b0 is the negated half. So b1 is not exactly twice b0, and at a low cutoff b0 is a handful of LSBs.

Against the reference's own words for Cutoff 0-127: Resonance 0 exact for both filters (one LSB in -a1/2 at Cutoff
120), Resonance 64 and 100 within one LSB (the gain word). Band pass and band stop, and a gain above 1 (Serial 6's
second section), still take the rounded words of the values in §3.

## 8. Both arithmetics run the digital filter in words
The biquad runs as the instrument does: direct form, coefficients at half scale, the accumulator scaled up by two on
the way out and rounded (convergent) to a word, input and state in words (§9; SynthLib synthlibFixed.h notes §3-§5). It does so in Float as well
as Fixed, because its rounding is part of how it sounds. At a low cutoff the per-sample push b x input can fall under
half an LSB of the output; the recursion then cannot follow a small signal, and the output freezes into a constant
slope or level - a dead band. A filter fed by the oscillator stays well clear of it, but in Serial Filter 2 is fed
Filter 1's already quiet output: with a saw at C3 (130.8 Hz) and both filters at Cutoff 4, the reference's Filter 2
output is a straight ramp with nothing of the note in it (-140 dB against the open filter, where one filter alone
is -25). Where it sets in depends on the level reaching Filter 2, so two detuned oscillators beating in and out of
the band make it come and go. With these words and this arithmetic TiAlike follows the reference sample for sample
on the reference's own input. The same dead band leaves a small offset at the very bottom (about -0.0023 with a saw at
Cutoff 0).

## 9. The scale, and the arithmetic (`TI_FIXED_UNIT`)
A voice's sine of 1 stands at 1 / (4 x root 2), 0.1768, of full scale. Three separate measurements settle on it: the
saturation curves, the ladder's response, and its self-oscillation level.

The instrument computes in 24-bit words with 56-bit accumulators: SynthLib's `synthlibFixed.h` (since 2026-12-16; it
was `tiFixed.h` here, and the same arithmetic as Nl3Alike's). The Arithmetic parameter, per instance, runs the stages
that have been converted that way; Float, the default, is the same laws in doubles. Tests run with Fixed;
`tools/tirender` uses it unless TI_FLOAT is set. Converted so far: the digital biquad (§7-§8) and all four envelopes
(tiEnvelope §7). Everything else still runs in doubles.
