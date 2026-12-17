# vyVco.c - the Voyager's oscillator

## 1. One cycle, worked out when the Wave moves
The Wave control is continuous: it sweeps the cycle from a triangle (0) through a rising ramp to a square (about 11776)
and on to a narrowing pulse (16383). There is no set of stored waves. The cycle is drawn as straight lines whose
positions and levels are smooth functions of the 14-bit Wave. `vy_vco_shape` works them out only when the Wave
changes, so a static dial costs nothing.

Phase 0 is the cycle's falling edge. The cycle then has three parts:
- a fall from `fall` to the trough at `trough` (0 when there is no fall);
- a rise from the trough to `rise` at `topStart`;
- a flat top `top` from `topStart` to the end, where the falling edge returns.

Levels are over the trough. The mean is taken out, since the instrument's output is AC coupled.

## 2. The laws
All of these were measured at Mixer Out with Wave stepped every 256 at 64 Hz, each cycle recovered by folding on the
period and undoing the output's 10.5 Hz coupling. x = Wave / 16383.

| Quantity | Law | Fit |
|---|---|---|
| Trough position | quadratic, 0.476 at x = 0 falling to 0 near x = 0.42 | exact to 0.001 |
| Top's length | 1.405 x - 0.475, so it starts at x = 0.338 (Wave 5540) and reaches 0.926 | linear to 0.001 |
| Fall | quartic, from 2.13 (a symmetric triangle) to 0 by Wave 5400 | 0.008 rms |
| Rise | cubic below Wave 5376, quintic above 6144 | 0.005 rms |
| Top | quartic above Wave 5376 | 0.014 rms |

Between Wave 5376 and 6144 the triangle's laws hand over to the ramp's through a smooth step. That is where the fall
shrinks to nothing and the top appears.

## 3. The rounding
The triangle end is not straight-sided: its tips are rounded, and its third harmonic sits about 5 dB under an ideal
triangle's. A cubic `u - k u^3` on the cycle scaled to +-1 reproduces it. k rises from 0.19 at Wave 0 to about 0.33 at
3000 and fades out through the changeover. Afterwards the mean is taken out again and the rms is put back to the plain
cycle's, so the rounding changes only the shape. Both are worked out exactly from the three straight pieces (the
mean of u^n along a line), so the shape can be redone every sample while the Wave glides (vyPlugin notes §77).

Measured against the captures (harmonics 1-39, those above -30 dB), the shape is within 0.56 dB rms at the median,
and within 0.3 dB around the triangle and at 4096-5120. The pulse's far end (above 15000) is worst, at 1.5-4 dB, where
the top is only 3-10% of the cycle.

## 4. Band-limiting
Each corner gets a two-point polyBLEP for its jump and a polyBLAMP for its change of slope. Both are worked out
through the rounding, so a corrected edge lands where the rounded cycle goes. At 3.1 kHz and 48 kHz, aliases sit 53 dB
under the harmonics for the triangle and 22-28 dB for the ramp and pulse, against 8-12 dB uncorrected. The plug-in's
oversampling takes care of the rest.

The instrument's edges take 15-30 us. That is not modelled yet.
