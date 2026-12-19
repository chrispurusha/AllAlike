# z1ModOsc.c / .h

The MOD oscillator: OSC 2 whenever the OSC Set puts MOD in slot 2 (Sets 4, 7 and 9: Std+MOD, Comb+MOD, VPM+MOD) -
it is never in slot 1. The fixed-point path is the instrument's arithmetic word for word; the floating-point path is
the same algebra in doubles.

## §1 The program

All three types run every sample; Modulation Type picks which is heard.

- **Ring:** a carrier phase steps at the oscillator's pitch; the carrier is that phase (Saw), `4p(1 - |p|)` (Sin) or
  that times 16, saturated (Squ). It is multiplied by the input, and the product `r` is shaped `4r(1 - |r|)`.
- **Cross:** linear FM. The carrier's phase steps by the pitch plus the input times the depth; the depth glides
  1/128 of the way to its word a sample. Carriers as for Ring.
- **Sync:** the slave's phase steps at the pitch and restarts at zero when the master crosses zero upward. Two
  softeners keep the restart from clicking: an edge factor `1 - (1 - min(1, 256 e |m|))^4` from the master's last
  sample `m`, which scales the phase, and a fade `1 - (1 - min(1, 256 f (1 - |p|)))^4` near the ends of the phase.
  Saw is the scaled phase times the fade, halved; Tri is a half less the scaled phase's size.

Checked against the instrument on three traces of 594 samples (one per type), every word of state exact; the C
fixed point equals that, sample for sample, over 216,000 samples covering every type, input, carrier and wave.

## §2 The words

- Step: the oscillator's own pitch, as every other model's.
- Cross Modulation Depth: the 15-bit dial word, its EG and source added before the law as everywhere (vpmOsc §4).
- Sync's edge word is `7724 t` and its fade word `k t`, `t` Sync Modulator Shape's 15-bit value (for 0 see §8) and
  `k = floor(((128.125 - pitch) / 8)^4)`, the pitch as a MIDI note: the fade narrows as the pitch rises and is gone
  above note 128. The instrument computes `k` from its own pitch value; from the step this law is within 0.5%, and
  off by one or two at the very top.
- The Z1's fade word is 64 times that (`FADE_GAIN`, floored after the scaling, 2026-12-18): the Prophecy's closed the
  fade too early, and the Z1's Sync stays bright higher up. With a saw slave at +0, +12, +17 and +24 semitones
  (keys 60-100) and INIT SYNC1, the Prophecy's word left ours up to 35 dB short at the top keys (SYNC1 27 dB at key
  96); with 64 every take lands within about 1 dB to key 100, the +24 slave 2-2.6 dB short at keys 96-100. 32 leaves the
  top keys 2-8 dB short, 128 1-4 dB loud. Fading the other slave waves too changed INIT SYNC2 by 0.4 dB only.

## §3 The glide

Only the Cross depth glides, 1/128 of the way a sample. The fixed point floors at every step, so it settles a few
parts in a million below its word; the floating point settles on it.

## §4 Inputs

Input Select: OSC 1's sample of the same frame, the feedback bus, or the noise. Sync with OSC 1 follows OSC 1's
phase rather than its sample, so the slave restarts once per OSC 1 cycle whatever OSC 1's wave; with F.B. or Noise
it follows that signal's upward zero crossings. The instrument's feedback bus comes from its mixer, which Z1Alike
does not have yet: F.B. is the voice's last filtered sample, the nearest it has.

## §5 Floating point

Within -40 dB of the fixed point everywhere but Cross into a Saw carrier (-24 to -29 dB): the depth's settling
difference (§3) moves the phase by a few thousandths, and the Saw's edges land a fraction of a sample apart.

## §6 The Z1's additions (2026-12-17, first forms)

The Z1's MOD oscillator also takes the Sub OSC as its input (its sample, and for Sync its phase), and offers a
Triangle carrier and Square and Sine slave waves. Here the Triangle is 1 - 2|p| of the carrier's phase, the Square
slave the sign of the reset saw at half scale, and the Sine slave the parabolic sine of that saw at half scale, all
four played at full scale since (§8). The Sub runs whenever a MOD reads it, not only while it is heard. The Ring and
the Cross have their own laws (§7, §8).

## §7 The Z1's Ring (2026-12-17)

The Z1's Ring is not the Prophecy's: there is no shaping of the product, and Modulation Depth fades the carrier into
it. With the carrier c and the input x, both -1..1, and d the depth 0..1:

- Type 1: (1 - d) c + d 0.77 c x
- Type 2: (1 - d) c / 2 + d 1.02 c x

times `RING_CARRIER`, which puts the carrier at no depth 6 dB above the Cross carrier, as on the Z1 (a Saw carrier:
-25.9 dB against -31.8). Read from 36 takes with OSC 2 a sine at the same pitch, folded onto one cycle: the
carrier-plus-product form fits the sine-carrier cycles within 1-2% at depths 0, 50 and 99, and the input enters
linearly (within 2-4%), so nothing shapes it. Depth 50 lands halfway on both terms. The product weights are against
this engine's OSC 2 sine, which sits 3.8 dB under the Z1's; that is folded into them.

The carriers at no depth are the Z1's: Saw, a square, a triangle of odd harmonics at 1/n^2, and the parabolic sine
(third harmonic -29 dB). Wave Edge shapes the Saw carrier exactly as the Standard oscillator's Edge shapes its saw
(z1StdOsc §1, §2, the same code). Edge 50 already plays as 99; Edge 0 does not count as 1 here but as 1.2 times
Edge 1's word (`RING_EDGE_ZERO`), which puts it 17.8 and 14.8 dB under Edge 50 (Types 1 and 2) within 1.6 dB of the Z1's;
it was a fifth while the takes were read two octaves low.

The Ring can go 6 dB past a full-scale word, so it leaves the oscillator divided by `Z1_MOD_RING_HEADROOM` and the
voice restores it after the shapers, as for the Resonance oscillator (z1Voices §56). Both arithmetics compute it in
floating point; the fixed point takes its carrier from the instrument's words.

Against the 37 takes: within 1.6-4.5 dB, centred on the -3.2 dB a plain saw sits at, across the four carriers, both
Types and depths 0-99, and the Saw carrier's harmonics within 1-2 dB. Not reproduced: the Z1's products carry more
4th harmonic (Type 2 sine x sine -12 dB, here -49), OSC 2's saw as the input plays 7 dB quiet with too much
fundamental. The fold relates the input's phase to the carrier's only as this
engine starts them.

## §8 The Z1's Cross and Sync (2026-12-17)

**Cross** is linear frequency modulation: the input adds to the carrier's frequency, in hertz, by

    deviation = 10000 Hz x (depth)^2.75 x input       (input -1..1, depth 0..1)

whatever the note: depth 50 at the same pitch on notes 36, 60 and 84 fits one deviation, not one index. Read from 26
takes with OSC 2 a sine (and a saw, a triangle) at the same pitch, folded on one cycle and compared harmonic by
harmonic with a model of this law: depths 5, 10 and 25 fit within 0.4-3 dB on all four carriers, and the power 2.75
against a cube or a square settled it. Above depth 50 the spectrum turns on where OSC 2's cycle sits against the
carrier's; the carrier starting an eighth of a cycle on (`CROSS_START`, OSC 2 starting at 0) fits the Square at depth
25, the take that shows it most plainly (the pulse it becomes is uneven, -0.44 against +1). The Prophecy's law (a
phase push by the depth times the input) played depth 5 with harmonics 50 dB too strong.

`CROSS_SWING` is that deviation over this engine's OSC 2 sine, 16800: swept on the engine itself against 15 takes
(depths 10-99, all four carriers), it scores a mean 5.2 dB over the first ten harmonics, depths 10 and 25 within
1.2-3.3 dB, depths 50-99 within 4-12. 10000 over the sine's 0.536 peak would be 18657, which scores 5.6. Depth 99
is an index near 35 at the note, where the spectrum turns on the oscillators' phase and on a few percent of level,
and only one take each was made; no one start fits them all.

An earlier fit read the takes two octaves low, so its deviation came out a quarter of this (2500 Hz). Levels within -2.5 to -3.8
dB, as a plain saw. Wave Edge shapes the Saw carrier as for the Ring (§7); Edge 0 is 0.155 of Edge 1's word
(`CROSS_EDGE_ZERO`), 16.6 dB under Edge 50 as on the Z1 (a twentieth while the takes were read two octaves low).

**Sync**'s slave plays at full scale, twice the Prophecy's half scale: the Z1's Sync takes sit where its Standard saw
does, and this engine's were 20 dB quiet (the clamp holds it to a word). With that, every Sync take lands at -3.2 dB,
the four slave waves at 0, 7 and 12 semitones, other octaves and inputs alike, and the Saw and Triangle slaves'
harmonics match within 1 dB. Modulator Shape works as in §1; its 0 is 0.69 of 1's word (`SYNC_EDGE_ZERO`), 23.9 dB
under Shape 50 at no transposition, as on the Z1. Not reproduced: the Square slave's 3rd harmonic (-36 dB on the Z1, -55 here),
and the Sine slave's top harmonics fall a few dB faster. A Noise master plays 17 dB quiet.

## §9 Level against the Standard oscillator (2026-12-17)

On the Z1 the Standard oscillator's saw and the Cross carrier at no depth play within 0.7 dB of each other; here the
Cross carrier played 5.2 dB above the Standard saw. `MOD_LEVEL` (0.55) brings Ring, Cross and Sync down by that, in
both arithmetics. Four takes played back to back in one session (the Standard saw, the Cross saw at depth 0, an Organ
and a Resonance take) now land within 0.7 dB of one another against the Z1. The levels in §7 and §8 were read against
the Cross carrier and stand as levels relative to it.

## §10 The Sync's Square starts low (2026-12-17)

After each reset the Z1's Square slave starts LOW and goes high halfway through its cycle; ours started high. On its
own a Square slave sounds the same either way up, so no single-oscillator take showed it, but against anything
else its master drives - the Sub it is synced to, a second oscillator - the sum depends on it. A007 (both
oscillators Sync Square, OSC 1 synced to the Sub) went from 7.7 dB quiet and a cycle match of 0.77 to 1.6 dB and
0.99 once the Square was turned over, and every other factory program with a Square slave matched as well or better
(A088 0.78 to 0.90, A102, A118, A126, B077, B087). Turning the whole Sync output over instead made the Saw and Sine
slaves worse (A023 0.99 to 0.84), so only the Square is turned.

