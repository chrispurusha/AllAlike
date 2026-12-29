# prophReedOsc.c / .h notes

The Reed oscillator (OSC Set 11, OSC 1): the shared reed (pzReed notes) on this instrument's bore, with its types and controls,
fitted to a Prophecy.

## §1 The structure
The reed blows into one delay line, read at two places: at the hole, part of whose difference crosses back to the
reed, and at the bell, which sends its share back through a low-pass. It runs at the host's rate with Anti-alias on or off.

## §2 The settings
`proph_reed_osc_set()` works out what the reed is asked for. The noise is up to 2 % of the pressure. The reed's own resonance is
tuned to the note's pitch, moved by all its modulation, times a ratio by type, and stands a little lower as it rises on types 0 and 1.

## §3 Pressure and reed modulation
The pressure is the EG, the LFO and the source, each times its intensity, held to 0..1 and then scaled by the type's full
pressure. The EG's intensity is itself moved by a source. The Pressure EG selector is a source number (0 Off, 1-4
EG1-EG4, 5 Pitch EG).

### §3a The reed modulation's scale
How far the reed moves at full intensity and a full source is the type's own (`reedMod`).

### §3b The full pressure follows the key
On types 1, 3, 4, 5, 10 and 12 the full pressure leans with the key: a few per cent an octave either way, along a line or a slight
curve, up to three octaves from middle C. The key is the whole one OSC 1 is set to sound: the key played
through the Pitch Slope, with Octave, Semi Tone and Fine Tune added and rounded. A glide does not count.

## §4 The instrument types
`kTypes`: what the reed is made of, its full pressure, its tuning, and where the hole and the bell are, in periods of the
note and samples. Its settings are the instrument's, to about a hundredth, as a type is a choice on the panel and nothing else would
sound like it.

## §5 The hole and the bell follow the note
They move with the note's own pitch: its key, transposition and glide. Neither the bender, the pitch LFO, the Pitch EG
nor the pitch modulation moves them; those move only the reed's resonance.

## §6 The noise
The voice's Noise low-pass serves the breath too.

## §8 Smooth Bending
Moves the hole and the bell as well as the reed, by `s` semitones (voices notes §43). The bender alone reaches only
the reed (§5), so Smooth Bending is what lets a Reed bend without the breath breaking.

## §9 The settings land every 195 samples
The instrument moves the Reed's controls about every 4 ms and holds them between. The voice does the same: it works them out as the
note starts and then every 195 samples.

This decides how the reed plays, not just when. A fast attack of the pressure lands in one step, which kicks a strongly blown type such
as 10 into its full, bright oscillation. The same attack followed every 32 samples settles the same reed into a weak, nearly
sine oscillation, 15 dB short in its upper harmonics.

## §10 The breath and the reed bend the bore

A blown reed's pitch moves with the breath, and each type has a rule for it, an offset
in 256ths of a semitone from the pressure (`p`, 0..1 before the type's scale), the reed's modulation (`r`,
intensity times source) and, on four types, the key (`k`, semitones above middle C). It moves the hole, the
bell and the reed together.

| Type | Offset, 1/256 semitone |
|---|---|
| 0 | `min(18, -105 + 140.8 p + 35.1 r)` |
| 1 | `(73 - 632 p + 714 p^2)(1 - 0.0141 k)` |
| 2 | `max(-96 - 51 p, -192 + 256.5 p - 246 r)` |
| 3 | `max(-8.7 + 0.71 k, -132 + 177 p)` |
| 4 | nothing but a dip between `p = 0.125 + 1.39 r` and `p = 0.237 + 2.17 r` |
| 5 | `-26.8 + 35.9 p` |
| 6 | `min(0, 23 - 77 r)` |
| 7 | `min(17, 86 - 115 p) + 89.8 r` |
| 8 | a level of -10 falling away from middle C, then from `p = 0.65` a slope of `108 + 2.1 k + 102 r` |
| 9 | 0 up to `r = 0.35`, then a parabola down to -123 at 1 |
| 10 | `-26 + 26.7 p + 10.4 p^2 + 25.8 r` |
| 11, 12 | 0 |

No factory program uses a negative reed modulation, and what the instrument does with one is not reproduced.

## §11 Between notes (2026-12-23)
The bore never stops. A program load leaves its pressure at one half and the reed plays on it, so the reed is already sounding, behind
a closed amp, when the first key comes; the key's pressure takes that vibration over. After a note the bore keeps the last settings it had:
most programs let the pressure fall away, but one whose pressure no EG closes (Airworks) blows on.

The rest is the same for every voice, so there is one (`tProphReedRest`), run for 8192 frames at key 69 ahead of the first note as the
Brass's is (brassOsc notes §6). A voice copies it once and then keeps its own bore from note to note. Until then every note from
silence began with an empty bore and had to build its vibration up: TenorSax1 5 dB down in its first 0.3 s, Oboe 5 up.
