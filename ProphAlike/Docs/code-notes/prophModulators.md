# prophModulators.c / .h

EG 1-4 and LFO 1-4, the instrument's modulators. Their numbers are the instrument's own; what is measured rather
than known is said so.

## §1 EG times

Attack, Decay, Slope and Release (0..99) are durations in milliseconds from the instrument's table: 4 ms at 0,
about 5 ms a step to 100 ms at 20, then 20 ms a step to 500 ms at 40, 150 ms a step to 5 s at 70, and about 862 ms
a step to 30 s at 99. A segment takes its whole time whatever the distance it covers. Levels (-99..+99) are
fractions of full scale, linear. A key starts from Start; letting go starts the release from wherever the EG is.
Checked on OSC 2's pitch at Attack 10-80, at a half-size and at a negative-going attack.

## §2 EG curve

Every segment eases out: `level = from + (to - from)(1 - (1 - u)^2)`, u the fraction of the segment's time gone -
its slope falls in a straight line to zero at the end. Measured on attacks and on a decay. The instrument updates
its EGs about every 4 ms; here they move every 32 samples.

Not here yet: the time key tracking, the velocity controls of level and times.

## §3 LFO rate

A 16-bit phase steps every 195 samples (48 kHz), 246.15 times a second, by the Frequency's (0..199) table entry:
`Hz = entry x 246.15 / 65536`, from 0 at 0 to 59 Hz at 199. Checked at eleven settings from 0.27 Hz to 59 Hz.
Key Sync on starts the phase at 0 with each note. Mode OFF gives no output; BOTH is not known yet and plays as ON.

## §4 Waves

At phase p (0..1): SIN/COS 0 and 180, TRI 0/90/180/270 and SQR 0/180 as named; SAW UP 0 rises from the centre and
wraps at half a cycle, SAW UP 180 from the bottom (and SAW DN the inverses). The steps hold for whole fractions of a
cycle: Step TRI sixths at 1/3, 1, 1/3, -1/3, -1, -1/3; Step SAW quarters at 1/3, 1, -1, -1/3; Step TRI4 quarters
centred on the cycle's quarters at 0, 1, 0, -1; Step SAW6 sixths at 0.2, 0.6, 1, -1, -0.6, -0.2. Growl, Gtr
Vibrato, Str Vibrato and the three Exp waves are 64-point tables measured off the instrument, interpolated - close,
not exact. The RANDOM waves here hold a new random value each cycle; the instrument's are not measured yet.

## §5 Pitch modulation intensity

An intensity -99..+99 moves pitch by the instrument's table in 1/256 semitones: 1/32 semitone a step at first,
0.75 at 15, 1.75 at 25, 3 at 35, 5.75 at 50, 12 at 75 and 24 (two octaves) at 99. Checked at 30 intensities.

## §6 Delay and fade

Delay holds the LFO silent for the EG time of its value; Fade In (+) or out (-) takes the EG time of its size.
Assumed, not measured. Offset adds its fraction of full scale (also assumed). Frequency modulation, key tracking and
amplitude modulation are not here yet.

## §7 Velocity Control Level

With control c (-99..+99) and velocity v (0..1), the whole EG is scaled, from the key going down, by
`1 - (c/99)(1 - v)` for c >= 0 (full size at the hardest key) and `1 - (|c|/99) v` for c < 0 (full size at the
softest). Checked at five velocities and five settings.

## §8 Velocity Control of the times

Each time's control c (-99..+99) moves that time's setting down by `0.13 |c| w` steps of the time table, read
between steps, where w = 1 - v^2 for c >= 0 (most at the softest key, none at the hardest) and 1 - (1 - v)^2 for
c < 0 (the other way round). Fitted on a decay at three velocities and five settings; it predicts program A000's
EG 1 decay within about 2%. The very largest settings at the extreme velocity were not resolved.
