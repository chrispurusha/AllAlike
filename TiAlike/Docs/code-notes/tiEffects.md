# tiEffects.c - the effects

## 1. EQ
A low shelf, a parametric middle and a high shelf, 0.25 dB a step about 64. The shelves are gentle, the cookbook's with slope 0.5, their corners 1.75 times further in than the frequency shown.

The middle is not the cookbook's peak, whose cut is as wide as its boost: it is a band pass of unit peak added to the signal, (G - 1) of it, so a cut is much narrower than the boost of the same size (at Q 64, 0.87 octaves at -12 dB against 3.0 at +12, half-gain width). It is built as the digital filters are (tiFilter notes): on their third-octave points, the point Frequency / 4 - 1 (a semitone a step, 630 Hz at 64), and on their Q rows with two broader ones below them, Q -11 and -7 dB, then -3, -1, 4 and 9 dB; the row is 5 Q / 128, so the dial spans Q 0.28 to about 2.7. Point and row interpolate as the filter's do, the cosine linearly and r^2 / 2 between rows, which is why the Q does not climb smoothly. Against reference renders, every Frequency, Q and Gain tried within 0.24 dB (0.01-0.04 rms), Frequency 127 within 0.64.

## 2. Distortion
After the voices and before Patch Volume and the EQ, on each side, so its character does not change with Patch Volume, nor with its modulation, which is the part's (voices notes §7). Patch Volume slides from the last block's value across each block. A Single older than format 9 has no Distortion Mix; the upgrade sets it to full (tiUpgrade notes).

Nearly every curve is a shaper with no memory, then a delay of 26 samples, then a 14.7 Hz high-pass. A plain input-to-output curve cannot hold that, and is what the first version tried.

- Light, Soft, Medium, Hard and Digital are saturation curves 1-5, with Intensity as drive.
- Wide is the parabola of §2b on its own, with no filters, and straight through at Intensity 0 (2026-12-07).
- The Bounces and the Folds are one curve: level times a sine at a rate rising 10 dB every 16 steps. They differ in how far they follow it before holding: three quarters of a turn for the Bounces, without limit for the Folds. Triangle, Hard Bounce and Sawtooth use the same rate with their own wave. The level keeps the slope near 1 at low Intensity, so one formula covers the whole dial.
- Wave Shaper is a sine whose rate climbs 18 dB across Intensity.
- Rectifier crossfades from the signal to a folded form of it, and has no delay, but keeps the high-pass: the fold leaves a large offset, which the instrument does not pass (without it a quiet input came out 7-20 dB loud, all of it DC; the rest within 0.5 dB, 2026-11-12).
- Bit Reducer and its older form round to a step. The newer step doubles every 12 steps of Intensity up to 64 and every 24 above it.
- Treble Booster tilts the signal ahead of the shaper, cutting lows and lifting highs; High Cut is a two-pole low pass after it, its corner an octave lower every 21 steps.
- The Rate Reducers are a sample and hold. The older hold doubles every 23 steps, the newer every 12. Neither reducer takes Treble Booster or High Cut, and neither goes through the delay and high-pass.
- Low Pass and High Pass are the one-pole of tiTone notes §1 at place 1 - Intensity/128 and Intensity/128.
- At a low Intensity, where the signal has not reached the curve, some curves run straight through.
- The Overdrives are a chain of their own, in §2b.
- The Rate Reducers pass no DC: a hold landing on the same point of each cycle gives silence, not a constant.

## 2b. The Overdrives
Each Overdrive is the instrument's own chain: first-order filters around a shaper, then the delay and high-pass of §2. Checked against the instrument (2026-12-07); every stage of every curve matches its output to within rounding.

**Filters.** Every filter is a bilinear first-order section, its corner on a 1/12-octave grid from 13.6 Hz. Low-pass and high-pass have unity gain unless a gain is given. The **tilt** is a low-pass and a high-pass on one corner f, weighted 1/r and r, with r = sqrt(f / 82.42 Hz). It has a zero fixed at 82.42 Hz and a pole at f: the lows are cut by sqrt(82.42 / f), the highs lifted by sqrt(f / 82.42), and it is unity at the geometric mean of the two. A **split** feeds one input to a low-pass and a high-pass with gains of their own, and sums them; Tone moves the gains. Pepper's **band-pass** is a two-pole band-pass whose peak gain is 1.

**Shaper.** The shaper has no memory. Its input is scaled by 2^15 y34. Mint, Curry and Saffron then read a 129-point curve of the instrument's, which is odd and saturates to 1. It is kept as its 65 positive points: no closed form came within 2% of it. Onion, Pepper and Wide use 2u - u|u| instead, with u clipped to ±1. The output is scaled by y35. With d = max(0, 0.625 Intensity/128 - 0.013672):
- y34 = 2^((64/3)(d - c - 0.703125)), where c is 0.140625 for the curve and 0.046875 for the parabola.
- y35 = 2^((64/3)(g - 0.220703)), where a = max(0, 0.408203 - d) and g = (4/3) a^2 up to a = 0.375, a - 0.1875 above.

Intensity moves only these two words and, in Curry and Pepper, the tilt (and Pepper's Q). It does not move the level, so the old level ramp over Intensity is gone. Our signal is 3.73 times the instrument's at the shaper: the input is divided by that, and the output multiplied by it.

**Chains.** Points are at Tone or Intensity 0, 32, 64, 96 and 128. Mint's and Pepper's Tone corners are at 0, 16, 32, 48 and 64, and hold from 64. Corners are interpolated in their logarithm; gains and Q are linear in the gain and logarithmic in Q.
- **Mint**: tilt 1077 Hz, low-pass 5275 Hz, curve, low-pass on Tone (440, 622, 784, 1108, 3521 Hz), high-pass 49 Hz.
- **Curry**: tilt on Intensity (82, 151, 247, 360, 933 Hz), low-pass 2218 Hz, high-pass 87 Hz, then the curve, last.
- **Saffron**: tilt 831 Hz, curve, split (low-pass 293 Hz with gains 1, 0.64, 0.55, 0.31, 0.14; high-pass 985 Hz with gains 0, 0.16, 0.34, 0.55, 0.69), low-pass 14036 Hz at 2.83.
- **Onion**: low-pass 465 Hz, high-pass 155 Hz, parabola, split (low-pass 522 Hz with gains 1, 0.75, 0.56, 0.34, 0.125; high-pass 1314 Hz with gains 0, 0.16, 0.39, 0.625, 0.91), low-pass 11139 Hz at 2.
- **Pepper**: tilt on Intensity (1760, 1760, 1047, 523, 82 Hz), band-pass at 586 Hz with Q on Intensity (0.031, 0.195, 0.195, 0.489, 0.696), parabola, low-pass on Tone (414, 696, 2628, 3508, 9366 Hz).

Wide matches the instrument from Intensity 1 (-97 dB at 64, -102 dB at 127, -42 to -62 dB below 24, where the drive word is only a few bits); its three presets came closer (mean 3.3 to 3.0). Against reference renders, every preset using an Overdrive (12 of them) came closer, and none came further: mean 5.6 to 2.3, A060 6.5 to 3.4.

Not yet the instrument's: after the chain, before the mix, the instrument runs a 13.6 Hz high-pass (ours is the 14.7 Hz of §2). It then runs a low shelf at 252 Hz (+3 dB at DC); whether that belongs to the distortion or to Analog Boost (§5) is not settled.

## 2a. Quality
Quality acts on the Rate Reducer and the Bit Reducer only, as a share q = Quality / 128 (127 is a full 1).

- **Rate Reducer**: each new held value is reached by a straight glide, over (1 - q)^2 of the hold - the whole hold at
  0 (a straight line from one value to the next), none at 127 (the plain hold). Measured from the waveform at
  Intensity 64 and 80: 1.0, 0.77, 0.56, 0.39, 0.25, 0.14, 0.06 and 0.02 of the hold at Quality 0-112, every one within
  0.01-0.07 of the law.
- **Bit Reducer**: a crossfade from the input (Quality 0) to the rounded signal (127). The reference's output at any
  Quality is that blend of its own two ends to within -41 to -53 dB, the share rising faster than q: 1.0947 q +
  1.0389 q^2 - 1.1529 q^3, scaled to reach 1 at Quality 120 and held there (within 0.003 at Quality 4-112).

Against reference renders, a sine at Intensity 32, 64 and 96 and Quality 0-127: octave bands within about 1 dB.

## 3. Phaser
Stages n is n second-order allpass sections on each side, all sharing one pair of coefficients, so n notches once mixed with the dry signal (the instrument's own structure, 2026-12-07; it had been 2n first-order sections). Each side's input gets its own output from a sample ago times the feedback, 0.9375 x (Feedback - 64)/64. Mix is two straight lines, not an equal-power crossfade: with m = (Mix - 64)/64, and 1 at 127, the dry is 0.707 - 0.293 m below the centre and 0.707 (1 - m) above it, the wet 0.707 (1 + m) below and 0.707 + 0.293 m above - 0.707 each at 64, all wet at 127. Checked against the reference on a saw at nine settings, held and swept, every octave within 0.1 dB of the reference's on-minus-off. The phaser comes before the panning, so a sound panned hard left stays left; which side feeds which cannot be told from the output, and each side feeding itself matches.

## 4. Chorus
A delay line read at a moving point, the two sides in antiphase, Mix an equal-power crossfade. Delay sets the base time, 0.156 ms a step, and Depth the movement, up to half the base either way; at Delay 0 nothing is left to hear. Vintage, Hyper, Air, Vibrato and Rotary use the same for now.

## 5. Character
Analog Boost (type 0) is a low shelf: Intensity sets the lift, up to about 6 dB; Tune moves its corner and takes the lift down as it rises. It sits here, after the distortion, as the instrument has it: V037 and V038 (Distortion Intensity 100) lift their lows 6 dB on the instrument, which a boost ahead of the distortion cannot do (2026-12-06). It was in the voice output until then. The instrument's shelf also dips 1-3 dB above about 1 kHz, not reproduced. Vintage 1-3, Pad Opener, Lead Enhancer and Bass Enhancer are fixed tone curves that Intensity and Tune do not change, built as octave bands; Vintage 3 is flat. Speaker Cabinet is one fourth-order filter: a pole pair fixed near 84 Hz and a Butterworth pair that Tune moves, over a numerator with zeros at DC and Nyquist that is a straight line in Intensity, so Intensity crossfades between two filters. Stereo Widener leaves the middle alone: left gains a side signal and right loses it. The side is the middle through a sixth-order filter, its level a straight line in Intensity, its poles and zeros following Tune.

## 6. Filter bank
Before Distortion, as a clipped signal after a low pass shows.

- Ring Modulator multiplies by a sine. Frequency Shifter uses a phase splitter, so Shape L and Shape R move each side from one sideband through both to the other. Both run at 12 kHz times 2^(-3(64 - d)/16), d being the distance of Frequency from 64.
- Vowel is two formants in parallel, sharing one level. Their places were measured every 16 steps of Frequency and the dial wraps round to where it began. Q is 0.5 times 2^(res/24.2).
- Comb is a delay tuned as a note, Frequency plus 12, Stereo Phase spreading the two sides around it. Feedback is a straight line in Resonance.
- 1, 2, 4 and 6 Pole XFade and the VariSlopes are bilinear state-variable sections. Cutoff is in semitones and Q is 0.487 times 2^(res/16). At no resonance the 1 Pole type is low pass plus half the band output, which is exactly first order, and the 6 Pole is a Butterworth. Shape runs low, band, high, equal-power between neighbours; resonance sits on the first section.
- VariSlope band pass moves through one to three sections. Low and high pass move from two poles towards three, and are the least exact of these.
- Mix is an equal-power crossfade, except on Comb, which keeps its dry path, and Ring, which leans towards dry.

Filter bank values are measured on a mono signal at 48 kHz.

## 7. Off means off
An effect that is off does no work: Distortion at Mix 0 or Off, the Filter Bank at Mix 0, the Widener at Intensity 0, the EQ's flat bands. When one goes off its delay lines and filters are cleared, so switching it on again plays nothing stale. The voices do the same (tiVoices §7).

## 8. Delay
A step of Delay Time is 256 samples at 46.875 kHz, 5.461 ms, as on a tape (the reference at 44.1 and 48 kHz agrees within 0.3%, 2026-12-02; 5.333 ms had been assumed). Send leaves the dry signal alone up to 95 and then takes 1/32 of it away a step, 127 counting as 128: at full Send the dry is there at -1/32. The wet rises to 1 at Send 96 (0.056, 0.146, 0.258, 0.417, 0.676 at 16 to 80). Feedback is the byte / 128. (2026-12-22, from the echoes of a short pluck, within 0.003.) Every classic mode, Simple Delay included, reads one line from two places, fed with the sum of both sides and the left tap's feedback, so both sides repeat at the left's period (Simple Delay had been two lines; a sound panned hard left then never echoed on the right, which the reference does). The feedback comes back inverted, every repeat the negative of the one before (correlation -0.77 to -1.00 at Feedback 30-127, Simple, Ping Pong and Pattern, 2026-12-02): overlapping repeats of a long note partly cancel instead of piling up. Send sets what goes into the line, not what comes out, so a Send the matrix moves shapes each repeat as it enters and the repeats already in the line keep their level (the reference's repeat-to-repeat ratio stays at the feedback's with LFO 2 on Send; with the Send at the output it swung 0.83-1.2). The matrix on Send moves the dry as well as the wet, as the dial would (2026-12-23, LFO and constant sources; an earlier reading of B052 with the amplifier envelope as source had it moving the wet alone, but the envelopes reach no shared setting, tiVoices notes §22). Tape keeps its own loop, unmeasured: Ping Pong sets the right to a ratio of the left, and Patterns count sixteenths of the tempo for each side. Their sixteenth is the tempo's (2026-12-22). Color, modulation, Tape delay and where Delay sits against the EQ are not measured.

The plug-in has global Delay and Reverb switches, outside the sound, so a DAW's effects can take over. Off means the dry signal, untouched, whatever Send says.

All seventeen patterns (2026-11-09): Pattern x+y is x sixteenths on the left and y on the right, modes 6-22 in the
instrument's list order. Only the first six (1+1 to 2+3) had been built; the eleven after them (2+5 to 5+5) played 1+1,
which is why A006 (Pattern 5+3) sounded nothing like the instrument.

The routing is the other classic modes': one line, the left tap fed back, the right a second tap on it, so both sides
repeat at the left's period. The longer side sets the pattern's length: when that is too long for the line (§11) it is
halved and the shorter side with it, and the modulation's swing (§8a) is a share of it, not of the Time dial. Before
2026-12-22 ours never halved a pattern and swung it by the dial. Against reference renders, all seventeen patterns at 84, 120
and 150 BPM: every echo within 6 ms (gaps in the renders account for 3 a time) and 0.03 of its level.

## 8b. Tape
Tape Type replaces the classic delay with a tape: two lines, left and right, whatever Delay Mode says.

- **Times.** Tape Clocked takes Left and Right from their lists, 1/32 and 1 to 8 sixteenths at the host's tempo, each
  side stopping at 734 ms. Tape Free and Tape Doppler take Delay Time, 5.461 ms a step (256 samples at 46.875 kHz,
  the classic delay's too), and Ratio shortens one side: 1/4, 2/4 and 3/4 the left, 4/3, 4/2 and 4/1 the right
  (to 3/4, 1/2 and 1/4 of the time). Against reference renders: every case tried within 0.6 ms (Clocked within 4 ms
  at the longest).
- **No delay modulation.** Rate and Depth move nothing on a tape: the reference's two sides stay together.
- **Feedback** is Feedback / 64 a trip, so 64 keeps the repeats at one level (0.496 at 32, 0.986 at 64 measured).
  Above 64 what goes round is limited: straight up to a knee and rounding off below a ceiling, so at 127 the repeats
  settle about 20 dB below full scale instead of growing (the reference settles at -21 dB).
- **Bandwidth** narrows the band on to 1 kHz from both sides, two poles each way, the corners moving in by 1.2 octaves
  every 32 steps (31 Hz and 29 kHz at 0, 970 Hz and 1 kHz at 127). The whole of it acts once, on the way in; three
  quarters of it again on each trip round. Against reference renders the single echo within about 3 dB in each octave
  at 32, 64, 96 and 127 (two-pole fits within 0.05-3 dB), the first echo at 127 18.1 dB down against 18.4, then about
  4.5 dB a repeat against 3.5-5.
- **Tape Doppler and Tape Free** sound the same on a steady time. A change of time glides over about 0.2 s, so the
  pitch bends as a tape's would - not measured, and the two are not yet told apart.

Measure long times with a held note: the reference stops processing about 0.4 s after its voices end, so an echo due
later never comes out and looks like a limit that is not there (2026-11-12).

A classic delay is one line for both sides and the Tape two. Changing to the Tape copies the one into the second, so that its echoes go on at both sides;
before 2027-01-02 the right side began with what it had held when the Tape was last in use.

## 9. Reverb
A tank of tapped delays and allpasses in one ring of 16382 words, run at half the sample rate, each Type its own list of read offsets. These lists are the one table here: their entries must sum exactly for the read points to keep their places, so scaling them does not work. Two values drive it: one from Time, scaled by the room, and one from Damping; the other coefficients follow them with simple limits. Send follows Delay's law; Predelay is §9a. Color and the Feedback modes are §9b. It counts samples, at half the rate whatever the rate is, so at 88.2 and 96 kHz the room is half the size and its reflections come twice as soon, as on the instrument. The modulation is §9c, Time and Damping §9d.

## 9b. Reverb Color and the Feedback modes
The pre-delay is a loop, at the tank's half rate, with Color inside it. Color is Delay Colour's filter and law (§25a):
a bilinear one-pole, low pass below 64, high pass above, nothing at 64, its place moved by 3/32 for the half rate (tiTone notes §1). With
d the pre-delay's output and k the feedback:

- **Reverb** and **Feedback 1**: the tank takes Color(d); the line takes the input minus k x Color(d).
- **Feedback 2**: v = Color(input minus k x d) goes both into the line and into the tank, so the first pass reaches the
  tank with no pre-delay.

k is Feedback / 128 in the two Feedback modes and 0 in Reverb, so Feedback 1 at Feedback 0 is plain Reverb. The minus
matters: every other repeat comes back inverted, and with a long tail overlapping the next repeat the sum is 4-5 dB
quieter than with the repeats in step. Against reference renders (2026-11-20): each repeat k down to within 0.1 dB at
Feedback 16-127; the level with Feedback within about 1 dB at Time 32-127, Damping 0 and 127; each repeat's colouring
within about 1 dB at Colour 16-127 in octave bands, 3 dB at Colour 0. Plain Reverb's spectrum moved closer too (mean
error at Colour 127 from 2.9 to 1.8 dB); a dip at 400-800 Hz that does not depend on Color is the tank's.

## 9c. The tank's modulation
One read point of the tank moves: a triangle, once a tank sample, goes 1678/2^23 of the way from -1 to 1, and the point
reads up to ten words further back at either end. A cycle is about 10000 tank samples, 0.42 s at 48 kHz.

## 9d. Time and Damping
Each dial is dial/128, 127 counting as 1. Time goes through the room's own curve of nine even steps, is squared and
raised by 129/128: the feedback g. Damping is turned over, bent through 0, 1/16, 1/4, 1/2, 1 at quarter steps, taken
through the same room curve, x 127/128 + 4/128: the share that passes the damping filter. The two diffusers follow g:
0.4 + 0.75 g held in 0.45..0.62 and 0.25 + 0.55 g held in 0.3..0.48. With these and the fixed half rate, noise through
the four rooms is within 1.5-2.5 dB rms of the instrument at 44.1 to 96 kHz (about 7 at 88.2 kHz before), at the same
level, and each reflection lands on the instrument's sample.

## 9a. Reverb Predelay and Clock
Predelay is 5.461 ms a step (256 samples at 46.875 kHz), up to 502 ms at 92. Reverb Clock replaces the dial with a
note value at the host's tempo - Delay Clock's list (§11), but at the tempo as it is, without the delay's 0.9816 -
halved while it is longer than 533 ms (25600 samples at 48 kHz): at 120 BPM a half note is folded to 500 ms, three
quarters to 375. Against reference renders, a held note with the Send at full, the wet sound's arrival: every
Predelay step tried from 10 to 92 within 0.5 ms, the clock values 1/64 to 3/4 at 120 BPM within 0.5 ms, the fold
between a 531 and a 536 ms quarter note (2026-11-12; Predelay had been 1.875 ms a step, a third of the instrument's,
and Clock did nothing). A short note is no use for the long values: the reference stops processing about 0.4 s
after its voices end, so a later arrival never comes out.

## 10. Sample rates
Nothing is resampled: the engine runs at the host's rate. The tables stay as they are and values are scaled to hold their hertz and seconds, as checked at 44.1 kHz against 48 kHz. Two things count samples, as the instrument's do, and so shrink as the rate rises: the Reverb tank (§9) and the Vintage chorus (§26f). The one-poles move their place on a fixed grid (tiTone notes §1). Speaker Cabinet and Stereo Widener were measured at 48 kHz, so their coefficients are moved to the running rate by an allpass substitution in z^-1, which keeps the response in hertz.

## 11. Delay Clock
A Delay Clock division replaces the Time dial. It is a fraction of a whole note at exactly the host's tempo (2026-12-22, five tempos from 70 to 180 BPM, within 0.03%; an earlier 0.9816, and times that wandered with tempo, came from how those renders were clocked). A time longer than 32704 samples at 44.1 or 48 kHz is halved until it fits, so 1/2 can play as 1/4: 101 BPM halves 5/16 and 102 does not.

## 12. Distortion High Pass
tiTone notes §1. Until 2026-12-23 a corner of 711 Hz at Amount 64, six times higher every 32 steps, fitted at 48 kHz.

## 13. Chorus
A Single older than format 11 has no Chorus Type; the upgrade sets it to Classic (tiUpgrade notes), so Mix alone turns it on.

The delay is 8 samples per step of Delay at 48 kHz, and swings down from there, reaching nothing at full Depth: d x (1 - Depth x (1 - wave) / 2), with the two sides mirror images. Rate is half an LFO's at the same dial value across the whole dial, the phaser's too: the instrument's three LFOs, the chorus and the phaser run one rate routine, and the phaser's sweep measures half an LFO's within 0.4% from Rate 0 (0.0017 Hz) to 127 (50 Hz). Below 64 it had been measured from renders and was far too fast at the bottom, 0.0127 Hz at Rate 0 (2026-12-07). Sine and triangle start at the top; the saw falls and jumps half way; the square starts low.

The chorus's delay and depth glide toward their values over 10 ms, every sample (2026-11-09). Modulation reaches
the effects by rewriting their bytes once per block (tiVoices notes §22), and a step of Chorus Delay is 8 samples of
delay time, so a modulated chorus jumped at every block boundary - a fast zipper on a held note (A053), worse at
larger host blocks. Reading the line between samples cannot hide a jump in the delay itself.

## 14. Phaser sweep
Once every 64 samples both sides' coefficients are worked out afresh. The sweep is a triangle u from 1 down to 0 and back, at the Chorus's rate (§13), starting at the top. With F = Frequency/128 and D = Depth/128 the place is F + u (1 - F) D: Depth sweeps from the Frequency up towards the top, by a share of what is left above it. The right side stands 2/128 higher.

The place, moved for the rate as tiTone notes §1 says, reads a grid of 32 columns, three to the octave from 18.52 Hz (column k at 18.52 x 2^(k/3) Hz, the last held at 21.6 kHz): column 2 + 29 x place, taken to 1/256 of a column. Each column holds the centre's cosine and, for each of seven rows, the allpass's a2 = (1 - t/Q + t^2)/(1 + t/Q + t^2), t = tan(pi f/rate); 1/Q down the rows is 11, 7, 3, 1, -4, -9, -14 dB. Spread picks the row, 5 (1 - Spread/128): Spread 0 gives the narrowest notches, 127 the widest. Both are read between neighbouring columns and rows in a straight line, and the section is a2 x + a1 x1 + x2 - a1 y1 - a2 y2 with a1 = -cos (1 + a2). The grid's frequencies are in hertz, so the notches stand where the instrument's do at any sample rate. Spread was thought to space the stages apart; it does not - every section shares the same coefficients.

## 15. Reset
`ti_effects_reset` empties every line and filter, as a new instance has them, and keeps the rate, the tempo and the plug-in's Delay and Reverb switches. The plug-in calls it on the audio thread when a sound loads (tiPlugin §12).

## 8a. Delay modulation
Rate, Depth and Shape run an LFO of their own: the voices' LFO (tiLfo notes §1) at half its rate - 0.29 Hz at Rate 50,
1.14 Hz at 80 - with its first six shapes. Taken from 0 to 1 (u), it shortens the left tap by D u and the right by D (1 - u),
D = 0.2 x Depth/128 of the delay time: each tap swings D/2 either way, the two in antiphase, and both sit D/2 short of
the delay time on average. The LFO starts at u = 1, the left tap at its shortest and the right at the delay time
(measured from the echo times at Depth 64 and 117, Rate 8, within 2-12 ms, 2026-12-02; the earlier form kept both taps
centred on the delay time and swung 0.104 either way, so a slow, deep modulation repeated 18% too slowly on the left). In the Ping Pong modes the swing is
a share of the Delay Time (or its clocked length), not of either side's tap; in a Pattern, of its longer side (§8). Measured from the pitch track of a sine's echo
in reference renders, wet only: the rate within 1% at Rate 50 and 80, the swing 10.4% at Depth 127 at both rates. The
LFO starts its cycle afresh when the delay is switched on.

## 25. Modulated effects glide
Modulation reaches the effects by rewriting their bytes once per block (tiVoices notes §22). The phaser (mix, depth,
frequency, feedback, spread), the delay (send, feedback, both taps) and the reverb (send, pre-delay, the colour's
filters, the tank's coefficients) glide toward those values over 10 ms, every sample, as the chorus does (§13); the
delay's taps and the reverb's pre-delay are read between samples, so a moving time slides. A value starts on its
target, and again whenever its effect is switched off, so a sound that does not modulate them is unchanged; 13 of 20
Bank A Singles render identically, the rest differ only where a clocked delay time falls between samples, which had
been rounded down (2026-11-09).

## 25a. Delay Colour
A bilinear one-pole on what goes into the line (the input with the feedback), so every repeat is coloured again: a low
pass below 64, a high pass above, nothing at 64. The filter is tiTone notes §1's,
at place x + 1 for the low pass and x for the high pass, x = 2 (0.75 Colour / 128 - 0.375) - about 133 Hz at 0, 1.9 kHz at 32, 320 Hz at 96 and 4.4 kHz at 127. Against reference
renders, octave bands of a saw's echo against Colour 64: within about 1 dB from 125 Hz to 8 kHz at 0, 32 and 96 (at 0
the reference levels off near -29 dB above 4 kHz where ours keeps falling); at 127 the lowest band is 9 dB short.

Under the matrix (Delay Coloration, tiVoices notes §22b) the filter takes the moved Colour unrounded, and its
coefficient is set outright at each block - it does not glide as the delay's other settings do (§25), and the low or
high pass is chosen from the same moved value, so a sweep through 64 switches cleanly. The reference re-derives the
coefficients from the moved value every 64 samples and writes them straight in, with no smoothing (checked 2026-12-02).
With a bipolar LFO at full amount through 32 and through 64, against reference renders:
octave-band error 2.6 -> 2.2 and 4.4 -> 2.9 (fast LFO), the static sound's own being 2.3.


## 26. The Chorus types after Classic (instrument, 2026-12-22)
Vintage, Hyper Chorus, Air Chorus, Vibrato and Rotary Speaker (`tiChorus.c`). They do not use Mix: Vintage, Hyper and
Rotary have Mix 2, Air and Vibrato are all effect. They play whenever chosen, but Hyper, Air and Vibrato pass the sound
through at Distance 0. No factory Single uses one. Dials below are byte/128.

Common to all but Rotary: the sound is split at X Over, 20.6 Hz x 2^(byte/12), by a first-order pair that adds up to the
input. The lows stay dry and the effect keeps only what is above. The settings move every 64 samples at 44.1 kHz and every
delay and level ramps between them. A delay line is read by a first-order allpass between neighbours, y = older + f
(newer - y'), as the instrument reads. A delay of 1 is 65536 samples, taken at 48 kHz as Classic's (§13). The LFO w runs
-0.5..0.5, a sine crossfaded to a triangle by a shape. A sweep starts anywhere on the instrument; here always at the
same places.

### 26a. Distance as a sweep (Hyper, Air, Vibrato)
Distance gives D: 0.003912 a step of 1/32 up to 7/32, then 2^(0.20762 (32 d - 32)), smoothed at 0.25 Hz. The swing is
D x bend / (16 rate), so the pitch bends as far whatever the rate; bend is 0.2379 (Hyper, Vibrato) or 0.1189 (Air). Where the
swing would pass its limit (0.00732 Hyper, 0.0078 the others) it stops there and the rate rises instead, by the ratio
rounded down to an eighth. Hyper and Air have no Rate and start from 0.0999 Hz.

### 26b. Vintage
In through a Butterworth low pass at 4.2 kHz; one voice a side, triangle, the right side's inverted. Rate 0.25 to 10 Hz. Delay
from 0.002014 / 0.001144 / 0.001038 and swing 0 / 0.001587 / 0.002747 at Distance 0 / 64 / 128, straight lines between. Wet Mix 2,
dry 1 falling to 0.707.

### 26c. Hyper Chorus
Three voices a side, shape 0.5, the right a quarter cycle on, delay swing x (0.5625 + w). Their speeds against §26a's at
Depth 0 / 64 / 128: 1, 0.84, 0.7; 1.4, 1.16, 1; (2), 1.6, 1.4. Depth brings in the second voice up to 64 and the third above. Level
G at Mix 2 0 / 128: 0.5 / 0.707, 0.5 / 0.577, 0.5 / 0.5 at those Depths; dry G (2 - Mix 2), voices G Mix 2. The split is never below
1.445 / the swing's length, which keeps the lows out of a long sweep.

### 26d. Air Chorus and Vibrato
Air: one voice a side, shape 0.5, inverted on the right. Vibrato: a sine, both sides alike, Rate 1 to 15.7 Hz.

### 26e. Rotary Speaker
Mono in, a fourth-order low pass at 4.2 kHz, then half the rate, brought back by a straight line between samples. Mix 2 and
Feedback (the balance, drum at 0 to horn at 127) are equal-power crossfades. Distance d sets how near the microphones stand,
away = d (1.5 - 0.5 d). Depth is the angle between them, Depth - 0.5 of a turn. Every LFO has shape 0.25. Delays are whole
steps of 40 microseconds.
- Horn: a shelf at 800 Hz (lows halved), a high pass at 400, delay 22 (0.5 + w), level 1 + 2 (1 - away) (u^4 + u^8) / 2 with
  u = 0.5 - w; five reflections at 0.447, swings 26 28 23 26 25, delays 31 36 35 42 39, each at its own angle.
- Drum, the same on both sides: a shelf at 400 Hz (highs halved), a low pass at 800. Its part above 300 Hz, x (7 to 1 by
  away), swells undelayed with u, and 1/14 to 0 of it is taken from the rest; three reflections at 0.577.
- Each side ends in a room echo, -0.3125 of itself 43 steps ago.
- Rate: horn 0.75 to 6.5 Hz, drum 0.66 to 6.2; both change speed slowly, the horn in 0.47 s, the drum in 2.5.

### 26f. The check
The instrument's own sound just before its chorus, played through these at 44.1 kHz and compared with its sound just after,
sixteen settings: the difference is 57 to 64 dB down for Vintage, 39 to 47 Hyper, 50 to 68 Air, 32 to 75 Vibrato, 26 to 43
Rotary. 44.1 to 192 kHz, any block size and moving dials: nothing unbounded, no clicks. 555 factory Singles unchanged.

### 26f. Vintage counts samples
Vintage's delays are a number of samples whatever the rate - 134 at Distance 0, at 44.1 to 96 kHz alike - so it is
half as deep in time at 96 kHz. The other types keep their delays in seconds. Checked by tracking the delay on noise,
Distance 0, 60 and 127 (2026-12-23).
