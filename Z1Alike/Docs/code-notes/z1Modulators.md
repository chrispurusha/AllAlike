# z1Modulators.c / .h

EG 1-4 and LFO 1-4, their laws measured on a Z1.

## §1 EG times

Attack, Decay, Slope and Release (0..99) are durations: a step at 0 (the
Z1's amp is at full level within the first half-period of a note at Attack 0, 2026-12-17), 8 ms at 1 and about 5 ms
a step to 95 ms at 19; 120 ms at 20 and 20.48 ms a step to 1021 ms at 64; 512 ms a step to 10.24 s at 82;
1024 ms a step to 27.6 s at 99. Measured on the Z1's amp EG attack at every setting 41-90 and every fifth below
(2026-12-16), within 1% from 20 to 90; 91-99, longer than the notes, follow the last segment. Decay and Release at 70
took the same time as Attack, so the one law serves all four. A segment takes its whole time whatever the distance it covers. Levels (-99..+99) are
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
The LFO (pzLfo notes) moves every 4.096 ms. Frequency (0..199) is hertz along straight lines: about 0.02 a setting to 49, 0.05 to 69,
0.1 to 149 and 1 to 199, which is 58.6 Hz. Measured on the Z1 on vibrato at 53 settings (2026-12-16): within 0.7% from setting 8 up; 1-5,
too slow to see a whole cycle in a note, are good to about 15%. Settings 3 and 6 were read again over whole cycles (2026-12-20).
Mode OFF never moves: the LFO keeps the value it had as the note began.

## §3a Frequency modulation
The terms - KBD TRK (an octave from key 60 at 99 is nearly full), CC#1 times its control, the Mod.Source times its intensity and the second
source (§10) - are summed and clipped to -1..1. What the sum does to the rate is in pzLfo notes §3.

## §4 Waves, pitch intensity, delay, fade and offset
All shared: pzLfo notes §1, §4 and §2.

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
| Random1 (S/H) | RANDOM 4 | held a half cycle, the values wander (pzParts notes §8) |
| Random2 (Vector) | Vector (30) | a straight glide from the last draw to the next over each half cycle |
| Tri Random | TRI Random (31) | a full triangle; only its start is random, drawn at each sync |

Tri Random's peaks are all within 2% of full height and its half cycles regular to 1%, over 26 halves on four
notes; with Key Sync each note starts at another place (-0.31, -0.59, +0.62 of full scale). The draws are this engine's own, so the values
themselves differ from the Z1's. Shapes against ours (rms of the normalised
pitch over 3 s): the fixed waves 0.02-0.15, from 1.03 for the Saws and 0.86 for Exp Tri.

Fade In restarts at every note from nothing, Key Sync on or off, and at the same rate (Fade 65's swing within a
few cents of ours over 3 s, half second by half second).

## §7 Velocity Control Level

With control c (-99..+99) and velocity v (0..1), the whole EG is scaled, from the key going down, by
`1 - (c/99)(1 - v)` for c >= 0 (full size at the hardest key) and `1 - (|c|/99) v` for c < 0 (full size at the
softest). Checked at five velocities and five settings.
On the Z1 too (2026-12-20): the Amp EG on a plain sawtooth at velocity 100, control -99, -50, 0, +50, +91 and +99,
within 0.1 dB at every one, and the same at velocity 40.

## §8 Velocity Control of the times

Each time's control c (-99..+99) shortens that time in proportion: `T' = T (1 - (|c|/99) w)`, where w = 1 - v^2
for c >= 0 (most at the softest key, none at the hardest) and 1 - (1 - v)^2 for c < 0 (the other way round). So at
99 the softest key makes the segment all but instant. Measured on the instrument's pitch at fifteen velocities
for three settings (2026-12-16), on the Pitch EG and on EG 1, which behave the same; within a few per cent
except under about 40 ms, where the instrument's own update rate shows.
The Pitch EG has one Velocity Control Time for all four segments.

## §8a KBD TRK of the times

Each time's KBD TRK control k (-99..+99) scales it by the key, about C4: with x = k (key - 60), `T' = T (1 + x /
297)` for x >= 0 (at 99 a third longer for each semitone up) and `T (1 + x / 1100)` for x < 0, down to nothing.
Positive k lengthens the time up the keyboard. Measured at 25 keys for 99, 16 for +-25 and 11 at a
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
segment's time setting before it becomes a time, and the result is held to 0..99. A segment already under way
keeps its place and goes on at the new rate, so a moving source speeds or slows a long segment as it runs. A level
modulation that reads another EG as its source sees the EG's value as the note begins, not from the first sub-block on.

Checked on the Z1 (2026-12-18) through the Amp EG's attack from Velocity Medium: node time mod at -99, -50 and +25,
whole-EG time mod at -50, and attack 35 and 65 unmodulated, nine velocities each. The times to -20, -6 and -1 dB of the
plateau agree within about 20 ms below a quarter of a second and within 5% above, both signs.

The steps are floored, not truncated toward 0 (2026-12-19): -2 x 0.99 is -2 steps and +10 x 0.99 is +9. Measured on the Z1 through the Amp EG's Decay 60, Slope 67 and Release 65 under the
whole-EG Time Mod by Velocity Soft at velocity 127, intensities 0, -2, -10, -50 and +10: the times to -20 and -40 dB
agree within 4% at every one. Truncated, -2 moved a step, and Slope 67 took 0.84 s to fall 20 dB against the Z1's
0.655; Steel Drum 243 (Amp EG Time Mod -2 by Velocity Soft, Slope 67) decayed 10-13 dB slow by its first second.

## §10 The LFO's second frequency source
Each LFO's Frequency has a second Mod.Source and Mod.Intensity beside the first (§3a), summed with it and the Key Track and CC#1
terms before the clip.

## §11 MIDI Sync
With MIDI Sync on, the LFO's rate does not come from Frequency (§3) but from the host's tempo: one cycle takes
`Base x (Time + 1)` beats, Base choosing 1/4, 1/3, 1/2, 2/3, 1, 4/3, 2 or 4 of a beat for settings 0 to 7 and Time
being 0.., so the rate is the tempo in beats a second over that. The plug-in works the rate out in hertz (`syncHz`, zero
when sync is off) and the tick turns it into a phase step in place of the Frequency's; the frequency modulation of §3a does not act on a synced LFO. Everything after the step - the wave, delay, fade, offset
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
