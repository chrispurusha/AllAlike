# z1BowedOsc.c

The Bowed String model (OSC 1 Type 12), built 2026-12-18 as a bowed-string waveguide and fitted to the Z1 itself:
one control changed at a time from a plain program (OSC 1 Bowed alone into Filter 1 wide open, the Amp EG and the
bow's speed and pressure on the Amp EG, which steps straight to its sustain), keys 48, 60 and 72 at velocity 100,
compared by level, by the share of the sound in each octave of harmonics, and by waveform. The fit and what it
leaves are in §11.

## §1 A string bowed between two delay lines

The string is two delay lines that meet at the bow: one from the bow to the bridge and back, one from the bow to the
nut and back, each holding the velocity wave that travels along that part (Smith's bowed-string waveguide). Their
lengths together are the note's period. A wave returning from the bridge passes the bridge's low-pass (Damping) and
the dispersion's allpasses, and both ends turn it over and scale it (Reflection, §6). At the bow the two returning
waves meet the bow's own speed; the difference is the slip, and the friction curve (§4) says how much of it the bow
passes into both lines. So the bow either drags the string with it (it sticks) or lets it slide back (it slips),
and a held bow settles into the stick-slip cycle of a bowed string.

Each half is a ring of 8192 words, so a period of up to 8192 samples fits (6 Hz at 48 kHz). The model runs at the
host's rate in both modes, as the other physical models do; its words follow the host's block (§2).

## §2 The words

Once a block the settings and their modulators become the words the sample loop uses: the bow's speed, the friction
curve's slope, each half's length (a whole number of samples and a Q30 fraction, read between two samples), the ends'
reflections, the low-pass and allpass coefficients and the output's high-pass. The modulators are each a 15-bit
signed value, full at 32767, as for the other models; a Z1 source list is turned into the engine's numbering by
`z1_engine_source()`, and the Speed EG and Pressure EG lists (EG1-4, Amp EG) start at EG1.

A voice from silence starts with a still string; a voice bowed again while it sounds keeps its string, as the Pluck
does.

## §3 Bow speed

The speed is the sum of the Speed EG times its intensity and the two modulators times theirs, -1 to 1, and the bow's
speed is `SPEED_TOP` times that sum to the power `SPEED_POWER`, its sign kept. The bow reaches a new speed through a
one-pole of `GLIDE_MS` (10 ms), so a block's step is not a click.

The attack - from where the note is first heard to half the held level - is then a median 85 ms at key 48, 50 ms at
60 and 20 ms at 72 (with the output's two poles, §7; one pole gave 45/45/20), against the Z1's 80, 35 and 25 ms
over every sounding sweep take; single takes spread from 5 to 370 ms. Most of the
Z1's spread is the string finding its way of vibrating, not the bow gathering speed: a slower glide (40 ms, 120 ms)
lengthened ours at every key and fitted the held sound worse. Nor is it the pressure building up: a pressure that
follows its setting through a one-pole of 60-400 ms slowed keys 60 and 72 as much as 48 (80-125 ms where the Z1
takes 35 and 25) and worsened the fit from 3.5 to 4.3-4.9 dB, so neither glide is lengthened.

With Bow Differential on the bow moves by how fast the sum changes, not by the sum: its change a second, smoothed by
a one-pole of `DIFF_MS` (10 ms), times `DIFF_SCALE` (0.0039), to the power `DIFF_POWER` (0.3), no more than
`DIFF_LIMIT` (0.6), its sign kept, and the same law after. A held EG then leaves the bow still - the Z1 is silent with
Differential on and the speed on the Amp EG, which steps to its sustain - and a moving modulator scrubs it: A010
Aliens Chitchat and B124 put LFO 1 on the speed with Differential on. The smoothing matters because the engine's LFOs
reach a block as steps a few blocks apart: unsmoothed, each step was one block at full speed and nothing between, a
train of kicks.

The law is measured on the Z1 (2026-12-18) from the Bowed base program with the Speed EG at 0, Differential on and
LFO 1 alone on the speed, keys 48/60/72. With a rising saw the speed's change is steady between wraps, so the level
reads the law directly: at 0.6 Hz depth 55 (about 0.7 of the sum a second) the bow plays like Bow Speed 15-20, and
like it still at 1.2-3.2 a second; at 5.5-5.8 (5 Hz, or 2.9 Hz at depth 99) like 30-50, and no louder at 11.8
(10.7 Hz). So the speed grows as the change's cube root, not in proportion: a fast LFO cannot overdrive the bow,
where the earlier proportional law (0.2 of the change, up to full speed) left the fast saws 18-27 dB quiet and A010's
and B124's bow mostly sliding. Each wrap shows on the Z1 as a dip of 40-60 ms, the bow turned back for a moment,
which the ceiling gives too. Differential acts on the speed only: with only a pressure LFO and the speed held,
the Z1 is silent.

A010's and B124's LFO 1 is RANDOM 2, a triangle whose height is drawn afresh at each crossing from the LFO's shift
register, so a take of them holds one run of heights: ours and the Z1's are not the same run, and the register's
next value is often about half the last, so a run can fade for a second. Over the rising-saw takes the law fits
within 3.3 dB rms (it was 14.4), over the RANDOM 2 takes 5.1 (10.4), and over A010's and B124's simplified versions
at key 60 5.6 (10.4).

Below `DIFF_KNEE` (0.3 of the sum a second) the speed falls in proportion to the change instead of as its cube
root, so a Speed EG easing into its sustain lets the bow go quiet, as on the Z1: with B124's LFO 1 at Freq 0 the Z1
sounds through the Speed EG's attack and fades to -41 to -46 dB by 1.5 s. Over four start takes (B124 with LFO 1
still, and with a rising saw in place of RANDOM 2, keys 48/60/72) the knee brings the error from 12.6 to 8.1 dB rms;
the other groups move by 0.2 dB.

Where A010's and B124's quiet first 0.35 s comes from (2026-12-18). Not the bow's attack: with the speed on the EG
and Differential off both start on time or loud (A010 +7, B124 0 dB early), and at Pressure 99 ours reaches the
Z1's level by 40 ms. Not RANDOM 2's first segment alone: with a rising saw in its place, B124 is still 5 dB quiet
early at key 60. What is left is the Differential's start: the Z1's saw take is loudest in its first 30 ms (-22,
-17 dB) where ours builds over 70 ms, and each turn of the LFO's speed stops our bow for a moment. Part of the gap is
how it is measured: a Z1 take is timed from where the note is heard and ours from the key, so a slow start counts
twice; timed alike, A010 is 3-4 dB nearer. A one-sample push on the string at the key moved A010 and B124 under 0.5 dB
and made a still Differential bow ring (-51 dB where the Z1 is silent), so the string starts at rest.

The Z1's level against Bow Speed (Pressure 50, Rosin 50, key 48/60/72): 5 -59/-52/-53 dB, 10 -43/-38/-36, 20
-32/-33/-32, 30 -25/-27/-24, 40 -25/-26/-30, 50 -24/-28/-26, and silence at 60 and 99. Too fast a bow for the
pressure cannot catch the string at all and slides; too slow a bow still starts it, only quietly (§6).

## §4 Friction: Pressure and Rosin

The bow passes the slip times `min(1, (|slip x slope + offset| + knee)^-4)`: all of it while the slip is small (the
bow sticks), less and less beyond (it slides). Pressure is the Pressure EG times its intensity plus the Pressure
modulator times its, 0 to 1. The slope falls from `SLOPE_HIGH` at no pressure to `SLOPE_LOW` at full, as (1 - pressure)
to the power `SLOPE_POWER`, times a scale from `ROSIN_LOW` at no rosin to `ROSIN_HIGH` at full.

**When the bow slips (2026-12-29).** The string follows the bow (`follow`, `FOLLOW_MS`). If the bow gets ahead of it by more than
`bow_limit()` it slips, the slope `LOOSE`, until its speed is back under the limit; else the
string catches (`CATCH`) and holds at any speed. A string started gently holds on the Z1 to Speed 99 at all nine settings of
Pressure and Rosin tried; the same speed reached at once does not catch. Speed raised from 0 to 99 in about 45 ms holds, in under
20 ms it slips at Pressure 50 Rosin 50 and holds at 64/28; a jump from 40 to 99 slips. One rule gives all of these. The limit is
the fastest speed that catches at once, measured at 42 settings of Speed, Pressure and Rosin, keys 48, 60 and 72 (the bow on
a steady EG). It holds at the first Speed and is silent at the second:

| Pressure | Rosin 0 | 20 | 35 | 50 | 99 |
|---|---|---|---|---|---|
| 50 | 75, - | 60, - | | 45, 52 | 45, - |
| 70 | | | | 45, 60 | |
| 85 | 75, 99 | -, 75 | -, 67 | 60, 67 | 52, 60 |
| 99 | | | | 60, 67 | |

So more rosin lowers the limit, the opposite of the law before, and pressure matters only with rosin on and below about 75.
At Speed 72, Pressure 64, Rosin 28 the Z1 is silent whatever the Damping (10, 40, 72), Position (40, 76, 90), Dispersion or
Reflection. All 42 are on the right side (12 were not in 1.4.3). Cellone's bow starts slowly and then swings past the limit
with its LFO: it holds for the whole note at velocities 40, 100 and 127, as the Z1's does.

The knee falls from `KNEE_SOFT` (0.75) at Rosin 0 to `KNEE` (0.60) at Rosin 50 (`KNEE_ROSIN`) and stays there. On the Z1 the bow without rosin plays much
darker: at Speed 45, Pressure 85, key 60 the band above 8 kHz is 57 dB under the lowest at Rosin 0 and 37 at 50, and stays there to 99. With one
knee of 0.60 ours was 34 under at Rosin 0, and Zee Solo Violin (Rosin 5) 4 to 13 dB too bright above 2 kHz (2026-12-29).

The slope glides to a new value as the speed does (`GLIDE_MS`): Zee Solo Violin puts a stepped random LFO on the pressure, and each step
clicked.

The Z1's level against Pressure (speed 30): 10 -33/-35/-35 dB, 30 -30/-26/-35, 50 -25/-27/-24, 80 -25/-26/-29, 99
-25/-26/-24. Against Rosin it is not monotonic (0 -30/-27/-35, 20 -25/-29/-27, 80 -26/-23/-25, 99 -29/-35/-25): the
string changes its way of vibrating, between the Helmholtz motion and motions with several slips a period, as the
grip changes, and a key can flip between them.

## §5 String Position and pitch

The bow sits at 1/(1 + `POS_STEP` x Position/99) of the string, never nearer the middle than 1/`POS_LEAST`: a fifth of the way at
Position 40, a seventh at 60, 1/8.5 at 75 and 1/10.9 at 99. A string bowed at one n-th of its length has no n-th harmonic, and the Z1's clean
takes show it: at Position 60 the 7th and 14th are 30 dB down, at 40 every fifth. (Until 2026-12-29 the place ran the other way, 0.30 to
0.48, fitted to takes whose bow started at full speed and half slipped, and it wandered by 0.03 to 0.05 of the string at 3.1 Hz to fill the
harmonics that lost. The wander put a pair of tones 10 Hz either side of every harmonic, 25 to 35 dB down, where the Z1 has none above -50.)

The low-pass's and the allpasses' own delays at the note's frequency come off the bridge half - 85% and 97% of them, where the note
settles (`LOW_PASS_HELD`, `ALL_PASS_HELD`), and off the nut half what the bridge half has no room for - so the note stays in
tune whatever the Damping and Dispersion; one sample comes off each half for the sample read before the line moves.

## §6 Damping, Reflection, Dispersion, and the held deflection

**Damping** is a one-pole low-pass at the bridge, its pole `DAMP_TOP` (0.62) x Damping/99 to the power `DAMP_POWER`,
and it also takes `DAMP_LOSS` (0.31) x Damping/99 off the bridge's reflection. Most of the loss is in the low-pass,
not the flat part: with the flat part at 0.52 and the pole at 0.35, Damping 60 took 325/210/80 ms to start at keys
48/60/72 where the Z1 takes 20/5/5, as a flat loss starves the stick-slip of its returning wave; refitted, it starts
in 40/30/20 ms at the same held level and fit. Its keyboard track adds Low Int or High Int times
the keys below or above the track key, `DAMP_TRACK` of the full range an octave at 99; the factory programs and the
captures leave the track at 0 (every sweep take too), so this law is a reading, not a measurement. The Z1 is 6-10 dB quieter at Damping 60
than 20 and silent at 99.

**Reflection** sets how much of the moving wave each end returns: `REFL_TOP` x (Reflection/99)^`REFL_POWER`. The
Z1 is silent at Reflection 0, 5-9 dB quieter at 50 and up to 4 dB louder at 99 than at 80.

**The held deflection.** A string pulled aside stays aside: its tension holds the deflection, so the ends lose only
what moves. Each end therefore splits its returning wave at `STILL_HZ` and turns the part below over with
`STILL_KEEP` (all but a thousandth) and only the part above with the Reflection's loss. Without this a slow bow
never starts the string - with a loss at DC the deflection the bow builds settles before the friction lets go - and
Bow Speed 5 and 10 were silent where the Z1 plays at -55 and -39 dB. With it a slow bow starts the string, quietly,
as on the Z1.

**Dispersion** is four first-order allpasses on the bridge's return, each of coefficient -`DISP_TOP` x
Dispersion/99, so the upper partials take a shorter way round than the fundamental, as in a stiff string. At 0 they
are left out.

## §7 The output

What is heard is mostly the wave arriving at the bridge, with `HEARD_BOW` of the string's speed under the bow (all of it until 2026-12-29), through a
fixed high-pass - `HP_ORDER` (2) one-poles at `DC_HZ` (70 Hz) - then `OUT_GAIN` to the Z1's level at the mixer.

Where the Z1's string and ours move alike (one slip a period) every harmonic but the lowest was within 2 dB; the lowest was about 7 dB strong at 65 Hz,
3 to 4 at 131 and 1 at 262, whichever key played it, so the cut is fixed. Until 2026-12-29 it followed the note.

## §8 Fixed point

The FIXED words are the same laws as Q-words: samples Q23 (24-bit, saturating), coefficients Q30, the slope Q24.
Products are 64-bit and shifted back down, each line read is a + (b - a) x fraction, and the friction curve's
`y^-4` is an integer reciprocal (2^53 / y, Q30) squared twice. FIXED and FLOAT agree to within a few hundredths of a
dB on every sweep take.

## §9 Floating point

The same laws in double precision with the lines held as floats.

## §10 The peaking band

The Bowed's PEQ (Freq, Q, Gain) is its own, after the model and before `OUT_GAIN`, not the Reed's and the Brass's
peaking band (z1Voices notes §60), which it was until 2026-12-18. Measured on the Z1 from the Bowed base program with
the PEQ set one control at a time against the same program at Gain 0, partial by partial at keys 48/60/72: a partial
at one frequency changes by the same dB from every key (262 Hz +25.0 dB from keys 48 and 60; 523 Hz +9.2 dB from
48, 60 and 72), so it is a fixed filter on the sound, and far stronger than the Reed's +Gain dB: Freq 15 (283 Hz),
Q 6, Gain 8 lifts 262 Hz by 25 dB. Nor is it a plain peak: at Q 24 a notch sits below the peak (523 Hz -13.6 dB,
916 Hz +16.0), at Q 12 the lowest partials fall 26 dB, at Freq 35 everything below the peak falls a flat 5.6 dB, and
Gain -8 does not cut but lifts 131-262 Hz by 16-19 dB with a notch above (654 Hz -13.5).

All of it is one form: the input plus a band, part band-pass and part two-pole resonator,

    y = x + peak (cos turn x BP(x) - sin turn x RES(x))

with BP the band-pass (zeros at DC and Nyquist) and RES the resonator (no zeros), both on the same two poles and each
scaled to 1 at the centre. The poles are at the centre, 50 Hz x 2^(Freq/6), with Q `PEQ_Q_LOW` + `PEQ_Q_STEP` x
Q^`PEQ_Q_POWER` (2.23 + 0.382 Q^1.056); the peak is `PEQ_PEAK` x (|Gain|/8)^`PEQ_GAIN_POWER` x (283 Hz /
centre)^`PEQ_FREQ_POWER` (19.98, 1.42, 0.84), rising faster than the setting and falling with the centre; the turn
from band-pass to resonator is `PEQ_TURN` (85.3 degrees) plus `PEQ_TURN_OCTAVE` (13.7) an octave above 283 Hz, so
the band is nearly all resonator and its zeros move off the poles: below them at positive Gain (the notch and the
low cut), above at negative. Below 0 the peak is negative and `PEQ_CUT` (0.395) of the same law, its Q `PEQ_CUT_Q`
(0.369) of it - one take only, Freq 15 Q 6 Gain -8. Together this is one biquad, its numerator the poles' own plus
the band's two terms; Q28 coefficients in FIXED, doubles in FLOAT.

Fitted to the nine takes together (Freq 15 Q 6 Gain 4, 8 and -8; Freq 25 Q 0, 6, 12 and 24 at Gain 8, and Q 10
Gain 12; Freq 35 Q 6 Gain 8): each within 0.4-1.1 dB rms over its partials, about as far as the same partial
measured from two keys differs. A free two-pole, two-zero filter per take fits no better. Through the plug-in the
rendered change matches the Z1's within 0.4-1.1 dB on all ten (§11).

The PEQ can lift the Bowed's output 25 dB and more, past the voice's word, where the shapers clip every
oscillator (z1Voices notes §56): our base program already peaks at that limit, and the clipped boost filled the
bow's nulls 20-60 dB and missed the Z1's change by 6-9 dB at Freq 15. So the Bowed enters the shapers divided by
`Z1_BOWED_HEADROOM` (16) and is multiplied back after them, as the Resonance oscillator is; the Z1 stays clean at
Gain 8 (z1Voices notes §56). Our bow was spikier than the Z1's
(crest factor 11-12.5 dB against 5.5-6.7) at the same level, its lowest partials strong: see §7.

Below Gain 4 the peak falls by `PEQ_GAIN_LOW` (0.837) instead: Zee Solo Violin's Gain 2 (Freq 17, Q 7) lowers 262 Hz by 7 dB on the Z1 and the law
above gave 12. One program, one key; keys 48 and 72 agree (2026-12-29).

Not followed: Gain 16 - the Z1 lifts 262 Hz less there than at Gain 8 and its partials scatter by 5-7 dB from key
to key, a limit inside the Z1's band that a clip at any headroom does not reproduce (8 dB rms over the partials;
its level is within 2.3 dB). The law past the takes - Gain 9-18, the cut beyond -8, Freq above 35 - is the fit
carried on.

## §11 The fit and what it leaves

Fitted 2026-12-18 in the model alone (no mixer, filter or amp) against the bow2 sweep takes (Bow Speed 30 base) and
the silent Speed 60 and 99 takes, by level plus a third of the octave-band gaps: mean error 3.6 dB with the wander
(§5), 3.35 with the output's two poles (§7). (The slope and Rosin laws were refitted 2026-12-29, §4.) Every silent case is silent (Speed 60/99, Reflection 0, Damping
99, Differential on a held EG) and Speed 5-50 follow the Z1 within 1-5 dB at most keys. FIXED and FLOAT agree
through the plug-in to 0.3 dB on the sweep takes, 0.9 on A010 and B124.

A010 and B124 (key 60, ours - Z1, early/late dB, through the plug-in, effects bypassed; the last column FIXED, FLOAT
within 0.9 dB):

| take | first measured | peaking band (§10) | Differential law (§3) | two poles, knee (§7, §3) |
|---|---|---|---|---|
| A010, dry bank take | -19.3/-5.3 | -15.4/-4.2 | -15.8/-0.9 | -16.0/+1.3 |
| B124, dry bank take | -10.7/-12.1 | -9.6/-13.5 | -6.6/-2.4 | -5.2/-0.9 |
| A010, new take | | -8.4/-0.2 | -8.8/+3.0 | -9.0/+5.3 |
| A010, speed held | | | +6.6/+1.9 | +7.7/+3.2 |
| B124, new take | | -9.7/-14.1 | -6.8/-3.1 | -5.4/-1.5 |
| B124, Pressure LFO at 0 | | -9.1/-22.1 | -7.3/-5.4 | -5.9/-3.5 |
| B124, Speed LFO at 0 | | -7.4/-12.9 | -4.6/-4.5 | -3.3/-3.8 |
| B124, speed held | | -0.4/+0.8 | -0.4/+0.8 | +0.8/+1.8 |

The first column is before the peaking band and the Differential's smoothing; the second has the band and the
headroom, the Differential still proportional (0.2, 20 ms). A010 swings 20-35 dB within a note and 4-7 dB between
takes; B124 repeats to 0.7 dB. The peaking band was found by stepping the Bowed base program to A010's bow one
setting at a time: Position 73, Dispersion 81, Damping 51 and Rosin 21 stayed within 2-5 dB, and the PEQ step opened
a 10-15 dB gap at keys 48/60.

The peaking band through the plug-in, the rendered change of each partial against the Z1's (rms dB, the earlier law
then this one): Freq 15 Q 6 Gain 4 6.8 to 1.1, Gain 8 9.3 to 0.4, Gain -8 6.5 to 1.0, Gain 16 10.5 to 8.1; Freq 25
Gain 8 at Q 0, 6, 12, 24 6.2/3.7/6.1/4.6 to 1.1/1.0/1.0/1.0; Freq 35 4.4 to 1.1; Freq 25 Q 10 Gain 12 5.3 to 0.4.

With the output's two poles (§7) the peaking band at Freq 15 Q 6 Gain 8 is +5.0/+2.2, -1.8/-1.9 and -1.0/-3.7 dB
at keys 48/60/72, against the base program's +0.9/-2.9, +1.2/-1.5 and -0.7/-4.3: within 1 dB of the Z1's change
at keys 60 and 72, still 4-5 dB loud at 48. The stepped program's two loud steps: Pressure 78 at key 60 from +8.1 to
+2.8 dB (keys 48/72 -3.7/-1.8), OSC 1 an octave up at key 72 from +8.1 to +2.8 (keys 48/60 +0.1/-3.7); the steps
from Damping 51 on sit 3-7 dB quiet at the other keys.

Left:
- B124 and A010 start 5-9 dB quiet (the first 0.35 s): the Differential's start (§3), and one run of RANDOM 2's
  heights cannot be matched to the Z1's; A010 is 9 dB quiet early and 5 dB loud late, its speed held 8 dB loud early;
- the 1st harmonic leads where the Z1 often has several slips a period (its 4th harmonic the strongest at Position
  20, keys 48 and 72); the 2nd harmonic is 9-11 dB strong on the base program, and the peaking band low down still
  4-5 dB loud at key 48;
- the stepped program's two loud steps are still a key each 5-7 dB above its neighbours: a motion the string takes
  at one key;
- Position 50 (octave-like on the Z1); the wander's holes at 33-44 dB (§5);
- the peaking band at Gain 16 and its law past the takes (§10);
- the attack at key 60, 50 ms against the Z1's 35 (key 48 now 85 against 80, §3);
- Rosin is not monotonic on the Z1 and a stronger reach moves A010 to a different motion (§4); the damping key
  track is unmeasured (§6).

## §12 The refit on clean notes (2026-12-29)

The first fit used takes whose bow started at full speed, many of them half slipping on the Z1. With a bow that rises in 0.3 s
the Z1 plays clean. With the bow's place from the harmonics' gaps (§5), the losses, the dispersion, the bow's speed, the slope, the output's high-pass and
the share heard at the bridge (`HEARD_BOW`, §7: 0.07 under the bow, the rest at the bridge) were fitted together to 27 takes: sweeps of Position,
Damping, Dispersion and Reflection, Cellone at keys 48 and 60, and Zee Solo Violin. Each program's own filters were allowed for; a plain saw
through Cellone's and Zee's filters is within 1 dB of the Z1's on every harmonic. The flat loss `DAMP_LOSS` came out at 0, so `DAMP_STOP`
brings back the silence at Damping 99.

**The start of a note.** The bow starts at its speed, not from rest (from rest the lowest harmonics came 7 to 9 dB late at 30 to 60 ms, 5 to 6 now). `KNEE` 0.6, `SLOPE_LOW` 0.80: with 0.75 and 1.083 a Cellone note first shook at its 4th to 6th harmonics and jumped 6 to 8 dB
to the full motion 0.4 s in. Now key 60 follows the Z1's harmonics from about 0.1 s and key 48 from about 0.2 s.

Harmonics' mean gap over 28 takes: 9.2 dB before the refit, 6.8 now; Cellone's 7.5, now 3.3, Zee's 9.5, now 3.1. All 42 settings of §4 are on the right side.
The energy off Cellone's harmonics is level with the Z1's or below. Levels: Cellone about 3 dB loud, Zee 2 to 3 quiet (7 at key 72). Left: the Z1 often drops into a motion of
several slips a period on low keys (at key 60 sometimes only every third harmonic), where ours holds one; no setting of these constants gives it.
Also Position 50, Reflection 20, and Dispersion 99, 12 cents sharp on the Z1.

## §13 Zee Solo Violin's tone (2026-12-29)

With the dispersion on the bridge's return the 8th and 15th harmonics came 7 to 10 dB short, their vibrato sidebands with
them. The allpasses are on the nut's return now, which brought those back but left Zee bright: 6 to 8 dB over at 3.2 and 5 kHz.
So the fit was run again over 44 harmonics rather than 16, thirds of an octave with them, and with Cellone held to what it had been.

The Z1's dips stand at multiples of 8.25 with Dispersion 0 and of about 8.8 at Zee's 78, evenly from 2.3 kHz up: one end of the string 1.2 samples
shorter. Ours moved the other way. Two weak allpasses with `ALL_PASS_BRIDGE` of their delay off the bridge half come nearest. Four with a
coefficient of 0 fitted a little better, but then the dial does nothing. `HEARD_LOW` takes what is heard at the bridge a little
toward the low-passed. The constants in §4, §6, §7 and §12 are the earlier ones; the source has today's.

Zee held at key 60 is now 5 dB under to 2 over the Z1 in every band; Cellone's bands are within about 1 dB of what they were. 42 of 42 settings are
on the right side. A pickup at the nut and allpasses that delay the top more were tried and were worse.
Left: Zee 2 to 3 dB quiet at every key, its harmonics 17 and 18 about 10 over, 14 and 15 under, and at key 48 up to 7 dB dull above 1 kHz;
Cellone about 3 loud; the first 50 ms of a note darker than the Z1's; the bare program at Position 90 wavers by about 0.5 dB
at 6 Hz where the Z1 is steady; Dispersion 99 plays in tune where the Z1 is 12 cents sharp.
