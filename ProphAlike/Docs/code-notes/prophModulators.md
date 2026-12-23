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
its slope falls in a straight line to zero at the end. Measured on attacks and on a decay.

## §2a The steps (2026-12-23)
Read off the word an EG alone moves, tick by tick, for six settings. The EG moves every 195 samples (4.06 ms), as the LFOs do. A segment is
ceil(ms / 4) steps before its controls (§8), at least one: 1 at a time of 0, 13 at 50 ms, 75 at 300 ms; after n of N steps u = n / N. Where one segment meets the
next the level stands still for one step.

The note sounds with the EG at its Start level, and the first step comes about 7.5 ms later (6 to 9, by where the note fell between
steps). That one is not heard: the instrument is busy with the new note and writes no control word of the oscillators, the filters or
the amps for some 9 ms after the first, so what arrives next is the second step (from -99 straight to 99 at an attack of two steps). With Start 0 and an Attack time of 0 there is no attack: the note sounds at the Attack Level, and the first step is the
decay's. After a key up the first step comes 1.6 ms later. Until then every envelope here ran smoothly from the moment of the note, so
short decays were 8 to 12 ms early - enough that a softly blown brass did not speak.

## §3 LFO rate

A 16-bit phase steps every 195 samples (48 kHz), 246.15 times a second, by the Frequency's (0..199) table entry:
`Hz = entry x 246.15 / 65536`, from 0 at 0 to 59 Hz at 199. Checked at eleven settings from 0.27 Hz to 59 Hz.
Each tick keeps the phase it had, adds the step and moves a sum of exactly 0x8000 on to 0x8001, then works out the
wave (§4) - the wave is the instrument's tick by tick, not interpolated. Key Sync on starts the phase at 0 with the
tick before marked 0x8000, and that first tick holds the phase at 0. Mode OFF never ticks: the LFO keeps the value it
worked out as the note began (0 for SIN and TRI, full scale for SQR; 0 with a positive Fade In). BOTH plays as ON
(no difference found on the reference).

## §3a Frequency modulation

The three terms are summed in the instrument's words (-0x7FFF..0x7FFF) and clipped:
Frequency KBD TRK `trunc((note - 60) x 27.576) x KBD TRK` (one octave at 99 is nearly full scale), CC#1 x
CC#1 Control, and the Mod.Source x Mod.Intensity, each intensity as §6's word. With that sum m, a positive m moves
the step towards `min(8 x step, the step at 199)` (a step of 0 counts as 1), `step + (target - step) m`, and a
negative m scales it, `step (1 + m)`, both truncated as the instrument's 16-bit product. Checked on the reference at
KBD TRK +99 (keys 72 and 48), -60, +40 (key 84) and CC#1 Control +99 at CC#1 127 and 64.

## §4 Waves

Each wave is the instrument's own, in its 16-bit words, from the signed phase x:
- SIN 0/180, COS 0/180: a quarter-sine table `floor(32767 sin(i pi / 512))`, i 0..256, read at x >> 6 and
  interpolated over the low 6 bits; TRI 0/90/180/270: `2x` folded at full scale; SAW UP 0 is x itself (rising from
  the centre, wrapping at half a cycle), SAW UP 180 is x + 0x8000, SAW DN the negations; SQR 0/180 full scale by sign.
- Step TRI quantises the triangle at -2/3, 0, 2/3 to -1, -1/3, 1/3, 1; Step SAW the saw at -1/2, 0, 1/2 to the same
  levels; Step TRI4 the triangle at -1/2, 1/2 to -1, 0, 1; Step SAW6 the saw in sixths to -1, -0.6, -0.2, 0.2, 0.6, 1.
- Growl: `1 - ((1 - cos) / 2)^2 x 2` from the COS wave, squared in 16 bits. Gtr Vibrato: a 256-step table (a hump
  from -1 up to 1 and back) interpolated over the phase's low byte. Exp Saw Up/Down: the rising/falling saw cubed,
  as 0..1, then back to -1..1; Exp TRI: the triangle's size doubled, cubed, halved, signed; Str Vibrato: TRI 270
  cubed as 0..1.
- RANDOM: a 16-bit shift register stepped one bit per draw - the new top bit is the parity of bits 15, 11, 8 and 2.
  RANDOM 1 draws as the phase rises through 0 and RANDOM 2 at both zero crossings; both scale the triangle by the
  register / 2 (0..1). RANDOM 3 is a square whose height is the register x 2 (signed), drawn once a cycle. RANDOM 4
  holds the register itself, drawn twice a cycle (a draw shifts the last value right, so values halve between new
  top bits). RANDOM 5 (once a cycle) and 6 (twice) bend the triangle: its peak falls at
  `(r >> 2) + (r >> 3) + 0x3FFF` of the half cycle instead of the middle.
The register is never cleared, on the instrument it starts with whatever the memory held at switch-on; here it is
seeded once per voice. Checked on the reference with its memory seeded the same way: the shift and feedback law held on
59 of 59 and 46 of 46 draws, and waves 0-29 have a median error of 0.0001 of full scale. (With its memory left at
zero the reference's register stays at 0 and every RANDOM wave is silent or a plain triangle - not the instrument.)

## §5 Pitch modulation intensity

An intensity -99..+99 moves pitch by the instrument's table in 1/256 semitones: 1/32 semitone a step at first,
0.75 at 15, 1.75 at 25, 3 at 35, 5.75 at 50, 12 at 75 and 24 (two octaves) at 99. Checked at 30 intensities.

## §6 Delay, fade, offset

An intensity's word: `trunc(v x 32767 / 99)`, with +-50 exactly +-16384. Delay counts `word x 7500 / 32768` ticks
(0.31 s at 1, 0.92 s at 3, 2.46 s at 8, 30.5 s at 99); while it runs the LFO does not tick at all and holds the value
it worked out as the note began, then starts from there (phase 0 with Key Sync). Fade In (+) starts the fade level at
0 and adds the instrument's per-tick step for its size each tick after the Delay (32767/5n-ish to 50, 1 s at 50; a
second run from 51, 0.6 s, to 99, 5.1 s - 51 really is faster than 50); Fade out (-) runs at full level through the
Delay and then takes the same steps down (starting at 0x7FFE, since a level at 0x7FFF never moves). Offset
makes room for itself: `wave x (1 - |o|) + o`, clipped, then x the fade level. Checked on the reference at Delay 1, 3,
8, 30, Fade In 10, 50, 51, 70, -30 after Delay 3, and Offset 50, -99, 30.

## §7 Velocity Control Level

With control c (-99..+99) and velocity v (0..1), the whole EG is scaled, from the key going down, by
`1 - (c/99)(1 - v)` for c >= 0 (full size at the hardest key) and `1 - (|c|/99) v` for c < 0 (full size at the
softest). Checked at five velocities and five settings.

## §8 Velocity Control of the times

A segment's length is counted in steps (§2a), and its controls work on the count: `N = floor(ceil(ms / 4) x V x K)`, at least 1, V
being the velocity's factor and K the key's (§8a). Read off the steps themselves at eight velocities, four times and five settings
(2026-12-23); all but one of some sixty agree to the step.

Each time's control c (-99..+99) shortens that time in proportion: `V = 1 - (|c| / 99) w`, where w = 1 - v^2 for c >= 0 (most at the
softest key, none at the hardest) and 1 - (1 - v)^2 for c < 0 (the other way round). A control of 50 is exactly one half. So at 99 the
softest key makes the segment all but instant. The Pitch EG has one Velocity Control Time for all four segments.

## §8a KBD TRK of the times

Each time's KBD TRK control k (-99..+99) scales it by the key, about C4: with x = (k / 99) (key - 60) / 12, held to -1..1, `K = 1 + 4x`
for x >= 0 and `1 + x` for x < 0. So at full tracking an octave one way empties the time, an octave the other way makes it five times
as long, and further keys change nothing more (2026-12-23; before that the long side went on growing). Positive k lengthens the time
up the keyboard.
that is off by about 0.05 T near x = -900. The same law serves EG 1-4, the Pitch EG (one control for all four
segments) and the Amp EG.
