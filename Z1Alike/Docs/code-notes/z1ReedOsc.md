# z1ReedOsc - notes

The Reed oscillator (OSC Set 11, OSC 1), in the instrument's fixed point and in floating point. Built 2026-12-15
for A001 "Airworks"; the fixed-point half follows the instrument's own program word for word.

## §1 The structure

A waveguide reed:

- the breath: the pressure word, smoothed toward its target by 1/128 a sample, plus noise from the oscillator's
  own generator scaled by the smoothed pressure (§2 Noise);
- the pressure difference: the wave returning from the bore plus the breath;
- a state-variable filter on that difference, tuned to the note (§2 Filter); its high-pass output, times the
  smoothed reed word and offset, sets the reed's opening `x`;
- the reed's two regions: below a threshold the opening is `x + c98 (1/2 + x/2)`; above it `1 + 16 (c9A + c99 (x - c9B))`,
  saturated;
- the output: the opening times the pressure difference, a 24-bit sample, written into ONE delay line;
- two fractional taps of that line (linear interpolation): the first returns to a scattering junction
  (coefficient c84), the second passes a one-pole low-pass and the bell's reflection (cA7) back into the junction.

The words keep the instrument's addresses (`c[0x8B]` and so on) so the code reads against the program. The
program also writes the junction's other side to a second region of the delay memory that nothing reads; that
write is left out.

## §2 The words

`v` is a dial 0..99 and `t(v) = v x 32767 / 99`, 50 being exactly 0x4000.

| Word | Law |
|---|---|
| Noise (c89) | `t(Noise Level) x 1312` - exact at 0, 25, 50, 75, 99 |
| Filter (c90) | `2 sin(pi f x tune / 48000)`, `f` the pitch with its modulation, `tune` per instrument type (§4) |
| Noise low-pass (c12) | the mixer's Noise filter word (voices notes §32), the same coefficient |
| Taps (c9E/c9F, cA1/cA2) | `k x (samples a period) + b`, whole and fraction, k and b per instrument type (§4) |

The taps were fitted per type against the reference's words at keys 48, 60 and 72 with every pitch modulation
off: exact for ten types, within 0.03 samples for types 1, 8 and 9. An earlier fit taken from programs that
moved their pitch was 1-2 % out. The noise low-pass was a straight line in the key fitted on one program; the
reference writes the mixer's own word there (A01 0x2175BD14 against our 0x2176A4E2).

## §3 Pressure and reed modulation

Pressure (c85) `= P(type) x clamp(EG x A / 99 + LFO x Li / 99 + Source x Si / 99 + Source2 x Si2 / 99, 0, 1) ^ g(type)`
(Source2 the Z1's Pressure Mod2, measured alike to Mod1, z1Params notes §37), where `A` is
the EG Intensity moved by its own modulator, `clamp(EG Int + EG Mod Int x mod, 0, 99)`, and `P(type)` and `g(type)`
the type's full pressure and its power (§10). The sum and its clamp below are the model this port started from; the
power is the Z1's (§10). Checked at EG
intensities 25, 51, 75 and 99 (exact), with the modulations at their ends, with the EG Intensity's modulator at
both ends (additive), at velocities 127, 100 and 64 (no effect of its own), and with the sum over 1 (clamped
before the scale).

Reed (c93) `= the type's word, moved toward the type's ceiling or floor by f(Reed Mod Int) x source` (§3a). Each modulator is one of
the Z1's mod sources; the Pressure EG selector is 1-4 for EG1-EG4 and 5 for the Amp EG (z1Patch notes §11).

### §3a The reed modulation's scale

`R(type)`, the reed word's move at full intensity and a full source, was the type's own on the model this port
started from, very nearly `(ceiling - reed word)` with a ceiling of 80-99 per type. The Z1's types (§10) carry their
own ends: at a full positive source the word reaches the type's `ceiling`, at a full negative one its `floor`, and in
between it moves along the straight line from the type's word, `word + |a| x (end - word)` with `a = f(Reed Mod Int)
x source`.

Taken on the Z1 (2026-12-18) on clean programs of HardSax1, HardSax2, SoftSax1, Clarinet, Flute1, Flute2 and Pan
Flute, EG2 held flat at the top as the source, Reed Mod Intensity at -99, -60, -30, 0, 30, 60 and 99, keys 48, 60
and 72. What the Z1 does:
- positive intensity adds harmonics, odd ones first on Clarinet (h3 from -14 to -5 dB under h1), at a level that
  moves 0-5 dB; HardSax1 at 99 also rises in pitch (276 Hz at key 60);
- negative intensity silences the saxes (HardSax1 from -30, SoftSax1 and HardSax2 at -99) and darkens the flutes;
  Clarinet goes silent at -30 and from -60 plays about a semitone higher (142, 286, 574 Hz at keys 48, 60, 72),
  which the loop does too when its reed word falls past the silent band.

A move proportional to `1 - word` cannot do that: a type whose word sits near the top (Clarinet, 86 in the first
fit) does not move. Each of those seven types is therefore fitted again (§10) to the sweep and its Pressure EG
takes together, with its `ceiling` and `floor`. The other ten types keep the first fit with the median of the
seven's moves: the ceiling half of the way from the word to the top (0.51), the floor 0.17 of the way from it to the
bottom (taken before Flute2's second fit, below, which would otherwise move them).

Flute2 is fitted again to its Reed Mod sweep at three pressures, Pressure EG 70, 85 and 99, intensities -99 to 99,
with INIT REED4's own takes (Noise 40, the Reed HPF at 30). On the Z1 the modulation acts against a pressure
threshold: at 99 every intensity sounds (-99 10 dB down), at 85 only -99 is silent, at 70 everything from -30 down is
silent, and at +99 all three pressures meet within 2.5 dB. Fitted at full pressure alone, the ceiling sat at the word
and the floor just under it, so ours still played at -37 to -43 dB where the Z1 was silent; fitted to all three, the
floor is 30.7 under a word of 41.8 and the ceiling 65.9, and ours falls silent where the Z1 does. The pressure's
power fitted with them, 0.78.
`f(i)` is `i / 99`, both
signs, for every intensity checked (1, 2, 5, 10 ... 98, 99) except 50, which gives exactly one half where 49 and 51 sit
on `i / 99`.

## §4 The instrument types (the model this port started from)

Superseded by §10 on 2026-12-18; kept for the laws, which §10 still uses. Each of the 13 types loaded its own words (junction, filter damping, reed offset and gain, the two regions, the
low-pass and the reflection), its own two tap laws, the filter's tuning and the full pressure. The words are the
reference's own, read with the pressure modulation off. The filter's `tune` is the ratio of the reference's c90 to
`2 sin(pi f / 48000)` at the nominal pitch, constant across keys: 0.84 (type 11) to 1.03 (type 2), so on types 6, 7,
9 and 11 the filter sits 2.5-3 semitones below the note. The full pressure is the reference's c85 with a Pressure EG
at 99 and Intensity 50, against type 10's.

## §5 The taps follow the note

The reference rewrites the taps every few milliseconds from the note's own pitch: its key, transposition and
glide. Neither the bender, the pitch LFO nor the pitch modulation source moves them; on Airworks a Pitch EG swinging
the filter word by 19 semitones left the taps where they were. They move only the filter word. On AltoSax's onset
the taps and the filter moved together by half a semitone and settled together, which a glide fits; that case is
not settled. A voice from silence starts with an empty line and its words at zero, as the reference's do.

Airworks's taps and filter both sit 0.05 semitones above the law of §4. Copying AltoSax's bytes into it a block at a
time moves that by about 0.01 per block (its LFO and EG block, its Reed block) and no single byte does it; not
traced further.

## §6 The noise

The program's noise generator: a linear congruence (x5 + 1) through a one-pole low-pass, the same as the Comb
oscillator's.

## §7 Floating point

The same structure in doubles, each stage clipped to -1..1 where the fixed point saturates. Over a second of A001's
reed it stays within 0.00024 RMS of the fixed point.

## §8 Smooth Bending

Smooth Bending moves the taps as well as the filter, by `s` semitones: the bender reaches only the filter (§5), so
Smooth Bending is what lets a Reed bend without the breath breaking. `s` is in voices notes §43. Against the
reference on AltoSax with the bender, CC#16 and aftertouch as sources, in all three directions and at Intensity 0,
1, 2, 6 and 12, the sounding pitch agrees within 0.02 semitones (0.08 at the bender's extremes).

## §9 The words land every 195 samples

The instrument writes the Reed's words (pressure, filter, taps, reed, noise) on its control tick, about every 194
samples, as it does the filter cutoff (voices notes §23), and the DSP holds each until the next. The voice does the same:
it works the words out as the note starts and then every 195 samples, and holds them between.

This decides the reed's regime, not just its timing. A fast pressure attack lands in one write, a step the DSP's own
smoothing (c86) rounds only a little, and a strongly blown type such as 10 is kicked into its full, bright oscillation.
The same attack followed every 32 samples is a ramp over 2 ms, which settles the same reed into a weak, nearly sine
oscillation 15 dB short in its upper harmonics - the "dark Airworks" that the words themselves never explained. Shown by
driving the FIXED program with the reference's own word stream (exact, 0.1 dB) and then with only the pressure replaced
by the ramp (the dark result).

## §10 The Z1's instrument types

The Z1 has 17 Reed types (HardSax1-3, SoftSax1-2, Double Reed1-2, Bassoon, Clarinet, Flute1-2, Pan Flute, Ocarina,
Shakuhachi, Harmonica1-2, Reed Synth). A Z1 program's type is a template: choosing it copies that type's physical
values into the program, and the voice plays those values; a dump written to the Z1 keeps the values already
loaded, so every program of a type carries the same ones, and one value cannot be moved apart from the type to see
what it does. Each type is therefore fitted whole, to the Z1 itself.

Takes (2026-12-18): every type chosen on the Z1 on a clean program (Wave Shape 0, effects off), keys 36, 48, 60, 72
and 84, at Pressure EG Intensity 99, 70 and 45. The fit: the junction, filter damping, reed word, the two regions'
knee, the reed filter's split and gain, the low-pass and the reflection as dials, by the laws of §4 (`kTypes`); the
bore's period over the note's and the two taps' share and offset (§5); the filter's tune; the full pressure; and
the pressure's power `g`, as the Z1's level moves far less between Intensity 99 and 70 than a straight line gives.
Fitted at keys 36, 60 and 84 and all three pressures against the harmonic shape, the pitch and the level, in the
instrument's arithmetic.

The pitch the fitted loop plays drifts from the Z1's with the key (on HardSax1 from +7 cents at key 36 to -33 at 84),
as its delays are not the Z1's; `trim` holds the cents to add at keys 36, 48, 60, 72 and 84, measured against the
Z1's takes, applied along the key to the taps and the filter together, as Smooth Bending moves them (§8). The
length alone cannot do it: above key 72 the reed's filter sets the pitch.

The fitted loop alone reaches the voice's output 24.0 dB down at every key with Wave Shape 0, where the takes'
level was set, where the fit had taken -11.8 dB (the gain on a Shape 39 program); `LEVEL`, +12.2 dB on the
oscillator's output, makes up the difference. On the Z1, Wave Shape 39 adds 15-18 dB to a Reed over Shape 0; ours adds about 12.

Ocarina does not speak on the Z1 with Wave Shape 0 (breath alone, -67 dB); it is fitted to its Shape 39 take at full
pressure, with `g` 0.75.

Where it stands (FIXED; FLOAT within 0.1 dB of level, and within 2.4 dB of harmonics on one factory program):
- the Reed Mod sweep: Clarinet within 0-5 dB from -99 to 99, its shape within 4-7 dB RMS (8-11 before the ceiling
  and floor), the saxes and Pan Flute within about 3 dB, Flute1 5-6 dB loud at 99, Flute2 1-5 dB under at Pressure EG
  70, 85 and 99 and silent where the Z1 is (at 99 and -99, -3 to +4);
- the types' Pressure EG takes, Intensity 99 and 70, within about 5 dB on most keys; at Intensity 45 the Z1 sits at
  the reed's threshold (most of the swept types are silent there) and the two disagree;
- INIT REED3 (Clarinet) -1.3 to +1.8 dB at keys 36-96, harmonics 5-9 dB under (3-13 dB quiet and up to 30 dB darker
  before); REED1 (HardSax1) -11 at key 36, -6 to +2 from 48 to 84, +5 at 96, harmonics within -0.3 to -18 (-5 to
  -20 before); REED2 (SoftSax1) +0.7 to -4.7 dB at keys 36-96, harmonics 4-6 dB under (3-9 dB quiet before its
  pressure law was fitted to the Z1's sweep from 55 to 99, below); REED4 (Flute2) -2.5 to -8.6 dB, harmonics 1-11
  under (10-44 dB quiet and silent at key 48 before Flute2's refits); the Flute2 sweeps within about 1-5 dB, silent
  where the Z1 is;
- one period at keys 48, 60 and 72 correlates 0.62, 0.81, 0.74 with the Z1's for REED1 (0.49, 0.77, 0.80 before),
  0.93, 0.96, 0.99 for REED2 (0.61, 0.99, 0.95), 0.60, 0.93, 0.98 for REED3 and 0.79, 0.97, 0.99 for REED4 (0.74,
  0.98, 0.98);
- the factory Reed programs at key 60: harmonics 5.8 dB from the Z1's on average (11.0 at the start of the
  Reed Mod work, 8.1 before SoftSax1's pressure law; the damped ones, B091, B251, B254, from 15-35 dB dark to within
  2-15), early level 3.2 dB (5.6); B181, the one on Flute2, -3.9 dB and 6 dB dark (-4.9, 13); the three SoftSax1
  programs whose reed an LFO moves (B020, B051, B179) 4.5-7.3 dB quiet early, within 2 dB late, spread 6-7 dB (14-15
  before: SoftSax1's pressure law, and their LFO wave, a triangle, read as a square);
- the levels above are a first note's; a note soon after another plays quieter on the Z1 (§11).

Each type has a level of its own (`level`, dB) since the voice's fixed high-pass came in (z1Voices notes §60,
2026-12-20). The types had been fitted without it, so their levels leant with the key - 4 to 9 dB loud at key 36
against 60-84 on all but HardSax1 - and the fit had settled a compromise; with the high-pass most sat at one offset
across keys 36-84, about 3 dB under the Z1 (DblReed1 7, ReedSynth 15, Harmonica1 4 over), which `level` takes up: the
median gap over keys 48-84 at Pressure EG 99. Every type then lands within about 1 dB at keys 36-84, except HardSax1,
still 14 dB quiet at key 36 and 3.5 loud at 84, and Ocarina, silent on the Z1 at Shape 0. DoubleReed2, silent here
before, now speaks within 2 dB. At Pressure EG 70 most types run 1-5 dB quieter than at 99 against the Z1 (Shakuhachi
10, Harmonica2 10), their pressure laws still to do. Over the factory programs at key 60 the change is small either way
(6 closer, 8 further, by 0.5 dB each on average).

SoftSax1's pressure law, refitted (2026-12-18) to a sweep of Pressure EG Intensity 55, 60, 65, 70, 75, 80, 85, 90
and 99: the Z1's level moves only 2-3 dB over that whole range at keys 60 and 72, where the first fit, a power of
1.45, fell 5 dB. Full pressure 0.355 and power 0.88 put every one of them within 1.6 dB, the harmonic shape within
2-5 dB RMS, and key 48 within 1.2 dB from 55 to 90.

## §11 A note soon after another

On the Z1 a Reed or Brass note that starts within half a second of the previous note's release - on any key, the
same one included - plays 3.3-4.5 dB quieter and 7-15 dB darker in its harmonics than the same note started from
rest; after a gap of 1.5 s or more it is the same as from rest (SoftSax1 at Pressure EG 70 and INIT BRASS1, key 48
alone, after 36, after 42, after 60, after 48, and after 36 with a 3 s gap; key 60 alone and after 48). The sound
itself has stopped within 5 ms of the release, so it is some state that is not heard. The voice here starts every
note from rest. Takes that played their keys 0.5 s apart hold the quieter note on every key after the first, and
the levels fitted to them (`LEVEL`, the Brass types' levels) lean that way: a single note of ours sits about 3 dB
under the Z1's at key 60. Not modelled yet.

## §12 The breath's smoothing, and HardSax2 refitted to the reed's dynamics (2026-12-19)

The breath's smoothing (c87, c88: `c86 = c85 c87 + c86 c88`) is a column of each type, `smooth`, the instrument's
1/128 a sample (0x00FFFFFF and 0x7F000000) for every type but HardSax2.

HardSax2 was refitted to its steady takes (Pressure EG Intensity 99, 70 and 45, keys 36-84) together with takes of
Deep Forest's reed alone at key 60 (its pitch modulations, the Sub and the Noise out): pressures held at 1-60% of full
from note-on; a square LFO stepping it from full down to 0, 10, 20, 40 and 60%; triangles at 2 and 8 Hz, with and
without the same LFO on the pitch. Both sides pass a 20 Hz high-pass before they are compared, as the Z1's outputs
are AC-coupled: the breath reaches our output as a slow step at the note's start, which the plug-in's DC blocker
removes (z1Effect §22). What the takes showed:

- held pressures sit within 1 dB of the Z1's at 10, 20, 40 and 60% on the old words already, and stepped down to
  them from full as well; the Z1 does not speak at 5% and at 7% grows over 3 s to -54 dB;
- on the old words the low keys kicked at the note's start, fell 20-25 dB and took up to a second to grow back (key
  36, Pressure 45), where the Z1 grows smoothly to its level in 0.15-0.25 s; refitted, the steady takes' score fell
  from 110 to 35, the full pressure from 2-2.5 dB quiet to within 1, with the smoothing at 0.0288 a sample and the
  filter's tune up 1.7%, which `trim` takes back (within 3 cents at keys 36-84);
- the ceiling and floor fitted again to the type's Reed Mod sweep: -60 from +4 to +7 dB loud to within 1, the rest within
  2.5; at -99 both are silent (an earlier reading of 11-15 dB under was the Z1's breath step, below 20 Hz);
- not reached by any words: at zero pressure the Z1's reed holds a tone at -50 dB for 0.4 s and then fades at about
  35 dB a second, where ours stops within 0.1 s (the same with the pressure held at zero by its clamp, so it is the
  Z1's reed and not the LFO's Offset); and an LFO on the pitch costs the Z1's reed 8 dB and swings its pitch less
  (8 Hz: +-80 cents against our +-125), where ours loses nothing.

Where the Z1's reed does not speak, against the same takes: HardSax2 and SoftSax1 at Reed Mod -99, SoftSax1 also at
Pressure 45 on key 84 (key 72 speaks) and at Reed Mod -60 on key 72; Clarinet at Pressure 45 on keys 36-72 and at
Reed Mod -30; Flute1 at Pressure 45 on every key and at Reed Mod -60 and -99; Flute2 at Pressure 45 on every key. The
threshold moves with the key, which ours does not reach for SoftSax1: ours speaks at -40 dB where the Z1 is silent. A
fit scores each note to at most 300 (a squared 17 dB) so one such note does not pull the rest.

SoftSax1, Clarinet, Flute1, Flute2 and PanFlute were refitted the same way on 2026-12-19, against their steady takes
and their Reed Mod sweep (no dynamic takes): every word but the bore's (period, split, offset), the smoothing, the
ceiling (at most 99) and the floor. Scores, mean squared dB over 10 ms envelopes and harmonics, each note capped:
SoftSax1 66 to 55, Clarinet 164 to 130, Flute1 77 to 49, Flute2 119 to 46, PanFlute 104 to 52. The trims then put
every key within 3.3 cents of the Z1 at Pressure 99; before, Flute1 played 40-54 cents flat at keys 36-72 and
Clarinet 30-95 cents sharp. Clarinet fits worst: at Pressure 45 the Z1's sits at its threshold on keys 36-72.
## §13 Pitch modulation, and what holds the reed's pitch (2026-12-19)
A static pitch offset on the Z1's HardSax2 (OSC 1 Pitch Mod1 by Velocity Soft at velocity 127, key 60) moves the note
by +9, +19, +36, +66 cents at intensity 0, 10, 20, 30, then jumps to +569 at 44 (364 Hz, not a semitone step of the
note), +681 at 60, +1724 at 80 and +2594 at 99; -21 and -123 at -20 and -44, and silence at -99. Small offsets are
resisted - the bore holds the pitch - until the reed's resonance is far enough off to pull the tone onto another of
the bore's modes. Ours follows the filter's word freely: +28, +85, +190 at 10, 20, 30, -102 and -382 at -20 and -44.
In ours the fitted bore (Period 0.36 of the note) barely constrains the pitch: moving the bore's taps with the pitch
and not the filter gives only +21/+50 cents on the 8 Hz LFO take where the Z1 swings +101/+263 and ours +86/+329. Two
refits of HardSax2 with every field free and these takes in the cost (one from the 12-19 row, one from a bore-led
start at Period 0.96) both kept a filter-led pitch; the first is now HardSax2's row (score 67 to 57 over the steady,
dynamic and offset takes, the held-pressure steps most of the gain) with its pitch trimmed, which leaves Deep Forest 253
(pitch and pressure both on LFO1) 13 dB loud late. A reed whose pitch the bore holds needs a structure change - the
bore's Period near the note and the filter's pull weaker - not another row.

## §14 The reed's speaking threshold (2026-12-20)

Below a breath pressure of about 0.3 the Z1's reed does not speak at all, and up to about 0.45 it speaks late or
quietly; ours spoke from 0.1, 20-40 dB too early. Pressure EG Intensity 10-99 on two programs with their pressure
modulation off: on HardSax2 (Deep Forest) the Z1 is silent at 10 and 20, unsteady at 30 (one take -68 dB, the next
silent) and speaking at 40; on SoftSax1 (Wind Evolves) silent to 30, and at 40 silent for the first half second and
-29 dB after. Ours played -55 dB at 10 and -42 at 20 on the first.

The clean takes of every type at 45, 70 and 99 (§10) never went below 45, where ours already fell silent with the Z1
on types 2 and 10-16 and spoke with it, within about 2 dB, on the others.

`SPEAK_LOW` (0.30) and `SPEAK_FULL` (0.45) fade the pressure word in between them along a smoothstep, so nothing
fitted at 45 and above moves. Both sweeps then land silent where the Z1 is, within 2 dB at 40 and above on HardSax2
(+3.9 before at 40), and the three SoftSax1 programs whose reed an LFO moves (B020, B051, B179), 3-6 dB quiet early
before (§10), come within 3 dB. Pressure from a modulator counts the same as from the EG: LFO 1 held at +1 through
Pressure Mod2 at 40, 60, 80 and 99 plays within 2 dB of the EG at those values.

Deep Forest itself (B253) stays 12-15 dB loud: its pressure is LFO 1, whose rate LFO 2 moves, and LFO 2 is the
Vector wave, which follows the vector position; the Z1's own two takes flutter at 8.7 and 5.4 Hz.

