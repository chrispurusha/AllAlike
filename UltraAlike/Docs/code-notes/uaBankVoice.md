# uaBankVoice.c

## 1. Notes and zones
A note starts a voice for every zone of the preset whose key and velocity windows hold it. Its step is the sample's
own rate over the host's, times 2^((note - root + Tune)/12): the sample's tuning is in its rate (SynthLib emuBank
§3). Every note off releases, whatever the layer's Mode - a sampler's notes are held. Up to 64 voices a layer; past
that the oldest is faded out in 3 ms. Not yet read from the bank, so not played: a voice's tuning, level, pan,
envelopes, filter, LFOs and cords - each voice plays at unity through the layer's own envelope.

## 2. Loops
A looped sample plays to its loop end and then round the loop for as long as the voice sounds, release included.
The interpolator's taps either side of the seam are gathered in the order they sound - past the loop end, the
loop's start again; once looping, before the loop start, the loop's end - so the seam reads as one continuous
signal. Away from the seam it reads the sample directly.

## 3. The amplifier envelope
Every voice plays the E5000's envelope (uaEosEnv): the zone's own, converted from the bank's times when the preset
was made, with the AMP ENVELOPE dials' edits (§6). A loose sample plays as a one-voice preset (uaPlugin §16) with the
dials' envelope.

## 4. Anti-alias Off
A note started with Anti-alias Off reads through the E5000's own kernels (uaEmuInterp) instead of samplerResample: the
kernel chosen once, from the note's ratio, at the note on. The loop seam is gathered the same either way; the reach
around the seam and the end of a one-shot are the kernel's own length.

## 6. The AMP ENVELOPE dials
The dials show a preset's first voice's rates and levels when it is chosen in the editor (uaPlugin §15). At a note on
each voice's envelope gets every dial's movement since then added, step for step - a rate up 5 is 5 steps faster in
every voice - clamped to 0-127 and 0-100%. Untouched dials leave every voice as converted. A loose sample's envelope
is the dials' own.

## 7. Solo
Any Solo mode but Off plays one note at a time: a new note fades out what is sounding. The modes' differences
(retrigger, legato, priority, fingered glide) are not built yet. A voice a bank gives a Solo mode (2026-12-22) ends its
own last note the same way, and leaves the preset's other voices alone.

## 8. Pitch
A note plays at the sample's rate times 2^((note - root + Transpose + Coarse + Fine / 64) / 12), the root the zone's
or, for a loose sample, the Root dial; Non-Transpose plays every key at the root's pitch.

## 9. The sustain pedal
With the pedal down a note off leaves its voices sounding, marked as held by the pedal; when it lifts, every voice so
held releases. A held voice whose key is struck again keeps sounding beside the new note, as the voices do anyway.

## 10. Pitch bend
Every sounding voice reads its sample at its note's rate times the wheel's ratio, 2^(wheel x Bend Range / 12) with the
wheel -1..1, read once a block - so a bend moves held and releasing notes too. The interpolation kernel (§4) stays the
one chosen at the note on.

## 11. Voice limit, stealing and the same note
Measured on the E5000 (2026-11-16): a key struck again does not cut its last voice - with the sustain pedal down each
strike adds a voice, without it each sums with the last one's release - so a repeated note under the pedal fills
every voice. Three GLOBAL settings bound it:
- **Voice Limit** (1-64, default the E5000's 64): voices sounding at once, a fading one not counted.
- **Steal**, at the limit: *Released* (default) fades the quietest voice whose key is up - pedal-held or releasing -
  and only if every voice is held, the oldest; *Oldest* fades the oldest. The stolen voice fades over the steal
  fade while the new note takes a free slot. What the E5000 itself takes is not yet measured; the default follows it
  once it is.
- **Same Note**: *Piano* (default, owner 2026-11-16) fades a key's last voice when it is struck again, as a
  piano's damper - the better choice with a sustain pedal; *Stack* is the E5000's own behaviour.
A voice past its attack whose level is under -100 dB is let go, pedal or not: a pedalled tail that has died away
stops costing anything. Before this a note took a free slot, else the oldest outright, and nothing below the limit
of 64 ever ended while the pedal was down.

## 12. A zone's own level, pan and one-shot
Each zone carries a level in dB, a pan and a one-shot flag (SynthLib `emuBank.c` notes §8-§9): the level and pan are
applied per voice, constant power with the centre at unity, inside the layer's own pan and gain; a one-shot zone's
voice ignores the note off and plays to its sample's end (an SFZ `loop_mode=one_shot`). An E4B's level and pan are
its voice's plus its zone's - read, not yet compared with the E5000.

## 13. Release zones
A zone marked `release` (an SFZ's `trigger=release`) sounds when its key is let go, not when it is struck: the
percussion libraries' "& note off" instruments hold the sound of a hand lifting off the skin on the same keys as the
hits. Note-on starts only the struck zones and remembers the key's velocity; after the note off, the release zones of
that key start, chosen by the velocity it was struck with (as SFZ does), and play to their end whatever the key does
next. Only a layer that played the note releases it, so a muted layer or one out of range stays silent. The sustain
pedal does not delay them: the hand leaves the skin when the key does.

## 14. Releasing every note
For Tails (uaPlugin notes §21): every sounding voice starts its release, a pedal-held or one-shot zone too. Release zones are not triggered.

## 15. The filter
A voice from an EOS bank plays through its own filter (uaFilter), set at note-on from the bank's type, frequency and Q.
A loose sample, an Emulator X bank and an SFZ instrument have none. Its patch cords to the cutoff and Q move it
(§16, §17).

A change of the filter's type on a held note (2026-12-22) would click, as nothing of one type carries over to another: the
voice fades out over a tick, starts the new type empty, and fades in over the next.

## 16. The filter envelope on the cutoff
A cord from FEnv+, FEnv~ or FEnv< (E-mu's sources 80-82) to FilFreq (destination 56) moves the cutoff, every 10 ms
(uaModEnv notes §1). The cord's amount is a signed byte, -127..127 for -100..100 %, times 32. Each tick, every such
cord adds (source x amount) >> 12, where the source is the envelope's output (uaModEnv notes §4). The cutoff is then
((frequency << 4) + that sum) >> 4, held to 0-255, in the filter's own steps of 0-255. So 100 % of the envelope through
a 100 % cord moves the cutoff 252 steps, and 50 % through 100 % moves it 127. Measured on the E5000 (2026-12-13): five
held levels and amounts, positive and negative, on all three sources' laws, each landed on the predicted step.

## 17. The cords to the filter
Every cord to FilFreq (56) or FilRes (57) whose source is modelled is summed as in §16, each tick: the cords read
their sources as they stood, then the filter envelope and both LFOs move, then the filter is set, only if its cutoff
or Q changed. Q is ((Q << 5) + its sum) >> 5, held to 0-127. The sources, as words:

| Source | Number | Word |
|---|---|---|
| Key+, Key~ | 8, 9 | key x 32; less 60 x 32 |
| Vel+, Vel~, Vel< | 10, 11, 12 | velocity x 32; less 90 x 32; less 127 x 32 |
| PitWl | 16 | (bend - 8192) / 2, -4096..4095 |
| ModWl, Press | 17, 18 | the controller x 32 |
| FEnv+, FEnv~, FEnv< | 80-82 | uaModEnv notes §4 |
| Lfo1~, Lfo1+, Lfo2~, Lfo2+ | 96, 97, 104, 105 | uaLfo notes §4 |

Measured on the E5000 (2026-12-13), each on its own through a 2-pole at Q 0: mod wheel and pressure at 127, the pitch
wheel at both ends, Vel~ at 127 and Key~ at key 72 all landed on the predicted step, and the LFO matched its rate and
phase (uaLfo notes). The wheels and pressure are read every tick, so they move a sounding note. A voice with no such
cord does not tick at all. Cords to level and pan are §18, to pitch and to other cords' amounts §20, to the amplifier envelope's rates §21, the auxiliary envelope and the filter and auxiliary envelopes' rates §22, the lags §23.

## 18. Level and pan of an EOS voice, and cords to them
An EOS voice (one with a filter, §15) takes its level and pan from words on the same scale as the cords, so velocity
and key reach it the way a bank sets them, through cords to AmpVol and AmpPan, and the Velocity dial does not apply.

Level: the volume word is 4096 + 64 + 32 x (the voice's plus the zone's volume), plus the cords. Its top 8 bits are
steps of 0.386 dB, clipped at 255, so the bank's volume is about 0.77 dB a unit with 4 steps of headroom: +6 sounds
as 0, -12 as -7.6 (the E5000: -7.4), -24 as -16.9 (-16.3). With no cord velocity changes nothing (the E5000: 0 dB
between 32 and 127).

Velocity: the common Vel< cord (0 at 127) through it, measured at middle C on a full-open 2-pole:

| Cord, velocity | E5000 | Here |
|---|---|---|
| 25%, 96 | -4.2 | -4.5 |
| 25%, 64 | -10.2 | -10.7 |
| 25%, 1 | -22.4 | -22.6 |
| 100%, 96 | -21.7 | -22.3 |
| 100%, 64 | -45.8 | -46.6 |

Pan, and the Pan Bug switch (Global, uaParams §17): EOS 4.70 reaches hard left and right at pan +-32 rather than at
the ends of its -64..+63 range, and swings a pan cord twice as far - a known bug of that version, which the owner's
E5000 runs, and what was measured below. Pan Bug On plays it so; Off (the default) plays pan over its full range, as
the banks were voiced on earlier versions: the position is the pan word's top bits one shift further down, and the
centre is balanced. The pan word is 32 x (voice + zone pan), plus the cords; its top bits less 64 pick a position 0-127, and each
channel loses a number of steps along a constant-power curve, 632 x log2(sin(pi x position / 254)) in 1/16 steps (the
quieter side is off by a few steps below -40 dB). Those steps reach the outputs as dB through a curve measured at four
positions: 5 steps 0.62 dB, 11 1.81, 20 3.44, 34 7.12, 55 14.6, then 0.4 dB a step; 200 or more is silence. Pan -8
gives +1.63 / -3.68 dB, -16 +2.82 / -11.15, -32 and beyond +3.44 and nothing, all as measured. The centre is a step
off the table's middle, so with Pan Bug On the left sits 0.26 dB under the right, as on the instrument; Off, both
sides take the centre's value. Off, pan -32 gives +2.82 / -11.15 dB (what -16 gives with the bug) and -64 is hard.

Cords to either are summed each 10 ms tick with the filter's (§17), and the two gains glide to the tick's value over
the tick so a moving cord does not click. A note starts at its level.

## 19. Which zones a note reaches
`ua_bank_zone_sounds()` is the one test: a zone sounds when the note is in its key range, the velocity in its
velocity range, and it is a release zone exactly when the note is a release. The voices start zones by it and the
panel draws the struck note's zones by it (uaDraw §23), so the two cannot disagree.

## 20. The cord pass, pitch, and cords to cords
Every 10 ms each of the voice's cords, in the bank's order, works out source x amount >> 12 and adds to its
destination only what that has changed since the last tick, as the E5000 does. A destination is a word: the filter's
two, level, pan, pitch, fine pitch, the envelope rates - or another cord's amount (C00Amt...C17Amt), so a mod wheel can
bring in a cord of no amount of its own, which is how most banks put vibrato on the wheel (ModWl -> C02Amt in 7,964
of 18,939 voices surveyed). Because each cord adds its change, a cord that moves an earlier cord's amount is felt a tick
later and a later one's the same tick, as on the instrument. A cord of no amount is kept for that reason.

Pitch is in 1/64 semitone: the Pitch word over 2, plus the Fine word over 64, so a cord at 100% swings Pitch by 31.75
semitones and Fine by 63/64 of one. Measured on the E5000 with DC (a constant 4096) at middle C: Pitch 25% +8.00
semitones (8.00 here), -10% -3.255 (-3.25), Fine 100% +0.985 (0.984), -50% -0.501 (-0.50); and DC -> C05Amt at 25%
with cord 5 DC -> Pitch at 0, +8.00. The pitch steps with the tick, and the resampler's band limit follows it.

An EOS voice's pitch is its cords' alone: the pitch wheel reaches it through its PitWl -> Pitch cord, so the Bend
Range dial does not apply to it (it still does to a sample, an SFZ or an Emulator X bank).

## 21. Cords to the amplifier envelope's rates
VEnvAtk moves both attack stages' rates, VEnvDcy both decays', VEnvRls both releases', VEnvRts all six: a stage's rate
is its own less the words, in steps of 32, so a positive cord makes it faster, and clamped to 0..127 - worked out every
tick, so a stage under way speeds up or slows as its cord moves. Measured on the E5000 with DC -> VEnvAtk at attack
rate 60, as the rise from -20 to -1 dB on a steady tone: none 1.185 s, +25% 0.178 (an unmodulated rate 28: 0.173),
-10% 2.45 (rate 73). The common use is Vel< -> VEnvAtk (654 voices): softer notes attack slower.

## 22. The auxiliary envelope, and cords to the filter and auxiliary envelopes' rates
The auxiliary envelope (AEnv) is a third envelope like the filter's (uaModEnv), moving every tick and released with
the note, heard only through its cords: AEnv+, AEnv~ (less 2048) and AEnv< (less 4096), as FEnv's. Its common use is
AEnv -> Pitch (383 voices surveyed), a pitch sweep at the start of a note. FEnvAtk/Dcy/Rls/Rts and AEnvAtk/Dcy/Rls/Rts
move those envelopes' rates by the same law as the amplifier's (§21). Measured on the E5000: AEnv+ -> Pitch at 25%
with the attack at rate 60 to 100% rises from 0 to +7.94 semitones as here, point for point.

## 23. Lags
Two lag processors smooth whatever the cords send to Lag0in and Lag1in: each tick the output moves 1/2^amount of the
way to its input (the bank's lag amount, 0 none), and it starts at its input. Lag0in and Lag1in are also sources, the
input before smoothing. Measured on the E5000 with the mod wheel stepped to full and back through Lag0 -> Pitch at 25%:
at amount 6 the pitch rises +0.61, +1.16, +1.68, +2.15, +2.57 semitones in the first five 50 ms steps (+0.59, +1.14,
+1.66, +2.12, +2.56 here) and falls back the same way; amount 3 settles in about 0.15 s, as here. Few banks use them
(one voice in the 33 surveyed).

## 24. The modulation pages' dials
A voice taking the E-mu path starts from a copy of its zone with the modulation pages' dials applied (uaModDials §3),
relative to the preset's first voice, once the dials hold a preset's values; until then from the zone as stored. A
dial moved while the voice sounds reaches it too (§25).
Checked on OBe Lead: Freq down 60 moves the spectral centroid from 1645 to 709 Hz; the FEnv+ -> FilFreq cord at 0
holds it near 160 Hz, where the stored +66% sweeps it from 910 to 420 Hz over the note.

## 25. Dials followed while a note sounds
Each block, a sounding E-mu voice whose dials have moved since it last looked makes its zone again from the stored one
and takes up the difference without restarting anything (owner, 2026-12-13: turning the filter dials should move the
filter): the filter's frequency, Q and type (set afresh at the next tick); each cord's amount by the change, and a cord
given a new source or destination first withdrawing what it had added; both envelopes' rates and levels (a level
reached at the next stage); each LFO's rate by the change and its shape; a lag's amount, its smoothing going on from
its output. Every E-mu voice now ticks, cords or none, so a cord can be added to one that had none. Checked: OBe Lead
held, Freq down 80 halfway, the spectral centroid falls from 593 Hz to 236 Hz at once (533 Hz unmoved); untouched
dials render identically to before.

## 26. A voice with no filter of its own
A loose sample, an SFZ or an Emulator X voice holds no filter and no cords. Such a voice ("plain") now takes the same
path as an E4B voice - envelopes, LFOs, lags, cords, the filter - so the modulation pages act on it (owner,
2026-12-13: the filter did nothing on a simple patch, and an .exb's filter envelope did nothing even with a cord
patched). Its filter starts fully open (4-pole, Freq 255, Q 0) for the dials to move, and runs only while something
closes it, so an untouched voice sounds exactly as before (checked: renders identical for E4B, .exb and loose). What
the simpler path gave it stays: its level follows the Velocity dial (an E4B voice's velocity comes through its
cords), its level and pan are the zone's as before, moved only by what Volume and Pan cords add, and the pitch wheel
bends it directly. A loose sample's dials hold no preset's values, so they are its own; an .exb's are moved from its
first voice, as an E4B's. Checked: Saw Basses' first preset, Freq 70 and a FEnv+ -> FilFreq cord at 80, the spectral
centroid falls 1433 -> 217 Hz over the note; with the cord at 0 it stays near 150 Hz. An .exb's filter envelope is
read (SynthLib emuBank notes §5), and so are its filter (on or off, the cutoff) and tuning (emuBank §11); a voice with
no cords of its own - an Emulator X voice - stays on this path with the filter the bank gives it, so its velocity
still comes from the dial. Every modulation page acts on such a voice whatever its source holds -
an envelope it lacks is an empty one for the ENV dials to fill (uaModDials notes §4). Checked on a loose saw: FEnv
decay through FEnv+ -> FilFreq 80 at Freq 60 takes the centroid 4630 -> 300 Hz; LFO 1 at rate 40 through a cord to
FilFreq swings it 160-1020 Hz.

## 27. Pitch followed while a note sounds
Tune, Fine, Root Key (a loose sample's) and Non-Transpose are read again every block: a voice keeps the step and
semitones it started at, and a change moves the step by the difference (owner, 2026-12-13: the oscillator controls
should act on a sounding note). Volume and Pan already did. Start, End, Reverse, Snap, Delay and Velocity still act
only at a note's start, being about how it starts.


## 28. MIDI A..P
The sources MIDI A and B (20, 21), C..H (32..37) and I..L (40..43) - and M..P assumed to follow at 44..47 - give
the preset's initial controller value (SynthLib emuBank §13), unipolar as Vel+; a preset that sets none gives 0.
Emulator X's own banks route the front-panel knobs this way and many open their filter only through MIDI A's
initial 127 (Mo'Phatt). Live MIDI controllers do not reach them yet.

## 29. The cutoff between whole steps
The cords and envelopes move the cutoff in 1/16 of a frequency step; the filter takes that sum as it is rather than
truncated to a whole step (owner, 2026-12-15: sweeps stepped). Near the top a whole step is a semitone or more
(249 to 250 at Q 0 is four), so a filter envelope or LFO opening the filter there moved in audible stairs, each glided
over 10 ms (uaFilter §6). `ua_filter_set` interpolates its frames and offsets at a fractional frequency. Q still
moves in the E5000's steps of eight (uaFilter §2).

## 30. The playheads
After each block the 16 newest sounding voices publish their sample and place in it, newest first, for the panel's
lanes. A sample and its place are two stores, so a frame may pair one voice's sample with the next's place while the
list changes: one frame of a misplaced line, which the next frame corrects.

## 31. The voice's chorus (2026-12-22)
E-mu's chorus plays a voice on two channels, one a little flat and one as far sharp. Amount runs 0..63 (half the bank's
0..127, plus the ChrsAmt cords): the two play at 1 -+ (c/4096 + c/(8 x word)), where word is 16384 for a sample at its own
rate, so the widest is about 26 cents each way at the root. Each channel is four volume steps (3 dB) down. Width puts them
hard left and right at 100 % and both in the middle at 0. Delay starts one up to 64 samples after the other.

A mono sample is read at two places, both through the voice's one filter as its two channels, then panned apart. A
stereo sample gives its left from the first and its right from the second. Unused, it costs nothing: the second place
is read only once a voice has been doubled. A cord that raises it on a held note parts the two from the same place.

## 32. Where and when a voice starts (2026-12-22)
The bank's sample start (0..127) and the SStart cords, read once as the note begins, start the sample that fraction in,
in 4096ths of its length. That a full 128 is the whole sample is taken from the cords' scale, not measured. The bank's
delay holds a voice back in milliseconds; its envelopes and LFOs run meanwhile (not checked on the E5000).

## 33. More cord sources (2026-12-22)
XfdRnd (one random value for every voice of a note), Gate, FtSw1 (the sustain pedal), KeyGld (§35), the amplifier
envelope as a level (uaEosEnv §14), White (new each tick), Pink (White smoothed by an eighth a tick), Rand1 and Rand2 (one
each a voice), DC, and the clocks: a square wave from two bars down to a sixteenth at the host's tempo, from the note's
start rather than the host's bar. MidiVl reads full, as the plug-in is given no CC 7.

The seven processors take the sum of the cords that reach them and are sources themselves, a tick later: Sum; Switch, on
above 0; Abs; Diode, nothing below 0; Flip-Flop, turned over each time its input rises above 0; Quantize, to steps of
256; Gain4x.

MIDI A..P had been left out of the test that decides whether a voice has any modulation, so a voice whose only cords
came from them played with none.

## 34. Key, velocity and cord fades (2026-12-22)
A voice and each of its zones have a key and a velocity window with a fade at either end; the four multiply. Across a
fade the gain is sin(90 degrees x how far in)^2.2, so a pair of crossfaded zones does not dip or swell by more than
the instrument's do. The third window is moved by the AmpXfd cords from 0 to 127, at a power of 2.5, and is followed
while the note sounds.

## 35. Glide (2026-12-22)
From the last note struck, at the envelopes' own rate steps (uaModEnv §2) with 13107 of them an octave. The instrument
can bend the glide's curve (nine shapes); only the straight one is built.
