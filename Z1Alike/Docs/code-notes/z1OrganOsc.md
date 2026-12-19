# z1OrganOsc.c

The Organ model, measured on the Z1 (2026-12-17). First form. An earlier reading of the takes put them two octaves
low and four times long (it took 192 kHz for 48 kHz); the harmonics kept their ratios, and the percussion's decay
and the level were refitted.

## §1 Three drawbars

Each drawbar plays one wave on a harmonic of a base an octave below the note: Harmonics 1-16 (stored 0-15) is
harmonic n of half the note's frequency, so 1 is 16', 2 is 8' (the note), 4 is 4', as on a drawbar organ. Fine moves
a bar in a straight line in hertz, +-99 half a harmonic of the base (as the Resonance oscillator's Fine, z1ResonOsc
§1). A bar's Level is squared: 50 is -12.0 dB, 25 -23.9 dB, 75 -4.8 dB against 99 (-11.9, -23.9 and -4.8 for (l/99)^2).
Its two modulators move the Level before it is squared. The three bars add, but not in phase: bars on one harmonic
play at a level that changes from note to note and holds through it, two sine bars from 4.8 dB under one bar to 5.8
above over six notes and three from 0.6 to 9.0 above, averaging two and three times its power, as bars starting at
independent random phases would (2026-12-18). So each note starts the first bar at 0 and the others at a random
phase. Before, every bar started at 0 and two on one harmonic played 6 dB above one, Makalimba's percussion 5 dB
loud.

## §2 The waves

Sine1 is a sine. Sine2 adds the second harmonic at half the fundamental (-6.0 dB measured), Sine3 the third as well
at -9 dB (0.355), and both halve the fundamental against Sine1 (-5.0 and -4.6 dB in rms, as those sums at half
amplitude give). Triangle has the odd harmonics at 1/n^2 (-18.5, -28.1, -33.7 dB for the 3rd, 5th, 7th) and the
sine's peak. The phases of the added harmonics are not measured; here they start with the fundamental.

## §3 Percussion

A bar's Percussion Level adds a decaying copy of its wave on top of its Level, in amplitude: Level 50 with
Percussion 50 strikes at -33.2 dB and settles to the Level's -45.0 dB alone. The percussion is linear in its level
(25, 50, 99: -42, -36, -30 dB) and strikes 2.8 dB above a full bar at 99. It decays as an exponential heading
PERC_UNDER below silence and stops at silence, which the envelope's fit prefers to a plain exponential at every
Decay but the shortest; its time constant T follows ln T = -4.539 + 0.03044 d - 4.677e-4 d^2 + 6.138e-6 d^3
(Decay 0: 10.7 ms, 25: 19 ms, 50: 33 ms, 75: 0.10 s, 90: 0.33 s, 99: 0.86 s). The first fit (ln T = -3.99 + 0.00084 d +
3.86e-6 d^3) was flat below 25 and put Decay 0 at 18 ms; read from the envelope rather than 2 ms windows, the Z1's
Decay 0 falls 10 dB in 6-7 ms, a sine bar alone and three bars of wave 3 alike, against 12-13 ms (2026-12-18). Its
times to fall 10 dB now match within 1 ms at Decay 0, 25 and 50, and within 4% at 99. Multi strikes on every note, Single only when the voice starts from silence. The
Percussion Level's modulator scales every bar's Percussion Level as the Amp EG's Level Mod scales the amp (z1Voices
§63): by 1 - I + I s for a positive intensity I (-1..1) and 1 - |I| s for a negative one, s the source, so a full
source plays the levels as set. Makalimba's Velocity Medium at +99 (Decay 50) strikes 0.4 dB under them at velocity
127, 4.0 dB at 100 and 20.3 dB at 40 on the Z1, against 0, 4.1 and 20.1 for (velocity / 127) squared (2026-12-18).
It was added to the levels before, which at Percussion 99 did nothing.

## §4 Levels

`ORGAN_GAIN` puts the takes on the Z1's level against the plain saw of the same session, within 0.3 dB across
waves, Harmonics, Level, the three bars together, keys and Level modulation (2026-12-17); it was set 3.8 dB higher
against the takes' raw level, then 5.2 dB higher against the Cross carrier, before the Standard saw became the
yardstick (z1ModOsc §9). The takes' rig may sit apart from the factory bank's; see z1ResonOsc §5.
