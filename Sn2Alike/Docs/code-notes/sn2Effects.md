# sn2Effects.c - notes

In fixed point throughout (2026-12-22). Every
effect alone, every order, and the effect settings of all 1424 programs of the owner's backup, compared with the
instrument's arithmetic: the median program is within 0.01 dB in every octave from 60 Hz up, the sample-by-sample
remainder at -59 dB. A sweep left free-running is the one thing that need not line up.

## 1. Scale and rates

Everything runs at 39062.5 Hz. Inside, full scale is 1 and every stage limits there; the ceiling outside is 0.97665, which is
also the bypassed signal's. Sweeps, ramps and smoothed gains move once every 16 samples: a delay length and a pan gain go
in a straight line to the next step, a mix gain (§8) a quarter of the way. The first stages' gains (distortion, EQ, comb
boost) are ramped here too, so that a turning dial does not step; that is ours.

## 2. Distortion

`g = 1 - (1 - level)^2`, `y = x / (1 - g + g |x|)`: straight at Level 0, a square wave at 127. Out goes
`2 output (1 - g comp 15/16)`, so Output 64 is unity and Comp takes level away as the drive rises. The Curve byte does
nothing on the instrument, and is not a control here. Wheel adds to Level, all of it at either end.

## 3. EQ

After the distortion, still in mono: two one-pole filters (coefficients 0.0403 and 0.3223: 256 Hz and 2.4 kHz).
`out = x + low (1 + 2b) + 2t high`, where b and t run to -1 below the middle and to +1/2 and +1 above it, halved the other
way round, so a cut empties the shelf and a boost is gentler for Bass than for Treble. At Bass 64 the low shelf already adds
6 dB: that is the instrument's flat.

## 4. Comb

Always in line, after the EQ: one feedback comb a side, `y = x + boost z`, 152 samples long (254 Hz) at Frequency 64 and
from 2 to 304 over the dial. A negative Boost puts the peaks between. Spread below 64 turns the right side's sign over; above
64 it is heard nowhere. The sweep is a triangle of `(depth - 64)^2`, the right side reversed below 64. Boost 64 is off, and
costs nothing.

Once neither side of it is heard it stops, and its line is emptied: the next time it would otherwise begin with what it stopped on (2027-01-02).

## 5. Chorus

Two delay lines (left and right in), two taps on each, four sweeps:

| Type | Taps heard | Sweeps |
|---|---|---|
| Quad | all four, each on both sides, near and far | first pair half a cycle over the second, at rates 255 and 216 |
| Chorus / flanger | the first line's | half a cycle apart |
| Phaser | §5b | half a cycle apart |
| Ensemble | all four, reach halved | four rates (255, 116, 196, 151), free |
| Rotary | §5a | Width sets the angle between the two sides |

Depth in samples is a whole number; the middle is 8 samples clear of the write, or at Delay. Speed's square is followed by
a one-pole smoother whose pace is Inertia. Wave bends the triangle by one or two passes of `u + k (u - u^2)`. Width sets how much of each tap
reaches the far side. In the Wheel To Speed 2 mode the wheel past the Wheel dial picks Speed 2 (a rotor changing speed) and leaves Send alone.

### 5a. Rotary

The mono sum is split at about 800 Hz: the top to a line of its own (the horn, a quick rotor), the rest to the other (the
drum, slower to change). Each tap also passes a one-pole filter that opens and closes with its sweep.

### 5b. Phaser

Each side is three passes of a two-pole allpass whose double pole moves with the sweep; feedback goes round one sample late.
Depth and Delay set the sweep's width and middle, not a time.

## 6. Reverb

Mono in, a different network for each type, all lines end to end in one ring:

- The four gated types: six five-tap clusters in series, each a set of equally spaced taps, then two allpasses a side. No feedback, so the tail ends.
- The others: four allpasses, a cluster, a second cluster whose taps are also the early reflections (two for the left, three
  for the right), then a tank a side: two allpasses, a delay, a damping one-pole. Rooms and chambers feed each tank from the other,
  Medium and Large 1 from their own; the plates average the two on the way out.

Lengths scale with Decay by each type's own amount and are whole samples.

### 6a. Decay

Decay sets the tank's feedback, and through its square root the allpasses' feedback too (0.35 to 0.6), so a short decay is
also a thinner one.

## 7. Delay

Mono, from the left of what is sent to it. 6.592 ms per step of Time. The feedback always reads the full time; each side reads its share by
Ratio, and Width lets each side into the other. Lengths are whole samples. Longest 838 ms, so a long Sync at a slow tempo stops there.

### 7a. A turned Time

The length glides over about 40 ms and then stands on its whole sample (owner's choice, 2026-11).

## 8. Order

Each effect hears the voices and the other two, and each is heard, by a table of 19 orders. What an effect passes on is what
its own Send left over: send `s` gives `s` to the effect and `1 - s` to the next. Morph goes from side by side (0, whatever the
order) to in series (127), which is why the orders measured on the instrument with programs at Morph 0 all sounded alike. The sums over every way through
are worked out once, and each effect takes what the others gave the sample before. No gain passes 1.

## 9. Pan

A sine and cosine pair moves each side by the type's two amounts: Autopan opposite, Tremolo together, L - R and R - L a
quarter apart, the seven mixtures in between, and the last the left side alone. Speed 40 is 2.5 Hz, by its square. Dry is part of the same gain, so with Pan
Effects on the wet signal goes down with Dry, and Dry 0 is silence, as on the instrument.

## 10. What is not run

An effect whose input and output have been under -120 dB for longer than its ring is skipped until something reaches it. On the owner's Mac all
three together cost half of what the last version did, and none of them a sixth.

## Not built

Comb Sync (no program uses it). The instrument's tempo is not known to these sweeps: Pan and Chorus Sync take one cycle to the named length.
