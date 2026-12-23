# nl3Filter.c - the filter

The Nord Lead 3's single-mode lowpass and highpass at 6, 12 and 24 dB band-pass at 12 and 24 dB and band-reject, in
two arithmetics: FIXED is the instrument's
own, word for word (24-bit words, 56-bit accumulator, see SynthLib's `synthlibFixed.h` notes), FLOAT is the same steps in doubles. The
other modes (Classic, Distorted, the multi modes) are not built yet, and play as the
nearest built one.

## 1. The input
The lowpass modes average the input over two stored samples before the filter: the mean of this sample and the last,
then the mean of that and the last mean, which is (x + 2x' + x'')/4 overall. A zero at Nyquist, so the top octave is
softened as on the instrument. 12 dB takes the input at 1/32, 24 dB at 1/4. The highpass modes take no average; their
input is scaled by N² (§5), 1/32 at 12 dB and 1/4 at 24 dB.

## 2. A stage
A state-variable stage with the low state updated from the previous band:

    low  = low' + F·band'
    high = u − low − (k·band' + (1 − k)(1 − F)·band'³)
    band = band' + 4F·high

The cubic term is the damping's own non-linearity: it is negligible at normal levels and takes over as the band state
nears full scale, which is what holds a self-oscillating filter at a steady level. Every stored state is limited to a
word. 24 dB is two identical stages: LP feeds stage 2 with 2·low₁/8 (averaged again, §1), HP with N²·2·high₁/8.

## 3. Fixed point
`stage_fixed` is the stage as the instrument computes it, each step the same operation in the same order: products
doubled, sums kept in the 56-bit accumulator, a value limited to a word only where the instrument moves one out. The
output is 2·low (LP) or 2·(u − low − damping) (HP) as a word, times the gain rounded convergently, shifted up 5 and
down 2. Checked sample for sample on noise against the measured output: LP and HP, 12 and 24 dB, cutoff 20,
64, 100 and 127, resonance 0, 64, 120 and 127, two input levels, 3000 samples each - no difference in any word.

## 4. Cutoff
The dial stands for 440·2^((v − 61)/12) Hz, a semitone a step, and sets the word prewarped, in every mode alike:
w = tan(1.00022 · 8 · (969/2²³) · 2^(v/12)) / 8, so that g = 8w puts the peak where the dial says all the way up. The top
of the dial is a fixed word, 0.8125, well above the 127th step: fully open.

Whatever modulates the cutoff - Keyboard Track, the envelopes, the LFOs - multiplies that word by 2^(semitones/12),
*after* the prewarp, and the result stops at 0.8125. High up a semitone of modulation is therefore less than a semitone of
frequency: from 4189 Hz, two octaves of Keyboard Track reach 12464 Hz, not 16744, and 20 steps of envelope 10847, not
13290 (both now matched to 10 Hz in the lowpass, highpass, band pass, Dist and multi modes, 2026-12-23). Until then the
band passes and multi modes were prewarped with the modulation already in, up to five semitones sharp, and the 12 and 24
dB lowpass and highpass were not prewarped at all, a dial of 116 playing 9049 Hz for 10546.

A morph of the cutoff moves the dial.

## 5. The coefficients
With q the damping (§6) and N = 1 / √(1 + 2qg + g²):

    F = g·N        k = q·N        and N² for the highpass input

At resonance 0 this is F = g/(1 + g) and F + k = 1; at the top of the resonance, F = g/√(1 + g²). N is read from a
table of 1/√(1 + i/8), i = 0..640, rounded to words, with straight lines between entries; s = 1 + 2qg + g² beyond 81
takes the last entry. The table is computed, not stored. Against the instrument's coefficients over 145 settings
(cutoff 0-127, resonance 0-127): within 12 of 2²³ for F, 10 for k, 19 for N².

## 6. Resonance
d = 1 − Resonance/128, with 127 counting as 128 (d = 0, no damping at all). 12 dB: q = d⁴. 24 dB: q = d², held at
1/64 or more, so the two stages together do not ring past self-oscillation. Both stages of 24 dB take the same F and k.

## 7. The rate
The voices run at 44.1 kHz. The coefficient law of §4-5 puts the 12 dB filter's resonant peak at the dial's displayed
frequency only at that rate: measured, 523.25 Hz at cutoff 64 places the peak at 0.011856 of the rate, 44.13 kHz.
The instrument's DACs run at 44.1 kHz.

## 8. Gain
The output is scaled by G = 1 − c(1 − r), where c is 0.75 at 12 dB and 0.9 at 24 dB, and r is d² (12 dB) or
max(d², 1/64) (24 dB). It falls as resonance rises - 0.25 and 0.114 at full resonance - so the peak does not jump in
level. Within 2.3 of 2²³ against the instrument's over the 145 settings.

## 9. Band-pass 12 dB
The same stage (§2) with the band state as the output, 8·gain·band. The input is taken at N rather than N² and
averaged once - (u + u')/2 with u = N·x/32 - where the lowpass averages twice. Its coefficients differ in one
way besides N: the gain's take is 0.875, so G = 1 − 0.875(1 − d²), 0.125 at full resonance. Q is the 12 dB lowpass's, d⁴.
Measured over a grid of 150 cutoff and resonance settings: F, k and N within 37 of 2²³, gain within 3; and the fixed
path reproduces the measured output exactly on noise at every cutoff and resonance of §3's test.

## 10. Band-pass 24 dB
Two band-pass stages (§9) in series: the input at 1/4 into the first, the first stage's band at 1/8 into the second -
taken before it is limited to a word - each stage with its own input
average; the second's band is the output. Both stages share F, k and N. Q and the gain are the 24 dB lowpass's -
q = max(d², 1/64), take 0.9 - with the band-pass's prewarp and N. Within 36 of 2²³ over the grid, and exact on noise as
§3.

## 11. Lowpass 6 dB
The state-variable stage again (§2), run differently: the input is (x + x')/2 at 1/16, the low state takes
2·F·band' and is stored halved, and the output is the new low plus the last one, less N times the new band - a
first-order response from the second-order stage. Out 4·gain·that. Its coefficients are the band-pass's frequency and
N (§9: prewarped, N rather than N²) with the 12 dB lowpass's damping (d⁴) and gain take (0.75). Within 37 of 2²³ over
the grid, and exact on noise as §3.

## 12. Highpass 6 dB
The same stage with the input N·x/16 (rounded), no averaging; the output is the mean of the new band and the last,
less N times the high leg, 4·gain·that. Coefficients as §11. Within 37 of 2²³ over the grid, exact on noise as §3.
In floating point both 6 dB modes part from the fixed path with the cutoff fully open and the input near full scale,
where the stage runs into saturation.

## 13. Classic: a ladder as two stages
Two passes a sample over the held input - the filter runs at twice the voice's rate - each a plain stage (§2 less
its cubic term) feeding a full stage at half level; out 2·gain·low of the second stage. The sample path is exact on
noise, each stage with its own coefficients.
The coefficients are a four-pole ladder's. A ladder with feedback has two pole pairs; with r the feedback's fourth
root they sit at √(1 − √2·r + r²) and √(1 + √2·r + r²) times the cutoff, damped (1 ∓ r/√2) over that. The second,
resonant stage is the first pair, its damping d⁴ (d = 1 − Resonance/128); r is the feedback that gives the pair that
damping, r = √2·u with u = √(1 − q²) / (q + √(1 − q²)), q = d⁴ (held at 1/256 from Resonance 96 up). The first stage
is the other pair, its damping held at 0.8949 - the pair's own at full resonance, 2/√5. The frequency they part from
is half §4's g; each stage stops at 0.76038. Gain 1 − 0.75(1 − d²).
At Resonance 0 both stages sit together; at full the resonant pair is at the cutoff and the other √5 above it.
Measured: every coefficient within 0.15% of the instrument's over the grid (under 2.5 cents of frequency), the gain
exact; through the instrument (Init saw, C3, Freq 64) the harmonics within 0.7 dB rms at Resonance 0, 0.6 at 64 and
1.8 at 100, where the resonant peak is about 6 dB high - against 7.4 and 9.7 dB as the 24 dB lowpass it played as
before. Floating point within 2·10⁻⁴.

## 14. Band-reject
§2's stage without the cubic term, input at 1/16; the output is the previous sample's N²·high plus the mean of this
and the last low sum (2·low + F·band halved, plus the last low), at 4× - no gain stage. One form serves both slopes.
Coefficients: the band-pass's prewarp (§9), q = max(d², (21/64)²) - a notch never sharper than that - and N² for the
high leg. Within 38 of 2²³ over the grid; exact on noise as §3.

## 15. Multi mode, Filter 2 type 1: lowpass beside highpass
The input, scaled by the gain first, goes to two 12 dB stages side by side: a lowpass on the first cutoff (the input
averaged twice, as §1, at 1/4) and a highpass on the second (the input at N², §1, at 1/4); out (8·high + 8·low)/4, the
low leg limited to a word before the sum. Both filters are prewarped (§9), take q = d² - not the 12 dB lowpass's d⁴ -
and the gain is the band-pass's, 1 − 0.875(1 − d²). Measured over the grid with the two cutoffs moving in opposite
directions: every coefficient within 30 of 2²³; exact on noise as §3, and the floating-point path within 5·10⁻⁴.
The second cutoff takes the envelope, LFO and morph moves only when Filter 2 Env is on; otherwise only keyboard
tracking (types 0 to 3, each within 0.04 dB of the instrument with its tracking on, 2026-12-23). In types 4 and 5, Peak
and Notch, neither keyboard tracking nor the envelope moves the second cutoff, whatever Filter 2 Env says: it stays at
Freq 2. The other five multi modes still play as the first
filter alone.

## 16. Multi modes, Filter 2 types 4 and 5: three all-pass stages with feedback
Three linear stages (§2 without the cubic term) taken as all-passes - low + high − 2k·band - in series, all on one F
and k, their output fed back to the input. The input is first scaled by 1 + c·R (c = −0.85 for type 4, −0.75 for type
5) and taken at 1/16, the feedback subtracted (type 4) or added (type 5) at R, then averaged once. Type 4 puts out the
all-pass chain, 4×; type 5 the chain plus the scaled input, 2× - the dry and phase-turned signals cancelling into
notches. Coefficients, measured over the grid: F from Filter 1 Freq, prewarped (§9); the damping from Filter 2 Freq,
q = (Freq2/128)², 127 counting as 128 - so Freq 2 sets how wide the peaks or notches are; and R = Resonance/128.
F within 23 of 2²³, k within 8, R exact; exact on noise as §3, floating point within 3·10⁻³.

## 17. Dist LP
The 12 dB lowpass driven four times harder, then a clip, with one form at every slope. The input goes in at 1/8 in
place of 1/32 (after the same two-sample average); the stage is §2 unchanged; its output, 2 x low times the gain,
goes up 3 (not 5) into the distortion, which ends with the output's quarter like the other modes. With d = Distortion
/ 128 (127 counting as 1):

- y = the output times 64 x max(d^3, 1/64), clipped to +-1;
- y - c y^3, with c = 64 min(d^3, 1/64) / 3 - nothing at 0, a third from Distortion 32 up;
- times (1 - d)^2 + (45/128)(2d - d^2), which holds the level as the drive rises.

So at Distortion 0 it is the plain 12 dB lowpass (four times the stage level, the same output); up to 32 a soft cubic
on the unchanged level; above it the drive rises with the cube and the sound clips. The distortion follows the
filter rather than sitting in a feedback loop, whatever the manual's wording. Nothing modulates Distortion.
Checked against the instrument's arithmetic sample for sample (2026-11-20, a saw, Freq 80, Resonance 40): at
Distortion 32 the output is 0.179 of the stage's, at 127 every sample matches the formula exactly. In fixed point
the stage is the instrument's own arithmetic and the distortion is computed as here.

## 18. Osc Mod FILT
Osc 2 frequency-modulates the cutoff, linearly and at audio rate: Osc 2's raw output times d^3 / 2 (d = Osc Mod
Amount / 128, 127 as 1, the Mod Env's steps added) is added to the cutoff word w of §4, the sum folded at zero -
w' = |w + offset| - and the coefficients of §5 worked out again from it every sample, for both cutoffs of a multi mode
alike. The offset is Osc 2's sample before, as the instrument computes the next sample's coefficients from it. The
audio itself passes Osc Mod untouched. Against renders of the instrument's arithmetic (2026-11-20, sines, Osc 2 a
fifth up, Freq 60, Resonance 60, Amount 48, 64 and 96): half-octave bands within about 1 dB.
The coefficients are worked out every second sample, and held for the one between (2026-12-23): against 22.05 kHz the
modulated filter leaves the instrument's own tones below the fundamental, 24 dB under it with two saws at C4, which were
missing altogether before. In Classic the offset goes on each stage's frequency, after the pairs part (§13), not on the
frequency they part from: within 0.5 dB a half octave, against 4 to 9. With Osc 2 at Osc 1's own
pitch the result hangs on the two free-running phases, so it cannot be compared there.

## 19. Band pass at the 6 dB slope
Its own form, not the 12 dB band pass with a gentler slope. The damping is d^2 with no floor (the 12 dB band pass
takes d^4); the coefficients are the band pass's (prewarped, N not N^2). Per sample, with the stage's pieces of §2:
u = (x + x') / 16; low = low' + F band'; damping D = k band' + (1 - k)(1 - F) band'^3; high H = u - 2 low - 2D;
band = band' + 2F H; and the output is N H from the sample before, less this low and the last, halved - times the
gain, up 4 and down 2 as the other modes. The gain is 1 - 0.75 (1 - d^2), as the 12 dB lowpass's, not the 12 dB band
pass's 0.875, which left it 2 dB low at Resonance 64 and 6 at 127 (2026-12-23). Against renders of the instrument's arithmetic (2026-11-20, a saw at A4,
Freq 60 Res 0 and 64, Freq 100 Res 110): harmonics 1-16 within about 1 dB. It played as the 12 dB band pass before,
which is far steeper (harmonic 2 26 dB down where this is 15) - 1:15 Open Air sounded more closed than the
instrument. In fixed point it runs in floating point for now.

## 20. Multi modes, Filter 2 types 0, 2 and 3
Built alike to type 1 (§15): both filters prewarped, q = d^2, the band pass's gain; the filter on the first cutoff and
the one on the second side by side or in series.

- **Type 0, lowpass beside band pass**: the input times the gain; the lowpass as §15's (averaged twice, at 1/4) on
  cutoff 1; the band pass on cutoff 2 taking N x the input / 4, averaged once; out (8 x low + 4 x band) / 4.
- **Type 2, highpass into lowpass**: the highpass on cutoff 1 takes N^2 x the input / 16; its high leg, averaged twice
  (§1), feeds the lowpass on cutoff 2; out 8 x gain x low. Until 2026-12-23 the high leg was quartered as well, as the
  side-by-side modes' inputs are, which left this mode 12 dB low at every cutoff.
- **Type 3, band pass beside band pass**: the input times the gain into a band pass on each cutoff as type 0's band
  pass; out (4 x band 1 + 4 x band 2) / 4.

Against renders of the instrument's arithmetic (2026-11-20, a saw at A4, cutoffs 60 and 90, Resonance 40): harmonics
1-16 within about 1 dB for all three. They played as the single filter before - 157 of the 1010 programs use them.
In fixed point they run in floating point for now.
