# vyPlugin.c - notes

## 1. The parameters
Ranges follow the instrument's, 0..127 dials where it has them, so a captured setting can be typed in. The
ids are saved by projects: append, never insert.

## 2. Width from the dial
The dial value shifted into the width word's top byte, confirmed against the instrument across PW 16-127
(findings 2026-10-17).

## 3. Note priority
Last note, with a stack so releasing the top note returns to the one held under it. The instrument's own
priority and retrigger behaviour (GLIDE MODE, ENVF/ENVA TRIGGER) are not yet modelled.

## 4. Oscillators into the filter
The DCO mix (±1 at full level) is scaled by 0.3 before the filter, which sets how hard the oscillators drive
its saturation. Provisional, until the level captures (osc levels 127/64/32) say how hard the instrument's
oscillators drive it.

## 5. Oversampling
The voice (oscillators and filter) runs at 4× the host rate, and comes down through a 64-tap Blackman-windowed
sinc that cuts at 0.45 of the host rate. Fixed for now; selectable later for CPU (todo).
Since 2026-12-16 the sinc has 64 taps per step of oversampling (128 at 2x, 256 at 4x). At 4x the 64 taps left a
transition band 16 kHz wide at the host rate: -0.9 dB at 18 kHz, -3.0 at 20 kHz, and 28 kHz only 43 dB down,
folding onto 20 kHz. Now flat to 20 kHz and 111 dB down at 28 kHz, at about 0.6 ms more delay at 48 kHz.

## 6. The gate is the VCA
The oscillators and the filter run whether or not a note is held, as on the instrument. The gate multiplies
the filter's output, so a self-oscillating filter is silent until a note opens it.

## 7. Cutoff and resonance glide
Both are continuous parameters, not 127 steps, and the filter follows them through a 15 ms one-pole glide
updated once per host sample (3 ms until 2026-12-16, which left a host's block-sized jumps audible as steps; the
Voyager's own knobs are continuous). Stepping a whole semitone per CC value, applied instantly, zippered audibly (CT,
2026-10-17). The instrument itself moves its cutoff smoothly between MIDI steps, so a glide is the faithful
choice as well as the clean one.

## 8. Shapes
The shape lists are the instrument's (10 for osc 1, 5 for osc 2). The DCO plays PWM, SAW, TRI and APW; unison and
PARA-8/4 are built from several DCOs (§12, §21).

X3-PWM and X1-PWM (2026-10-24, findings): osc 2's pulse multiplied by a band-limited 50 % square (vyDco notes §9) -
an XOR of the two, in +-1 terms. X3-PWM's square runs at osc 3's rate, X1-PWM's at half osc 1's: measured from the
sum and difference lines with the other oscillator 7 semitones up, which track osc 2's width as the product predicts
(within ~1 dB at widths 20-127). Neither the other oscillator's shape (SQR = TRI, SAW within ~1 dB) nor its level
matters - X3-PWM sounds with osc 3 at 0 - and at width 0 X3-PWM is osc 3's square. The swing is 1.11 of osc 2's own
pulse. The square's sign is set so that osc 3 audible at level 127 partly cancels the XOR's component at osc 3's
pitch, as on the instrument (that line 7 dB down there; the opposite sign raised it 12 dB).

In the unison and paraphonic modes osc 2 and osc 3 are not there (the manual: "you cannot use OSC 2 and OSC 3";
PARA-4's second pulse per voice plays at osc 1's Level - osc 2's Level changes nothing there, §57): osc 3's audio, FB loop and LEVEL2/VCF/DRIVE routings
are off, and osc 2 is silent in unison and PARA-8. The voices reach the mixer through osc 3's input, so osc 1's Level
takes osc 3's taper there (§36; the voices' gains were measured at full level, where the two agree). Osc 1's Keytrack
does not hold the pitch in these modes: a unison cluster at Keytrack OFF follows the key, its spread the same (47
cents at Unison Detune 42, notes 36 and 72, on or off - findings 2026-10-24). P038 went from 26-38 dB rms on its
harmonics to 4-9, P018 from 7 to 1-3.

## 9. Pitch offsets and levels, as measured
Semitone and detune are offsets to the pitch before the period law, detune 2/256 of a semitone per step, which
is why it inherits the law's mid-semitone error exactly as the captures show. The level law,
`((CC − 12.6) / 114.4)^0.864` and silent below that, was read at the output, so it may still hold some of the
filter's compression (findings). Osc 3's SQR is the DCO's pulse at its widest width, pending a capture.
Noise is white (xorshift), through the same level law, also pending a capture.

## 10. The control tick
Envelopes and the cutoff target are worked out on a control tick: every 1 ms with Anomalies on, which is the
instrument's measured update rate, and every host sample with it off. The VCA and the cutoff then follow their
targets through a one-pole with a 0.3 ms time constant, the measured smoothing of each step (findings,
"cutoff modulation"). So with Anomalies on, modulation reaches the filter as the instrument's softened 1 kHz
staircase. The cutoff target is the knob (after its 3 ms glide), plus the filter envelope × amount, plus
keytrack × (note − 60). The amount's range (±127 steps at full) and the keytrack reference note are
provisional, pending the filter-envelope session.

## 11. Triggering
SNG1 and SNG2 trigger the envelope only on a fresh note (no other key held), and are legato otherwise. RET1,
RET2 and RET3 trigger on every note. SNG2 and RET2 restart the attack from zero; the others start it from
wherever the envelope is. The SNG/RET split is measured (findings, "triggers"). The from-zero variants and
RET3's exception are not yet confirmed by capture, so RET3 is treated as RET1 for now (todo).

## 12. Paraphonic voices
PARA-8 and PARA-4 (osc 1 shapes 8 and 9) run 8 or 4 voices into the one filter, VCA and pair of envelopes, as
measured (findings, "paraphonic modes"). A PARA-8 voice is one pulse at osc 1's pitch offsets and width. A PARA-4
voice adds a second pulse at osc 2's, scaled by osc 2's level relative to osc 1's. A held note again reuses its
voice. A new note takes a free voice, else steals the most recent, which is what the captures show. Voices fade
in and out over a provisional 20 ms, until OSC1/OSC2 ENVA FADE is measured. The envelopes keep the mono trigger
rules (the first note from silence, or every note in RET modes). A PARA-8 voice's gain is 0.29: one held note 15.4 dB under
a saw at the same Level (width 64; 11.2 at width 127, the same at Level 40), rms against a saw and a pulse taken in
the same session (findings 2026-11-09; 0.263 had it 0.8 dB quiet).

## 13. The mod matrix
Eight slots, each source × (amount − 64)·|amount − 64| / 32, summed per target on the control tick, in the
target's own units. Measured on three targets, all the same law: cutoff (steps), pitch (semitones) and osc
level (dial steps, then the level law; findings, "mod matrix scaling"). The same law is used for the other
targets (PW, resonance, volume, LFO speed, env amount) until they are measured. All 24 sources are built: LFO 1,
LFO 1 × mod wheel (§28), LFO 1 × pressure, LFO 2, LFO 2 × amp env, both envelopes, velocity, keytrack and pitch
follow ((note − 64)/64), bend, mod wheel, pressure, breath, CTRL X (the CC the Control X setting names), release
velocity, the six math outputs M-ACCU..M-MAX (§18), and the highest and lowest held notes (on keytrack's scale).

## 14. LFO 2
LFO 2 has no shape setting; it is taken as a triangle. Its Delay is a wait, not a fade: LFO 2 stays at zero for
2 x Delay^2 ms after each trigger, then runs at full depth at once, starting from zero going up (measured
2026-10-25, LFO 2 at ~9.75 Hz on osc 1's pitch, Delay 0-127: the vibrato starts at 0.512, 1.800, 4.050 and
7.17 s for Delay 16, 30, 45 and 60, full depth within its first cycle; from Delay 75 the wait outlasts a 12 s
note). The engine had faded it in over the attack-time law, which at Delay 30 gave 0.1 s.
With no Delay it starts at its BOTTOM going up instead, and its Phase setting does not move that: 0, 90, 180, 270
and RAND all started at the bottom, FREE ran on (measured 2026-12-08, LFO 2 at speed 16 into the self-oscillating
filter, `tools/lfo_session.py phase2`; Delay 30 held the middle, then rose from it). The engine had started it at
its Phase like LFO 1, at the middle going down for 0.

## 15. Volume, velocity and the VCA
Measured (findings, "velocity and volume"): the level is one curve of envelope × effective volume, where
effective volume = volume + velocity × (amp velocity − 64)/64. The volume law is that curve. It also predicts
the sustain table (measured at volume 40) to about 1 dB, which is why one curve serves both. Filter velocity
adds (value − 64) × velocity / 128 cutoff steps.

## 15a. Amp Velocity on a loaded sound (2026-12-07)
Loaded by program change or dump, a sound's Volume gives way to velocity as Amp Velocity rises: with
a = (Amp Velocity - 64)/64, effective volume = Volume x (1 - a/2) + velocity x a for a above 0, and Volume +
velocity x a otherwise (§15), clamped to 127. Fitted to 16 dumps of the test sound (Volume 0-127, Amp Velocity
0-127, velocity 32-127; `48k-qu/live20-1207/velload2.json`): every point within about 0.6 of a step. Turning Volume
over its CC switches the instrument back to §15's plain sum until the next load; the engine does not model that and
always uses the loaded law. Stored Volume 31 with Amp Velocity 95 - most of CT's live set - played 1.2-1.9 dB loud
under the plain sum.

## 16. Loading a patch
`vy_load_patch()` reads the `.syx` (`vyPatch.c`) over the current values and hands every parameter to the host
through `synthlib_plugin_param_edited()`, so the host sees the change (automation, undo) and the processor
receives it the normal way. The plug-in's own settings (oversampling, Anomalies) are left alone.

## 17. Glide
Measured (findings, "glide"): every millisecond the pitch moves towards the note by x = distance × k(rate) / 2^17
(1/256-semitone units), rounded as floor(x) + ceil(x), so a glide never stalls short of the note. It moves at
least one unit a millisecond (3.9 semitones a second), which is all the slow rates ever do over an octave.
k(rate) × 2^17 = 2^(17.129 − 0.12697 × (rate + 10)) up to rate 74, then 265.16 − 2.0916 × (rate + 10). Against
the captured glides (48 → 60 at rates 48-112) this law is within 0.01-0.06 semitone rms. OFF jumps, NORM always
glides, and FNGR glides only on a legato note. FNON and FOFF are taken as FNGR until what separates them is
[superseded 2026-10-25, below]
measured.

## 18. The math destinations and sources
M-ACCU, M-PRODUCT, M-DELAY, M-SMOOTH, M-MIN and M-MAX are mod targets (25-30) whose results are sources (17-22).
The slots run in order, so a slot sees what earlier slots fed in this tick.
- **M-ACCU, M-PRODUCT, M-MIN, M-MAX:** the sum, product, lowest and highest of their inputs, where an input is
  source × ±weight(|amount − 64|) / 256 (§51), clipped to ±1.
- **M-DELAY:** a slot writes its source, inverted for amounts below 64, |amount − 64| × 16 ms ahead into a
  1024 ms line; the output is what arrives now.
- **M-SMOOTH:** a lag on the slot's source, moving (k + k²/256)/2048 of the way per millisecond, k = |amount − 64|.

K-HIGHEST and K-LOWEST are the highest and lowest held keys, (note − 64)/64. MOD1 AMOUNT shifts slot 1's amount.
These follow the instrument's behaviour as far as studied. M-DELAY's timing and M-SMOOTH's rates are to be
confirmed by capture (todo).

## 19. Output gain and Master
The final gain is 4.497 (3.926 until the volume law was remeasured on 2026-12-07; raised by the 1.18 dB the new law
puts Volume 40 lower, so Volume 40 stays where it was measured): the instrument's own level, as captured through the rig (Fireface inputs at +4 dBu, the
same path the instrument is heard through). The same saw at Volume 40 measured −14.1 dBFS on the instrument and
−22.0 from the engine at the previous 1.58 (which was itself +10 dB on the first version's 0.5), so +7.9 dB. Master Volume (default 127) is the plug-in's own
volume after everything else, with a squared taper (−12 dB at 64, −6 dB at 90). The sound's Volume stays as the
instrument's.
Since 2026-11-07 the output is 6 dB under that (OUTPUT_HEADROOM 0.5, CT's choice): at the rig's level the loudest
sounds passed full scale (P024 at +2.9 dBFS, as the instrument did on the Fireface). Only the output is scaled - the
fault check and a voice's quiet test keep the old level - and tools/p2render doubles it back, so the comparisons are
unchanged.

The GLOBAL page's Headroom dial (2026-12-13, owner, in every Alike; a -6 / 0 dB switch from 2026-12-02) sets that level
in eight steps: 0, -3, -6, -9, -12, -18, -24, -30 dB under the instrument's level (SynthLib synthlibHeadroom.h).
VoyAlike's default is -12 dB (owner, 2026-12-17: it played too loud at -6), the other Alikes' -6; the MPC build's
stays 0 dB. It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale.

## 20. Program change
Bank select (CC 32) and program change pick a sound as the instrument does, as measured: P(100 × (bank mod 5) +
min(program, 99) + 1). Bank 1 program 0 is P101, programs 99 and 100 are both P100, and bank 2 program 5 is P206.
A program change to the sound already loaded (by program change, or by opening its library file) is ignored, so
an edited sound is not thrown away by a host re-sending the same program.
The presets are read once per process into a cache (vyPatch notes §2, §6). A program change only copies a cached
sound, on the audio thread with no file access, then tells the host of each parameter it changed. Program and Bank
are hidden and never saved, so reopening a project restores its sound as edited rather than reloading the program
(the preset number it came from is saved, §48).

## 21. Unison
Measured (findings, "unison"): UNISON and UNIAPW are eight pulse (or APW) oscillators at osc 1's width, spread
symmetrically about the note, Unison Detune × 1.25 / 256 semitone apart (15.6 cents at 32, 31.1 at 64, 62 at
127). M is monophonic: the newest note, with glide. P shares the eight between the held notes, which so far is
provisional: they are split evenly, and the captured chord was more lopsided than that. Each oscillator is scaled
so the eight come out at the measured level: 7.0 dB below a saw and 2.4 below a 50 % pulse at the same Level, the
same at Unison Detune 8-121, Level 109/127, width 64/89, M and P, and UNIAPW 2.6 below the saw (rms, findings
2026-11-09; the first reading, 5.5 below a pulse from the fundamental's line alone, left the cluster 3 dB quiet). Osc 2 and osc 3 are not
there in unison (§8). At Unison Detune 0 the eight play one pitch at unrelated phases, so their sum's harmonics are
a random draw on the instrument as in the engine (P102 cannot be compared take to take).

## 22. Sync
OSC3 SYNC>OSC2 makes osc 3 the master of osc 2: osc 3's main edge restarts osc 2. Synced, osc 2's wave is read 0.88
of a cycle round from its timing (vyDco notes §10) and its pulse is the other way up from a free-running one (the
narrow part a bump, not a dip: measured on the instrument alone, free against synced, 0.993). Fitted 2026-10-25 to
six synced takes at osc 3's pitch - osc 2's pulse and saw alone and against osc 3's saw and square (mean correlation
0.74 -> 0.93) - and kept by P006's LEVEL2 path (level -1.6/-0.6 dB) and P015. Between restarts osc 2 starts a
new cycle only if that cycle's first edge (a pulse's rise, the saw's half-cycle) comes before osc 3's next edge;
otherwise it holds (vyDco notes §8). Measured 2026-10-24 (findings): with osc 2 at +7, +12 and +19 semitones a saw
plays 1, 2 and 3 ramps per master cycle and a pulse 1, 1 and 3 pulses - the 10-17 "one cycle, then hold" was +7's
case of this. Osc 3 runs whether or not its level is up, as on the instrument, where sync
works with osc 3 silent.

## 23. Saving
A save writes the parameters through vy_patch_to_syx, keeping the unmodelled bytes of the dump the sound came
from (a file, or the library's copy after a program change). Saving into the library folder under a number
updates that program at once. Init sets every sound parameter to its default and forgets the dump.

## 24. Name, file and the plug-in's own state
The sound's name and its file belong to the instance: the panel shows this instance's, every sync. Both go in
the plug-in's own block of the saved state ("P2S1": name, the kept dump, path), so a reopened project shows its
name and file, and saves as before. A rename changes only the name; it reaches a file at the next save.

## 25. Osc 3's routing and FB
As the manual describes them: MIX into the mixer; LEVEL2 adds osc 3 to osc 2's level; VCF adds it to the cutoff
(audio-rate filter FM, the filter recomputed every oversampled sample); DRIVE adds it to the drive amount. Only MIX
puts osc 3 in the mixer. On the three control routings osc 3 is AC coupled (a high-pass near 14 Hz), measured with
osc 3 as an 8 Hz square on the self-oscillating filter: each edge kicks the cutoff and it decays back in about
30 ms. The depth is 125 cutoff steps per unit of osc 3 (+-1) at full level, scaled by the oscillator level curve. The
square's kicks read 28 off the self-oscillating filter's pitch track, which cannot follow a kick that decays in
11 ms; P002's audio-rate FM (osc 3 four octaves up on VCF) matched the instrument only at 112-168 (brightness within
3 dB at notes 48/60/72 at 125). LEVEL2: osc 2's level plus osc 3's level x osc 3, floored at zero, as the 8 Hz square measured (8 dB apart at level
32). A depth of 3, fitted to one band of one take of P006, was tried and reverted: CT heard P006 go further wrong.
DRIVE: 30 drive units per unit of osc 3 at full level, measured (findings, "osc 3 to DRIVE"). FB, osc 3's fifth
shape, SUBTRACTS the drive's output from the mixer (negative feedback, findings "FB"), at 5.7 × osc 3's level:
with a saw that matches the instrument's level within 1.4 dB at every FB. The instrument also sings with FB alone
(from FB 64 at cutoff 64, near 950 Hz, quietly), which one gain cannot do: its feedback must be stronger near the
filter's corner than in the passband. Not reproduced yet. A tiny noise seed lets a loop start, as the
instrument's noise floor does.
## 26. The paraphonic voice fade
Measured (findings, "voice fade"): in PARA-8/PARA-4 a released voice dies away while the others hold the amp
envelope open, as a release stage of R − 5.5 − 0.61 × (127 − Fade), R the amp envelope's Release: from two points
(Fade 127 and 100 at R 70) and checked by the rest (Fade 83 almost at once, 64 and below at once, R 40 at once
whatever Fade). Osc 2's part of a PARA-4 voice uses osc 2's Fade. The fade in is not changed by Fade; it runs at
the amp envelope's Attack (it was a fixed 20 ms, which ate a pluck's start: PARA-8 at Attack 0, Decay 30 began
8 dB quiet; now within 0.1 dB of the instrument, 2026-10-25). When the
last key is released no voice fades on its own: the amp envelope's release is the release (CT, P010: the pad's
release was far shorter than the instrument's when every voice faded by itself).

## 27. LFO phase at a note
What restarts an LFO is the FILTER envelope's trigger, following that envelope's Trigger mode (SNG on a fresh note
only, RET on every note). When it triggers, LFO 2 restarts at its bottom (§14) unless its Phase is FREE, its delay starts again, and
LFO 1 does too if its shape is one of the fast five. The slow shapes (sSIN on) are never restarted by a note: they
run free whatever their Phase, which is why two identical takes of P011 (sTRI) started at different points.
## 28. Performance controls
Pitch bend, the mod wheel, pressure (channel aftertouch), breath (CC 2) and the sustain pedal (CC 64) are hidden
parameters mapped to their MIDI controls, which is how a VST3 host delivers them (the AU passes the same MIDI to
the same parameters); they are played, never saved, and a program change or Init leaves them alone. Bend moves
every oscillator by Bend Up or Bend Down semitones at full throw, and is also the PITCHBEND mod source (-1..+1).
The wheel, pressure and breath are mod sources 0..1, and LFO1*MODW / LFO1*PRS are LFO 1 times the wheel or
pressure. V.RELEASE is the last note-off's velocity. The pedal holds released notes until it is lifted (64 and
up is down). CC 7 is the sound's Volume, as on the instrument. CONTROL-X: the Control X setting (§61).
Depths are as the mod matrix's own; none of this is measured against the instrument yet.

## 29. Filter velocity scales the envelope
Velocity's term, (Filter Velocity − 64) × velocity / 128 steps, is added to the envelope amount's and the sum is
multiplied by the filter envelope: velocity makes the envelope deeper or shallower, as the manual's "the overall
modulation ... is the sum of both the ENV F Amount and Filter Velocity" says. With the envelope at full (the
earlier velocity captures, sustain 127) it reads as a plain offset, which is how it was first modelled. P011 showed
the difference: its envelope sustains at 47, where velocity adds about 9 steps, not 25 (findings, "P011").

## 30. The pulse's level
On the instrument a pulse is quieter than the saw against which the plug-in's output was set: with the filter
open, PWM (width 64) measured 4.4 dB and APW 4.2 dB (every width) below what the engine made, while the saw and
triangle agree. Every pulse in the mix (osc 1's PWM and APW, the unison and paraphonic voices, osc 2's PWM, osc 3's
SQR on MIX) is scaled by 0.525 (first set to 0.61 from older captures; a same-session comparison at widths 8-127,
PWM and APW, put every pulse 1.3 dB loud at 0.61, the saw within 0.2 dB). Only in the mix: osc 3's square as a control (LEVEL2, VCF, DRIVE) keeps its full
size, which is what those depths were measured with.

## 31. Keytrack OFF
Osc 1's and osc 2's Keytrack OFF hold the oscillator at note 60: its semitone, detune and modulation still apply,
the played note does not (the instrument adds a fixed C4 in place of the note). Not in the paraphonic shapes,
where each voice has its own note. A patch can then give an oscillator its pitch back through the mod matrix:
P004 WITH DELAY holds osc 2 and feeds it the key through M-ACCU and M-DELAY, a second oscillator that follows late.

## 32. The arpeggiator in the engine
With Arp Active on, keys go to the arpeggiator (vyArp) rather than the voice, and it plays the voice through the
same note-on and note-off a key would, a step's Glide forcing a glide. It always runs at the host's tempo - 120 BPM until
the host gives one, and the last it gave once it stops - and follows the host's position while the host plays; the
sound's own Arp Tempo is kept with the sound but not used; the Global "clock" setting of the
instrument has no equivalent. The accent reads the mod sources as the last control tick left them.

## 33. Oversampling
The engine (oscillators, filter, drive) runs at 1, 2 or 4 times the host's rate, the Oversampling setting on the
Global page (default 4 since 2026-12-17, owner: it sounds much better; 2 from 2026-10-24, when real patches measured
no different from 4), and a 64-tap windowed-sinc decimator brings it back down; at 1 there is none. Changing it
rebuilds the decimator and restarts the filter and drive from rest, so it clicks once. At lower factors the
filter's top end is held below the oversampled rate's Nyquist, so the brightest cutoffs close in a little.

## 34. The noise level
Measured with the noise alone (levels 104 and 127, filter open) against the saw: the engine's white noise was 4 dB
below the instrument's in every octave band from 30 Hz to 16 kHz, with the same gentle tilt (a little more bass,
the top octave cut by the filter's top poles). Scaled by 1.585.
A floor of white noise about 100 dB down is always in the mix, as the instrument's analogue floor is, so the filter
or the FB loop can start to oscillate with every source off (a patch playing the self-oscillating filter as a sine
was silent without it).

The noise is darker than white: one pole at 8.5 kHz and a level of 1.4, fitted to the noise alone with the filter
open (within 0.5 dB in every band) and to P006's noise between osc 1's harmonics at three osc 1 levels
(`p006_masking/`, each dump read back from the edit buffer; within 0.7 dB at 1-4 kHz, 1.4 dB low at 4-12 kHz, where
the two sets pull apart). It had been one pole at 5.7 kHz and 1.585 (from the filter's EXT IN pole, removed). A loud
oscillator squashes the noise in the filter's saturation as it does on the instrument (osc 1 at 127: -4.5 dB at
250 Hz-1 kHz on the instrument, -4.0 in the engine). It is band-limited (two Butterworth sections at 22 kHz) and its amplitude scales with the square root of the
internal rate, so its density - what is heard - is the level above at any host rate and oversampling. White at the
internal rate, as it first was, it carried most of its power above the audio band: at a 48 kHz host the audible noise
came out 6 dB over the 192 kHz renders it was measured in, and the ultrasonic power drove the filter's saturation,
pulling the oscillators down 2.4 dB at P006's level 104 (3.4 dB at 127). The instrument shows neither: its triangle
holds its level and harmonics with the noise added.

A paraphonic voice is quieter than the same pulse played mono (measured, one note, PW 127): PARA-8 11.6 dB down
(0.263), PARA-4 8.8 dB (0.363). P010 had come out 10 dB loud.

## 35. Free-running oscillators
The instrument's DCOs never reset, so two of them slightly detuned (P001: osc 3 19 steps from osc 1, a beat of about
1.8 s) start a note anywhere in their beat. Each instance starts its oscillators at its own phases, as the
instrument would be. P001's "darker sustain" in the comparison was its beat caught at a different point (the
instrument's dip at 0.56 s, the plug-in's at 0.9 s), not a fault.

## 36. The oscillator level law, as the engine needs it
((Level − 11.41) / (127 − 11.41))^0.979. The instrument's own law, read off its output, is ((Level − 12.6) / 114.4)^0.864;
the engine's soft saturation at the filter input squeezes the range a little, so with that law a saw at level
16-48 came out 1-1.7 dB loud (and patches mixing two or three oscillators at middle levels 2-4 dB loud). Refitted so
the engine's OUTPUT follows the instrument's from level 16 to 127, within 0.16 dB (law_level captures).
Osc 3 in the mix is louder and less tapered than osc 1 and 2 (a saw alone, the same session: +1.5 dB at level 127,
+2.6 dB at 58 against the shared law; osc 2 matches osc 1): 1.20 x ((Level - 11.41) / 115.59)^0.912 (refitted
2026-10-25, `osc_levels/`: osc 1, 2 and 3 alone, saw and pulse/square, Levels 20-127 - the exponent was 0.709, which
left osc 3 4.8-5.4 dB loud at Level 20 and 2-2.7 at 40; now within 0.4 dB of osc 1's own fit at 20-90). Its control
routings (LEVEL2, VCF, DRIVE) keep the shared law: their depths were measured and fitted with it, and giving them the
louder one deepened P006's LEVEL2 modulation unmeasured.

## 37. The mix into the filter: routing gain and coupling
With osc 3 routed anywhere but MIX (LEVEL2, VCF or DRIVE), the instrument's whole oscillator mix - osc 1, osc 2 and
the noise alike - reaches the filter 1.8 times as hot, even with osc 3's level at 0: +5.1 dB for a quiet saw, falling
to +3.6 dB at level 127 as the filter's input saturates and rounds the wave (the harmonics fall 2-3 dB). The filter's
own saturation reproduces that compression within 0.3 dB and its harmonics within 1 dB, so the gain is all the
engine adds. P006 (osc 3 on LEVEL2) had come out 5 dB quiet in every oscillator.

The mix reaches the filter AC-coupled, and the filter's output is coupled again before the drive and the VCA, both at
5 Hz. Osc 3 on LEVEL2 near osc 2's pitch makes a difference tone of a fraction of a hertz, and an asymmetric wave
through the filter's saturation leaves DC; the instrument's output carries neither (60 dB less below 20 Hz than the
engine had), and the engine's pushed the filter's saturation and its measured level 10-17 dB over the instrument's
with the filter closed. Below 20 Hz is ignored in every comparison since.

## 38. Hiss
The instrument hisses while a note sounds: white across the band, gated by the amp envelope (gone at Sustain 0 once
the decay is over), following Volume exactly as the signal does, so it enters before the VCA. 73.4 dB under a saw
at the same Volume with the filter open and 79.2 dB with it shut, so part of it reaches the filter (74.7 dB under)
and part comes after it (79.2 dB). Two band-limited white sources reproduce both, within 0.2 dB and the spectrum
within 1-3 dB above 150 Hz; the instrument's mains hum below that is left out.
Off by default (the Hiss switch on the GLOBAL page), not saved with a sound. Under a closed filter it is all there
is above 4 kHz, and it is what made the instrument sound brighter on dark patches (15-18 dB more at 4-16 kHz, as
strong between a note's harmonics as on them). Comparisons render the engine with Hiss on, so it cancels.

## 39. The oscillators' polarity
The instrument's saw falls and jumps up (CT, comparing recordings; confirmed 2026-10-23 through the capture chain),
and its pulse is high for the width law's fraction of the cycle - 25% at PW 90 (findings, "pulse width",
2026-10-23; an earlier reading of 74% was the inverted one the findings warned of). The oscillators' audio is
inverted in the mix, and the DCO hands the pulse over the other way up (vyDco notes §6) so it comes out right;
the noise, the FB loop and osc 3's control paths (LEVEL2, VCF, DRIVE - their directions measured) are not
inverted.

The polarity audit (2026-10-24, findings; `tools/polarity_session.py`, `polarity_sync_session.py`): each source
alone against the instrument's waveform, the symmetric shapes against sync's restart. Osc 2's pulse and triangle
are the other way up from osc 1's (its saw is not), and APW was upside down for both (vyDco notes §7) - fixed. Osc 1
PWM/SAW/PARA, osc 2 SAW, osc 3 SAW/TRI and X1/X3-PWM were right; EXT IN does not invert on the instrument. Open: osc
3's square against a synced osc 2 matches neither way (its edges' place against the sync, not its sign).

## 40. The filter input's slew
A saw through the open filter darkens with its level on the instrument: at level 127 its 20th harmonic is 1.9 dB and
its 60th 3.4 dB down on level 63's, more than the filter's saturation gives. A slew limit of 15000 per second (filter
input units) on the mix fits saws at levels 32, 63, 95 and 127 to 1.0 dB rms over 60 harmonics (1.2 without).
Left: the instrument's small overshoot right at each jump, and level 32's top octave 2-3 dB dark.

## 41. Link: the instrument following the sound
With Link on, `link_tick()` (`synthlibIdle`: the main thread, window or not, since 2026-12-24) keeps the Voyager playing the plug-in's sound (2026-12-17):

- A preset of the Voyager's own bank (1-128) goes as its program change on the Channel setting, so the Voyager
  plays that preset from its own memory - the exact sound, the parts the plug-in does not model included.
- 0.4 s later (or at once, for a sound not from that bank, or when Link is switched on) the Voyager's Panel Dump is
  asked for (vyHardware notes §5) and decoded: that is what the Voyager plays, and every Voyager parameter
  (`vy_voyager_carries()`) is compared with it from then on. A preset the plug-in has stored over, or edited,
  therefore goes as its differences only.
- A change to a parameter with a panel controller goes as that controller (vyVoyager notes §11); one without (the
  busses' PGM sources, the touch surface, the Pot Maps, bend range, kb mode, the pole switches), or more than 8 at
  once, sends a Panel Dump written over the Voyager's own (vyVoyager notes §12), at most every 0.1 s.

Link stays on when the instrument does not answer (2026-12-24; it switched itself off before, which
lost it from a project opened with the instrument off): it tries again every 2 s and sends all of the sound, the button
reads NO PORT or NO REPLY, and the reason is told once, only with the window open. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. Voyager > Send
Sound to Voyager does the dump once. Nothing writes the Voyager's memory. Checked on the instrument 2026-12-17
through a MIDI interface: in a host, Link sent program 1 and read the panel back, a cutoff edit went as its controller
and a Touch Gate switch edit as a Panel Dump, both read back from the Voyager.

## 42. Pitch goes on moving in the release
The oscillators' pitches are recomputed every control tick whether or not a key is held: the instrument keeps
modulating them through the release (CT, P004 with osc 1 down: its osc 2 follows the keyboard through
PITCH FLW -> M-ACCU -> M-DELAY (224 ms) -> OSC2 PITCH, and steps to the new note even after a short note is let go).
The engine had frozen them at the key-up, so a note shorter than the delay never got there. Before the first note
they run at the reference note, as the instrument's never stop: started only by the first note, they began
abruptly and the mix's coupling turned that into a one-sided thump decaying over ~40 ms (seen in a render). M-DELAY's 16 ms per step of amount stands: the matrix runs once per 1 ms tick,
the tick the glide law was measured on.

## 43. The mixer's levels follow the control tick; the Pulse 2's thump (replaced)
**The Voyager's own thump replaced this one on 2026-12-17 (§103).** What follows about the thump is the Pulse 2's,
measured on the Pulse 2, kept as its history; none of its constants are in the code any more. The preset A/B had
heard it after every note-off: Soft Midi (P004) held -35 dB at 35 Hz for a second where the Voyager is silent.

The oscillator and noise levels, with their modulation, are taken every control tick (1 ms) and glided per sample;
they had been read once per audio block, so a modulated level (P004: the filter envelope pulling osc 2 down) moved
in steps of a block - 5 ms at 256 samples - and its burst at the attack came out late, long and abrupt.
The thump is the VCA's control leaking into its output (measured 2026-10-25, `thump/`: oscillators and noise off,
LP12 at cutoff 0, Volume 0-127, amp envelope Attack 0/20/40, Decay 0/34/80, Sustain 0/127, the filter closed and
open). It is there in every mode with every oscillator at Level 0, scales with Volume (0.148 at 127, 0.058 at 64,
0.014 at 30, none at 0), does not care about the filter, and follows the amp envelope: a step to +0.148 within
2 ms at Attack 0, through zero by ~28 ms, an undershoot to -0.040 that lasts past 60 ms; a slow attack makes it a
dip (-0.065 at Attack 20, -0.072 at 40). Modelled as VCA_FEEDTHROUGH x (VCA gain)^1.2 through two AC couplings
(2.3 and 2.8 Hz), fitted to those takes by `tools/thump_fit.py`: Attack 0 at Volumes 30-127 and Decays 34-80 land
within 0.01; Decay 0 comes out too big (0.149 against 0.103) and Attack 20 has a small positive bump before its dip
that the instrument has not. P001-P015 59.24 -> 49.95, every envelope score down (P008 10.8 -> 3.1, P009 7.9 -> 1.5,
P003 9.0 -> 1.9); P017's start, which was 16 dB quiet, and its "held tail" at -47 dB were this thump and its
undershoot. The osc level controls' own leak (LEVEL_FEEDTHROUGH) stays at zero: with the VCA's, nothing is left
to explain.
The instrument's osc 2 burst there is also shorter and earlier (peak 0.155 at ~3 ms, gone by ~7 ms) than the
engine's: likely the filter envelope's short attacks are faster than the amp envelope's table; to measure with
noise through the filter (a saw's cycles make 2 ms windows useless at low notes).

Refitted 2026-11-09 to the same nine cases taken through the QU-24 (`48k-qu/thump/`), over 1 s: 0.0425 x (VCA
gain)^0.95 through couplings at 0.58 and 0.59 Hz. The 10-25 takes came through the Fireface, whose inputs take off
much of this low end - normalised to its first peak, the same thump crosses zero at ~20 ms there and ~45 ms through
the QU, and undershoots -0.27 for ~150 ms against -0.13 for ~550 ms - so the 2.3 and 2.8 Hz were partly the
Fireface's. Error down 3-10x in every case (A40 0.049 -> 0.006); against Volume the engine is -0.3 dB at 127, +1.2 at
100, +2.0 at 64, +2.9 at 30 (one power cannot follow the instrument's law). The Thump setting (on by default) turns
the leak off; it is the plug-in's, not the sound's.
The thump comes out through the filter's output (`48k-qu/resthump/`, oscillators silent, Volume 100): the same
waveform on every output, scaled only - LP12 x1.00 at Resonance 0 rising to x1.51 at 96, LP24 inverted, x-0.63 at 0
falling to x-0.06 at 96, BP12 x0.78 and HP12 x0.16 whatever the resonance; Cutoff 0-127 changes it little (LP24
-0.35 at Cutoff 0, -0.32 at 64). In the filter's feedback k (vyFilter notes §2): LP12 1 + 0.64 k / (1.07 + k), LP24
-0.645 / (1 + 0.92 k)^1.55, within 0.7 dB at Resonance 0-96. Every type and resonance then lands within ~1 dB of the
instrument, LP12 at Resonance 0 unchanged; LP24 near self-oscillation (Resonance 96) is ringing more than thump.
Its filter envelope adds 0-1 dB on P017, not modelled.

Backed out the same day for CT to compare by ear (P020, LP24, sounded different with it), and put back: on P043
(LP24, Resonance 90, factor -0.07) the instrument has almost no thump where the single thump had LP12's full one.

## 44. The instrument's mild distortion: per oscillator, and after the filter
A triangle through LP24 with its cutoff just above the fundamental (`postsat/`: osc levels 40-127, osc 3 on MIX and
LEVEL2, Volume 40 and 100) - an almost pure sine, so any 2nd or 3rd harmonic is distortion. Volume changes nothing,
so it all happens before the VCA.
- The 2nd harmonic (asymmetry) grows with level, -58 to -45 dB, and barely depends on the routing gain: it belongs
  to each oscillator's own level stage, x + 0.06 x^2 per oscillator, its DC coupled off at 20 Hz. On the mixed
  signal instead (the filter input) it fitted the triangle and P006 but made the oscillators intermodulate -
  P001's attack 4.5 dB dark - which the instrument does not do.
- The 3rd harmonic grows with level and with the routing gain (-46 to -34 dB). It was modelled as a stage after the
  filter, h - 4 h^3, which matched this test - and was wrong (2026-10-23): with the filter OPEN the instrument's
  triangle keeps a triangle's own harmonics at every level 30-127 (3rd -20.9 to -18.9 dB, level rising 16 dB), while
  the stage rounded it to a near-sine at 120-127 (3rd -37 to -47 dB, 3 dB of compression) - P006's osc 1, "very
  different" (CT). So the 3rd harmonic appears only near the cutoff: the filter's stages saturating on their own
  input, as an OTA ladder does, not a stage after it. The stage is removed; the filter's ladder stages (vyFilter
  notes §9) now give the near-cutoff 3rd harmonic within 0.6 dB rms (2026-10-25); it was 10-25 dB short until the filter's stages saturate - tried the same day and not kept, since it pulls the
  self-oscillation flat (findings 2026-10-23); a refit of the filter's law with it is in the todo. The loop's saturation also rounds the open triangle
  (3rd -21.9 at 120 against -20.1 without), to be refitted with it.
Triangle test within ~2 dB (2nd) and ~3 dB (3rd); P006's osc 1 alone - CT heard the hardware "PWM-like" - now has
its 2nd harmonic within 2 dB (it was 50 dB short). Open: P006's 3rd harmonic (-12 dB with osc 3 on LEVEL2, +15 on
MIX), set by the filter there rather than by distortion.

## 45. Arp Active changing, by hand or by a program change
The engine notices Arp Active change at the next note or audio block and hands the voice over:

- **From OFF to ON or HOLD:** every note the keys were playing is released (the pedal's too), and the arp takes
  the keys still down - it is told of every key even while off, so it starts with them.
- **To OFF:** the arp ends what it is playing; keys still down stay silent until played again.
- **To ON:** a chord HOLD kept is dropped; only keys down play.
- **From OFF to HOLD:** with Anomalies on, a chord an earlier HOLD sound kept starts again (going from a HOLD
  sound through a non-arp sound to another HOLD sound); off, it is dropped. The plug-in's choice, not yet checked
  on the instrument.
- **HOLD to HOLD** (one HOLD sound to another): nothing changes, the kept chord goes on in the new sound.

A reset (the host stopping the plug-in) forgets the arp's keys and every note.

## 46. The Voyager's MIDI channel is remembered
The channel Link sends on belongs to the rig, not to a project, so it is kept in the plug-in's settings file
(`synthlibPanelUi`; key `voyagerChannel`, 1-16). Changing the Channel dial saves
it; each instance takes it before Link sends anything, or when its editor first opens, over whatever a project saved.
Link waits five ticks after it is switched on, as a project's state may still be arriving. Before anything is saved the default is still 1.

## 47. The fault guard
Hiss switched on once broke the engine live (2026-10-21): off brought it back, on again was fine. Nothing offline
reproduces it - 3,663 renders (every library sound, 44.1/48/96 kHz, 1/2/4x, Hiss switched on and off during
notes) gave no invalid or runaway sample - and no stage can make an invalid value from a finite input. So each
output frame is checked: a value that is not finite, or more than 24 dB over full scale, is replaced with silence,
and the signal path's state (filter, drive, couplings, noise and hiss band limits, decimator history) is put back
to rest so the sound recovers by itself. The first fault per instance logs that state, to say which part went
bad; later ones only count. Enable the log with `touch /tmp/voyalike-log`, read `/tmp/voyalike.log`.

## 48. Presets
The sound remembers the preset it came from (0 for none: a file, or Init), and the panel shows it as P012 - P012*,
in white, once any byte the sound would store differs from the preset's (its address and checksum aside). Loading
a preset (by number, Prev/Next, Revert) goes through the host like loading a file (§16); a program change does the
same from the audio thread, from the cache (§20), and the panel takes the preset's dump as the base a save keeps.
Store writes the sound as it is now into a preset, through vyPatch's write-through (vyPatch notes §6).
A new instance loads P001, whichever comes first of its first audio block and its editor's first frame (a host
need not process before playback), exactly once (an atomic exchange). A restored project does not - its state
carries its own sound - and an offline render plays what it is given. The project state is `P2S2` (2026-10-23):
`P2S1` plus the preset number, so a reopened project shows its number. A `P2S1` state (a project saved before
the presets) takes its number from the sound's file name ("004 WITH DELAY.syx" is P004), or else from the slot its
stored dump is addressed to, so Prev/Next carry on from where that project was (CT, 2026-10-23).
Another process's store is noticed within a second: the editor's frame looks at the file's time once a second.

## 49. One instance owns the instrument
Everything that talks to the Pulse 2 goes through the instance holding its lock (vyHardware notes §3; design §7.7).
Link takes it while on and gives it back when off. Link on while another instance holds it leaves Link on but
idle: the panel's button reads "Link busy" in amber, and the instance takes over - sending its whole sound - as
soon as the lock is free, without the Link setting being changed behind the host's back. A one-off Send takes the
lock only while it sends, and is refused with a message if another instance has it. Destroying an instance gives
the lock back (closing its descriptor), as does its host quitting or crashing.

## 50. Backup Pulse 2 to Presets
The instance takes the lock for the whole run (or keeps Link's), starts vyHardware's backup thread, and polls it
from the editor's frame: progress to the panel, and when it finishes, the 500 dumps stored at once
(`vy_presets_store_all`). Link sends nothing while it runs and sends the whole sound afterwards. Cancelling stores
nothing. Destroying the instance mid-run cancels the thread and waits for it. Checked on the instrument through
vst3host (2026-10-23): 407 sounds read in under a minute, identical byte for byte to the library, 93 slots INIT.

## 51. What a mod amount weighs
Measured on the instrument (2026-10-23, findings "mod amounts"): every amount 1-63 above 64, through MOD 8 into
OSC2 PITCH, and 16 of them through MOD 5 into M-ACCU, which gave the same weights. An amount scales its source by
weight(|amount − 64|)/256, sign from the side of 64, and `kModWeight` is that weight as measured. It is close to
(d/4)², which is what the code used before, but not equal: 1/8 at d 1 doubling to 1 at d 4, runs that rise by a
constant step between, and 256 - full scale - at amount 127, where (63/4)² gives 248. Amounts 0 (d −64) and 127
weigh the same; the negative side mirrors the positive (−16 and −32 measured). Both uses keep their units: an input
to the math destinations is source × weight/256 (so full scale is 1), a target gets source × weight × 16 / 32 in
its own units (so full scale on a pitch target is 128 semitones per unit of source). A fractional amount (MOD1
AMOUNT moving slot 1's) is interpolated between entries.
At the old law P004's osc 2, which gets the key back through PITCH FLW -> M-ACCU (109) -> M-DELAY -> OSC2 PITCH
(127), tracked 0.958 semitone per key - half a semitone flat per octave; the instrument tracks exactly 1, which is
weight 128 at d 45 x 256 at d 63 x 2 semitones per key at full scale.

## 52. LEVEL2: exponential, AC coupled, deeper at lower osc 2 Levels (2026-10-25)
Osc 3 on LEVEL2 multiplies osc 2's level by exp(g): g is a soft minimum (knee 3.94) of the swing - osc 3 inverted and
AC coupled (27.4 ms), times 4.02 x min(1, (osc 3 Level / 59.1)^2.73) x 77 / (osc 2 Level - 50) nepers - and the
ceiling, the headroom from osc 2's level up to Level 127's gain, less 0.075 nepers. Measured (findings 2026-10-24/25)
on osc 2 a saw at 2 kHz and osc 3 at 16 Hz, saw and square, osc 3 Levels 15-127, osc 2 Levels 64/101/127: osc 2's level
falls straight in log along osc 3's ramp; the boost stops at the headroom; the cut reaches silence; osc 3's frequency
does not matter (16-131 Hz). Mean level 2.2 -> 1.2 dB rms on those takes; osc 2 at Level 64 is still 2-4 dB loud. It
replaced a linear law fitted on a square (`1 + K x depth x osc 3`, K 46.4 rising / 86.2 falling, depth
((L3 + 4.2)/131.2)^3.42, capped 3.0), which only held for P006 while the synced pulse sat in the wrong place (§22).

## 53. Pan
The instrument's VCA runs per side on envelope x volume x sqrt(that side's share): Pan 0-127 is a share p = Pan/128
to the right, 1 - p to the left, and each side's gain is the VCA curve (§15) of envelope x volume x sqrt(2 x share)
- against centre +5.1 dB at the hard side, -6.2 at Pan 96, -14.0 at 112 (measured, `tools/pan_session.py`; the
engine within 0.5 dB, 1 at 112). The engine keeps one VCA at the centre's gain and scales each output by its side's
ratio to it, so a centred sound is unchanged. A PANNING mod moves Pan half as far as it would move another target's
dial, and a positive one moves it RIGHT (measured 2026-12-08: the wheel at +63 sends the test sound hard right, the
filter envelope at +63 starts it right; findings, "LFO starts and pan direction"). The engine had it the other way,
fitted to P014 when LFO 1 and LFO 2 were both thought to start half a period from where they do.

## 54. The remaining mod targets
Every target is its dial plus the modulation in that dial's own steps (§51), clamped to the dial's range. ENVF RATES
and ENVA RATES move that envelope's Attack, Decay and Release together (not Sustain) - a positive mod slows all three;
UNISON DET moves Unison Detune (§21), PARA FADE 1/2 the Osc 1/2 Env A Fade dials, ARP SWING the swing (14-114).
Checked on library sounds that use the rates (findings 2026-10-24): P031's release harmonics 6.1 -> 0.8 dB rms,
P057's attack 14 -> 9 and release bands 5.6 -> 1.9, P061's release bands 7.7 -> 5.5. CV OUT has nothing to drive.

## 55. The drive's output gate
With a drive curve on (TUBE, FUZZ or FX, at any Drive), the instrument's output follows how much could be coming
through: G = clamp((L x C - 8) / 16, 0, 1), multiplying envelope x volume inside the VCA curve (as pan does, §53).
L is the largest of the osc 1/2/3 Levels (with mods; osc 2/3 not in unison or PARA), twice the Noise level, and
16 x (Resonance - 100) clamped to 0-128; C how open the filter is - LP24/LP12 (cutoff - 4)/32, HP12 (118 - cutoff)/32,
BP12 1, each clamped to 0-1, with L's resonance term /256 added, where cutoff is the whole sum the filter gets
(envelope, keytrack, velocity, mods). G rises at once and falls with a 32 ms time constant. So a quiet oscillator,
or a closing filter, shuts the drive down - P003, a FUZZ pluck, falls to the instrument's floor within 0.5 s
(-21/-35/-57/-60/-75 dB every 0.1 s; the engine -20/-31/-58/-73/-80), where it had held a FUZZ sustain 37 dB over it.
Measured (findings 2026-10-24): the level sweep's quiet osc levels (output level rms over 85 takes 8.6 -> 4.3 dB; FUZZ
within 1 dB from Level 16), and a saw at Level 30 through LP12 with the cutoff stepped (FUZZ - NONE at cutoff
16/20/24: -30.0/-12.2/-0.5 dB on the instrument, -29.1/-12.2/-2.2 in the engine) - which set the LP threshold at 4,
not the 6 the structure alone gives. HP12's (118 - cutoff)/32 measured as it stands: FUZZ - NONE at cutoff 104
-13.4 dB on the instrument, -15.5 in the engine, both shut from 110. It replaced the fitted quiet-input loss of
vyDrive notes §5: through BP12 (the gate open) the drive's output does not fall with a quieter input (vyDrive §7).

## 56. Legato: the return to a held key, glide modes and triggers (2026-10-25)
Letting go of the sounding key while others are held goes back to the newest of them (it stayed on the released
note until now). On a return NORM, FNGR and FNOFF glide and OFF and FNON jump; on a legato press NORM, FNGR and FNON
glide and OFF and FNOFF jump (the manual: FNON glides when legato notes are triggered, FNOFF glides back to the former
note on release). The envelopes: SNG1/SNG2 start only on a first note, RET1/RET2 also restart on a legato press and
on a return, RET3 on a legato press but not on a return; SNG2 and RET2 from zero. Measured on the instrument (48 held,
55 pressed and let go: `tools/legato_session.py`, findings 2026-10-25) - the engine's pitch within 0.1-0.2 semitone
of the instrument's in every mode, every trigger's restarts in the same places.

## 57. PARA-4's second pulse
Each PARA-4 voice is osc 1's pulse and osc 2's (its own Semitone, Detune, Width and Fade), both at osc 1's Level:
on the instrument osc 2's Level changes nothing (PARA-4, osc 2 a semitone up: its line -31.7 dB at Level 0 and at
127, level with osc 1's). The engine had scaled the second pulse by osc 2's Level, so P010 (osc 2 Level 0, Detune
69 against osc 1's 66) played one pulse a voice where the instrument plays a beating pair - the chorus CT heard.
PARA-4's voice gain is 0.243 (from 0.363) now that both pulses always sound: -27.0 dBFS against -27.2.

## 58. The paraphonic voices' own low-pass
Paraphonic pulses lose more top end on the instrument than osc 1's normal pulse: against PWM mode (filter open,
note 48, widths 20/64/110 alike) 0.4 dB more at 2 kHz, 1.3 at 4 kHz, 2.7 at 8 kHz, 5.2 at 16 kHz - their own path to
the mixer. The sum of the voices goes through a one-pole at 9 kHz (PARA_LOWPASS_HZ); with the pulses' edge (vyDco
notes §11) PARA-8's top octave lands within 0.7 dB of its middle, as the instrument's (2026-10-25). P010, averaged over
three 6 s takes: 4 and 8 kHz +2.3/+1.5 dB against an overall +1.1 (they were +3.0/+4.0).

## 59. Master Tune and Transpose (2026-10-26)
The instrument's two global pitch settings, on the GLOBAL page: Master Tune 420-460 Hz in 1 Hz steps (440 the
default) and Transpose -24..+24 semitones. Both shift every oscillator, 12 log2(tune/440) + transpose semitones,
added to the note before the oscillators' own offsets and modulation. They are the plug-in's settings, not a
sound's: a preset or a sound dump leaves them alone (both exclusion lists), as on the instrument. Both are read rounded to their steps (whole hertz, whole semitones), so a host's
automation between steps cannot leave the pitch between them.

## 57. Voices
Up to 32, as on every Alike. The instrument is monophonic, and at Voices 1 the plug-in is too, through exactly the same code. Above 1, each extra voice is a whole further engine, with its own oscillators, envelopes, filter, VCA and LFOs (the drive is shared, §60), following the plug-in's parameters a block at a time. A new key takes the voice free longest, else the oldest held - but Same Note (an instance setting, default Piano) decides a key struck again: Piano gives it back the voice last on that key, held, pedal-held or releasing, so a sustain pedal does not pile up a voice for every strike; Stack releases that voice (the pedal keeps it ringing) and passes over it for another. Before 2026-11-17 it was Piano while the key was held and Stack once it was up. A glide starts from the last key played. Above one voice the arpeggiator is off, whatever its setting says. An extra voice that has been silent for 50 blocks is not rendered, so it costs nothing. Voices is a setting of the instance, not of a sound, and is not sent to the instrument: notes beyond the first voice are only heard in the plug-in. Above one voice the mix is scaled by Voices to the power -1/4 (-3 dB at 4, -4.5 dB at 8), so a chord leaves some headroom; at one nothing changes. It was one over the root of Voices until 2026-11-02, which CT found took too much: the scale follows the setting, not the notes sounding, so a single note at Voices 8 was 9 dB down.

Every extra voice starts its oscillators (and unison oscillators) at the phases the plug-in's own engine drew (2026-11-02). Each engine used to draw its own, and with oscillators at exact ratios and no detune the phase between them never moves, so each voice kept a timbre of its own for good: on P045 (osc 2 at the key, osc 3 an octave down) the fifth voice was clearly duller than the others, so at Voices 5 every fifth note was. Detune and modulation still move each voice's phases apart once it plays. Voices 1 is unchanged, sample for sample.

## 60. One drive per instance (2026-11-02)
On the instrument the drive is one mono circuit ahead of the two VCAs (left and right): with a drive curve on and Pan
centred, its two outputs are the same waveform down to the noise floor (192k/drive_init_tri/, TUBE and FUZZ at Drive
0/64/127: what no linear filter takes from left to right is 55-58 dB under the signal, about -81 dBFS, the same as with
NONE). Two clippers would not match that closely, and one clipper feeding two VCAs means the drive comes before them.

So above one voice with a drive curve on, every voice stops at its VCA and the voices go through ONE drive, as a
chord would through the instrument's. Per oversampled sample the voices' filter outputs are summed, each times its VCA
gain v (envelope x volume x the output gate, §55); the sum is divided by the loudest v, driven, and multiplied by it
again. One voice sounding is therefore exactly the mono chain (filter, drive, VCA); under a louder voice a quieter
one enters the drive at its share. The Drive amount (with its mods and osc 3 on DRIVE) and the pan are the voices'
means weighted by v. Osc 3's FB keeps feeding back each voice's own drive, which runs for that alone: the loop is
per sample and the voices are rendered a chunk at a time. The VCA feedthrough (§43) stays per voice.

The shared drive's output is not scaled by §57's headroom, since one clipper's output does not grow with the voices,
so one note at Voices 4 is as loud as at Voices 1, where it was 6 dB quieter. A TUBE chord now intermodulates:
its energy off the notes' harmonics is -8 dB of the total, where four separate drives gave -32. Voices 1, and any
voice count with Drive Curve NONE, render sample for sample as before. Switching the curve on or off with notes
sounding can click, since the voices' own drives were not running.

## 61. Control X (2026-11-06)
The instrument's global CONTROL X names one controller (1-119) as the CONTROL-X mod source; the CT unit has it at 4,
the foot controller, which is the plug-in's default. Control X (GLOBAL > PERFORMANCE) is a setting, not part of a sound
(both exclusion lists). vy_midi_mapping takes that controller to the hidden Control X Value ahead of the table, as
the instrument takes it ahead of its CC map (the manual: the CC then serves only Control X); every other controller
maps as the table says. Mod source 15 reads it, 0..1. An Audio Unit asks the mapping for each controller, so a change
takes effect at once; a VST3 host reads the assignments when it loads the plug-in and may keep them until the project
is reopened. Only P255 uses CONTROL-X among the 500 presets.

## 62. A loaded sound goes into the engine under the fade (2026-11-06)
Open Patch, Load Preset and Init change the whole sound behind a swap fade. They used to report each value to the
host only (synthlib_plugin_param_edited), and the host's copies come back a block or more later on VST3 - on an
Audio Unit only once the main thread is free, which is after the fade has ended. So the fade opened on the old
sound and the new values then landed one by one with nothing over them. load_value now writes each value into
the engine's parameters as well, while the fade holds, as TiAlike's ti_load_single does (Sn2Alike and Nl3Alike
already did). A sound parameter's setter only stores it; the oscillators are retuned on the next control tick.
Init had no fade at all and now has one. A program change was never affected: it runs on the audio thread and
writes the engine directly (§20).

## 63. Each oscillator's level against pitch and Level (2026-11-06)
The engine had every shape the same size at every pitch. On the instrument the DCOs' ramps are only roughly held
level against pitch, and loud oscillator levels are squeezed in the mix. Measured on `192k/shapes/` (each shape
alone at notes 36-96, Levels 40 and 127, filter open) and `osc/law_level_*` (osc 1 saw, note 48, Levels 0-127):
- kPitchGainDb, dB by octave from note 36, at Level 40 where the squeeze is nothing: osc 1/2 saw -0.9 .. +1.7,
  triangle +0.4 .. +1.4, pulse and APW +0.6 flat; osc 3 saw -0.8 .. +2.8, triangle +1.3 .. +2.6 (note 60 from its
  neighbours: that take was flipped, vyDco notes §12). Osc 3's square needed nothing. Read at the oscillator's own
  pitch (its period), so semitone offsets and modulation count. Unison, para and X-PWM keep 1 - not measured.
- kLevelTrimDb: 0 to Level 64, then down to -0.8 dB at 127 (osc 1, 2); osc 3 the same x 1.25. Applied to the mix's
  levels, not the VCA feedthrough (§43), which was fitted with the untrimmed law.
Result: every shape within +-0.4 dB at both Levels and every note (was up to 2.8 dB); the law sweep flat at +0.2 to
+0.4 dB from Level 16 to 127 (was +0.1 rising to +1.0); the cycles closer too (osc 1 TRI at 40: 5.7 -> 1.3%, osc 3
SAW at 40: 9.9 -> 4.3%). P001-P015: no patch worse by 0.5 in patch_regress (55.79 -> 55.20); sustain level error
1.42 -> 1.19 dB mean (P003 aside).
Still open: the squeeze is a saturation, and its shape in the cycle (the error still grows a little with Level)
is not modelled - only its level.

**No longer used on a Voyager's oscillators (2026-12-27).** Measured at Mixer Out from note 24 to 108, twice, the second after
two hours' warming: osc 1 and osc 3 hold their level within 0.3 dB (0.4 dB at one Wave) from note 36 up, at Waves 0, 6144 and
11776. The rise above came from another instrument. `osc_gain()` is one figure for every pitch.

## 64. The noise's level law and its darkening (2026-11-06)
Superseded by §97 (2026-12-16): this and §34's colour were the Pulse 2's.
`192k/noise_law/`: noise alone, filter open, Volume 40, Levels 12/20/30/40/64/90/127 (`tools/noise_law_session.py`,
which retakes any take not quiet before its note). Against them (`noise_law_compare.py`) the engine was -10.6, -1.9,
-1.3, -0.9, +0.1, +1.2, +2.7 dB, and the instrument's noise darkens as it gets louder: the top octave, against the
middle, flat to Level 40, then +1.7 / +3.1 / +4.8 dB too bright at 64 / 90 / 127 - one further pole whose 1/f^2 grows
about linearly with Level over 40 (23, 16, 11 kHz at 64, 90, 127). Now: that pole (NOISE_DARK_PER_STEP), then
kNoiseTrimDb on the noise's level, interpolated in Level: every Level within 0.2 dB, every octave band within about 1
dB (125 Hz about 1 dB low at most Levels), the amplitude distribution as the instrument's (crest 3.2-3.3 on both).

## 65. Osc 3 EXT: the side-chain (2026-11-06)
The plug-in declares one aux input bus, "Side-chain (EXT IN)" (stereo, off by default); its channels averaged are
the EXT IN jack. With osc 3's Shape on EXT its signal takes osc 3's place - Level, mix and routings (LEVEL2, VCF,
DRIVE) as the oscillator's - interpolated up to the oversampled rate; osc 3's DCO keeps running for its sync and
gates. Every extra voice hears it. EXT_IN_GAIN 3.51, measured against the instrument at INPUT GAIN 0 (the CT unit's):
a 1 kHz sine at -60 / -20 dBFS gives -46.4 / -6.5 dB against the instrument's -46.1 / -6.4. INPUT GAIN itself is not
a parameter yet. tools/p2render takes ext=<wav> to play a file into it.
The EXT input rolls off, one pole at 4.8 kHz (EXT_IN_POLE_HZ), measured with white noise through NONE against the
engine playing the same noise (`192k/drive_quiet2/`); EXT_IN_GAIN raised 0.2 dB to 3.59 to keep 1 kHz where it was.


## 66. Osc 3's square on VCF is a pulse (2026-11-07)
§25's depth (125 cutoff steps per unit at full level) was fitted to P002, whose osc 3 is a triangle; the 8 Hz square
had read far less (28). On the instrument a pulse is 0.525 of a saw or triangle (§30), and on VCF the square is
scaled the same, the depth then about 66. P021 (osc 3 SQR at 33 Hz on VCF, level 66, mods cleared), engine minus
instrument at 125-8k Hz: before -4.3 -17.8 -13.5 -2.6 +4.2 +11.1 +21.7 dB, after -4.3 -13.2 -6.6 +10.8 +7.2 +2.4
-0.9 - the fizz CT heard was the top octaves 11-22 dB over. A low-pass on the control path was tried instead and
made it worse. LEVEL2 and DRIVE keep the square's full size: their depths were measured with it.

## 67. Held keys across sound changes and the pedal (2026-11-07)
CT heard a stray note on lifting a key, perhaps after Prev/Next. `tools/notefuzz` (built by `tools/do-notefuzz`)
plays random keys, releases, pedal moves and program changes through the engine and checks after each block that no
voice lists a note, is marked held, or starts an envelope with no key down. It found three faults, now fixed:
- With the arpeggiator on, a key's release went only to it, so voice 0 stayed marked held after a key pressed
  before the arpeggiator came on (a sound changed under it). A release now always clears it.
- A change of Voices (a preset brings its own, §57 and vyPatch notes §6): one voice keeps every key in a list, the
  others one key each, and a key kept the one way was never released the other - it played again when a later key
  went up. Every voice now lets go of what it holds when the count changes (`voices_follow`).
- The pedal up released its notes one at a time, and each release fell back to another note the pedal still held,
  retriggering it for a moment. They now go together, and only a key still down is returned to. Switching the
  arpeggiator on lets go of the held keys the same way (`release_all`).
After the fixes: no failures in 120 000 events over P001-P060, six seeds.

## 68. Polyphonic pressure (2026-11-16)
Many keyboards send polyphonic key pressure (0xA0), which a VST3 host delivers as an event, not through the channel
pressure parameter IMidiMapping maps, so aftertouch did nothing from such a keyboard. The instrument has one pressure,
so each key's pressure is taken as it (a block's value, as every parameter here).
Only a key actually sounding is taken, as G2Alike does: in Mono a key still held underneath would otherwise fight the
one being played.

## 69. The MPC build (2026-11-21)
AllAlike's `./do-mpc VoyAlike` builds VoyAlike for the Akai MPC and Force (its flags in that script's table) through SynthLib's VST2 wrapper,
with `VY_NO_EDITOR` (the offline renderer's switch: no panel, no instrument link, no preferences). SynthLib's
`hardwareLink` sends nothing there. Oversampling defaults to 1x there (`VY_DEFAULT_OVERSAMPLE`): the
Live and Force are 32-bit Cortex-A17s, and the DCO at 2x was expected to cost far more than Akai's guide of about
15% of one core for a whole instrument. The setting can still be raised on the machine. The side-chain input
(EXT IN, §65) is an aux bus, which the MPC build does not offer.

Since 2026-12-08 the MPC sees a spare parameter 0 that does nothing, ahead of the plug-in's own (SynthLib's
synthlibPluginVst2.c notes §10): the MPC nudges parameter 0 on every prepare. The MPC's parameter indices are one
more than the plug-in's own order.

Programs (2026-12-08): on the MPC the presets file is the user's `AllAlike Presets/<Plug-in>.syx` at the top of the drive (AllAlike's `Docs/mpc.md`; `./mpc-install <address> bank <Plug-in> [file]` puts one there), else `Content/presets.syx` in the plug-in's own folder, which no build fills: every program is Init. Found from the library's path (SynthLib's synthlibPluginFiles). The Program parameter's text is the stored sound's name, which is what the MPC's preset list shows.

## 70. The plug-in's own engine sleeps (2026-12-08)
The extra engines of Voices already stopped rendering after `POLY_QUIET_BLOCKS` silent blocks; the plug-in's own
engine never did, so a silent instance cost as much as a playing one (about 1.1% of real time natively, 20% of the
MPC Live's core). It now sleeps the same way, on the path where each voice has its own drive, once it has been
silent for that many host blocks with nothing that could wake it: no key held or sustained, the arpeggiator off and
stopped, no preset change waiting, and no signal at the input. Any parameter change wakes it too. While it sleeps its
free-running parts (oscillator phases, LFOs) stand still, as the extra engines' already did; the next note starts
them from where they stopped, which is as arbitrary as the instrument's own phases at a key.


## 71. Aftertouch (2026-12-08)

GLOBAL's Aftertouch, after Headroom, Off/On, default On: Off reads pressure as 0 where the modulation takes it (the `pressure` source of the eight slots), so neither channel nor polyphonic pressure moves the sound. Added because the MPC's pads send pressure as soon as they are touched, so a sound with pressure in it jumps straight there (CT 2026-12-08). A plug-in setting, not part of the sound; appended so no saved id moves.

## 72. The panel's tap (2026-12-12)

The instrument has no effects, so one tap serves: the output as it leaves the plug-in, every voice and the shared
drive included. The panel draws the oscilloscope and the left and right meters from it, with no separate voices
meter (SynthLib synthlibTap.c and meterView.c notes). Every note on and off goes through `note_heard()`, so the
scope knows the lowest key held.

## 73. The host's transport (2026-12-16)
The descriptor asks for it (`wantsTransport`). Without that an Audio Unit installs no host callbacks and is given no
tempo and no song position at all, so everything synced to the host ran at the 120 default there; a VST3 host fills
in its process context either way, so the VST3 was right all along. Host tempo is required (owner, 2026-12-16).

## 74. Dial values in their units (2026-12-16)
`vy_param_units()` gives a dial's value in its unit, from the engine's own laws and never a copy of them: the
semitones as set; Detune in cents (§9, `DETUNE_PITCH_PER_STEP` 1/256-semitone units a step from 64); Unison Detune in
cents between neighbouring copies (§21); Cutoff in hertz (`vy_filter_oscillation_hz()`, where the filter self-oscillates);
the envelope times from `vy_env_attack_seconds()` (to -1 dB) and `vy_env_decay_seconds()` (to -40 dB, release the
same); Filter Env Sustain as a percentage of the envelope, Amp Env Sustain and Volume in decibels through the VCA curve
(§15) against its level at full; Master in decibels as its square (§19); the LFO speeds from `vy_lfo_hz()`; LFO 2's
Delay as its 2 x Delay^2 ms wait (§14); Bend in semitones; Master Tune in hertz.

The same function serves the host's parameter text (through `vy_param_text()`) and the panel (`vy_draw_init()`'s
units hook), so the two cannot disagree, and the panel shows the unit while a dial is dragged too. Left as numbers,
because the law is not settled enough to name a unit: Glide Rate (`glide_pull()` is a divisor per control tick, not yet
expressed as a time), the keytracks and velocities, the drive, Resonance, the levels and the modulation amounts.

## 75. The 14-bit dials (2026-12-16)
The Voyager's Cutoff, Resonance and Wave are 14-bit, 0-16383, and so are the plug-in's: the full range of settings is
there to reach. The engine underneath still works on the inherited 0-127 scale (modulation, key tracking, the
envelope's depth). `dial14()` divides by 16383/127 and keeps the fraction, so no step is lost. The filter and the
oscillator multiply back to the instrument's own units. The other dials stay 7-bit until their laws are measured.

## 76. Osc 3's shapes
Osc 3's SQR, SAW and TRI are points on the same continuous Wave: 11776 (where the ramp's start meets its top, a
square), 6144 (the ramp) and 0 (the triangle). This is to be checked against osc 3's own captures, whose triangle is
lopsided (h2 -16 dB).

## 77. The Wave glides (2026-12-16)
Osc 1 and 2's Wave dial glides like Cutoff (§7, 15 ms), every sample, and the cycle is worked out again each time it
moves: vyVco's shape is closed-form, so this costs a few polynomials. The modulation added to it (Pulse Width 1/2 in
the inherited mod matrix) is worked out once per control tick and smoothed over 1 ms, so an LFO keeps its speed.
Before this the Wave moved once per audio block and stepped audibly (CT, 2026-12-16). The other dials are still
the inherited 128-step controls; they become continuous with the Voyager's own control set.

## 78. Filter Mode (2026-12-16)
The Voyager has two filter modes (owner): DUAL LP, a low-pass on each side with Spacing between them (design §8),
and HP/LP, a high-pass and a low-pass. The control offers those two. DUAL LP plays the measured ladder (both sides
the same until the stereo pair is built). HP/LP plays the same ladder with the measured high-pass after it (vyFilter
notes §9), Spacing on its own control.

## 79. The Voyager's controls (2026-12-16)
*Corrected by §116: the shapings' gains, the bus into pitch (47.8 semitones) and the LFO square (0 to +1.32, not -1 to
+1).*
From the fields of the Voyager's preset dump, as SynthPatchLibEdit's `layouts/voyager.txt` gives them, so a preset
carries them (vyVoyager notes §6); appended to the parameters, on the BUSSES page and in GLIDE.
- Two busses, Mod Wheel and Pedal: source (triangle and square of the LFO, osc 3, sample and hold, On, or the PGM
  source), shaping (filter envelope, velocity, pressure, On), amount (14-bit) times the wheel, or the pedal - CC 4,
  full when none has been sent, as the instrument is with nothing plugged in - into a destination (pitch, osc 2,
  osc 3, filter, wave, or the PGM destination). Added each control tick onto the engine's modulation targets.
  Measured on the Voyager (LFO triangle into pitch, wheel at 0 or full alike): nothing below an amount of about 737,
  then linear - 0.69, 1.51, 7.0 and about 15 semitones peak to peak at 868, 1024, 2048 and 4096 - so 43.1 semitones
  peak at full above the dead zone. Filter Env shaping at a full envelope gives 2.45 times On (BUS_FILTER_ENV_GAIN; 2.48, 2.47, 2.40 with On as source at
  amounts 1024, 1756, 4096, `busshape-2026-12-17` - the 2.18 first read from the LFO's swing was low), whatever the Filter
  Env Amount. At 8192 the Voyager stops at +47.7 semitones where this gives +53.3; at half and quarter Sustain it
  gives 0.46 and 0.31 of full where this gives 0.5 and 0.25 - neither modelled. Wave, LFO rate, resonance, pan and the levels are measured (§104);
  the filter is measured (§89). The sample and hold takes a new
  noise value as the LFO's cycle starts; the smoothed one follows it over 50 ms. Osc 3 as a source is read at the
  control rate. The touch surface sources give nothing.
- Glide: the switch and the Voyager's eight modes. Off jumps; Normal glides on every note, as the instrument does
  between separate notes (design §13); the legato modes glide only from a held note (all seven alike for now). The
  Pulse 2's glide mode is kept, hidden, for the arpeggiator's state.
- KB Mode: lower, higher or last key among those held. A key that does not change the note playing does nothing.
- Release switch: off still follows the dial, on a shorter law of its own (vyVoyager notes §10).
- LFO Sync: KB restarts the LFO at every key, Env Gate at a new gate, at the bottom of the triangle, rising; MIDI
  is not modelled.

Release off, measured across the bank (2026-12-17): fourteen presets with the switch off and the note held at
sustain fall from -6 to -26 dB in 57 ms (median; 39-93, P030 and P086 faster at 26 and 14) once the release starts,
against 210 ms in the plug-in with the old 68 ms-per-6 dB time (design §9). That gave one time for every dial
(-40 dB at 0.115 s). Read directly the same day, the switch off follows the dial after all, from about 2 ms at 0
to 89 ms at 16383: the law is in vyVoyager notes §10, and the bank's median was just where its presets' dials sit.
The filter envelope takes the same.

## 80. Glide (2026-12-16)
The Voyager glides at a constant rate in pitch: a straight line in semitones whatever the interval, an octave taking
half as long as two. Measured between notes 48, 60 and 72 at nine Rate settings (Osc 1 alone, filter open):
about 120 st/s at 8192, 60 at 10240, 29 at 12288, 13.7 at 14336 and 6.4 at 16383 - halving every 1.06 x 2048 steps,
the slope of the LFO's rate law. Fitted: 123.6 st/s x 2^(-1.06 (v - 8192) / 2048). Settings below 8192 move too fast
for the pitch tracker and follow the same law. The plug-in moves its pitch that far each control tick, carrying the
fraction, and stops on the note. Rendered at 8192, 12288 and 16383 it glides at 122.8, 28.3 and 6.5 st/s.

**It eases in (2026-12-21).** The last semitone or so is not a straight line: the rate is the law above times
tanh(distance / 0.67 semitones) (GLIDE_EASE_SEMITONES), so the pitch slides in exponentially with a time constant of
0.67 / rate - 104 ms at 16383, 50 ms at 14336, 25 ms at 12288. Fitted to the same takes (`glidelaw-2026-12-16`)
approach by approach: 0.66-0.79 semitones at 12288-16383 (0.7-1.0 at the faster Rates, where the tracker has fewer
cycles), the same width at every Rate, and the last few semitones within 0.001-0.01 of a semitone rms where the
straight line was 0.06-0.08 out. Rendered at 16383 the plug-in now fits 0.67 and 102 ms.

## 80a. The filter's key tracking glides too (2026-12-21)
The filter's KB Amount follows the glided pitch, not the key: on the owner's Voyager the key-tracking input of the
filter is fed from the keyboard voltage after the glide, a change Moog made to the analogue board, standard on later
Voyagers and fitted to earlier ones. Without it a long glide slides the oscillators while the filter's tracking
jumps to the new key. Rendered with the filter self-oscillating, KB Amount 96 and Glide Rate full, its pitch now
slides 11.6 semitones over 2 s for a 12-semitone glide, easing in as the oscillators do (§80). Not yet checked
against a take.

## 81. Pot Maps (2026-12-16)
Four routings stored in every preset: a source (a performance control or a panel dial) through a direction and an
amount (Off, 25, 50, 100%) to a destination, from the same list of 40. MOD 1 is the Pedal bus's control - the pedal
input, full with nothing there - and MOD 2 the bus source On; a map onto either, or onto the wheel or pressure, takes
its place.

The amount is a swing about the source's middle, not a gain from zero. At 25% and 50% the destination is its own dial
plus (source - 1/2) times 1/4 or 1/2, so 25% sweeps a quarter of the range centred on the dial; an inverted map
subtracts. At 100% the dial is left out: the destination is the source itself (or 1 - source inverted), across the
whole range. The result is held to the range. The maps are worked in order, a map reading a source sees what an
earlier map wrote there, and of two maps onto one destination the later wins.

Checked on Chris Lead, whose second map sends the wheel to Cutoff at 100%: on the Voyager the Cutoff dial makes no
difference once a map owns it (wheel at 64: the same level and brightness with the dial at 20 or 110), and with the
wheel down the filter is nearly shut - the plug-in now does the same. At full wheel the Voyager is brighter than the
plug-in (spectral centroid 3094 Hz against 1301), which is the cutoff's top end, not the map.

Also from Chris Lead (preset 9): Pressure into MOD 1 at 100%, so its Pedal bus vibrato comes only with aftertouch. Played on the Voyager with full channel pressure it gave 1.19 semitones peak to peak, the plug-in 1.24;
with none, both hold still. Destinations not listed in `pot_maps()` (octaves, osc 3's Wave and Ext as destinations, phones) do nothing yet;
the envelope dials are in since §108.

The key source (KEY, 7) is the note over MIDI's whole range, note / 127 (2026-12-17): played on the Voyager with KEY
mapped onto Cutoff at 100% and the filter oscillating, notes 24 to 108 every 6 read back as 0.172 to 0.839, a
straight line through 1.7 / 126.5 to within 0.005, with no end stops. Middle C is 0.47. It had been taken as notes
36 to 97, which put middle C at 0.39, and 59 of the 128 presets map KEY onto Spacing (inverted, mostly 50%), the
factory way of narrowing the spacing up the keyboard: at middle C those played Filter B about 870 steps of Spacing
too wide, so in DUAL LP the left side sounded brighter than the Voyager's (preset 18: 1.22 times the right side's
spectral centroid against the Voyager's 1.05).

## 82. Glide modes (2026-12-16)

The eight glide modes are not eight rules about notes; each switches the glide circuit in or out at every key change,
from three facts: a key is held, a second key is held, and a flag the mode keeps between changes. What it leaves set
decides whether the next pitch move glides. `glide_hook()` runs on every press, release, sustain release and
all-notes-off, and `glide_now()` is that switch AND the Glide on/off switch. Mode 0 glides always.

Played on the Voyager at Glide Rate 12288, notes 48, then 60 legato, 60 released back to 48, all released, then 72:

| Mode | Legato press | Return to the held key | New phrase |
|---|---|---|---|
| 1 | glides | glides | jumps |
| 2 | glides | jumps | jumps |
| 3 | jumps | glides | jumps |
| 4 | jumps | jumps | glides |
| 5 | jumps | glides | glides |
| 6 | glides | jumps | glides |

The plug-in gives the same table. Mode 7 (the flag toggles at each second key) is not yet checked against the Voyager.

## 83. Receive CCs (2026-12-16)

So the Voyager's own knobs, switches and Touch Surface can play the plug-in (owner, 2026-12-16). Global, in the
HARDWARE section, Off by default and saved with the instance. Every controller 0-119 that nothing else claims
(the wheel, pedals, Volume, Bank Select, Control X) is always mapped to a hidden, unsaved parameter of its own,
`kVyParamCcIn + n`; the switch only decides whether a value arriving there moves anything. Since 2026-12-16 the plumbing is SynthLib's (synthlibCcIn notes), shared with the other Alikes. Mapping them always
means a VST3 host never has to be told the mapping changed, and on an Audio Unit or VST2 the raw controller takes
the same path. A value equal to the last one changes nothing, so a host sending its values again moves nothing.

`vy_voyager_cc()` (vyVoyager notes §8) turns the controller into the parameters it moves, and each goes to the
engine and to the host as an edit, so the panel follows and the host can record it. A move from the instrument is
not an undo step.

With Link on as well, an edit made this way is sent back to the Voyager with the rest of the sound, as any edit is.
The Touch Surface sends whatever controller its MIDI CTRL NO names (EDIT 5.1), so pointing it at one of the
knobs' controllers makes it move that knob here.

## 84. The pole switches (2026-12-16)

Filter A and Filter B each take their low-pass from stage 1, 2, 3 or 4 of the ladder (vyFilter notes §10). The
plug-in has one filter for now, the one Spacing leaves at the Cutoff, and on the Voyager that is the one Filter A's
switch acts on; so Poles A sets it and Poles B waits for the stereo pair. Most presets run four poles; Chris Lead runs
both filters at two, which is most of why it was darker here than on the Voyager.

## 85. Osc 3's Wave (2026-12-16)
Osc 3 has the same continuous Wave as 1 and 2, and a preset's own value is used (Chris Lead's 1944, between the
triangle and the ramp) instead of the nearest of SQR, SAW and TRI. Shape keeps EXT and FB; for the plain shapes the
level and pulse calibration follow whichever of the three (§76) the Wave is nearest.

## 86. The cutoff sum passes the dial's top (2026-12-16)
Cutoff alone tops out at 4.7 kHz (Filter In sweeps, no keyboard or envelope), but the envelope and keyboard amounts
add after it: Chris Lead at full wheel sweeps open to about 14 kHz, which is step 149 by the same law, and at every
wheel position its corner is about 2850 (22 steps) above the dial alone, its envelope's share. The sum is clamped at
160 steps (about 22 kHz) rather than 127. Keyboard tracking itself is the engine's: full KB Amount doubles the corner
per octave and half gives 0.45 octave per octave, both about note 64.

## 87. Osc 3's Freq, KB Track and Freq Range (2026-12-16)
Measured on osc 3 alone at the mixer's output, with KB Track off:
- Freq swings 2.39 octaves either side of its middle (28.7 semitones), even in octaves, in both ranges. Osc 2's
  swings 7 semitones (checked again: 7.3).
- Freq Range LO is exactly six octaves below HI: 1' at Freq's middle is 17.41 Hz against 1115.6 Hz, and the octave
  switch still doubles (32' LO is 0.55 Hz). Preset 1's 1' LO at Freq 4980 is 9.1 Hz, the bubbling.
- KB Track off holds osc 3 at about note 61.3 (8' at Freq's middle: 139.4 Hz, against 129.4 Hz for note 60 with
  it on); with it on, osc 3 follows the key a semitone per semitone.
Both switches are read from a sound and from CCs 79 and 80. Before them, osc 3 always followed the key in its
audio range, so a sound using it as a slow modulator ran it hundreds of times too fast.

## 88. The Touch Surface (2026-12-16)
Three axes, X, Y and A, each with a destination (32: the Pot Map destinations from LFO Rate to Master Volume, then
Key Pitch), a direction, an amount (Off, 25, 50, 100%) and a MIDI controller, all read from the sound. Each axis
works as one more Pot Map after the four, with the axis as its source: at 100% it replaces its destination, below
that it swings it about the dial.
- An axis acts while the pad is touched (§107), or once it has been moved from outside the pad (its parameter or its
  controller) - a host or a controller has no touch to give. Chris Lead's X is set to Cutoff at 100%, yet on the
  Voyager its wheel still sets the cutoff and the dial is ignored, which fits: an untouched axis does nothing.
- The positions are kept across program changes, as the instrument's Touch Surface Memory Global does, and with
  the project.
- An axis's Ctrl is the controller the Voyager SENDS it on while touched; sent to the Voyager it does nothing (checked
  2026-12-17, `touchcc-2026-12-17`). With Receive CCs on, the plug-in takes it, so touching the Voyager moves the pad.
- Not yet: the destinations not yet modelled (§81).

## 89. A bus into the filter (2026-12-16)
*Corrected by §116: 49.8 steps for each unit of bus.*
Measured on a self-oscillating filter (Resonance full, nothing else moving it), the Mod Wheel bus at full wheel
with shaping On, its oscillation pitch tracked:
- LFO triangle, full amount: plus and minus 2.75 octaves about the rest (Cutoff 12288: 844 Hz at rest, 141 to
  5719 Hz); half amount gives half, in octaves. So 37.7 steps peak at full above the dead zone (§79), by the
  cutoff law's slope there, where the placeholder was 63.5 (4.9 octaves).
- Osc 3 (LO, triangle) as the source: 0.53 of the LFO's swing.
Preset 1 (Filter Bubbles) checks it: on the Voyager, untouched, it whistles at 10 to 29 kHz, ramping down at 9.1 Hz
each bubble; before this the plug-in swept 0.4 to 20 kHz.

Re-measured the same evening (2026-12-16, after §90's envelope bias was found), by zero crossings, which see the
sweep down to about 160 Hz where an FFT tracker stopped at 281: in the middle of the LFO's sweep, where nothing
clips, the cutoff moves 8.0 octaves a second against the plug-in's 6.3, so the full-amount swing is 1.28 times the
first fit, about 3.5 octaves either side; the Voyager's low point (-3.54 octaves at Cutoff 12288) agrees, and its high
point (+2.72) is short because the top of the cutoff flattens. So 48.3 steps. Osc 3 folded over its cycle against the
plug-in's: the shapes agree (triangle, saw, the saw with a notch as Wave moves on to the square, the sloped pulse,
the square), and saw and square agree in size at 0.83 of the LFO, the other way up (a saw falls slowly and jumps
back up). The triangle spans the same but sits 1.25 octaves lower, an offset that is gone by Wave 4800 (the saw at
4332 sits 0.15 octave lower).

A bus reaches the cutoff through a limit. The LFO triangle into the filter, Cutoff 10240 (1062 Hz at rest): with
shaping On, half and full amount swing 1.7 and 3.3 octaves, straight in the amount; with Filt Env shaping at full
Sustain a quarter and a half swing 1.9 and 3.6 octaves (the 2.18 measured into pitch, §79, holds here), but full
amount, which would swing 7.4, is the triangle cut flat at -4.0 and +3.45 octaves from rest. So each bus's push on
the cutoff is held to those, in steps by the bus's own 3.5 octaves to 48.3 steps. In the limited sweep the slope
is 12.3 octaves a second where twice the half amount's 10.0 was expected - something before the limit squeezes too,
not modelled. Preset 1 shows it: its bubbles fell 6 octaves below the rest here before, 3.85 on the Voyager.

## 90. The filter envelope's reach (2026-12-16)
Measured on a self-oscillating filter at Cutoff 8192, envelope held at full Sustain: Env Amount 4096, 8192, 12288
and 16383 give 46 Hz, 456 Hz, 4065 Hz and 26 kHz. So the amount is bipolar about its middle and even in octaves,
3.2 octaves per 4096 (0.1 octave per amount step of 128), and Sustain scales it straight (half gives half).
That is 1.24 cutoff steps per step at the law's middle, where 2.0 was used. The envelope's sum is still taken in
steps, so its octaves stretch slightly where the law bends; to be moved to octaves with the other modulation.
These measurements also found that every neutral-panel capture had this envelope at work (vyFilter notes §11),
so the cutoff law was 1.54 octaves low. With both, the summed cutoff's ceiling is step 135, 20 kHz.

## 91. Osc 3's level (2026-12-16)
Osc 3 and osc 1 alone on the Voyager, Level full, filter open, at C3 (130 Hz), Wave 0, 2048, 4332, 6144, 9000,
11776 and 16383. Osc 1 against its triangle: 0, +0.6, +1.0, +0.2, +3.5, +3.6, -4.1 dB - the oscillator's own laws
(vyVco notes §2) give 0, +0.6, +1.0, +0.6, +3.9, +3.7, -4.9. Osc 3 is its own: 0, +0.1, -0.1, 0, +5.2, +6.0, 0 dB,
and its triangle 2.5 dB under osc 1's. Osc 3 took the Pulse 2's per-shape gains on top of the oscillator's laws
(a pulse at 0.525, its own saw and triangle pitch gains, stepping where the nearest shape changed), which made its
square 2.4 dB too quiet against its triangle and its triangle 2.4 dB over osc 1's. On a Voyager wave it now takes
osc 1's saw gain and a trim by Wave, dB against the oscillator's laws at those seven Waves: -4.9, -5.4, -6.0, -5.1,
-3.2, -2.5, +0.3, straight between. The shapes match within 0.3 dB after it.

**Replaced 2026-12-27.** Osc 3 has its own shape (vyVco notes §8) and one gain, OSC3_VOYAGER_GAIN; the trim by Wave is gone.

## 92. Self-oscillation against the oscillators (2026-12-16)
On the Voyager, oscillators off and Resonance full, the self-oscillation sits 1.0-1.3 dB over osc 1's triangle at
full Level (both on the same take set, so the rig's gain is out of it), from 84 Hz to 2.4 kHz, 0.6 at 5.4 kHz;
Resonance 14336 gives 2.0 dB less, and 12288 does not oscillate. The plug-in gave 9.8 dB at every cutoff. Referred
to the filter's own units (vyFilter notes §4: 1.0 is a full-scale sine into EXT IN at External 8192), by the
morning's EXT IN sweep on the same rig: the Voyager's oscillation is a 0.377 peak and osc 1's full triangle reaches
the filter at about 0.40, where the filter code oscillates at 0.26 and the plug-in fed osc 1 in at 0.10, the Pulse 2's
0.3 into the filter with the output gain after making up the rest. More feedback does not close the filter's own
3.2 dB (0.377 would take a k near 8, and spoil 14336 against full), so the balance is matched instead: the
oscillators go in 8.5 dB hotter (OSC_INTO_FILTER 0.80) and the filter's output comes down by as much
(FILTER_OUT_TRIM), so a patch of oscillators plays as before (Chris Lead within 0.5 dB and 1% in centroid) while
preset 1 drops 8.7 dB and stops clipping. The slew before the filter (§40) is scaled with it, and osc 3's feedback
routing keeps its loop gain, since it leaves after the trim and comes back through the gain. Now within 0.4-1.1 dB
of the Voyager at every cutoff, and 0.1 dB at Resonance 14336.
With the filter's two drives (vyFilter notes §4, the same night) the oscillation grew to 0.365, and the balance
moved to OSC_INTO_FILTER 1.17 and FILTER_OUT_TRIM 0.256: +1.4 dB at every cutoff, presets within 0.1 dB.
Checked the same evening with a -12 dBFS sine into EXT IN (External 8192, filter open) on the same take set:
the oscillation reads 0.404 peak and osc 1's triangle 0.385, against 0.377 and 0.40 by the morning's sweep.
Superseded by §96: the comparison above ran at the 1-pole tap (preset 1 leaves Filter B there), not at 4 poles.

## 93. DUAL LP's two filters, and the Output choice (2026-12-16)
The Voyager has two complete ladders. In DUAL LP the right output is Filter A at the Cutoff and the left output - the
one the instrument labels mono - is Filter B, whose corner is A's times 2^(0.812 (Spacing - 8192) / 2048): measured
46, 135, 439, 1351 and 4155 Hz at Spacing 0, 4096, 8192, 12288, 16383 (Cutoff 8192, Resonance 12288) while the right
side stayed at 439. Poles B sets B's tap, Poles A A's; one Resonance drives both. HP/LP sends the one (A) filter to both
outputs. `filterB` runs with its own drive, coupling and decimator history only while both sides play; when they
start it takes over the one filter's state, so turning to STEREO does not click. Pan still weighs the two sides'
VCAs (§53).

Since 2026-12-17 Spacing is added to Filter B's cutoff, 0.676 of a Cutoff step per step from 8192, ahead of the one
cutoff law and under the same ceiling as the rest of the sum (§98), not a ratio of frequencies. Both filters
oscillating, Cutoff 2048, 6144, 10240 and 14336 by Spacing 0 to 16383: B is within 0.06 octave of the Voyager's from
Cutoff 6144 up, except at the bottom (18 Hz against 22) and the very top (25.3 kHz against 27.0); the ratio was up to
1 octave high there. At Cutoff 2048 both sides are off, by the cutoff law. The preset bank scores the same either way.

Output (appended, the plug-in's own): STEREO plays both sides; LEFT or RIGHT runs one filter - B's or A's corner and
poles - into both channels, for a mono bass part where the two sides' small differences would smear it. The side's own
level goes to both channels too, so a sound that pans swells there, as one cable from the instrument would give. A host with one
output channel gets the left side, as a single cable from the instrument would. Checked: the plug-in's resonant
peaks with noise through each side follow Spacing at 2.99 and 9.2 times the right side at 12288 and 16383 (the Voyager
3.08 and 9.5); LEFT and RIGHT each give one peak on both channels; HP/LP gives the right side's on both.

## 94. The oscillator level law, measured on the Voyager (2026-12-16)
Each oscillator alone at Mixer Out (Waves 0, 6144, 11776, 16383, note 48, Level 2048-16383): the level is linear in
Level above a dead zone of 570 steps (4.42 on the 0-127 dial), the same for all three oscillators - steps of +7.5,
+6.8, +3.7 and +2.6 dB from 2048 to 16383, matched to 0.05 dB. The harmonics do not change with Level at all, on any
oscillator or wave (2nd and 3rd constant to 1 dB from Level 2048 to full), so the mix adds no distortion of its own:
OSC_EVEN (§44, the Pulse 2's) is 0, and §36's law and §63's squeeze are replaced - the squeeze is a constant -0.8 dB,
its old value at full Level, so every oscillator's full level (§91, §92) is where it was. The plug-in now steps +7.5,
+6.6, +3.6 and +2.3 dB; Chris Lead and Filter Bubbles render within 0.2 dB of before.

## 95. The External channel (2026-12-16)
The Voyager's mixer has a sixth input, EXTERNAL: EXT IN at its own Level and On switch, ahead of the filter like the
oscillators. Measured at Mixer Out with sweeps into EXT IN, small-signal gain at 1 kHz: -30.0, -20.8, -16.2, -12.7,
-9.2, -4.9 and +2.2 dB at External 2048 to 14336, and about +13.8 at 16383 (inferred from the -36 dBFS take); 0 is
off. The plug-in takes it from the side-chain, in the filter's units (vyFilter notes §4: 1.0 is a full-scale sine at
External 8192), through `kExternalDb` interpolated in Level, then a clip `z / (1 + |z|^n)^(1/n)` with the knee at 1.0
and n = 11.57, which fits the Voyager's to 0.06 dB. The response is flat (-1.7 dB at 25 Hz, -0.5 at 15 kHz), so no
filter. The side-chain comes up to the oversampled rate through the decimator's own low-pass, polyphase
(`ext_upsampled()`), since linear interpolation cost 1.5 dB at 11 kHz and 3.3 at 16 kHz at a 48 kHz host. Checked
at Cutoff 16383: the plug-in's open filter, through EXT IN, within 0.4 dB of the Voyager's from 4 to 18 kHz at 48 kHz
and 96 kHz. A preset's External Level and On come from the dump; CC 14 is the Level and CC 81 the switch. Osc 3's
EXT shape (§65) is a separate path and unchanged.

## 96. Self-oscillation at each pole tap, and the oscillators into the filter (2026-12-16)
Measured on the Voyager with the cable in J3 (so FILTER IN, not the mixer, feeds the filter), Resonance full,
against the morning's triangle on the same rig (the 4-pole takes repeat the morning's to 0.0 dB): the oscillation
over osc 1's full triangle is +1.3, +4.2, +7.0 and +9.5 dB at 4, 3, 2 and 1 pole at Cutoff 8192, the taps standing
apart by the same at every Cutoff, and the whole falling at the top by about a pole at 16 kHz would (-0.4, -0.7,
-1.1, -1.9 dB at 3.6, 5.4, 7.8, 11.1 kHz). The open filter at Cutoff 16383 has no such loss (-11.5 dB at 11 kHz,
four poles at their corner), so it belongs to the oscillation, and is not modelled yet. §92 had matched +1.3 at
the 1-pole tap: at 4 poles the plug-in was 8 dB low. The triangle's size at the filter is measured directly now:
Mixer Out with the cable in, against EXT IN's gain there (§95), puts its peak at 0.384 units. OSC_INTO_FILTER is
that, and FILTER_OUT_TRIM 0.781 keeps their product at 0.3, so a patch of oscillators plays as before and the
oscillation comes up 9.7 dB. Every tap within 0.2 dB of the Voyager at Cutoff 8192 and 12288.

## 97. The noise (2026-12-16)
The Voyager's noise, alone at Mixer Out, Levels 2048 to 16383: its colour does not change with Level, falling a
steady 4.8 dB per octave from 500 Hz to 16 kHz, flat at 125-250 Hz and cut below about 60 Hz; fitted by a high-pass
at 107.4 Hz and three pole-zero sections (pole 107.4 / zero 258.4, pole 434.1 / zero 5151.4, pole 9393.5), within
0.3 dB rms in third octaves from 25 Hz to 20 kHz, 0.8 at worst. It takes the oscillators' Level law (§94): -20.1,
-12.7, -6.1 and -2.3 dB at 2048 to 12288 against full, where that law gives -20.6, -13.0, -6.3 and -2.6. At full it
is 1.6 dB under the full triangle in rms (to 20 kHz). The Pulse 2's colour (§34) and its trims and darkening (§64)
are gone; NOISE_LEVEL sets the size: every Level within 0.1 dB of the Voyager against the triangle. The plug-in's
noise had been nearly white to 1.6 kHz.

## 98. The cutoff's modulation under the new law (2026-12-16)
Each modulation amount was measured in octaves and turned into cutoff steps through the old law's slope, so with
vyFilter notes §11b they are converted again. The Voyager adds its control voltages before one converter: the
envelope at full from Cutoff 8192 reaches 26 kHz, short of the 38 kHz its 3.2 octaves per 4096 would give, by the
same flattening the dial shows at its top. So the sum stays in steps, through the law. The filter envelope's factor
is fitted to §90's points under the new law: 1.343, 1.357 and 1.348 from 46 Hz, 4065 Hz and 26 kHz, so 1.349; the
plug-in gives 47, 4108 and 26528 Hz. The sum's ceiling moves to 149, where the filter oscillates at 26.8 kHz; the
Voyager tops out at 28 kHz in preset 1. The buses' push (§89), its floor and its top go to 50.0, -58.8 and 50.6, each
by its octaves under the new law against the old. Keyboard tracking: full KB Amount (96 on the panel) was 0.93
octave per octave against the old slope's 0.97; KEYTRACK_STEPS_PER_NOTE makes it 1.00, as measured (§86), and half
gives 0.50 (Voyager 0.45). The noise peaks of §93 were compared with a noise source and a sweep at different
levels: like for like (a sweep at 0.25 units), Resonance 12288 peaks at 426 Hz on both, and the Spacing side at 46,
1360 and 4080 Hz on both at Spacing 0, 12288 and 16383 (4096: within one analysis bin).
Preset 1 (Filter Bubbles) is still wrong, and loud (+0.6 dBFS peak): on the Voyager each bubble glides from 28 kHz to
9.8 kHz in about 40 ms and then falls silent for 20-30 ms; the plug-in holds the ceiling for 60 ms, drops straight to
6.8 kHz and never goes quiet. Its modulation path is the next to measure.

## 99. Volume is a stage of its own (2026-12-17)
On the Voyager the Volume knob is not the envelope's VCA: the level goes as the square of the dial, while the
envelope goes through a near-linear VCA (vyEnv notes §7). Read off the preset A/B, 90 of the bank's presets each
played at C4 on the Voyager and rendered: against the presets at Volume above 120, the Voyager was 2.9 dB quieter
than the plug-in's old shared curve at Volume 95 (22 presets), 5.3 dB at 73, about 9.5 at 52-60 and 14 at 41-47 -
an exponent of 2.0-2.4 on dial/127, 2.0 where the presets are most. Volume (with velocity's share, §15a) now
multiplies the envelope's gain as (volume/127)^2 (VOLUME_LAW_POWER), and §15's single curve is gone. To measure
directly: a steady tone at Volume 0-16383 in steps.

With the square law alone the eight presets below Volume 60 were still 3 dB loud (median; 2026-12-17). The dial
reads from an offset of 0.07 of its travel, (x - 0.07) / 0.93 squared: then the bank sits within a dB of the
Voyager at every Volume (-0.6 below 60, +0.7 from 60 to 90, +0.85 at 95, against presets above 120). Volume 0
is silent, as P090 (Volume 0.4) is on the Voyager.

## 100. The bus's On, and an envelope as its source (2026-12-17)
*Corrected by §116: On is 1.70 times the triangle's peak; the 1.87 had part of the shaping's gain in it.*
Measured on the Voyager (`buson/`): Pedal bus, source On, shaping On, into pitch, Osc 1 at 128.5 Hz - 6.55, 16.76
and 36.4 semitones at amounts 2048, 4096 and 8192, the same dead zone (about 735) and 0.0049 semitones a step
above it. That is 1.87 times the LFO triangle's peak for the same amount (BUS_ON_LEVEL), nearly its full swing:
On is a full positive voltage where the triangle swings half of it either way. The amplifier envelope as the PGM
source at full sustain gave 16.72 - exactly On - so the envelopes as sources take the same scale; the filter
envelope is taken to be the same circuit. Below full the bus reads an envelope through a curve of its own: Sustain
2048, 4096, 8192, 12288 gave 0.172, 0.357, 0.663, 0.874 of On, 1 - (1 - E)^1.55 (BUS_ENV_CURVE), where the
envelope itself is linear in Sustain (vyEnv notes §7). A Pot Map onto MOD 2 stands in for On on the same scale. Found by the
preset A/B: Space Whistle (P107, On through Filter Env shaping into pitch at 1756) played an octave higher on the
Voyager than the plug-in's +5.8 semitones; with Filter Env shaping at 2.45 it plays +12.6 against the Voyager's +12.4.

## 101. 1-2 Sync and 3-1 FM (2026-12-17)
The Voyager's two oscillator switches, appended as parameters and read from a preset (vyVoyager notes §1) and from
controllers 77 and 78. 29 of the bank's 128 presets have 1-2 Sync on and 7 have FM; before this they played as if
both were off. **1-2 Sync:** each wrap of osc 1 restarts osc 2, placed where it would be since the edge (osc 1's
phase past the wrap times the ratio of their rates) - plain hard sync, not the Pulse 2's hold-until-the-master
(§22, which stays for its own OSC3 SYNC). The restart is band-limited since 2026-12-22
(vyVco notes §7), and both switches are on the OSC page (SYNC / FM). Space Whistle (P107) went from two
unrelated tones to one at 984 Hz, against the Voyager's 1069. **3-1 FM** comes from
the same voltage osc 3 gives the busses (§115), not from its centred signal. Measured again 2026-12-27 with osc 3's own shape
(vyVco notes §8), osc 1's rate, in its own, is 0.8112 - 1.0604 v - 0.1532 v^2 - 0.3305 v^3 (`fm_rate`), read with osc 3 in its
low range. **In its normal range the FM is AC coupled**: osc 1 keeps its own rate on average, whatever osc 3's Wave, so the rate
is 1 + f - mean(f), held at zero, f going no lower than -0.19 (FM_FLOOR; a rate of its own). The coupling settles in 0.16 s
(FM_COUPLING_SECONDS), seen as osc 1's pitch sliding after each change of Wave: 0.48, 0.26, 0.12, 0.06 of its rate off at 0.2,
0.3, 0.45 and 0.6 s. In the low range the voltage goes straight in. Fourteen takes (six Waves at 16 and 64 Hz, and osc 1 of
presets 59 and 128) agree 0.94 to 0.996 on the waveform, 0.984 on average, with the one law; without the coupling 0.62, and with
the law before it (0.96 - 1.18 v + 0.08 v^2) 0.49. A new voice starts with the mean of the cycle it finds (`fm_mean`).
A one-pole low-pass on that voltage was tried (2026-12-21) at 50, 106, 200 and 400 Hz: presets 59 (osc 1 alone, as
it is and with the filter open) and 128 each score worse the lower the corner (P059 osc 1 0.74 with none, 0.56 at 50 Hz;
P128 0.91 against 0.82), so osc 1 follows osc 3's voltage unfiltered.

## 102. The VCA overshoots a fast rise (2026-12-17)
At a fast attack the Voyager's gain goes past its level and comes back: 1.17 of the held level at 4-6 ms after the
key, 1.10 at 10 ms, 1.05 at 20 ms, 1.01 by 60 ms (`thump-2026-12-17/g-*`: osc 1 at full level, the filter open,
the gain read as the RMS over one cycle). It is the same at Decay 0, 4096 and 12288, so it is not the envelope's
decay; it is smaller for a slower rise (1.09 at Attack 4096) and gone at 8192; a release shows nothing like it.
Modelled as a kick: each sample the smoothed gain rises, VCA_KICK (0.276) times the rise is added to a term that
falls away with a time constant of 7.6 ms, and the audio sees gain plus kick. Fitted to seven attacks (fast and
slow, Sustain 0/8192/16383, three Decays): the mean error of the gain over the first 250 ms goes from 0.033 to 0.020
of full. The slow part of the return (+2-3% from 20 to 60 ms) is not in it.

## 103. The Voyager's thump (2026-12-17)
With every source off the Voyager's output still moves at each note-on and note-off (`thump-2026-12-17/`, a silent
panel, held 2.5 s; Sustain, Attack, Release, Volume and the Release switch varied one at a time, three repeats
agreeing within 2%). At note-on it steps down to -0.0146 (the plug-in's output units) within 2 ms, comes back
through zero at about 50 ms and peaks at +0.002 around 110 ms; at note-off it does the same the other way. A slow
attack turns the step into a shallow dip for as long as the ramp lasts; the note-off step follows the release's
speed and the level it starts from (0.43 and 0.19 of full at Sustain 8192 and 4096); Volume scales it linearly
(0.20 at 8192, none at 0). So it is the VCA's control leaking into the output.

Once the release (vyVoyager notes §10) and the overshoot (§102) were the Voyager's, one linear response from the
VCA's gain to the thump explained every take to within the hiss left after a 300 Hz low-pass. Its step response is
-A e^(-t/T) + C t e^(-t/T): the leak through a high-pass, plus some of that low-passed, both of time constant
T = 56 ms (2.8 Hz). The gain goes in as Volume's part times the envelope's to the power 1.25. The plug-in's
THUMP_LEAK and THUMP_LOWPASS are A and C x T at its own output level. Rendered from the same panels, the plug-in's
thump is within 2-9% (RMS of the difference over 0.6 s from each edge) of the Voyager's in every take.

The takes came through the Fireface's inputs, whose own high-pass sits near 2.5 Hz; one of the two couplings this
fit holds may be the interface's. A Voyager played through an audio interface shows the same. The left output's
thump is 0.79 of the right's, but ordinary audio comes in at 0.91 left to right through the same rig, so the plug-in
puts the thump equally on both sides. Thump is On by default, as in Pulse2Alike.

## 104. Where the busses take each destination (2026-12-17)
*Corrected by §116, which also settles the Wave question below: the On source and the others stand in one ratio once
each shaping has its own gain.*
Measured on the Voyager with the Pedal bus's source On, shaping On and nothing in the pedal input (`busdest-2026-12-17`,
`spacing-2026-12-17`), the amount at 0, 1024, 2048, 4096, 8192 and 16383; each read the same way off the plug-in's
render of the same panel. Below, x is the bus in On's units: (amount - 737) / 16383 at full On.
- Wave: all three oscillators move, osc 3 as far as 1 and 2 - the plug-in had left osc 3 alone. With the On source
  the Voyager moves Wave about 21000 steps for each x (1790, 3970, 9980 from Wave 0 at 2048, 4096, 8192; +1790 and
  +4610 from 8192), read by matching the harmonics against the plug-in's own Wave; that is 87 dial units for each unit
  of bus. The bank's two Wave-bus sounds, though, an LFO source and an osc 3 source, are each closer at the old 63.5
  (BUS_WAVE_UNITS), so the On source and the others do not stand in the plug-in's ratio for this destination; which
  one is off is not settled, and 63.5 stays. Whether the Voyager's Wave stops short of the top is not settled either:
  above Wave 10000 the harmonics match two Waves equally well, so the plug-in has no ceiling.
- LFO Rate: 60.1 dial units for each unit of bus (BUS_LFO_UNITS), and the bus takes it no further than about
  27 Hz (BUS_LFO_TOP, 113.3 on the dial) - 1.97, 3.80, 13.3 and 26.9 Hz from 1.28 at amounts 2048-16383, the
  plug-in now 1.95, 3.75, 14.0 and 27.6. The dial's own law agrees within 6% from 4096 to 12288.
- Resonance: full amount reaches about 7400 of 16383, BUS_RESO_UNITS 32.1 - half the guess, which had taken the
  filter into oscillation (+37.9 dB of peak against the Voyager's +10.9). Now within 1.4 dB at every amount.
- Pan: not the Pulse 2's pan. The bus turns the two outputs apart, positive towards the left: the side it turns to
  rises up to 5.08 dB, tanh(x / 0.357), and the other falls up to 14.08 dB, tanh(x / 0.687) - within 0.7 dB of the
  Voyager at every amount (L-R +1.5, +5.2, +12.4, +16.5 dB at 2048-16383). The plug-in had turned it the other way,
  -9 dB at full.
- Osc 1, 2, 3 and Noise levels: the bus scales the dial, it does not add to it - with the dial at 0 nothing sounds at
  any amount; at 8192 the level rises 1.6, 3.1, 4.1 and 4.1 dB, a factor of 1 + 0.577 tanh(x / 0.232) on the dial
  (BUS_LEVEL_GAIN, BUS_LEVEL_KNEE), within 0.1 dB. Noise the same (+4.2 at full).
- Spacing: the plug-in's law and the bus into it agree with the Voyager within 65 cents (the filters' whistles on the
  two outputs, Spacing 0 to 16383 and amounts to 8192); at full amount the Voyager goes 280 cents past the dial's top,
  which the plug-in does not.

## 105. What a held note on the Voyager varies by, and what it does not (2026-12-17)
Ten notes each of osc 1 alone, osc 1 and osc 2 at one setting, and the filter whistling, over three minutes with no
LFO, sample and hold or noise in the sound (`drift-2026-12-17`): osc 1 lands within 0.11 cent rms of the same pitch
from note to note and moves 0.5 cent rms within a note, spread over 8-100 Hz as the rig's hiss would; the whistle
holds 459.4 Hz to 0.1 cent. Osc 2 at its centre sits a steady 6.5 cents from osc 1 - a 0.96 Hz beat at 257 Hz in
every take - and where that beat is when the key goes down changes from note to note, as the oscillators run free.
The plug-in's oscillators run free from a random start, the same. So on this instrument, warmed up, what changes
between takes of one sound is deliberate modulation (the sample and hold, noise as a source, a free LFO) and the
oscillators' phases, not a wandering pitch.

## 106. The Touch Gate and the envelope gate sources, untouched (2026-12-17)
With the pad untouched the Touch Gate leaves its switch as the sound stores it at either polarity (Noise, Osc 2 and
the Release switch each tried on and off, `touchgate-2026-12-17`), so the plug-in ignoring it is right until the pad
is touched. The envelope gate sources (F.Env Gate / V.Env Gate in the dump) gave identical notes from the keyboard at
all seven values, and S&H Gate at a fast LFO did not retrigger the envelope. They are read but change nothing here.

## 107. The Touch Gate, and what a touch leaves behind (2026-12-17)
The pad is touched while it is held on the TOUCH page, while Touch Gate is on (a parameter, so a host can automate
it), or while the Voyager sends 127 on the sound's Touch Gate controller (0 for a release; Inverted polarity reads it
the other way round). A touch:
- lets the three axes act (§88): at 100% an axis sets its destination about the middle of its range, below that it
  swings it about the dial;
- turns over the switch the sound names (TS Gate Ctrl): Glide, Release, 1-2 Sync, 3-1 FM, Osc 3 KB, Osc 3 Freq,
  Filter Mode, or a mixer channel (EXT, Osc 1-3, Noise). A mixer channel turned on plays at its own level, read from
  the sound whatever its switch (Touch Gate Mixer Level). Everything reads the turned-over value through plain(), so
  no code path can miss it;
- restarts the LFO if TS Gate LFO Restart is on.
On release the destinations go back to their dials, unless Touch Memory is on, when they keep the touched values; T.S. X
and Y as a bus's PGM source (-1 to 1) go back to the middle, unless Touch Memory Mod Bus is on.
Checked against the Voyager untouched (§106) and with controllers alone (above), not yet by touching the pad: the
touched behaviour is still to be compared with captures. Not modelled: ENV GATE as the switch turned over (the
envelopes gated with no key), and Touch Gate as an envelope's gate source.

## 108. Where a map or a touch starts from, and the envelope dials (2026-12-17)
A map or a touch axis below 100% moves its destination from where that dial stands (§81). Some destinations had no
dial to start from, so a touch at 100% added the whole position instead of replacing the knob: osc 1's and osc 2's
Wave, osc 3's Wave, Ext, and the Frequency knobs of osc 2 and osc 3. Preset 1 (Filter Bubbles), touched at Y = 500,
bubbled every 515 ms where the same Frequency set by its knob bubbles every 270 ms, as on the Voyager.

The Waves and Ext now start from their dials. A Frequency knob's place is worked out from the pitch the oscillator
has and its Octave switch: the half-way point is the switch's own pitch, and the ends are 7 semitones either side for
osc 2 and half of osc 3's sweep. The plug-in keeps an oscillator's pitch as semitones and detune, so the switches of
osc 2 and osc 3 are kept beside them as two parameters of their own, appended (Osc 2 Octave, Osc 3 Octave). They come
from a preset's dump and go back into one, and they follow the octave controllers (vyVoyager notes §13). A pitch that
Frequency cannot reach from the switch falls back to the nearest switch. Preset 1 touched at Y = 500 now bubbles every
270 ms, as by the knob.

The eight envelope dials (attack, decay, sustain and release of both) are now destinations. A map or an axis pushes
the dial itself, before its time law, the same way as the other dials. Checked across the bank: preset 60 (Key into
Amp Decay, 25%, inverted) decays a little slower than before, and the Voyager decays faster than either. Preset 118's
attack score moves with its velocity map although the sound barely changes (largest sample difference 0.004), so
that score is sensitive near the onset.

## 109. Filt Env shaping goes only so far (2026-12-17)
*The limit now applies to every shaping (§116).*
At full amount, Filt Env shaping does not give 2.45 times On (§79). §89 had already seen this: the LFO into the
filter at full amount, limited, swept 12.3 octaves a second where twice the half amount's 10.0 was expected. Preset 1
shows it plainly. With osc 3 (Wave 4332) on the Pedal bus at full amount, shaped by a filter envelope held at
Sustain 124, the Voyager's cutoff jumps up and then falls about 48 octaves a second, with no flat top. Its peak is
3.25 octaves above the rest. The plug-in fell at 74 and held its +3.45-octave ceiling for 85 ms of each 270 ms
bubble, and that was the whistle.

The gain the shaping gives is a squeeze of the envelope times the amount, in On's units: 1.6 tanh(2.45 x / 1.6). That
gives 0.59, 1.03 and 1.46 at a quarter, half and full, against 0.54, 1.03 and 1.27 to 1.59 measured (§89's three
points and preset 1). The squeeze is on the gain, not on the bus's output. A limit on the output would leave the
slope through the middle of a sweep unchanged, and the measured slope is what shrinks.

Preset 1 now falls 40-45 octaves a second, with the top held about 20 ms. The peak is still about 0.2 octave higher
than the Voyager's, so the plug-in's osc 3 still reaches the ceiling where the Voyager's stays under it. Osc 3's own
waveform differs too. Captured at Mixer Out, the Voyager's Wave 4332 has a fast edge that takes 24-29% of the cycle,
from 91 Hz to 1.1 kHz, where the plug-in's takes 13-15%. At 6144 the Voyager's takes 28%, the plug-in's 8%. So osc 3's
Wave law is not osc 1's, which is what vyVco notes §2 measured. Scored against the 128 captured presets, the mean difference
goes from 5.40 to 5.32: 9 presets better, 5 worse. Preset 1 goes from 12.5 to 10.8.

## 110. Osc 3's Freq range follows KB Track (2026-12-17)
§87 measured osc 3's Freq with KB Track off: 28.7 semitones either side of its middle. With KB Track on it is
7.26, the same as osc 2's (§113; first taken as 7.42 from frequencies measured against the wrong tuning). The six octave switch positions read back within 0.2 semitone for
osc 1 and osc 3 alike. The plug-in had read every sound with KB Track on through the wider range, so a Freq away from
its middle was too far off; a test sound at Semitone 0 came out 18 semitones from the Voyager. A sound is now read
and written, and its controllers sent and taken, with the range its KB Track gives. Turning KB Track over keeps the
knob where it is, so the pitch moves, and a KB Track controller now sets the pitch too (vyVoyager notes §13). The
Pot Maps' and touch's Freq swing follows it. Now within 0.25 semitone at all five points. Scored against the 128
captured presets the mean difference goes from 5.32 to 4.97, 31 better and 9 worse (P022 14.3 -> 4.2, P104 8.8 ->
1.9, P126 11.8 -> 6.4).

Osc 3's wave itself was compared at the same time, through the main outputs with the filter open, every 1024 of
Wave at 360 Hz: the folded cycles agree within 0.02-0.19 of full scale (rms), closest above 8192. The Mixer Out
captures (§109) that seemed to show a slower edge were taken through another path.

## 111. Osc 3 as a bus source (2026-12-17)
On a bus, osc 3 is a voltage between fixed levels, the other way up from its sound and not centred: a narrow pulse
swings as far as a square. Read through osc 2's pitch, osc 3 at about 2 Hz, at twelve Waves, and folded over its
cycle. Each Wave has a level at the trough, one where the ramp ends and one on the flat top (`kOsc3Bus`, straight lines
between the Waves). The ramp between the first two is bowed, l (1 - l) (b0 + b1 l) for l from 0 to 1 along it: strong
for a triangle, gone by Wave 12288. The fit is within 0.005 of a unit at every Wave. With the Wave pushed below 0 the voltage goes on falling, to
-1.91.

It was first taken from seven cutoff readings as a size and an offset for each Wave on the audio's own shape, which
missed the bow and put the triangle's peak 0.2 low. In pitch that was 5 to 7 semitones in the middle of the sweep.
Preset 1 now glides down and falls silent in each bubble as the Voyager does. It stops at 6.8 kHz against 9.8.

**Replaced 2026-12-27**: the voltage and the sound are one shape, vyVco notes §8 (`vy_vco_volts`).

## 112. Preset 6's release (2026-12-17)
The amp envelope's release was measured at the bottom of its dial with Release on (osc 1 saw into an open filter,
dials 0 to 45): the first 20 dB fall in 4-5 ms on both at dials 0-14, and at 20, 30 and 45 within 1.3x; the
Voyager's tail from -20 to -40 dB is about 10 ms longer. Preset 6 plays a 32 Hz bass. After its note-off the Voyager's
capture keeps a leftover of a seventh of the peak, signed by where in the cycle the note stopped, and settling over
about 40 ms. The plug-in's settles in under 10 ms. A first-order high-pass of about 6 Hz on the plug-in's output
gives the same leftover (difference 0.01 of the peak against 0.03-0.04). The interface's inputs are AC-coupled
(§43), so the difference is the recording, not the instrument. A narrow pulse into the open filter gives no DC step
at the attack or the release on the Voyager, which supports §37 (the mix reaches the filter AC-coupled) with the full
internal path.

## 113. Osc 2 and osc 3's Freq knobs (2026-12-17)
Preset 13 (Orgone Box) beat three or four times a second in the plug-in and about one and a half times on the
Voyager. Its beat is osc 3 a fifth above osc 1, two of osc 3's cycles against three of osc 1's, so 8 cents on osc 3
doubled it. Each oscillator alone, the plug-in's osc 2 was 8 cents flat and its osc 3 8 cents sharp.

Measured on each oscillator alone (Wave 0, note 60, octave switch one above the middle, the filter open), Freq at
every 2048 from 0 to 16383, against the tuning the notes were played in:
- osc 2: -7.189 to +7.337 semitones from the note, a straight line within 1.1 cents: 7.265 either side of a middle
  7.3 cents sharp;
- osc 3, KB Track on: -7.163 to +7.355, 7.26 either side of a middle 9.0 cents sharp. Osc 3 at the middle position
  of the octave switch, note 48, gave the same within a cent at Freq 0, 4096, 12288 and 16383, and every octave
  switch position at Freq's middle is 6-10 cents sharp;
- osc 1 in the same session: 1.7 cents sharp.
So both knobs swing 7.26 semitones either side (osc 2 had been taken as 7.0, osc 3 as 7.42), and their middle sits
6.5 cents above osc 1 (FREQ_MIDDLE_SEMITONES). The plug-in keeps osc 1 exact, so the middle is taken relative to
it. With KB Track off osc 3 keeps §87's 28.7 and the same middle, not measured there. Preset 13's three oscillators
now each come within 1.2 cents of the Voyager's, and its beats agree: 1.49 Hz against 1.51 Hz, and 0.98 against
1.01 Hz between osc 1 and osc 2. The Pot Maps' and touch's Freq swing follow.

## 114. What a sound carries (2026-12-17)
A sound chosen on the panel (Prev, Next, the preset list, Revert), a file loaded and Init set the parameters
`sound_param()` names; a program change set its own list. The panel's list stopped at the controller block and
every parameter added after it was left out: both filters' poles, osc 3's Wave, KB Track and Freq Range, Ext's
level, 1-2 Sync, 3-1 FM, the touch assignments and Touch Gate settings, and the two octave switches. Each kept the
sound before's value. Preset 3 chosen after preset 1 kept preset 1's Touch Gate Switch (NOISE), so a touch turned
off preset 3's only source and it went silent; a program change, and every render here, loaded it properly. Both
paths now use the one list: everything but the plug-in's settings, the performance controls, the controller block
and the touch position and gate themselves. Filter Output (§93) is left alone too: no sound carries it, so a
mono part set to LEFT or RIGHT stays mono through preset changes.
Preset 13's tick in a host, chosen on the panel after other presets, went with the same fix (owner, 2026-12-17).

## 115. Osc 3 moving the Wave (2026-12-17)
An oscillator on a bus is read for every sample, not once a control tick: into Wave, the pitches and the cutoff. The
Wave's shape then comes from a table (vyVco notes §5).

While the Wave moves this fast its cycle's mean cannot be taken out of each shape, as it is for a still Wave: the
Voyager holds a level still and lets the rest move, and only the slow mean is lost further on. Above Wave 5540 the
level that holds is the flat top. Below, where there is none, it goes down with the Wave: 2.6 - 1.44 (1 - w / 5540)^1.5
over the trough, and 0.4 for each thousand steps under 0. Those four are fitted together on five captures of preset 8
made simple (osc 1 alone, the filter open, osc 3 into Wave at amounts 2500, 4492 and 8192, as a triangle, and as a
square), and the fit is loose: several sets do as well. The wave above the dial's end closes at 17200 (WAVE_CLOSED).

How alike the waveforms are (best correlation of 60 ms, 1 being the same): 0.99 with no bus, 0.95, 0.94 and 0.84 at the
three amounts, 0.90 with the triangle, 0.75 with the square. Preset 8 (Dramatic Entrance), which warbled, goes from
0.61 to 0.78.

## 116. The shapings (2026-12-17)
Each shaping sets the bus's gain through one exponential, 0.433 exp(1.778 s), on both busses:
- Velocity and Pressure: s is the controller, 0 to 1. So pressure at rest still passes 0.433; it passed nothing here.
- Filt Env: s = 0.095 + 0.899 E, 0.51 with the envelope at 0 and 2.54 at full.
- On: s is the mean of the two programmable shapers, whichever bus it is on. Each is a source from a list of 43, or a
  fixed value. 122 of the bank's 128 presets leave both at the middle, a gain of 1.05. They are on the BUSSES page
  (PGM SHAPING), appended as parameters, and read from a preset (vyVoyager notes §15).
The other bus's shaping makes no difference. The Mod Wheel bus gives 0.90 of the Pedal bus, straight in the wheel. The
gain times the amount, (amount - 737) / 16383, goes through 1.6 tanh(x / 1.6) for every shaping.

What a unit then does: pitch 47.8 semitones (osc 2 or osc 3 alone 3% more), cutoff 49.8 steps, Wave 13250 of its 16383,
LFO rate 64.8, resonance 34.6, Spacing 8826. On is 1.70 units. The LFO square runs from 0 to +1.32.

An envelope's time as a shaper's or a Pot Map's source is the knob's position, not the plug-in's dial.

Not measured: osc 1 and osc 2 as a bus's PGM source.

## 117. The touch axes glide (2026-12-17)
A drag on the pad, or a controller, arrives in steps some 30 ms apart and 1/127 or more in size, heard as stepping.
Each axis now follows through two one-pole stages of 12 ms (TOUCH_GLIDE_S). A cutoff swept 5 octaves in 1.3 s, a step
every 33 ms, jumped 180 cents at a time; now no 4 ms moves more than 29. A new touch starts where it lands, with no
glide from the last one.

## 118. A new sound finds the pad at rest (2026-12-17)
A preset stores what each axis does, not where the finger was. Every way of loading a sound (a program change, the
panel, a file, Init) puts X and Y back to the middle and A to 0, and the host is told. A value handed back by the host
does not count as a touch.

## 119. Osc 2's Freq with 1-2 Sync on (2026-12-17)
With the sync on, osc 2's Freq reaches much further up from the same lowest pitch: -7.2 to +46.1 semitones, a straight
line, 26.7 either side of a middle 19.5 above the unsynced one. Measured at twelve points with osc 2 two octaves over
osc 1, and at two with it four over; the plug-in agrees within 0.2 semitone at every one. It had played the unsynced
7.26, so the 29 presets with sync on played osc 2 up to 39 semitones low. The Semi and Detune dials go on showing the
knob as if unsynced. Preset 95 goes from 0.47 to 0.92 alike, preset 35 from 0.50 to 0.87, preset 100 from 0.69 to 0.96.
The Pot Maps' and touch's Freq swing is widened with it; not measured.

2026-12-27: the middle is 19.7, from ten more readings that were all 0.1 to 0.3 semitone over the line.

## 120. A voice that wakes (2026-12-17)
With more than one voice, a voice asleep since it was made started its first note with its coupling capacitors empty,
and the first note on a key thumped: up to 16 dB over the same note later (preset 50). A voice that has been quiet takes
the coupling states of the plug-in's own engine, which never sleeps, and runs 256 frames unheard before its note. Over
the 128 presets at 3 voices the first note's peak is now -0.2 dB (median) against one voice's, level 0.0. The largest left are presets 64
(+5.9 dB), 50 (+3.7) and 93 (+3.4).

## 121. Osc 3 moving its own Wave (2026-12-17)
A bus into Wave moves all three oscillators, osc 3 too, so with osc 3 as the bus's source it moves itself. Worked out
from the sample before, that loop swung between two Waves on alternate samples wherever osc 3's pulse edge, which the
Wave places, lay between them; osc 1 and osc 2 followed it, and the beat between the oscillators turned it into thumps every few seconds
in a held note (preset 8). The voltage where osc 3's bus and its own Wave agree is now found for each
sample, by halving from the last one's, to 0.002. Preset 8's slow level (under 25 Hz, note 72 held 20 s) peaks
at -25.2 dB against the Voyager's -25.4; it was -19.1. Slowing the loop instead (a 1 to 20 kHz lag) scores the same on presets but still thumps; leaving
osc 3's own Wave alone scores worse (preset 8, 0.58 against 0.68). The long swells in that preset are its
detuned oscillators beating, 7 dB deep on the Voyager too.

## 122. Osc 3's bus voltage (2026-12-17)
`kOsc3Bus` holds, for 13 Waves, the voltage at the trough, at the ramp's end, the ramp's two bends and the pulse's top. It was fitted again on presets
made simple: the trough is higher than first thought, and the first two rows are smoothed by hand. Preset 92 goes from
0.49 to 0.98 on the waveform score.

**Replaced 2026-12-27** by vyVco notes §8, and `kOsc3Bus` is gone.

## 123. What Anomalies leaves (2026-12-17)
Three quirks under Anomalies came with the Pulse 2 and are not the Voyager's, so they take the sensible behaviour at every
setting: the DCO's toggle flip (vyDco notes §12) is never made, the drive's FX curve plays as NONE (§25), and a HOLD arpeggio no
longer carries its chord into the next HOLD sound, nor does #ALT swing between its top two notes (vyArp notes §9). The rest of the
analogue character stays at every setting: the VCA's overshoot, the noise's colour, the filter's saturation, the level's dead zone
and osc 3 moving its own Wave. Thump keeps its own switch. What the dial does is §131.

Hiss is gone from the panel and makes nothing: its levels were the Pulse 2's. The parameter stays, so a project that
saved it still loads.

## 124. No modulation matrix (owner 2026-12-17)
The MOD page's eight slots (Mod 1-8, sources such as LFO1*MODW and M-ACCU) were the Pulse 2's matrix, carried over
from the skeleton. The Voyager has none, so no preset set them: its modulation is the two buses, the Pot Maps and the
Touch Surface. The page is gone and the slots act no more, so a project that set one cannot modulate unseen; the
parameters stay, so such a project still loads.

## 125. The Pulse 2's other controls (owner 2026-12-17)
Like the matrix (§124), these came with the Pulse 2 and have no counterpart on the Voyager, which no preset of its
sets: the oscillators' Shape lists (with unison and para) and Osc 1/2 Keytrack, Osc 3's Routing and its sync to osc 2,
Unison Detune and the para fades, Drive and its Curve, Pan, the filter's and the amp's Velocity, the envelopes' Loop,
LFO 1's Shape and Phase and the whole of LFO 2 (both fed only the matrix), Control X, the arpeggiator and Hiss
(§123). They are off the panel and held at their defaults wherever a value arrives - the host, a project, a preset:
SAW (the Voyager's Wave then shapes the oscillator), keytracking on, MIX, no sync, no detune, no drive, centred, no
velocity, no loop, the arpeggiator off. The Voyager's own routes to the same places stay: Pan, Drive and the LFO's
rate as bus and touch destinations, velocity through the buses and the Pot Maps. The parameters stay, so a project
that set one still loads; it plays as the Voyager would.

## 126. Osc Reset (2026-12-19)
GLOBAL > PLUG-IN > Osc Reset, after Aftertouch; Off by default. Off is the Voyager, whose oscillators run free, and
renders bit-identical to the build before it (14 renders: saw, sync, Voices 4, unison, paraphonic, 1x oversampling,
filter open and closed). It is a plug-in setting, not part of a sound: its id is the last one.

**When.** On a note the amp envelope triggers (`triggers()` returns it), so a legato note never resets; a Same Note
Piano restrike resets that voice. A paraphonic voice's oscillators start when that voice is given a note
(`para_note_on()`).

**What.** `reset_oscillators()` puts osc 1-3 at phase 0 together (vyDco notes §15): osc 3's start is the edge that
restarts a synced osc 2, so the slave's first cycle is a normal synced one. The unison oscillators start a
golden-ratio step apart (`UNISON_RESET_SPREAD`: 0, 0.618, 0.236, ...), the same every note but not in step, so the
stack is not one loud pulse at the start. Noise, the busses and the filter are left alone.

**Declick.** Each oscillator path runs through SynthLib's `synthlibDeclick.h` at the oversampled rate, made again
when the rate or the oversampling changes: osc 1 and osc 2 as they enter the mix, osc 3's output, the unison sum and
the paraphonic sum (`click[]`). `declicked()` also moves the oscillator's `lastOut` by the same amount, so the busses
that read it (FM, the mod busses) see the value that is heard. A path not sounding runs at 0 (`idle_clicks()`), so
a path a reset brings in starts from silence. A jump is marked only by a reset and only while the VCA is above -60 dB
(`CLICK_HEARD_VCA`): from silence the jump is not heard.

**Measured** (offline, 48 kHz, note 48 struck five times 0.45 s apart with Amp Release 100, so each lands in the
last one's tail; HF is the energy above 8 kHz in the 2 ms after the note, against a steady 2 ms):

| | HF Off / On / On undeclicked |
|---|---|
| saw | +22.5 / +23.4 / +29.3 dB |
| saw, filter open | +6.0 / +2.8 / +9.1 dB |
| Voices 4, Same Note Piano, filter open | +6.0 / +2.8 / +9.1 dB |
| 1x oversampling, filter open | +9.0 / +6.4 / +12.8 dB |
| osc 3 synced to osc 2, filter open | +7.2 / +9.5 / +6.3 dB |

With osc 3 synced, On has more HF than undeclicked; it is the saw's own edge, which the reset puts at the note's
start (phase 0 is the edge), not a jump. On's largest step there is 0.032 against the wave's own 0.060, and taking
the `lastOut` correction out changes nothing. The same note twice from silence: its first 50 ms differ by -20.3 dB
On against -3.4 dB Off; in a saw's tail by -19.6 to -45.7 dB On against +3.3 to +4.8 dB Off.

## 127. Dials turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders: an Audio Unit's window does.
`vy_set_param()` used to set the oscillators, and with Oversample the filters and drives, on that thread. A filter being
rebuilt has a sample rate of zero for a moment, and a block that met it gave NaN from there on. It now stores the value and
leaves a mark in `edits`; `take_edits()` does the work on the audio thread, before the next note or block. The extra voices'
engines are followed on the audio thread already, and take theirs at once.

## 128. What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `vy_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## 129. The effect

VoyAlike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## 130. How far a bus moves a pitch (2026-12-27)
A bus moves an oscillator's pitch no further than 1.036 of a unit down and 1.0 up (BUS_PITCH_FLOOR, BUS_PITCH_TOP), about 51
semitones and 48. Osc 3 alone on its own pitch takes 47.8 semitones a unit as all three do; osc 2 alone takes 1.03 times it.

A preset with osc 3 bending osc 2 at audio rate is a very fine test: a shift of 0.01 in the voltage, a third of a semitone at
preset 92's depth, takes the waveform score from 0.98 to 0.7. Its own osc 2, raw, now scores 0.98 (0.88 before). A lower score for
such a preset against an old recording may be only the instrument's tuning that day: compare against a fresh raw take.

## 131. The Anomalies dial (2026-12-27)
Anomalies was a switch and is a dial, 0 to 100, 50 by default. 0: exactly in tune, steady, and every movement smooth. 50: a warm
Voyager as measured. Above it, one that is not warm yet.

- **The filter's 1 ms steps** (§10) are there whenever the dial is over 0.
- **Wander**: each oscillator's rate drifts by itself (`drift_tick`), a random walk pulled back over DRIFT_SECONDS. 0.3 cent rms at
  the middle, growing with the square of what is over it to 9 cents more at the top.
- **Spread**: osc 1 runs sharper up the keyboard by 0.5 cent an octave and osc 2 flatter by 0.45; osc 3 is even. Measured from note
  24 to 108. Up to six times that at the top.

The instrument's overall offset is not copied. Osc 2's and 3's Freq middles (§113) stay at every setting: presets were tuned by
ear against them. The dial is a new parameter; the switch stays as a hidden one, and a project saved with it Off opens with the dial
at 0 (`link_tick`).
