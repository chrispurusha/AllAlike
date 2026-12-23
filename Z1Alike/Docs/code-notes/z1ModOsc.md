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
- Sync's edge and fade words, and the Saw carrier's: §12 and §13 (the Prophecy's laws, used until 2026-12-22, do not
  hold on the Z1).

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

## §7 The Z1's Ring (2026-12-17, its products 2026-12-22)

Modulation Depth fades the carrier into its product with the input. With the carrier c, the input x and `r = c x`, all
-1..1, and d the depth 0..1:

- Type 1: (1 - d) c + d r
- Type 2: ((1 - d) c + d 4r(1 - |r|)) / 2

times `RING_CARRIER`, which puts the carrier at no depth 6 dB above the Cross carrier, as on the Z1 (a Saw carrier:
-25.9 dB against -31.8). So Type 2 is the instrument's own shaped product (§1), the carrier unshaped beside it, and Type
1 leaves the shaper out. `RING_PRODUCT` puts this engine's Standard oscillator on the Z1's word.

Read from takes with OSC 2 a tritone up (Captures/Z1/ring-2026-12-22), so that the two phases drift past every pair of
values: every m f1 + n f2 fitted at once (what is left is 35-50 dB down), the two phases taken from the sum and
difference tones, and the output laid against c x. It is a single curve of c x: a line for Type 1; for Type 2 0.109,
0.207, 0.30, 0.375, 0.430, 0.464, 0.485, 0.508 at c x = 1/16 to 1/2 in steps of 1/16, the parabola within 0.012, and the
same curve with OSC 2 at half and a quarter of its level. At depth 50 every product is 6.0 dB down and as shaped as at
99. Sine and Triangle carriers, a sine or a saw as the input and depths 0, 50 and 99 now land within 0.1 dB in every
term down to -80 dB. The first form (2026-12-17), read from OSC 2 at the carrier's own pitch, had no shaper: Type 2's
3f1 + f2 terms were 13 dB short, its products 1 dB and Type 1's 1.6 dB quiet, and Ring Streamer (012), two Rings
hearing each other, 12-20 dB short in its upper harmonics.

The carriers at no depth are the Z1's: Saw, a square, a triangle of odd harmonics at 1/n^2, and the parabolic sine
(third harmonic -29 dB). Wave Edge shapes the Saw carrier by a law of its own, shared with the Cross (§13).

The Ring can go 6 dB past a full-scale word, so it leaves the oscillator divided by `Z1_MOD_RING_HEADROOM` and the
voice restores it after the shapers, as for the Resonance oscillator (z1Voices §56). Both arithmetics compute it in
floating point; the fixed point takes its carrier from the instrument's words.

## §8 The Z1's Cross and Sync (2026-12-17)

**Cross** is linear frequency modulation: the input adds to the carrier's frequency, in hertz, by

    deviation = 12390 Hz x depth^3 x input       (depth 0..1 in the dial's 16-bit steps, input a Standard sine)

whatever the note. Read again on 2026-12-22 (Captures/Z1/cross-2026-12-22) from a Triangle carrier under a sine at the
same pitch, depths 5 to 65 on keys 36, 48 and 60. Free-running oscillators meet at an arbitrary phase, so each take is
fitted for the swing with that phase left free; the three keys agree within 1% from depth 30 up, and the swings (105, 343, 813,
1547, 3502 Hz at 20, 30, 40, 50, 65) are the cube within 3%. The earlier power of 2.75 came from comparing harmonics
at one assumed phase. `CROSS_SWING` is the deviation over this engine's OSC 2 sine; fitted the same way, the engine's
own output gives the Z1's swings. The carrier starts an eighth of a cycle on (`CROSS_START`).

Wave Edge shapes the Saw carrier as for the Ring (§13). What a Cross hands to the other oscillator, and two of them
fed by each other: z1Voices §74.

**Sync**'s slave plays at full scale, twice the Prophecy's half scale: the Z1's Sync takes sit where its Standard saw
does, and this engine's were 20 dB quiet (the clamp holds it to a word). With that, every Sync take lands at -3.2 dB,
the four slave waves at 0, 7 and 12 semitones, other octaves and inputs alike, and the Saw and Triangle slaves'
harmonics match within 1 dB. Modulator Shape and all four slave waves follow §12 since 2026-12-22. A Noise master plays 17 dB quiet.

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

## §12 Sync's softeners on the Z1 (2026-12-22)

Read from takes of a slave at 0, +7, +12 and +24 semitones, 15 Shapes, all four waves, keys 36-120 (Captures/Z1/
modedge-2026-12-22), each fitted on up to 24 harmonics. With `S(x) = 1 - (1 - min(1, x))^4`, `m` the master's last
sample, `p` the slave's phase, and a softener

    s(note) = (V / 99)^2 x ((128.125 - note) / 8)^2        V = max(Shape, floor(7 + 0.6 Shape))

the start of a cycle is softened by `start = S((s(slave's note) |m|)^2)` and its end by `end = S(s(master's note) (1 - |p|))`.
Shape 0 and 1 therefore play alike, as do 2 and 3, and from about 18 up V is the Shape. The waves are:

- Saw: `p start end`.
- Triangle: `1/2 - |p start|`, with no end softener.
- Square: `sign(p) start end S(s(master's note) |p|)` - its flip in mid-cycle is softened as its end is.
- Sine: `start x 4p(1 - |p|)`: the start scales the sine, not its phase, and there is no end softener.

The words hold `s / 256`; squaring the saturated `s |m|` is the same as saturating its square. The master's note is that
of the other oscillator or the Sub; for the feedback and the noise, which have none, the slave's own is used, a guess.
Before this the slave stayed up to 58 dB too loud at the top keys with a low Shape; now every harmonic down to -110 dB
lands within 0.3 dB of a constant level, to key 108.

## §13 The Ring's and Cross's Saw carrier (2026-12-22)

The edge's width does not follow the pitch, as the Standard oscillator's does: with `S` as in §12 the carrier is

    p S(w (1 - |p|))        w = 1/8 + 64 (Edge / 99)^2

at every key, in Ring and Cross alike, both Ring Types. At Edge 0 that is nearly the parabolic sine. Read at Edges 0, 1,
5, 10, 20, 30, 40, 50, 70 and 99 over keys 36-120. The Standard oscillator's law then, used here before, was 12 dB loud at Edge 0 in the low
keys and 46 dB quiet at the top; now every harmonic is within 0.3 dB. The word holds `w / 256`.
