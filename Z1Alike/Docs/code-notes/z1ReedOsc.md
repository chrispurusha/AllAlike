# z1ReedOsc - notes

The Reed oscillator (OSC Set 11, OSC 1): the shared reed (pzReed notes) on a bore of its own, with the Z1's types, measured on a Z1.

## §1 The structure
The bore is two delay lines joined at a hole. The reed blows into the first; at the hole a share of the difference between the waves
crosses over, one part going back to the reed and the other on into the second line, to the bell, whose return comes back to the
hole. Each line is read between two samples along a straight line.

## §2 The settings
`z1_reed_osc_set()` works out what the reed is asked for: the noise up to 2 % of the pressure, the reed's resonance tuned to the pitch with
its modulation, the type's transposition and tune and the breath's bend (§13), and the two lengths (§5). The breath's noise passes the
mixer's Noise low-pass (voices notes §32).

## §3 Pressure and reed modulation

Pressure `= P x clamp(EG x A / 99 + LFO x Li / 99 + Source x Si / 99 + Source2 x Si2 / 99, 0, 1)`, a straight
line, where `A` is the EG Intensity moved by its own modulator, `clamp(EG Int + EG Mod Int x mod, 0, 99)`, and
Source2 the Z1's Pressure Mod2 (z1Params notes §37). `P` is the type's full pressure, which follows the key:
`P = clamp((pressure + pressureKey x (key - centre) / 127) / 99, 0, 1)`, the centre key `28 + pressureCentre`.

Each modulator is one of the Z1's mod sources; the Pressure EG selector is 1-4 for EG1-EG4 and 5 for the Amp EG
(z1Patch notes §11).

### §3a The reed modulation

The reed's strength is `(reed + m (ceiling - reed)) / 99`, `m = f(Reed Mod Int) x source`, the same line for both signs: a
full negative source takes it as far below the type's own as a full positive one takes it above. `f(i)` is `i / 99`
except at 50, exactly one half.

Checked against the Z1's sweeps of 2026-12-18 (Reed Mod Intensity -99 to 99 on HardSax1, HardSax2, SoftSax1, Clarinet,
Flute1 and Pan Flute, EG2 held at the top as the source, key 60): median harmonic shape 1.6 dB and level within 1 dB
where the Z1 speaks (5.5 dB before), and silent where the Z1 is but for the Clarinet at -60, which speaks on another
mode. Nothing is fitted for this.

## §4 The instrument types

A type is seventeen values of the program (`kTypes`), which the program dump holds and the Z1 plays one by one: put
into the edit buffer, HardSax1 with the Pan Flute's values plays the Pan Flute. (Only the type's NUMBER is ignored in
a dump; an earlier reading that no value could be moved apart from its type was wrong.) So each was moved alone on
the Z1 (2026-12-22) and its law taken from the sound.

| Dial | Use |
|---|---|
| resonance | filter damping `= b/99 - 1`; at 99 the filter rings by itself |
| open | the reed's offset `= b/99` |
| ceiling | the strength's end under Reed Mod (§3a) |
| reed | the reed's strength `= b/99` |
| knee | where the reed is widest, `(1.9 - 0.9 b/99) / (2.1 + 0.9 b/99)` |
| pressure, pressureKey, pressureCentre | full pressure by key (§3) |
| reflection | the bell's reflection `= b/99` |
| junction | the hole's junction `= b/99` |
| bore, boreFine, boreOffset, split | the two lengths (§5) |
| lowPass | the bell's low-pass `= b/99`, what it keeps `= 1 - b/99` |
| transpose, tune | semitones and 99ths of one, on the bore and the filter |

The lengths were read with the reed's strength at 0 and noise as the breath, which leaves a linear pipe whose echoes give
each section's length directly; the filter's damping with the pipe closed off, and checked on the sounding types: an
exponent of 1 on `1 - b/99` matches best of 0.7 to 1.3.

## §5 The lengths

With `T` the note's period in samples, moved by the transposition, tune, breath bend (§13) and Smooth Bending (§8):

- the whole bore `L = T (1 + (5 bore + boreFine)/99) / 2 + 20 boreOffset/99`;
- the first section, to the hole, `L split/99`; the second, to the bell, the rest.

`T` follows the note's own pitch: its key, transposition and glide. Neither the bender, the pitch LFO nor the pitch
modulation source moves the lengths; they move only the reed's resonance. A voice from silence starts with empty lines.

## §6 The noise
The reed's own generator (pzParts notes §5), through the mixer's Noise low-pass.

## §8 Smooth Bending

Smooth Bending moves the taps as well as the filter, by `s` semitones: the bender reaches only the filter (§5), so
Smooth Bending is what lets a Reed bend without the breath breaking. `s` is in voices notes §43. Against the
Prophecy on AltoSax with the bender, CC#16 and aftertouch as sources, in all three directions and at Intensity 0,
1, 2, 6 and 12, the sounding pitch agrees within 0.02 semitones (0.08 at the bender's extremes).

## §9 The settings land every 195 samples

The instrument moves the Reed's settings on its control tick, about every 194
samples, as it does the filter cutoff (voices notes §23), and holds each until the next. The voice does the same:
it works them out as the note starts and then every 195 samples, and holds them between.

This decides the reed's regime, not just its timing. A fast pressure attack lands in one step, which the
smoothing rounds only a little, and a strongly blown type such as 10 is kicked into its full, bright oscillation.
The same attack followed every 32 samples is a ramp over 2 ms, which settles the same reed into a weak, nearly sine
oscillation 15 dB short in its upper harmonics.

## §10 Where it stands

Through the whole voice against the Z1's takes of every type (2026-12-18; keys 36, 60 and 84 at Pressure EG 99, key 60
at 70 and 45), nothing fitted but the breath bend (§13), one gain (`LEVEL`) and three types' levels: over the 71 notes the
Z1 speaks on, the median harmonic shape is 1.5 dB RMS from the Z1's (7.5 before) and the level spreads 0.8 dB.

- Double Reed2 and the two Harmonicas came out 2.8 and 4.2 dB over the rest at every key and pressure
  (`type_level()`); why is not known.
- The threshold is the loop's own: the types that fall silent at Pressure 45 on the Z1 do so here, except HardSax3,
  which rings below -100 dB.
- The Harmonicas and HardSax3 fit least well, 4-5 dB.
- Ocarina does not speak on the Z1 with Wave Shape 0; at key 36 and 48 ours does, at -42 and -56 dB.

The factory's 15 Reed programs at key 60: median shape 3.7 dB early and 3.4 late (5.2 and 5.4 before). Deep Forest
(253), 12-13 dB loud before, is within 2 dB, and Laughter (254), whose reed falls silent far under its key, 2.6 dB
of shape late (7.7). Whale Cries, Dream Flute and TREXvsHELICOPTER, all flutes, went from 13-15 dB of early shape to
2-5.

## §11 A note soon after another

What was played before does not matter: every note starts from an empty bore. On the Z1, SoftSax1 at Pressure EG 70 and INIT
BRASS1 on key 48 alone, after 36, 42, 48 or 60 with half a second between, and after 36 with 3 s, all settle to the same level
(within 0.1 dB) and the same tone, and SoftSax1's onset is the same to a decibel every 8 ms, as is the one here (2026-12-23,
the takes of 2026-12-18 with each note lined up on its own start). An earlier reading of the same takes, that the second note was 3.3-4.5 dB
quieter, had the notes misaligned.

## §12 Low and changing pressure

HardSax2 on Deep Forest's reed alone (2026-12-19 takes, key 60; both sides through a 20 Hz high-pass, as the Z1's outputs are
AC-coupled). The Z1 is silent at Pressure EG 1-3, creeps up over a second at 7, swells to -48 dB in 0.4 s at 10 and speaks at
once at 20; so does the model, within a decibel once settled. Stepped down to a low pressure it holds on at about -40 dB like the
Z1's. Left: 4-5 dB loud at 40 and 60; at no pressure at all the Z1 holds -40 dB for 0.4 s and fades slowly where the model stops
in 0.1 s; and with an LFO on both pitch and pressure it is 6-7 dB loud.

## §13 The breath bends the pitch

Each type's bore and filter move together by some cents with the breath pressure (before the type's full pressure
scales it), from nothing on Flute1 to 78 cents on the Clarinet at key 60. `kBend` holds it, measured on the Z1
(2026-12-22) with every other value the same, HardSax1's, so only the type differs: Pressure EG 30, 45, 60, 75, 88
and 99 at key 60, less what the same reed plays with no bend, and at 60 and 99 on keys 36, 48, 72 and 84. Between
points it runs along straight lines. The type's number chooses it: it is the one thing the dump's values do not carry.

The Reed Mod moves it as well, by its amount and whether or not the type's ceiling lets it move the reed: `reed` holds
the cents a modulation adds, measured the same way at Pressure EG 88 with the ceiling set
to the reed so that only the bend was left. Every type was read at -99, -50, 25, 50, 75 and
99, and the eight whose pitch moves on the negative side at five points between as well; HardSax2 jumps there, up 60
cents at -25 and down 95 at -37. Its value at
-62 is not the sweep's, which read 100 cents up there, but the one its clean take at -60 (2026-12-18) asks for, 104 down:
the two disagree by most of a jump, and which side of it -62 falls on is not settled. It simply adds: on Deep Forest's reed, Reed Mod on, the Z1 stood the same
20-24 cents over the pressure's bend alone at every Pressure EG from 10 to 99.

A static pitch offset on HardSax2 (OSC 1 Pitch Mod1) moves the note on the Z1 by +19, +36 and +66 cents at intensity 10,
20 and 30, then jumps to another of the bore's modes at 44. Not yet measured against this model; an LFO on the pitch
over the same reed is (+184 cents at its top against the Z1's +144, where the old model gave +340).

## §14 The reed's speaking threshold

Below a breath of about 0.3 the Z1's reed does not speak, and up to about 0.45 it speaks late or quietly (HardSax2 and
SoftSax1, 2026-12-20). The fitted types spoke from 0.1 and needed a fade of the pressure over that range; with the
types' own values (§4) the loop has the threshold itself and the fade is gone.
