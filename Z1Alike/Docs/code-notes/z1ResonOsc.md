# z1ResonOsc.c

The Resonance oscillator, measured on the Z1 (2026-12-17). First form: the laws below come from noise- and
tone-fed takes of a single band; the high-resonance end and the keyboard's top are still being settled.

## §1 Four band-passes on the note's harmonics

The oscillator's tone is the note itself, and each of its four bands is a resonant band-pass tuned to a harmonic of
it: Harmonics 1-16 (stored 0-15) puts band h at (h + 1) times the note's frequency. Fine moves a band in a straight
line in hertz, not in cents: +-99 is half the note's frequency either way (C4, Harmonics 4: 919 and 1180 Hz against
916 and 1177 Hz for half a harmonic; +-50: 982 and 1116 against 980 and 1112).

An earlier reading of these takes put them two octaves low (it took 192 kHz for 48 kHz); every frequency here is
the corrected one, and the warp, the ceiling and the noise's gain were refitted with it (2026-12-17).

The centres run slightly sharp as they rise, the warp of a resonator run at a low rate: about 1.5% at 4186 Hz (a
noise-fed band there reads 2.3% sharp), the offset that puts the tone-fed level against Resonance (§3) on the Z1's
within 0.25 dB, and under 1% below 2100 Hz.
`WARP_RATE` reproduces it as a frequency mapping, the band itself running exact at the host's rate.

Near 8 kHz the centres stop following: bands meant for 7849 and 8372 Hz still sit there, but bands meant for 16-31
kHz all sit between 7800 and 7900 Hz, whatever the note and Harmonics, and a noise-fed band meant for 33 kHz at
6464. `CENTRE_CEILING` bends the warped centre over toward 7900 Hz with a hard knee (24); the spread under it
(6400-7900) is not modelled. Every other centre measured, Harmonics 1 to 16 and notes 36 to 108, lands within 5
cents of the Z1's.

Each band is a state-variable band-pass (topology-preserving), its band output weighted by its Level.

## §2 The input

Input Select: OSC, the other oscillator; Sub OSC; Noise; Filter 1 or Filter 2 (both the voice's last filtered sample
here, as for the MOD oscillator). Input Level scales whichever is chosen, with its two modulators, 99 = full. It is linear: at 99, 75, 50, 25 and 12 the
Z1 and ours differ by the same 0.7-0.8 dB (2026-12-18).

OSC was taken for the oscillator's own saw until 2026-12-18. Every tone-fed take had a Standard saw at the same pitch
in the other oscillator, which cannot tell the two apart; with that saw's Wave Level at 0 the Z1 passes nothing (-87
dB against -19), and with it a fifth up the bands sound the fifth's harmonics (392, 784, 1177 Hz) at -37 dB. So OSC
is the other oscillator, a sample late when OSC 1 hears OSC 2 as for the MOD oscillator, and with its headroom undone
(z1Voices §56). It reaches the bands at OTHER_GAIN (2) times that oscillator's output, which puts the same-pitch take at
-20 dB against the Z1's -19.2 and the fifth at -37.3 against -37.3. The band centres still follow this oscillator's own
note (§1): Makalimba's bands, fed from an Organ, ring at 262, 1384 and 2001 Hz on both. The laws of §1, §3 and §5 were
fitted on the same-pitch saw and stand.

An Organ reaches the input at half (z1Voices §74, where every type has its own scale). With one drawbar and no percussion it plays at
the Z1's level straight out (+0.1 dB), but through a Resonance-0 band it ran 7.0 dB loud in ours against the saw's +0.7,
for both drawbar waves tried; at half it is +1.0 (2026-12-18).

## §3 Resonance and gain

Q against Resonance: log2 Q = 0.000425 r^2 + 0.0440 r, so 1.0 (0), 2.6 (25), 9.6 (50), 52 (75), 169 (90), 368 (99).
The low end is read off noise-fed spectra at 1047 Hz (1.0, 1.3, 2.6, 5.6 and 11 at 0, 10, 25, 40, 50); the top from
the tone-fed level against Resonance at 4186 Hz, 0-99 in fourteen steps, which this law with the centre 1.5% sharp
and the gain below fits within 0.25 dB. It also gives the 52 at 75 read independently from the tone's skirts. An
earlier reading of the top from the noise-fed envelopes (96 at 75, 1065 at 99) ran about three times high.

Tone-fed, the level rises with Resonance up to 75-80 and falls after (-3 dB at 99): the band grows narrower than its
small offset from the harmonic it sits on.

Fed with noise, the output rises with Resonance as Q^0.5 in power (+4.7 dB from 50 to 75, +5.4 dB from 75 to 90),
so a band's peak gain grows as Q^0.75: the band-pass's own peak gain of Q, times Q^-0.25.

Above Resonance 60 the damping alone runs ahead of that law: the band narrows by `DAMPING_RISE` (r/99)^`DAMPING_POWER`
octaves more (2.41 (r/99)^8.19: 0.4 at 80, 1.1 at 90, 2.4 at 99) while its gain still follows the Q above. It is read
from the ring-down after a short excitation (2026-12-18): four bands at 65-719 Hz (key 36) after a noise burst a few
ms long, and Makalimba's four at 262-3081 Hz after its Organ's strike. The decay gives the pole itself, Q = 27.3 f /
(dB per second). From Resonance 70 the bands agree within about 10%, so Q does not depend on the frequency, and the
law fits Q 40 (70), 57 (75), 100 (80), 188 (85), 281 (88), 440 (91), 722 (94), 1208 (97) and 1990 (99) within 0.06
octave: at 99 a band at 2 kHz is 1 Hz wide. Below 70 the ring is shorter than the excitation and cannot be read.

The damping term before this one (1.25 (r/99)^12) was fitted to noise-fed power, where the width and the gain trade
against each other, and gave half these Q from 94. With this one the noise-fed held levels of 2026-12-17 (Resonance
75-99) move from 0.5-3 dB quiet to within 0.9 dB of the Z1, and the tone-fed ones stay within 0.5-0.9 dB, but for the
band on harmonic 8 at 90 (+1.7 to +2.5 dB).

Resonance Mod adds to every band's Resonance before this law, clamped to 0-99, and nothing more: on the Z1 0 + 70,
0 + 80, 0 + 88, 0 + 94 and 0 + 99 ring exactly as 70, 80, 88, 94 and 99 set directly, 40 + 50 as 90, and 50 + 49 and
60 + 60 as 99 (2026-12-18).

A band's state saturates at `BAND_LIMIT` (15). Fed with the tone at Resonance 90, a band on harmonics 1, 2 or 4 plays
at one level on the Z1 (about -15 dB), where an unlimited band follows the saw's 1/n and ran 8-13 dB above it, then
clipped in the voice (its 3rd harmonic 11 dB down). Clamping the band-pass state inside the loop lets the band filter
what the clamp adds: the four takes land within 1.6 dB of the Z1, the 3rd harmonic 35 dB down (42 on the Z1), and
Resonance 50 never reaches the limit.

## §4 Floating point in both arithmetics

The instrument's own words for this oscillator are not known, so both arithmetics run the same floating-point
model.

## §5 Levels

A band's gain at Q 1 is `BAND_GAIN` (0.55): a Resonance-0 band on Harmonics 4, fed from the tone, plays 6.8 dB
below the Cross carrier on the Z1, and an unclipped band-pass of Q 1 on a saw gives 6.6; the 0.55 then moves the
whole oscillator onto the Standard saw's level, as z1ModOsc §9 does for Ring, Cross and Sync. The input OSC is the
other oscillator at `OTHER_GAIN` (§2).

The output goes well past a full-scale saw - tone-fed at Resonance 75 it is 6 dB above one, and unclipped - so it
reaches the voice scaled down by the voice's headroom and is scaled back up after the shapers' clamp (z1Voices
§56).

The noise reaches the bands 7.6 dB hotter than the Noise mixer input's (`NOISE_GAIN`); it was set 6.5 dB higher
while the bands were heard two octaves low, a quarter of the bandwidth in hertz. With these, the takes sit within
0-4 dB of the Z1 against the plain saw of the same session (2026-12-17). With the damping and the limit of §3, Resonance 75-99 noise-fed sits within 0.9 dB on held takes of 4 s; the
furthest are now the Sub input (-6.5) and the top keys, where the tone's own fundamental nears the ceiling: at key 96
(8372 Hz) the Z1's is 10 dB weaker than a saw's and here it is not, and key 90 leans the other way (-5).

A Resonance modulation adds straight on and stops at 99 (§3, by ring-down, 2026-12-18). The earlier reading from
noise-fed level (from 50, +50 near 83 and +99 near 77) came from the old damping term, which put too little of the
band's power in its width.

## §6 Bands summed (2026-12-19)

Four bands on the same harmonic, fed by a saw from the other oscillator, sum alike on the Z1 and here: any two at 99
5.6 dB over one, all four at 99, 80, 60 and 40 5.9 on the Z1 and 7.1 here. Fed by the noise at Resonance 50 they sum
alike too (two +5.3 and +6.0, four +12.0 and +12.1), and band 1's Level is linear on both from 10 to 99. At
Resonance 90, noise-fed, the Z1 seemed to sum less: bands 3 and 4 together +0.4 dB over one, 1 and 4 +4.0, all four at 99,
80, 60, 40 +2.7 against our +9.0 (program 200, its Resonance alone). That was the noise wandering: held for 4 s,
twice each (resonsum-2026-12-22), two bands sum +7.7 dB and four +11.5, as plain addition does.

## §7 A modulated band moves in whole harmonics (2026-12-20)
Harmonics modulation moves a band from harmonic to harmonic, never between them: the sum of the setting and its
modulation is rounded. Fed by the noise, a band's centre is the pitch it sounds, so this shows directly. Palawan MP
(A011, OSC 1 alone) has band 2 on harmonic 8 moved by LFO2 (RANDOM 4) at intensity 1; on the Z1 it sits on harmonic 8
and steps to 7 or 9 for 80-160 ms at a time, and the energy on the harmonics stands 17.3 dB over that midway between
them. Gliding, ours had 10.4 and its 1050 Hz partial 18-21 dB short (the tone heard as missing); rounded, 18.9 and
within 4-10 dB, the rest being where the random draws fall (the register's seed is not the Z1's). The same measure on
Sunflower (200, four bands swept at 4-10) is 55.6 dB on the Z1, 55.1 rounded and 33.0 gliding; on 202 16.2, 14.0 and
11.3. The intensity is in harmonics as the dial reads (-15..15).

Twelve factory programs move. 202's late bands went from 3.5 to 1.8 dB off; 200 now runs 10 dB loud late where it was
+2.3, its bands landing on the same harmonics at Resonance 90 and summing as §6 found they do not on the Z1; 183's late
bands went from 4.3 to 6.3 dB off (its bands follow OSC 2's pitch, which the measure above does not).
