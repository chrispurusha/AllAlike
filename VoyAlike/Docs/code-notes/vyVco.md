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
| Top's length | 1.3891 x - 0.4638, so it starts at x = 0.334 (Wave 5470) and reaches 0.925 | linear to 0.002 (2026-12-27; was 1.405 x - 0.475) |
| Fall | quartic, from 2.13 (a symmetric triangle) to 0 by Wave 5400 | 0.008 rms |
| Rise | cubic below Wave 5376, quintic above 6144 | 0.005 rms |
| Top | quartic above Wave 5376 | 0.014 rms |

Between Wave 5376 and 6144 the triangle's laws hand over to the ramp's through a smooth step. That is where the fall
shrinks to nothing and the top appears.

Osc 2 is osc 1 with its Wave 140 steps further on once the top has opened, coming in from Wave 5200 to 6000 (`osc2_wave`); its
triangle is the same. Measured 2026-12-27.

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

## 5. The table (2026-12-17)
Osc 3 on a bus can move the Wave every sample (vyPlugin notes §115), which the polynomials are too slow for. The shape
is worked out once at 1025 Waves from 0 to 17200 and read between them. Past 16383, which only a bus reaches, the top
goes on growing until the pulse closes.

## 6. Below Wave 0 (2026-12-17)
A bus can push the Wave under the dial's bottom, and about 25 of the bank's 128 presets do. Averaged cycles from a
slow sweep, 1000 to 7000 steps under: the rise keeps Wave 0's curve, but the trough comes later, and the cycle starts
again with a jump before the rise is done. The fall becomes an S curve, a tanh. With z the thousands of steps under 0:
- the fall's height 1.985 + 0.3 z - 0.0257 z^2;
- the trough's place 0.476 + 0.105 z + 0.0035 z^2 of the cycle, up to 0.987;
- the tanh's steepness 1.6 + 0.65 z + 0.02 z^2, up to 4.85, about 0.575 - 0.0037 z^2 of the way down.
From z = 4.9 down the shape stays the same. It matches the averaged cycles within 0.05 of their size. Its mean is
worked out exactly and taken out, and it has a table of its own, 257 shapes.

## 7. A restart between two samples (2026-12-22)
1-2 Sync restarts osc 2 at osc 1's edge, which falls between two samples. The jump there is the cycle's value and slope
just before the edge against those at its start, both known exactly, and the same two-point corrections (§4) spread it over
the sample either side. The cycle's own breaks are corrected only where they happen: one still to come after the
restart never comes, one behind it belongs to the cycle that ended. `vy_vco_before_sync()` gives the sample before the
edge and the correction the next one needs, `vy_vco_after_sync()` that next one. `since` is the time from the edge to it.

Osc 2 alone, synced, at six Waves and three ratios (up to 5.8), sounds that are no harmonic of osc 1, under the
harmonics: 26-45 dB at 4x before, 64-90 dB now; at 1x 13-31 dB before, 17-46 dB now.

## 8. Osc 3's own shape (2026-12-27)
Osc 3 is not osc 1 at another level. Its cycle was recovered at Mixer Out at 22 Waves and, closer, 33 around where the top opens,
twice, two hours apart: the two sets agree to 0.3 dB at every harmonic. `kThird` holds, by Wave and straight between: the trough's
place, where the flat top starts, the level the cycle starts from, and the ramp y = l (swing + (1 - l)(bow + lean l)) for l from 0 at
the trough to 1 at the ramp's end; then the flat top and, last, the bus voltage at the trough.

**The sound and the bus voltage are one signal**: the voltage is that last figure less the level over 0.8155 (VY_THIRD_PER_VOLT). Read
straight, with osc 3 slow into osc 2's pitch, the two agree within 1 or 2 %. The busses add 0.015 of their own (THIRD_REST), found from
preset 92, where 0.01 either way is heard (vyPlugin notes §130), and the voltage goes no lower than THIRD_FLOOR.
