# pzReverb.c / .h

The Reverb of a program's effects, mono in and stereo out at 48 kHz, for ProphAlike and Z1Alike, and the Z1's Hall.
In order: DC blocker, pre-delay, two allpasses in series, four damped combs side by side, one allpass a side, the
balance, the pan. The arithmetic is pzFixed's.

## §1 Settings
Pre Delay is in samples; Time n is a decay of 0.1 (n + 1) s; High Damp, Balance, Level and Pan are as the panel has
them, the pan as an angle. Balance and the two pan gains glide (pzFixed notes §3).

## §2 Lines
Every line holds 16-bit samples. The allpasses simply drop the low 8 bits. The pre-delay and the combs carry what they
drop into the next sample, which pushes the rounding noise up out of the audible tail; that sum wraps at 24 bits rather
than clipping, as does the difference in the DC blocker. All the lines are written at one frame count.

## §3 Pre-delay
Fed with the blocked input x 0.375, which is the headroom for the combs.

## §4 DC blocker
y = x - x[n-1] + 0.99951 y[n-1], 3.7 Hz. The dry side of the balance is this too, not the raw input.

## §5 Input allpasses
1463 samples at 0.7, then 939 at 0.64. Each is v = in - g d, out = d + g v, d being the line's end and v what it is given.
Sections pass their sums on unrounded. The second takes d by just under 1 instead of 1, a difference in the last bit.

## §6 Combs
| Line | Tap | Tap goes to | Tap gain | End gain |
|---|---|---|---|---|
| 5451 | 2399 | left | 0.704 | 0.451 |
| 5279 | 2639 | right | 0.620 | 0.408 |
| 4847 | 2447 | left | 0.634 | 0.437 |
| 4799 | 2399 | right | 0.634 | 0.493 |

Each side hears two combs at the end of their lines and the other two at a tap about half-way, so the sides share the
decay and differ in their echoes.

The line's end times the feedback is added to the input, goes through a one-pole lowpass, y = (1 - d) x + d y[n-1], and
back into the line with its sign turned over. For line length L the feedback is 10^(-3 (L + 2) / (4800 (n + 1))), 60 dB in
the decay time; the damping d is the High Damp setting times the comb's length over the longest's, so every comb damps
alike in time. The first comb takes the allpasses' sum unrounded, the others the rounded sample.

## §7 Output allpasses
1080 samples at 0.69 on the left, 1269 at 0.7 on the right, the same section as §5. Their output is used at 32 bits and
wraps past full scale instead of clipping.

## §8 Balance, pan and level
Each side is dry x (1 - b) + wet x b, clipped, then times 4 g, g = Level / 254 x sin (left) or cos (right) of the pan's
angle. Both gains are negative, so the dry sound comes out upside down; the combs' own turn (§6) puts the
first echoes the right way up.
