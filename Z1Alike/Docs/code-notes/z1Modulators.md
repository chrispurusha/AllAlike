# z1Modulators.c / .h

EG 1-4 and LFO 1-4, the instrument's modulators. Their numbers are the instrument's own; what is measured rather
than known is said so.

## §1 EG times

Attack, Decay, Slope and Release (0..99) are durations in milliseconds from the instrument's table: a step at 0 (the
Z1's amp is at full level within the first half-period of a note at Attack 0, 2026-12-17), 8 ms at 1 and about 5 ms
a step to 95 ms at 19; 120 ms at 20 and 20.48 ms a step to 1021 ms at 64; 512 ms a step to 10.24 s at 82;
1024 ms a step to 27.6 s at 99. Measured on the Z1's amp EG attack at every setting 41-90 and every fifth below
(2026-12-16), within 1% from 20 to 90; 91-99, longer than the notes, follow the last segment. Decay and Release at 70
took the same time as Attack, so the one table serves all four. A segment takes its whole time whatever the distance it covers. Levels (-99..+99) are
fractions of full scale, linear. A key starts from Start; letting go starts the release from wherever the EG is.
Checked on OSC 2's pitch at Attack 10-80, at a half-size and at a negative-going attack.

## §2 EG curve

Every segment eases out: `level = from + (to - from)(1 - (1 - u)^2)`, u the fraction of the segment's time gone -
its slope falls in a straight line to zero at the end. Measured on attacks and on a decay. The instrument updates
its EGs about every 4 ms; here they move every 32 samples.

Not here yet: the time key tracking, the velocity controls of level and times.

## §2a A segment of time 0 (2026-12-19)
A segment whose time is 0 jumps to its end level and holds it for one of the instrument's EG ticks, 4.096 ms, before
the next begins. On the Z1 an Amp EG of Attack 0 to 99, Decay 0 to Break 0 and Sustain 0 plays a click of 4-5 ms at
the full saw's level (three notes alike); before this the engine ran both segments within one step and played nothing.
Decay 3 to 0 (about 18 ms) matched already and still does.
Ring Hi Hat (B111; Attack 0, Decay 0 to Break 50, Slope 3) came from 12-16 dB under the Z1's click to within 4 dB.

## §3 LFO rate

A 16-bit phase steps every 4.096 ms, 244.14 times a second, by the Frequency's (0..199) table entry:
`Hz = entry x 244.14 / 65536`, from 0 at 0 to 58.6 Hz at 199. The entries rise about 5.26 a setting to 49, 13.15 to
69, 26.2 to 149 and 262 to 199. Measured on the Z1 on vibrato at 53 settings (2026-12-16): within 0.7% from setting 8
up; 1-5, too slow to see a whole cycle in a note, were fitted to part of one and are good to about 15%. The 150-199
entries, and 99-149, are the ones this engine had from the start; the Z1's lower settings run slower, and its tick
0.8% slower, than those first values.
Settings 3 and 6 were read again over whole cycles (2026-12-20, a TRI LFO through a sine's pitch for 8 s, the note
5.5 s after the program): 6 is step 36 (0.1341 Hz, a triangle fitted to 0.1 cent rms), 3 is step 20 (its one turn
in 8 s read at 6's depth), each one more than before.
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

## §4a The Z1's waves (2026-12-18)
The Z1 offers 18 waves; a program's number is turned into one of the waves above on loading (value map 18 in
`plugin/z1ProgramMap.inc`). Taken on the Z1 through pitch, every wave with Key Sync by Voice and four by Timbre (the
same starts), each set against ours:

| Z1 | here | |
|---|---|---|
| Triangle '0, '90, Sine, Square | TRI 0, TRI 90, SIN 0, SQR 0 | start at 0 rising, the top, 0 rising, the top |
| Saw Up '0 / '180 | SAW UP 180 / SAW UP 0 | '0 rises from the bottom; the Saw Downs likewise from the top |
| Step Tri 4/6, Step Saw 4/6, Exp Saw Up/Down | Step TRI4, Step TRI, Step SAW, Step SAW6, Exp SAW UP/DN | |
| Exp Tri | Str Vibrato (29) | one-sided: low, a sharp peak, low again |
| Random1 (S/H) | RANDOM 4 | held a half cycle, each value the last shifted one bit (four draws in a row to 0.02) |
| Random2 (Vector) | Vector (30) | a straight glide from the last draw to the next over each half cycle |
| Tri Random | TRI Random (31) | a full triangle; only its start is random, drawn at each sync |

Tri Random's peaks are all within 2% of full height and its half cycles regular to 1%, over 26 halves on four
notes; with Key Sync each note starts at another place (-0.31, -0.59, +0.62 of full scale). Its start is an LCG on
the register, so the RANDOM waves' draws are not disturbed. The S/H's and Vector's laws hold; their register's
seed is the voice's, not the Z1's, so the values themselves differ. Shapes against ours (rms of the normalised
pitch over 3 s): the fixed waves 0.02-0.15, from 1.03 for the Saws and 0.86 for Exp Tri.

Fade In restarts at every note from nothing, Key Sync on or off, and at the same rate (Fade 65's swing within a
few cents of ours over 3 s, half second by half second).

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
On the Z1 too (2026-12-20): the Amp EG on a plain sawtooth at velocity 100, control -99, -50, 0, +50, +91 and +99,
within 0.1 dB at every one, and the same at velocity 40.

## §8 Velocity Control of the times

Each time's control c (-99..+99) shortens that time in proportion: `T' = T (1 - (|c|/99) w)`, where w = 1 - v^2
for c >= 0 (most at the softest key, none at the hardest) and 1 - (1 - v)^2 for c < 0 (the other way round). So at
99 the softest key makes the segment all but instant. Read off the instrument's pitch words at fifteen velocities
for three settings (2026-12-16), on the Pitch EG and on EG 1, which behave the same; within a few per cent
except under about 40 ms, where the instrument's own update rate shows. (The first version moved the setting
down the time table by 0.13 |c| w steps; that agrees near the middle of the table and fails at large shifts.)
The Pitch EG has one Velocity Control Time for all four segments.

## §8a KBD TRK of the times

Each time's KBD TRK control k (-99..+99) scales it by the key, about C4: with x = k (key - 60), `T' = T (1 + x /
297)` for x >= 0 (at 99 a third longer for each semitone up) and `T (1 + x / 1100)` for x < 0, down to nothing.
Positive k lengthens the time up the keyboard. Read off the pitch words at 25 keys for 99, 16 for +-25 and 11 at a
second time (2026-12-16); the times scale with T, so the law is a ratio. The negative side is a straight-line fit
that is off by about 0.05 T near x = -900. The same law serves EG 1-4, the Pitch EG (one control for all four
segments) and the Amp EG.

## §9 Modulating the EG: Level Mod, Time Mod and the segments' own
A route is a mod source number and an intensity, -99..99 (`tZ1Route`); source 0 is off, so an unrouted EG is untouched.
An EG has three kinds, each read as a source in -1..1 and refreshed every sub-block (`z1_mod_eg_modulate()`).
Level Mod: with i the intensity over 99 and s the source, the EG's level is multiplied by 1 plus `i s - max(0, i)`,
never below 0. A positive intensity therefore only takes level away, the full amount at a source of 0 and none at a source of
full scale; a negative intensity takes it away as the source rises. Time Mod and each segment's own (Attack, Decay,
Slope, Release, from a single node source) are in dial steps: intensity times source, scaled by 0.99, is added to the
segment's time setting before the time table is read, and the result is held to 0..99. A segment already under way
keeps its place and goes on at the new rate, so a moving source speeds or slows a long segment as it runs. A level
modulation that reads another EG as its source sees the EG's value as the note begins, not from the first sub-block on.

Checked on the Z1 (2026-12-18) through the Amp EG's attack from Velocity Medium: node time mod at -99, -50 and +25,
whole-EG time mod at -50, and attack 35 and 65 unmodulated, nine velocities each. The times to -20, -6 and -1 dB of the
plateau agree within about 20 ms below a quarter of a second and within 5% above, both signs.

The steps are floored, not truncated toward 0 (2026-12-19): -2 x 0.99 is -2 steps and +10 x 0.99 is +9, as a shifted
two's-complement word gives. Measured on the Z1 through the Amp EG's Decay 60, Slope 67 and Release 65 under the
whole-EG Time Mod by Velocity Soft at velocity 127, intensities 0, -2, -10, -50 and +10: the times to -20 and -40 dB
agree within 4% at every one. Truncated, -2 moved a step, and Slope 67 took 0.84 s to fall 20 dB against the Z1's
0.655; Steel Drum 243 (Amp EG Time Mod -2 by Velocity Soft, Slope 67) decayed 10-13 dB slow by its first second.

## §10 The LFO's second frequency source
Each LFO's Frequency has a second Mod.Source and Mod.Intensity beside the first (§3a), summed with it and the Key Track and CC#1
terms before the clip to -0x7FFF..0x7FFF. It is the same arithmetic: the source in the instrument's words times the
intensity's word, halved by the 16-bit product.

## §11 MIDI Sync
With MIDI Sync on, the LFO's rate does not come from Frequency (§3) but from the host's tempo: one cycle takes
`Base x (Time + 1)` beats, Base choosing 1/4, 1/3, 1/2, 2/3, 1, 4/3, 2 or 4 of a beat for settings 0 to 7 and Time
being 0.., so the rate is the tempo in beats a second over that. The plug-in works the rate out in hertz (`syncHz`, zero
when sync is off) and the tick turns it into a phase step, `Hz x 4.096 ms x 65536`, in place of the table's
step; the frequency modulation of §3a does not act on a synced LFO. Everything after the step - the wave, delay, fade, offset
- is as for a free-running one. Nothing restarts a synced LFO but its Key Sync: not a program arriving, not a MIDI Start
(z1Voices notes §58).

## §12 Key Sync
An LFO's Key Sync is Off, by Timbre or by Voice. `z1_mod_lfo_start()` restarts the wave only for by Voice;
`z1_mod_lfo_sync()` restarts it for the caller, which handles by Timbre across the voices (z1Voices §58). The delay
and fade start again with every note whatever the setting.

Where a synced wave starts was checked on the Z1 (2026-12-20): LFO 1 by Voice at Frequency 0, so it holds its first
value, read through a sine's pitch at a fixed intensity, for each of the 18 waves a program can choose. The 15 that
draw nothing start where the Z1's do, to 0.4 cents in 237. TRI Random and RANDOM 4 draw a new value with every note on
the Z1 as here, and Vector follows the vector position.
