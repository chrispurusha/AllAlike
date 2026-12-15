# osBody.c

A kick drum's body, synthesised: a cosine whose pitch falls from Start to End, under its own envelope. A Body layer
(osParams §12) renders one on the loader thread whenever a control changes, and the layer then plays it as an ordinary
sample, so a hit costs what a sample costs.

## 1. The body
`os_body_render()` writes the whole body, from the first frame to the end of its decay, at the rate it is asked for.
`os_body_frames()` says how long that is. Each frame takes these steps in order: the pitch sweep (§2-§4), the oscillator
(§6), the low cut (§7), the fade under a click (§8), the drive (§6) and the envelope (§5). The phase is accumulated in
double and read as a 32-bit float, as a fixed-point oscillator would see it.

## 2. The sweep (Classic)
The frequency falls from Start to End over Sweep ms, following `End + (Start - End) * (1 - (t/T)^Curve)`. A small
Curve drops the pitch almost at once and leaves a long tail near End: the usual kick. A Curve near 1 makes the fall
almost straight. After Sweep the pitch holds at End.

## 3. The sweep (Hard)
Hard starts lower (2/13 of Start) and sweeps four times as fast. Under that sweep, a second, exponential chirp runs
over `150 ms * Chirp`. Its depth starts at -5.5 and shrinks by `exp(-40/N)` each frame, which gives a sharp front
edge with less of a whistle than Classic at the same Start. Both durations are whole frames, truncated, so a body
rendered at the same rate is identical sample for sample. For the first 5 ms the wave is pushed towards full scale,
`x + x * remaining/total` clamped to ±1. The fade (§8) is half as wide in Hard.

## 4. Deep
Deep lowers the pitch by up to 50 Hz more over `max(360 ms, Hold + Decay)`, so a long body keeps falling after the
sweep has ended: the "808 drop".

## 5. The envelope
Attack rises linearly from 0, Hold stays at full, and Decay falls to silence. The decay is linear for a short body.
From Hold + Decay = 360 ms it blends over 100 ms into an exponential `(11^(1-u) - 1) / 10`, so a long tail is heard
fading out instead of stopping.

## 6. Drive
Drive (0-6) shapes the wave in one of five modes:
- **Soft**: `sign(y) * (1 - e^-|y(1+d)|)`, a saturation that rounds the peaks and adds odd harmonics as Drive rises.
- **Crush**: mixes in `trunc(3.5 sin) / 3`, a few-level staircase of the wave, by `d/6`.
- **Saw**, **Hum**: mix in a single cycle from a table by `d/6`. Saw is a band-limited saw of 40 harmonics, and Hum is
  one of 6, each normalised to peak 1.
- **Third**: adds `d/6 * cos 3θ`, a pure third harmonic.

The table is 4096 points, plus one so it can be read in pairs. It is read at the phase taken as an unsigned 32-bit
fraction of a cycle: the top 12 bits pick a point and the low 20 bits interpolate linearly to the next. A phase past
one cycle saturates, so the read holds the last point. The body's Phase (0-360°) offsets where the oscillator starts.

## 7. Low cut
A gain of `(f / fc)^8` while the oscillator is below the cutoff (25, 30 or 40 Hz), 48 dB an octave. It is applied
by the oscillator's own frequency, so the tail of a deep sweep fades rather than rumbling below what a speaker plays.

## 8. The fade under a click
A click layer and the body overlap at the start. Cut dips the body there by `1 - cut / (d^2 + 1)`, where d is the
distance from Time in Width-sized steps, so the click is not smeared by the body's first cycle. With Cut 0 there is no dip.

## 9. Level
The body is scaled by 0.707 so a full-scale cosine leaves headroom for the drive. Body Level (osParams §12) is applied
afterwards in the plug-in, before the layer's own stages.

## 10. Precision
`os_body_round()` rounds every setting to a 32-bit float, as a synthesiser that keeps its settings as floats would.
That is Global ▸ Precision: 32-bit. 64-bit keeps the doubles.

## 11. Anti-alias
`os_body_render_clean()` renders at 4x and filters back down with a 65-tap Blackman-windowed sinc that passes up
to 0.45 of the output rate, centred so the body is not delayed. Drive, the Hard push and Crush all make harmonics above
half the rate. With Anti-alias Off they fold back down as an instrument's would, and the rendered body matches one
rendered without oversampling sample for sample.

## 12. Drive Mode Wave
Mixes in one cycle supplied by the caller (`wave`, `waveFrames`), by `d/6` like Saw and Hum, read through the same
4097-point table (§6). A cycle of exactly 4096 frames is used point for point, with its first point repeated at the
end. Any other length is interpolated linearly to 4096 points. The cycle is not normalised: a wave file's level is
what it mixes in. With no wave, a sine is used.

## 13. 32-bit sweep arithmetic
With `floatMath` set (Precision 32-bit), the Classic sweep and the Deep drop are worked in 32-bit float. Time is
kept as a running sum of the frame length and rounded to float at each frame. This is how a float-only DSP
implementation would work it out, and the rounding moves the pitch enough to show. Over 300 ms it shifts the
waveform by about a fifth of a frame. 64-bit uses `n * msPerFrame` in double. Hard's sweep was already float-exact
(§3) and is unchanged.

## 14. Oversampling keeps the base-rate phase
`os_body_render_clean()` does not render the body at 4x its rate: pitch, envelope, push and fade are worked out once
per base-rate frame, and only the oscillator and its waveshaping run four steps within the frame. A steep Classic
sweep (small Curve) spends its first frame at the start pitch, which may be several kHz. That one frame advances
the phase by a tenth of a cycle at 48 kHz, so a body made at 192 kHz would follow a different phase path and sound
different (−8 dB). With sub-steps the phase at every base frame is exactly the 1x render's, and the filter removes
only what folds over: switching Anti-alias On changes the sound almost only above 15 kHz.
