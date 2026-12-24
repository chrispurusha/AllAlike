# tiEnvelope.c - the envelopes

The amplifier envelope so far; the filter envelope will be the same code with its own five controls.

## 1. Ticks
The envelope moves in ticks, 46875 / 4 = 11718.75 a second, whatever the host's rate. Each control is worked out as a
rate per tick, then turned into a per-sample step for the host's rate: an added rate times ticks per sample, a
multiplier raised to the power of ticks per sample. So the times are the same at 44.1, 48 or 96 kHz.

## 2. Attack: a straight line
The level climbs from wherever it is to full in a straight line, adding a fixed rate each tick. The rate is a curve
read at every fourth step of the dial, straight-line between: at step i (dial = 4i) log2 rate = 0, log2 0.75, then
-1 per point to -5 at i = 6, -1/2 per point to -17 at i = 30, then -1 per point. Dial 0 is full in one tick; 64 takes
87.4 ms, 80 349.5 ms, 96 1.40 s; each 16 dial steps four times as long.

## 3. Decay and Release: an exponential fall
The level is multiplied by (1 - rate) each tick - an exponential fall towards zero. Decay stops at the sustain level
(a fall towards zero that stops, not an approach to the sustain level: with Sustain 0 or 64 the curve is the same until
it reaches 64's level). Release falls from wherever the level is. Both read one curve at every fourth dial step, log2
rate at breakpoints i = 0, 4, 7, 12, 24, 28, 33, 34, 35 of -4, -8, -9.5, -11, -14, -15.2, -17.2, -17.7, -19, straight
between, nothing past 35. Time constants: Release 4 2.7 ms, 32 76 ms, 64 350 ms, 96 1.40 s, 127 9.0 s.

## 4. Sustain, and Sustain Time
The amplifier's sustain level is half a curve plus half a line, with x = dial / 127: s = c(32x)/2 + x/2 + 2^-15,
limited at 1, where c is 0 at 0, then 0.1 x 2^(-2.8 - 0.8(5 - i)) up to i = 5, 0.1 x 2^(-0.4(12 - i)) up to 12
(-20 dB), then 1 dB per point to 0 dB at 32. Sustain 64 sits at 0.33, 127 at full scale - above where Attack stops,
so Decay ends at once and Sustain Time starts falling as the note starts. The filter's envelope and envelopes 3 and 4
take x + 2^-15, a straight line (§7). Until 2026-12-02 Float read c at dial/4 and added dial/256, 2% low at 127, and
used the amplifier's curve for all four envelopes; Sustain Time 0 at Sustain 127 then held full level for 150 ms
(Gruvalimb C058 played 20 dB loud in Float), and every filter envelope's sustain sat low.

Sustain Time (the panel's -64..+63; 64 on the wire is 0) moves the level once it has reached sustain:
- below the centre, an exponential fall towards 2^-15 at half the decay curve's rate at (9/16) x dial;
- above it, a straight rise at a quarter of the decay curve's rate at (9/16) x (128 - dial), stopping at 127/128;
- at the centre it holds.
So -32 falls with a 0.99 s time constant, -48 0.19 s; +16 rises 0.097 a second, +32 0.51.


## 4a. The mix levels
Sub, Noise and Ring take their level from the same table as the amplifier's sustain, mixed differently: a quarter of the
dial (over 127) and three quarters of the table read there, `ti_env_mix_level()`. Full at 127, 0.247 at 64. It replaced
a fitted curve (the sustain level to the power 1.25) that was within 0.2 dB of it everywhere (2026-11-12).
## 5. The end of a note
A release ends, and frees its voice, once the level is below 2^-16 (-96 dB). Where the instrument itself lets a voice go
is not known; this is far enough down not to be heard.

## 6. Changing Sustain while a note holds
While something moves Sustain (an LFO's assign, a matrix route - any modulation of it that is not zero), the level
in the Sustain stage is the modulated sustain at every update: it takes a new value at once, in one update, and
Sustain Time adds no slope. Checked against the reference 2026-12-07 on the filter envelope: a square LFO 2 on
Sustain steps the level within one update, exactly, and with Sustain Time 40 the level stays flat; a route at
amount 0 slopes as usual. With no modulation, a Sustain dial turned while a note holds glides to the new level in a
straight line, 2^-12 a tick (about 2.9 full-scale a second), then Sustain Time carries on from there - not yet
checked against the reference.

## 7. Checks (2026-10-27)
Against reference renders with the Init Single (oscillator 2 out, filter open, A4 held), each envelope against its own
peak: Attack 64 and 96, Decay 48 / Sustain 0, Decay 80 / Sustain 64, Sustain Time -32 and +32, Release 4, 16 and 64,
the shape within 0.1 dB from 20 ms on; times as §2-4 within 1% (Release 0 to 127). The level does not follow
velocity in the Init Single - its velocity to volume is 0 (tiVoices notes §7).

## 7. Fixed: matching the instrument
With Arithmetic at Fixed (and in tools/tirender) all four envelopes - amplifier, filter, 3 and 4 - are computed in
fixed point, and match the instrument at 44.1 kHz. The update, the level and the Decay, Release and Sustain Time rates
are the same for all four; the amplifier differs from the other three in its Attack, its sustain level, where it starts
and where Attack stops (see the end of this section). The amplifier's:
- The level is a 48-bit word, updated once every 16 samples. Attack adds its rate to the level's high word and stops at
  127/128 of full scale; Decay, Release and a falling Sustain Time take the level's high word times their rate off the whole
  48-bit level, so the bits below the word carry from update to update; Decay stops exactly on the sustain level, a
  falling Sustain Time on 1/32768 of full scale, a rising one on 127/128. A note from silence starts at 1/2048.
- The rates: the curve's points (33 for Attack, 37 for the falls), read at dial / 4 with a straight line between points
  (the fraction as a word, the product's lower bits dropped), times a scale of 0.5 x 46875 / the sample rate, doubled,
  the product's lower bits dropped towards minus; four times that per update. Sustain Time reads the fall curve at
  9/8 of twice its distance from 64, halved for a fall, quartered for a rise.
- The sustain level: the dial over 127 as a word (dial x 66052); half the sustain curve there, half that word, plus
  1/32768, limited at full scale - so Sustain 127 is full scale, above the attack's 127/128, and holds there.
Checked against the instrument: every rate for every dial value 0-127 the same; a whole note (Attack, Decay,
Sustain, Sustain Time 40 and Release 64) the same level at all 1944 updates; all 128 sustain levels. Sustain Time
now starts falling as the note does (it waited 150 ms behind a sustain level 2% low), and Sustain Time 0 sits on the
floor instead of 12 dB over it. At other sample rates the scale follows the rate; the update stays 16 samples.
The filter's envelope and envelopes 3 and 4:
- Attack reads the fall curve, not the attack curve: its rate there (as above, before the four) halved, plus that half
  times the curve's point as a fraction; Attack 0 jumps straight to the top. About eight times slower than the
  amplifier's at 64, the same at 120.
- The sustain level is the dial over 127 as a word, plus 1/32768: a straight line, no curve.
- A note from silence starts at 0, and Attack rises to full scale.
Checked: Attack and sustain levels for all 128 dial values, all three envelopes; three whole notes (filter, envelope 3,
envelope 4, different settings each) the same level at every update. Filter-envelope sweep against the reference:
Attack 0 band error 6.3 -> 0.5 dB; what is left is common to every setting, the filter's answer to the envelope.
Between updates the level moves in a straight line, sample by sample, from one update's level to the next's, as the
reference's does (an attack measured sample by sample rises at a constant 0.002 a sample); a note from silence takes
its first update at once, so Attack 0 starts at full level on the first sample. The amplifier uses it directly, in Float
too since 2026-12-07 (§7a). Amp envelope sweep: worst level 2.16 -> 0.43 dB.
Float keeps the closed forms of §2-§4 but with Fixed's laws throughout (2026-12-02): the sustain levels above, the
others' Attack off the fall curve (half the rate, times 1 + half the point; 0 jumps to the top), the amplifier's start
at 1/2048 and its top at 127/128. Both paths now give the same level within 0.1 dB after the first update.

## 7a. Float updates as Fixed does
Float's envelopes keep their closed forms (§2-§4) but reach the outside as Fixed's do (2026-12-07): every 16 samples an
update carries the next 16 samples' steps at once, and between updates the level moves in a straight line from one
update's level to the next's; a note from silence takes its first update at once. A gate (a new note, a release) takes
effect at the next update, as on the instrument. Before this Float moved every sample, so an Attack 0 note from
silence started at about a quarter of the level Fixed reaches at once, and a re-strike from a release rose without the
instrument's wait for its update. That was all that kept Float apart from Fixed on T076 (an arpeggio through the ring
modulator: 6.6/6.6 against the reference, now 3.1/2.3 as Fixed's 3.1/2.4), U048 (the filter envelope's opening into a
resonant band pass: 9.2 -> 1.9 in the first quarter second) and O062 (5.0 -> 2.3). The amplifier uses the level
directly in both Arithmetics, so voices notes §32's block-wide line has gone.

## 8. The input follower (2026-12-22)
It shares the filter envelope's level word. Each update the input's peak lets go by the envelope's Decay and the smoothed
level moves to it by its Attack; what the filter hears is 2 x level x (Sustain + 0.125). The ordinary envelope goes on
running on the same word, so a note's start still shows as a bump. In its decay stage the instrument overwrites the
smoothed level with the envelope's low half, a little noise on the cutoff: kept with Anti-alias Off, left out with it On.
Checked at eight settings of Attack, Decay and Sustain: the same shape, 0.5 dB apart in the noise floor.
