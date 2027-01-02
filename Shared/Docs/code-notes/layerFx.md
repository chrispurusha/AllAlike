# layerFx.c
OneShot's and UltraAlike's since 2027-01-02, when two copies became one. UltraAlike uses neither §7 nor §8.

Each layer's own effects, after its voices and before the layers are summed: the filter, then saturation.

## 1. Filter
Low Cut (a high-pass) and High Cut (a low-pass), 20 Hz to 20 kHz each, at 12 or 24 dB an octave: Butterworth, one
2-pole stage (Q 0.707) or two (Q 0.541 and 1.307), so the response is flat to the cutoff, -3 dB there, and falls at
the slope beyond. Measured (`tools/layerFxTest.c`, 48 kHz): High Cut 1 kHz -3.0 dB at 1 kHz, then -12.4 / -24.5 dB at 2 and
4 kHz (12 dB) or -24.2 / -48.9 (24 dB); Low Cut the mirror image.

## 2. Moving the cutoffs
Each stage is a trapezoidal state-variable filter, which stays stable and click-free while its cutoff moves. The
cutoffs glide toward their dials in octaves (10 ms) and the coefficients are worked out every 32 frames.

## 3. Saturation
Gain into a curve, then Output. Classic: tanh, a smooth soft clip - odd harmonics. Drums: a hard clip, flat-topping the
peaks of a hit. Tape: tanh leaning by a fixed offset, which adds even harmonics too (the offset taken out after by a
DC blocker at 8 Hz); Warmth turns the lows up or down before it (a shelf at 150 Hz, +-12 dB) and HF is a 12 dB/octave
low-pass after it (1 to 20 kHz).

## 4. Aliasing
A curve makes harmonics, and those above half the sample rate fold back as tones that are not harmonics. Each curve
is applied through its antiderivative (first-order antiderivative anti-aliasing): the output is the curve's mean
between this input and the last, which smooths what would fold. It adds no latency beyond half a sample, so layers stay
in step. Measured on a 5 kHz sine driven +18 dB at 48 kHz, worst alias against the same curve applied sample by sample:
Classic -21.9 dB (-17.0 plain), Drums -19.1 (-14.1), Tape -34.5 (-17.2, its HF helping). Near half the sample rate the
method helps least; §6 is the remedy, as an option.

## 5. Soft
A third slope, gentler and lopsided: Low Cut is two trapezoidal one-pole high-passes in series - 12 dB/octave with a
soft knee, -6 dB at the dial - and High Cut a single one-pole low-pass - 6 dB/octave, -3 dB at the dial, falling to
nothing at half the sample rate. It thins a sound's bottom firmly but only shades its top, which suits drums. Measured:
High Cut 1 kHz -3.0 / -7.0 / -12.5 dB at 1, 2, 4 kHz; Low Cut 1 kHz -6.0 dB at 1 kHz, -24.6 at 250 Hz.

## 6. 2x oversampling (optional)
Controls > Oversample Saturation 2x, for the whole instance (owner, 2026-11-11). The curve runs at twice the rate
between two 47-tap half-band filters (Kaiser 8; every other tap 0, so 24 multiplies a phase), with the antiderivative
kept at the doubled rate: without it the hard clip still aliased at -47.7 dB below 20 kHz. The filters make the
output 23 frames late (0.48 ms at 48 kHz), so while it is in force every layer is 23 frames late - a layer not
saturating through a plain delay - and the plug-in reports 23 to the host, which lines it up. It is in force only
while some layer with a sample has saturation on; otherwise nothing is delayed and 0 is reported (owner, 2026-11-11). The antiderivative adds a quarter
of a frame on a saturating layer (5 us; a comb under 0.1 dB below 20 kHz against an unsaturated twin).
Measured on a 5 kHz sine at +18 dB, worst alias below 20 kHz: Classic -35.1 dB -> -129.0, Drums -31.0 -> -82.7, Tape
-35.4 -> -122.5. What is left is at 23 kHz (the 25 kHz harmonic, at the half-band's corner): -28.6 / -25.9 / -41.1 dB,
above hearing. Cost per stereo layer: Tape 0.3% of a core, 0.7% oversampled; a 24 dB filter 0.1%.
Through the VST3: a note's sound starts at frame 389 without, 412 with it - 23 later - saturating or not.

## 7. Minimum-phase oversampling (2026-12-15)
The other choice of filters for §6 (`minimumPhase`): an elliptic half-band built as two branches of four first-order
all-pass sections, `y = a (x - y1) + x1` at the base rate. Its 8 coefficients come from the closed-form elliptic design
with a transition band of 0.04 cycles per doubled-rate sample: flat to 20 kHz at 48 kHz, -99 dB from 28 kHz. Going up,
the two branches give the two doubled-rate phases. Going down, each branch takes the opposite phase and the two are
averaged.

The delay depends on frequency: about 3.6 frames up and down in the bass, 3.8 at 5 kHz and 6 at 15 kHz. A layer
that is not saturating is not delayed at all, and the plug-in reports no latency. A saturating layer is therefore a
few frames behind an unsaturated one, mostly in the highs.

Measured by `tools/layerFxTest.c`, worst alias below 20 kHz at +18 dB on 5 kHz:

| | Classic | Drums | Tape |
|---|---|---|---|
| Linear phase (§6) | -129.0 dB | -82.7 dB | -122.5 dB |
| Minimum phase | -119.6 dB | -78.3 dB | -119.9 dB |

At 23 kHz minimum phase is cleaner: -52 to -67 dB, against -26 to -41. A 1 kHz tone through the curve below the clip
keeps its level to 0.005 dB.

## 8. A cutoff moved by a note
When velocity moves the cutoffs (OneShot, osParams notes §20), the 10 ms glide would leave a hit's attack with the last note's
filter. A note starts four quick sub-blocks instead, which arrive in under 3 ms without a click.

## 9. A stage switched on in the middle of a sound (2027-01-02)
The slope and the Tape mode can change while a note plays. A stage that did not run until then used to go on from what it held when it last did, which
clicked. It now starts where the sound goes through it as it was: a high-pass with nothing in it, a low-pass at the sound's present value. A stage that runs
before and after keeps its state. At a note's start nothing has changed, so a note played with its settings left alone is as it was, bit for bit.
