# z1Effect.c notes

The Z1's own effects (2026-12-18): Effect 1 into Effect 2, the Master Effect fed by the Effect Send, then the 2-band
EQ. They replace the Prophecy's chain (z1Fx.c), which no Z1 program uses; z1Fx.c keeps only the 2-band EQ's law (its
§6), the pan (§7) and the reverb the Hall runs (§14).

**Status (2026-12-18).** Fitted against takes of the Z1 with its GLOBAL Master Effect set to AVAIL and every
program's Effect Send above 0 (§19): every type, on noise, sawtooth and click takes, type by type and setting by
setting, then on 23 effect-heavy factory programs played with their effects on and off, comparing what the effects
change per third-octave: within 2.5 dB rms for 15 of them. Where a law is still a first draft from the signal path and
the MIDI spec's tables, its section says so; `Docs/todo.md` lists what is left.

## §1 Types
Effect 1 offers fifteen types and Effect 2 the first eleven, numbered as the program stores them: Over Drive,
Compressor, 4 Band PEQ, Wah, Exciter, Decimator, Chorus, Flanger, Phaser, Small Rotary SP, Delay, Talking Modulator,
Multitap Delay, Ensemble, Rotary Speaker. The Master Effect is Stereo Delay, Reverb-Hall or Reverb-Room. Every type
is modelled.

## §2 Settings and balance
A block's settings arrive by their place among the type's fields in the program (the parameter's `index`, as the
dump orders them), as the panel shows them: a list's entry from 0, a dial's value in its own units (an EQ gain in
half-dB steps, -36..36). The MIDI Sync fields of the modulated types sit at places 25 (on), 26 (note length) and 27
(times). Effect Balance is an equal-power crossfade, cos(b pi/2) dry + sin(b pi/2) wet: on the Z1 a Stereo Delay at
Balance 50 gives the sound and its echo each 2.1-3 dB down, at 25 the sound -1.2 dB and the echo -8.7 dB (equal power:
-0.7 and -8.3), and a Chorus on noise holds its level within 0.5 dB at every balance. Where each type's balance sits
is a table, `kBalanceAt`.

## §3 Modulation
A setting with a Mod Source moves by fraction(Intensity) x the setting's whole range x the source, the voices' law
(z1Voices). The sources are the voices' list less its last three entries (the effects' own on/off switches); a
source that belongs to a voice (an EG, an LFO) reads the latest voice, as the Prophecy's effects did. Settings that
stream (balances, rates) are smoothed over about 3 ms, so a moved setting does not step.

## §4 Tables
The panel's tables, calculated piece by piece rather than listed:
- Chorus and Flanger time: 0.1 ms steps to 10 ms (0..100), then 1 ms steps to 50 ms (140)
- LFO frequency: 0.04 Hz steps to 2 Hz (50), 0.1 Hz to 5 Hz (80), 0.2 Hz to 10 Hz (105), then 1 Hz
- Delay time: 1 ms steps to 50 ms, 2 ms to 300 ms (175), then 5 ms to 680 ms (251)
- Q: (0.5 + 0.1 n) / 2.08 - the Z1's peaks at Q 0, 25 and 95 are that much wider than the table's Q read as an
  RBJ filter's
- Band frequencies: Low 20 x 2^(n/8), Mid Low 50 x 2^(n/6), Mid High 200 x 2^(n/8), High 500 x 2^(n/9) Hz
- the pre-EQ of the modulated types: Trim, then a low and a high shelf (600 Hz and 4 kHz; the low corner from the
  Hall's pre-EQ on the Z1, roughly)

`fraction()` is the level law: 50 exactly a half, otherwise n / 99.

## §5 Chorus and Flanger
One line a side, each read at the base Time plus the LFO's swing. Measured on the Z1: Chorus Time 10, 100 and 140
read 1.02, 10.02 and 50.01 ms, the table plus one sample at 48 kHz, and the Flanger's 1.04 and 5.04 ms at 10 and 50,
two samples; the engine adds the same. The Chorus's Depth is exponential: a triangle's whole swing is 1.27, 3.13 and
15.3 ms at Depth 25, 50 and 99 (from the pitch steps it puts on a sawtooth), which 0.564 x 2^(Depth / 20.7) ms fits
within 5%; 0 is none. Its LFO at Frequency 20 runs at 0.77-0.80 Hz on the Z1, as the table says; faster rates could
not be read from the noise takes. The Flanger's Feedback (both signs, to 99) and High Damp match the Z1's comb to 0.01
in peak height; its Depth (7.1 ms at 99) is not yet measured. The LFO is a triangle or a sine; the flanger's Shape bends it towards its top or bottom. Frequency moves
by its Mod Source, or with MIDI Sync on the rate is the host's tempo over (note length x times), the lengths 16th,
8th triplet, 8th, quarter triplet, quarter, half triplet, half, whole. Output Phase + gives both sides the same tap, -
turns the right side over, +- runs the right side's LFO half a cycle behind. The flanger's Feedback returns the tap
into the line, damped by High Damp.

## §6 Phaser
Four first-order allpass stages, H = (a + z^-1) / (1 + a z^-1), all with the same coefficient a = -Manual / 99. On
the Z1 the two notches stand at 6.0 and 18.1 kHz (Manual 0), 3.72 and 14.7 kHz (25), 2.06 and 10.3 kHz (50) and 0.88
and 4.93 kHz (75), and none is left at 99. Each pair is four stages' 45 and 135 degree points at 48 kHz (the ratio of
their tan(pi f / fs) is 5.8 every time), and the coefficient they give is -0.251 per 25, linear. Resonance feeds the last stage back
to the first at 1.04 x its fraction, held under 0.998, damped by High Damp: the peak stands +5.4, +8.7 and +29 dB at
50, 75 and 99 on the Z1, and the engine within 1 dB.

The LFO only raises the coefficient: a = -Manual / 99 + swing x (LFO + 1) / 2, the LFO from -1 to +1, with
swing = 0.28 x (2^(Depth / 40) - 1), held between -0.998 and +0.95. Without Depth the Z1's notches follow -Manual /
99 to the top: 666 and 3753 Hz at Manual 80, 477 and 2840 at 85, 305 and 1719 at 90, 745 at 95 and none at 99, the
engine at the same frequencies. With Depth the coefficient read off the lowest notch (its 5th and 95th percentiles over
the sweep) runs -0.543..-0.395 on the Z1 at Manual 50, Depth 25 (the engine -0.543..-0.405), -0.530..-0.172 at Depth 50
(-0.530..-0.192) and -0.473..+0.737 at 99 (-0.475..+0.624), so the swing grows faster than Depth and crosses 0. At
Depth 30 the bottom stays at the Manual's coefficient: -0.824..-0.646 at Manual 80 (-0.822..-0.663), -0.912..-0.742 at
90 (-0.913..-0.756), -0.953..-0.815 at 99 (-0.961..-0.837). A swing centred on the Manual, the earlier law, took
factory program 025 (Manual 90, Depth 30) past -1, where the stages' pole reaches DC and they thump at the LFO's
rate; with the swing only upwards nothing needs the old stop at -0.9, and -0.998 only keeps Manual 99 off DC.

## §7 Ensemble
Measured 2026-12-21 with a sawtooth at key 12 through it (an edge every 61 ms, so each period shows the dry edge and
every tap after it), Speed, Depth, Shimmer and Balance one at a time.

Three taps on one line fed by the sum of both sides. Each moves on a triangle, the three a quarter of a cycle apart;
the first is on the left, the third on the right and the middle one on both. The delays run from 958 frames
(19.96 ms, on a whole sample: at Depth 0 a noise take keeps all its treble, which a fractional tap would dull) up by
Depth's swing:

- the rate is (Speed + 1) x 0.005 Hz: 0.005 Hz at 0, 0.255 at 50, 0.50 at 99;
- the swing is three straight runs, 0.0442 ms a step to Depth 40, 0.0895 to 80, 0.363 to 99: 1.76, 5.34 and
  12.2 ms, each within about 0.1 ms of the takes from 25 to 99;
- Shimmer adds a sine to each tap, a quarter of its cycle apart like the triangles, at 23.3 times the triangle's
  rate (read from the edges' wander, aliased by the period: 5.94 Hz at Speed 50, 11.7 at 99), lengthening the
  delay by up to 2 x 0.0287 of Depth's swing at Shimmer 99 (0.35 ms either way at Depth 99) and in proportion below.
  At Depth 0 it does nothing.

The pitch it puts on a held note is the triangle's slope, a steady few cents: 11 at Speed 50 and Depth 99, 7.5 at
Speed 80 and Depth 80. Each tap is 0.70 of the sound: at Balance 100 the Z1 is 2.97 dB over the dry sound at Depth 0
(the taps together) and the engine 2.97, at Depth 99 on noise -2.6 and -2.5, the sides correlating 0.50 on both.

Until 2026-12-21 this was guessed: a sine at 0.2-6 Hz swinging 3 ms and a 0.5 ms Shimmer at 7.3 times it, which put
a warble of near a semitone on a held note at the factory programs' settings.

## §8 Delay and Multitap
The line is 65536 frames a side, room for 680 ms at 48 kHz. Delay: one line a side, Low and High Damp inside the
loop, Feedback signed. Measured on the Stereo Delay: the time table holds (100 is 150 ms, 150 is 250 ms); Feedback is
plain, each repeat 12.0, 5.9 and 2.4 dB down at 25, 50 and 75 and 6.0 dB at -50; High Damp is the one-pole the engine
has, within 0.5 dB a repeat in every band; Low Damp is a one-pole high-pass in the loop with its corner at
42 x 2^(n / 16.8) Hz, 0 off, within 1 dB a repeat at 25 and 50. The insert Delay matches the same way (Time 100 at
150 ms, Feedback 60 at -4.4 dB a repeat).

Multitap, measured with Tap 1 at 150 ms, Tap 2 at 210 ms, Feedback 50, Spread +99: Normal, Cross1 and Cross2 sound
alike, both taps on both sides (0 and 60 ms after the first tap), repeating every Tap 2 time at -6 dB. Pan1 is a
ping-pong: each pass of both taps lands on the other side, the first on the right (right 0/60, left 210/270, right
420/480 ms). Pan2 puts Tap 1 and its repeats right and Tap 2 and its repeats left. Tap 1 Level 50 is
-6 dB. The engine's two lines do the same: in Pan1 the second line takes the first's feedback and returns it.

Spread pans each tap linearly at constant power: the near side (1 + s) and the far (1 - s), both over
sqrt(2 (1 + s^2)), s = Spread / 99. Measured in Pan2 on the echo tail: its level is the same at Spread 0, +50 and
-99 (within 0.2 dB), the two sides fully alike at 0, correlated 0.60 at +50 (the engine 0.60) and apart at -99, which
swaps the sides. Normal, Cross1 and Cross2 ignore Spread. In Pan1, echo by echo on a click (Tap 1 150 ms, Tap 2
210 ms, Feedback 50), each pass stands -9.9 / +9.5 / -9.9 / +9.4 dB right-left on the Z1 at Spread +50 and
-9.5 / +9.5 / -9.5 / +9.5 in the engine, 0 at Spread 0 on both, each pass 6 dB under the last. An earlier reading
of the tail's average lean (4 dB more in the engine) came from the windows: the Z1's take is aligned on its first
echo and the engine's on the click, so the same window held different passes.

## §9 The Master Effect
After the inserts, crossfaded with the sound by its own balance. Stereo Delay: a line each side, Cross feeding each
into the other. The Hall is the program effects' reverb (z1Fx notes §14), the Room a network of its own (below). The Hall's level and damping
are measured below.
Pre Delay 100 moves the Z1's onset by 116 ms, within the takes' timing. The Room's tail stands 11 dB over the Hall's
on the Z1 at Reverb Level 99, and its Early Reflections are two clusters a side, about 28 ms apart, the right side 3
ms behind the left, the left's -1 and -8 dB and the right's +1.5 and -4 dB against the sound; the engine draws each
cluster as one tap (on a click the Z1's clusters are 5-6 ms wide, as the click itself; four taps made them twice
that and 5 dB too loud in the second). The clusters do not wait for Pre Delay: with a 200 ms burst
at balance 50, Pre Delay 0 and 50 leave the first 400 ms alike on the Z1 (within 0.1 dB in every window), so the
engine takes them straight from the sound.

Pre Delay is a line of its own before the reverb, and Thru Level adds the sound to the reverb's input past it,
fraction(Thru) of it. On the same burst at balance 50 (Pre Delay 50), the Room's level against the burst over
110-190 ms and 250-400 ms: Thru 0 +0.2 and 0.0, 50 +1.6 and +1.0, 99 +3.8 and +2.0 dB on the Z1, the engine -0.2 and
-0.5, +0.8 and 0.0, +2.9 and +1.1; every window to 1.4 s within 2 dB. The Hall at Thru 0 and 99 is within 1 dB in
every window.

The Room has its own network: eight lines of 211-829 samples (4.4-17 ms), mixed by an 8-point Hadamard each pass, the
sound fed to each with alternating signs and two different sums of the lines taken for the sides. On the Z1's own
click its tail starts 5 ms after the click and is dense at once (the Hall's network, used before, started at 36 ms).
Each line's gain sets RT60: 1 / RT60 = 1 / (0.98 Time / 10 s) + 0.055 sqrt(Damp / 99), the same for every band. High Damp's treble loss is a one-pole
low-pass in the loop, 0.22 (Damp / 99)^1.4, and one on the way in, 0.48 x Damp / 99. Measured on the Z1 2027-01-02 with 250 ms noise bursts, balance 99,
by octave from 125 Hz to 8 kHz at Time 4, 9, 18 and 30 and High Damp 0, 50 and 99: at Time 30 the RT60 is 2.9 s at every band undamped, and at High Damp
99 2.6 s at 250 Hz, 2.3 at 1 kHz, 1.1 at 4 kHz and 0.55 at 8 kHz. Until then High Damp shortened every band by up to 30%, read off a click, which is mostly
treble: a bass or a lead lost its room a quarter too soon. The level is 0.265 x the lines, times (0.5 / RT60)^(1/4) and 1 + 0.1 / RT60^2, as short rooms
stand higher on the Z1 than their length gives (5 dB at Time 4). RT60 is now within about 5% from 500 Hz up (8 kHz at Time 4, High Damp 99: 14%), the level
at key-up mostly within 3 dB. Left: 8 kHz 3-5 dB low at High Damp 99.

The Hall, the same way, at Time 8, 20 and 45 and High Damp 0, 30 and 99: its fades were right undamped, its level 3 dB low and 8 kHz 4 dB too bright against that. Its gain is
1.92 (+5.7 dB), a one-pole at its output (0.42, and 0.26 (Damp / 99)^2 more) rolls off the top, and High Damp reaches 0.85 of its setting in the loop.
RT60 is within 10% from 500 Hz up at most settings (18% at worst), the level mostly within 2 dB.

Reading such fades: take the recording's own floor off in power, use only what stands 3 dB clear of it, and extrapolate the line to key-up. The bands
must be smooth ones: sharp-edged filters ring after the burst at -90 dB, which looks like a floor and hides the last 30 dB of the tail.

## §10 Over Drive
Low Cut, then Drive into the clip, four peaking bands, then Level. Measured on a sawtooth at key 36 against the
effect's own input: the gain is linear in Drive (0.14 a step, so Drive 0 is silence), Over Drive clips softly (tanh)
at 0.297 of the voices' level and Distortion hard at the same level with five times the gain; Level is 2 x
fraction(Level). Levels and fundamentals within 0.5 dB at every Drive, Level and both modes. Distortion's 2nd
harmonic at Drive 50 and 99 is stronger in the engine than on the Z1 (-26 against -29 dB at 50, -27 against -39 at
99): the clipped wave's period fold shows why, the Z1's tops sag as through a high-pass near 10 Hz after the clip
(with it the engine's fold meets the Z1's within 0.3-0.8 %), and the engine's clipped wave keeps a small offset and
an uneven duty that the Z1's does not. The energy at stake is small and the engine keeps it.

Low Cut is a one-pole high-pass at 20 x 2^(3 fraction) Hz (160 Hz at 99), 0 none. Measured on noise with Over Drive at
Drive 25, each Low Cut against 0 per third-octave: the Z1 takes 5.6, 8.6, 10.0 and 10.1 dB off at 25 Hz at Low Cut
25, 50, 75 and 99 and nothing above 400 Hz; the engine 4.8, 8.0, 11.7 and 14.9 dB, within 1 dB above 100 Hz except
Low Cut 99 (1-2 dB more cut from 100 to 250 Hz). The Z1's cut is shallower below 40 Hz than one pole, a second
corner the engine does not have. The former law (20 x 2^(6 fraction)) cut 17 dB too much at 160 Hz at Low Cut 99.

## §11 Compressor
Sensitivity's gain into a peak follower that holds the level, Attack its speed; Trim before and the two shelves and
Level (2 x fraction) after. The gain below the threshold follows the Z1's own points, 6.3, 10.2, 11.8 and 17.4 dB at
Sensitivity 1, 30, 60 and 99, straight lines between; within 0.4 dB at every Sensitivity, Trim and Level.

Attack sets how long a note's onset stands over the compressed level. On 0.4 s sawtooth notes (key 45) after
gaps of 30 ms to 1 s, the Z1's onset rises over the held level, measured through one period: at Attack 99 2.8 dB at
5 ms, 1.4 at 12, 0.5 at 20 after a long gap, at Attack 60 1.0 dB gone by 12 ms, at Attack 1 0.6 dB. After short
gaps it is smaller (0.6-1.1 dB at Attack 99 after 30-250 ms, 1.7 after 500 ms): the detector recovers slowly. The
engine holds the level through a period (a peak that falls over 30 ms) and a second, lagging copy that rises with
0.1 x 100^fraction(Attack) ms (0.1 ms at 1, 1.6 at 60, 10 at 99) and falls over 0.6 s; the onset is the ratio of the
two in dB, halved, at most 3 dB. It now gives 2.9, 1.9, 0.6 dB at 5, 12, 20 ms at Attack 99 after a long gap, 1.7
dB at Attack 60 and 0.2 at Attack 1, and 0.3-2.3 dB after the short gaps, growing with the gap (the Z1 0.6-1.9, less
regular). Before, it had none.
The steady levels are unchanged.

## §12 Decimator
A one-pole lowpass at 0.17 x the held rate (Pre LPF on), the sample held at the rate (1 to 24 kHz in 0.2 kHz
steps), rounded mid-riser to Resolution bits with full scale at 1.96 x the voices' level, High Damp after, then
fraction(Level). Within about 1 dB of the Z1, the 4-bit level included.

## §13 Exciter
A comb of three taps h samples apart, h = 1 + 14 x Emphatic Point / 99 (moved): the middle tap plus 2 x
fraction(Blend) times the middle less the mean of the outer two. Its response repeats every 48 kHz / h: peaks at
odd multiples of 24 kHz / h, notches at even ones, so Emphatic Point 0 lifts only near 24 kHz, 50 at 3.2 kHz and
odd multiples of it, 99 at 1.6 kHz. Measured on noise per 500 Hz band to 24 kHz: the Z1 lifts 14 dB at Blend 99 and
9.5 at -99 (a negative Blend's peaks fall where the positive's notches are); the engine is within 0.2-0.5 dB rms at
Blend +99, +50 and -99 and Emphatic Point 0, 50 and 99, at most 2.3 dB off in one band. The former linear-phase
average was 4-5 dB off in the 2 kHz bands; the Z1's "16 kHz roll-off" was the comb's first notch.

## §14 4 Band PEQ
Trim, then Low, Mid Low, Mid High and High; the outer two peaking or shelving by their Type, a shelf being a
first-order one whose corner sits on the far side of the band's frequency by the gain's ratio. Peaking bands within
0.5 dB of the Z1 at Q 0, 25 and 95 and at the cut, shelves within about 1 dB. Mid Low's gain has a Mod Source.

## §15 Wah
A trapezoidal state-variable filter, band-pass or low-pass, swept between Bottom and Top by its source (Mod.Source
mode) or the input's envelope (Auto, Sensitivity and Response). On noise the Z1's band-pass is the sound at
0.9 - 0.004 x Resonance plus 0.7 x the band, the centre 77.7 Hz a step of Frequency, linear (3.9 kHz at 50, 7.8 kHz
at 99), and Q 2.2 x 2^((Resonance - 50) / 12.4) (2.2 at 50, 30 at 99): within 1 dB at 50 and 99, the peak 3 dB short
at Resonance 99.

The low-pass mode (Filter LPF) is not a plain low-pass: on noise the Z1 keeps about half the sound and the band
too, per octave from 63 Hz -2.9 -1.9 -2.7 -3.3 -2.8 -0.4 +4.2 -7.3 -9.8 dB at Frequency 50, Resonance 50. The engine
gives 0.41 x the band-pass mode's dry part, plus 0.39 x the low-pass and 0.59 x the band: -3.4 -3.4 -3.4 -3.2 -2.8
-0.8 +4.8 -7.2 -10.5 dB (a plain low-pass was 23 dB short at the top).

Envelope Shape bends the sweep: the envelope (0 to 1) raised to 2^(-0.45 x Shape / 99) for a positive Shape and
2^(-0.91 x Shape / 99) for a negative. On noise pulses, the settled centre at Shape +99 is 1711 Hz on the Z1 and
1582 in the engine, at -99 164 and 188 Hz (both 961 before), at Shape 0 1020 and 961, at Sensitivity 50 457 and
457.

The envelope follows the input's size with an attack and a release: release 0.7 s x 2^(-Response / 30), the attack
0.4 x the release, the input times 2.0 x Sensitivity / 99. Response makes it faster, not slower. On a sawtooth at
110 Hz in 0.5 s pulses (Bottom 0, Top 99, Sensitivity and Resonance 99), the spectral centroid's fall to 37% after
a pulse is 332, 130, 108 and 62 ms at Response 0, 25, 50 and 75 on the Z1, 232, 170, 106 and 64 in the engine (before,
16, 48, 86 and 114: the other way round), and it opens to 555 Hz on the Z1 at Response 25-75 against 530-580 (940
before). At Response 0 the Z1 hardly opens within a pulse (371 Hz), the engine to 451.

## §16 Rotary speakers
A horn and a rotor, each moving towards its speed at its own Acceleration, their pitch (Doppler) and level swung by
their angles; Mic Distance sets how far, Mic Spread the two mics' angle apart (a quarter turn at 99), Horn/Rotor
Balance the mix. Both turn at 0.64 Hz Slow and 6.45 Hz Fast on the Z1 at Rate 50, and the engine at 0.45-0.64 and
6.33-6.46 Hz once its speed has settled; the rotor's level swings 8 dB on both, the horn's 5.4 dB on the Z1 and 4 dB
in the engine. The rates away from 50 and the accelerations are not measured. The Small Rotary SP is the same with one
speed switch.

## §17 The 2-band EQ
Last, after the Master Effect, a first-order shelf each (fx notes §6). The program stores each gain in half-dB steps:
raw / 2 dB. Programs with large EQ gains (Low 22, High 31 and so on) match the Z1 at half the raw value and are 6-10 dB
off at the whole of it, which is what the program map read until 2026-12-18.

## §18 In the plug-in
The plug-in fills a `tZ1EffectSound` from the parameters every block: each slot's type and the fields of that type,
each Mod Source as the engine's source number, the send, the pan and the EQ. The sources' values are read from the
voices that move them, the tail's from the tail's own voices (z1Plugin notes §18). The live effects and the tail's are
two states swapped at a change of sound, as the voices are. The GLOBAL page's Effects Bypass turns all three slots
off and leaves the pan and the EQ. SW1, SW2 and the Foot SW set to Master FX, Effect 1 or Effect 2 Off/On, and CC#92, 94
and 95, turn one slot off the same way (`z1_effect_on()`, z1Params notes §35); a slot switched off passes its input
through unchanged, so an insert off leaves the sound dry and the Master Effect off leaves the inserts' output. The
switch fades, as the Z1's does: with CC#94 on an Over Drive under a 1 kHz note the Z1's peak falls from 0.21 to the dry
0.05 over about 15 ms and rises back over about 14 ms, a time constant near 5 ms (z1Params notes §35). The engine
crossfades each slot's output with its input by a gain moving one-pole at 5 ms; a slot switched off runs until its
gain falls under 10^-5, then stops, and starts from silence when it is next on (2027-01-02;
its lines used to keep the old echoes and play them then). The inserts do the same when the Send is at 0. The gain starts where the switch stands after
a reset, so a new sound does not fade its effects in.

## §19 The Effect Send
At Send 0 the inserts are silent and the Master Effect still plays on the whole sound, by its own balance (Z1, 2027-01-02: five factory programs with
the Send set to 0 keep their delay or reverb, and the engine with them). Until then the engine skipped the Master Effect at Send 0 too, on takes made
while the instrument's global Master Effect was on BYPASS. Above 0 the Send splits the sound: its share goes through Effect 1 and Effect
2 and the rest goes round them, the two summed before the Master Effect. A Chorus at Balance 100 shows its echo at
0.30, 0.50 and 0.30 of the sound at Send 25, 50 and 75 (two equal paths at 50), and an Over Drive at Drive 99 keeps
its distorted level from 25 to 100 while its harmonics fill in. The Master Effect takes the whole sound: between 25
and 100 the Stereo Delay's echo moved less than 1 dB.

## §20 Talking Modulator
Five resonators a vowel in parallel on the sum of both sides, the control (Manual, or the source's size) moving the
vowel from Bottom (0) through Center (50) to Top (99), each formant's frequency and gain straight between the two
vowels; Formant Shift multiplies every frequency by 2^(Shift / 190) (+50 moves them 20% on the Z1). Measured on noise
at Resonance 50: A 711, 1184, 2690, 3888, 5054 Hz; I 223, 2540, 3314, 4311, 4807; U 238, 627, 2591, 4195, 4607;
E 443, 2166, 3081, 3765, 4771; O 471, 797, 2154, 3299, 3987, each with its own height. Every formant has the same
width in hertz, 190 at Resonance 50 and 3.4 at 99 (190 x 2^(-(Resonance - 50) / 8.44)), and its gain grows as it
narrows, as a plain resonator's does: at 99 the Z1's formants stand 44-51 dB over the noise. The engine is within 1-3
dB rms a third-octave of the Z1 for every vowel, the shift and a mid control, and 5 dB at Resonance 99. Below
Resonance 50 the width is extrapolated, and the control's response to a bipolar source is a guess.

## §21 Pan and the stereo input
The program's Pan places the voices before the effects, equal power; Pan 0 is left on the Z1 (a hard-left take is
53 dB down on the right). The Chorus mixes both sides into one before its lines: with the voices hard left its output
stands equally on both sides on the Z1, 5.5 dB under the centred sound. The Flanger, Phaser and delays keep the sides.

## §22 The DC blocker
The voices' DC-blocking high-pass (z1Voices notes §27: y = x - x[n-1] + (1 - 2^-11) y[n-1], 3.7 Hz at 48 kHz) runs
after the effects and the 2-band EQ, each side. Before the effects it tilted a held sawtooth's ramp enough to move its
zero crossing: the sum stayed at zero mean but stood above zero for 51.4% of the period, and the Distortion's hard
clip turned that into a square of the same duty, its 2nd harmonic -26 and -27 dB at Drive 50 and 99 against the Z1's
-29 and -39. With the blocker after the clip they are -30 and -42 (the 4th and 6th within 2 dB as well), and Over
Drive, which clips softly, is unchanged (-12 and -8 dB against -13 and -8). The dry sound is the same either way: the
blocker is linear and changes places with the linear stages after it. A fixed high-pass before the clip makes it
worse (-16 dB at 10 Hz), so the Z1's clip sees the voices unfiltered.

