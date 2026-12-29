# prophModulators.c / .h

EG 1-4 and LFO 1-4, their laws fitted to a Prophecy.

## §1 EG times

Attack, Decay, Slope and Release (0..99) are durations along straight lines: 4 ms at 0, 100 ms at 20, 500 ms at 40, 5 s
at 70, 30 s at 99. A segment takes its whole time whatever the distance it covers. Levels (-99..+99) are fractions of
full scale. A key starts from Start; letting go starts the release from wherever the EG is.

## §2 EG curve

Every segment eases out: `level = from + (to - from)(1 - (1 - u)^2)`, u the fraction of the segment's time gone -
its slope falls in a straight line to zero at the end. Measured on attacks and on a decay.

## §2a The steps (2026-12-23)
The EG moves every 4.06 ms, as the LFOs do. A segment is
ceil(ms / 4) steps before its controls (§8), at least one: 1 at a time of 0, 13 at 50 ms, 75 at 300 ms; after n of N steps u = n / N. Where one segment meets the
next the level stands still for one step.

The note sounds with the EG at its Start level, and the first step comes about 7.5 ms later (6 to 9, by where the note fell between
steps). That one is not heard: a new note keeps the instrument busy for some 9 ms, so what arrives next is the second step (from -99 straight to 99 at an attack of two steps). With Start 0 and an Attack time of 0 there is no attack: the note sounds at the Attack Level, and the first step is the
decay's. After a key up the first step comes 1.6 ms later. Until then every envelope here ran smoothly from the moment of the note, so
short decays were 8 to 12 ms early - enough that a softly blown brass did not speak.

## §3 LFO rate

The LFO (pzLfo notes) moves every 4.06 ms. Frequency (0..199) is hertz along straight lines: 0.05 at 1, 1 at 39, 2 at 59, 5 at 99, 10
at 149, 60 at 199. Key Sync starts the wave again with the note. Mode OFF never moves: the LFO keeps the value
it had as the note began. BOTH plays as ON, as no difference was found.

## §3a Frequency modulation

Three terms are summed and clipped to -1..1: KBD TRK (an octave from key 60 at 99 is nearly full), CC#1 times its control, and the
Mod.Source times its intensity. What the sum does to the rate is in pzLfo notes §3.

## §4 Waves, pitch intensity, delay, fade and offset

All shared: pzLfo notes §1, §2 and §4.

## §7 Velocity Control Level

With control c (-99..+99) and velocity v (0..1), the whole EG is scaled, from the key going down, by
`1 - (c/99)(1 - v)` for c >= 0 (full size at the hardest key) and `1 - (|c|/99) v` for c < 0 (full size at the
softest).

## §8 Velocity Control of the times

A segment's length is counted in steps (§2a), and its controls work on the count: `N = floor(ceil(ms / 4) x V x K)`, at least 1, V
being the velocity's factor and K the key's (§8a). Measured at eight velocities, four times and five settings.

Each time's control c (-99..+99) shortens that time in proportion: `V = 1 - (|c| / 99) w`, where w = 1 - v^2 for c >= 0 (most at the
softest key, none at the hardest) and 1 - (1 - v)^2 for c < 0 (the other way round). A control of 50 is exactly one half. So at 99 the
softest key makes the segment all but instant. The Pitch EG has one Velocity Control Time for all four segments.

## §8a KBD TRK of the times

Each time's KBD TRK control k (-99..+99) scales it by the key, about C4: with x = (k / 99) (key - 60) / 12, held to -1..1, `K = 1 + 4x`
for x >= 0 and `1 + x` for x < 0. So at full tracking an octave one way empties the time, an octave the other way makes it five times
as long, and further keys change nothing more. Positive k lengthens the time
up the keyboard.
The same law serves EG 1-4, the Pitch EG (one control for all four
segments) and the Amp EG.
