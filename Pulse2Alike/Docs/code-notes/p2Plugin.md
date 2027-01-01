# p2Plugin.c - notes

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

## 6. The gate is the VCA
The oscillators and the filter run whether or not a note is held, as on the instrument. The gate multiplies
the filter's output, so a self-oscillating filter is silent until a note opens it.

## 7. Cutoff and resonance glide
Both are continuous parameters, not 127 steps, and the filter follows them through a 3 ms one-pole glide
updated once per host sample. Stepping a whole semitone per CC value, applied instantly, zippered audibly (CT,
2026-10-17). The instrument itself moves its cutoff smoothly between MIDI steps, so a glide is the faithful
choice as well as the clean one.

## 8. Shapes
The shape lists are the instrument's (10 for osc 1, 5 for osc 2). The DCO plays PWM, SAW, TRI and APW; unison and
PARA-8/4 are built from several DCOs (§12, §21).

X3-PWM and X1-PWM (2026-10-24, findings): osc 2's pulse multiplied by a band-limited 50 % square (p2Dco notes §9) -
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
`p2_load_patch()` reads the `.syx` (`p2Patch.c`) over the current values and hands every parameter to the host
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
The filter's Keytrack follows the gliding pitch and the wheel, not the key.

## 18. The math destinations and sources
M-ACCU, M-PRODUCT, M-DELAY, M-SMOOTH, M-MIN and M-MAX are mod targets (25-30) whose results are sources (17-22).
The slots run in order, so a slot sees what earlier slots fed in this tick.
- **M-ACCU** adds its slots up as they come. **M-PRODUCT, M-MIN, M-MAX** take each slot's input on its own: the product,
  lowest and highest of their inputs, where an input is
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
in eight steps: 0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level (SynthLib
synthlibHeadroom.h). It holds the step, so a project saved with the old switch reads it as 0 or -3 dB (owner: not
worth keeping). An instance setting, held by the host and never part of a sound; at 0 dB the loudest sounds can pass
a host's full scale.

## 20. Program change
Bank select (CC 32) and program change pick a sound as the instrument does, as measured: P(100 × (bank mod 5) +
min(program, 99) + 1). Bank 1 program 0 is P101, programs 99 and 100 are both P100, and bank 2 program 5 is P206.
A program change to the sound already loaded (by program change, or by opening its library file) is ignored, so
an edited sound is not thrown away by a host re-sending the same program.
The presets are read once per process into a cache (p2Patch notes §2, §6). A program change only copies a cached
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
of a cycle round from its timing (p2Dco notes §10) and its pulse is the other way up from a free-running one (the
narrow part a bump, not a dip: measured on the instrument alone, free against synced, 0.993). Fitted 2026-10-25 to
six synced takes at osc 3's pitch - osc 2's pulse and saw alone and against osc 3's saw and square (mean correlation
0.74 -> 0.93) - and kept by P006's LEVEL2 path (level -1.6/-0.6 dB) and P015. Between restarts osc 2 starts a
new cycle only if that cycle's first edge (a pulse's rise, the saw's half-cycle) comes before osc 3's next edge;
otherwise it holds (p2Dco notes §8). Measured 2026-10-24 (findings): with osc 2 at +7, +12 and +19 semitones a saw
plays 1, 2 and 3 ramps per master cycle and a pulse 1, 1 and 3 pulses - the 10-17 "one cycle, then hold" was +7's
case of this. Osc 3 runs whether or not its level is up, as on the instrument, where sync
works with osc 3 silent.

## 23. Saving
A save writes the parameters through p2_patch_to_syx, keeping the unmodelled bytes of the dump the sound came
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
LFO 1 starts
as its Phase says (p2Lfo notes §3). A synced shape (sSIN on) keeps its place in the song and only takes its Phase, which
is why two identical takes of P011 (sTRI) started at different points.
## 28. Performance controls
Pitch bend, the mod wheel, pressure (channel aftertouch), breath (CC 2) and the sustain pedal (CC 64) are hidden
parameters mapped to their MIDI controls, which is how a VST3 host delivers them (the AU passes the same MIDI to
the same parameters); they are played, never saved, and a program change or Init leaves them alone. Bend moves
every oscillator by Bend Up or Bend Down semitones at full throw, and is also the PITCHBEND mod source (-1..+1).
The wheel, pressure, breath, CONTROL-X and velocity are mod sources of value / 128, and LFO1*MODW / LFO1*PRS are LFO 1 times the wheel or
pressure. What is played arrives through a short lag, 1/32 of the way a millisecond: the five above, bend, and velocity
on a note played over a held one (a fresh note's is there at once). V.RELEASE is 0 from each note-on; a release that
falls back to a key still held sets it to that release's velocity, and the last key's release leaves it alone. The pedal holds released notes until it is lifted (64 and
up is down). CC 7 is the sound's Volume, as on the instrument. CONTROL-X: the Control X setting (§61).
Depths are as the mod matrix's own.

## 29. Filter velocity scales the envelope
Velocity's term, (Filter Velocity − 64) × velocity / 128 steps, is added to the envelope amount's and the sum is
multiplied by the filter envelope: velocity makes the envelope deeper or shallower, as the manual's "the overall
modulation ... is the sum of both the ENV F Amount and Filter Velocity" says. With the envelope at full (the
earlier velocity captures, sustain 127) it reads as a plain offset, which is how it was first modelled. P011 showed
the difference: its envelope sustains at 47, where velocity adds about 9 steps, not 25 (findings, "P011"). The
VCF ENV AMT destination adds its own steps to the same sum, at half the weight a step of the Amount dial has.

## 30. The pulse's level
On the instrument a pulse is quieter than the saw against which the plug-in's output was set: with the filter
open, PWM (width 64) measured 4.4 dB and APW 4.2 dB (every width) below what the engine made, while the saw and
triangle agree. Every pulse in the mix (osc 1's PWM and APW, the unison and paraphonic voices, osc 2's PWM, osc 3's
SQR on MIX) is scaled by 0.525 (first set to 0.61 from older captures; a same-session comparison at widths 8-127,
PWM and APW, put every pulse 1.3 dB loud at 0.61, the saw within 0.2 dB). Only in the mix: osc 3's square as a control (LEVEL2, VCF, DRIVE) keeps its full
size, which is what those depths were measured with.

## 31. Keytrack OFF
Osc 1's and osc 2's Keytrack OFF hold the oscillator at note 60: its semitone, detune and own pitch destination still
apply; the played note, the pitch wheel and the common PITCH destination do not (the instrument adds a fixed C4 in
place of all three). Not in the paraphonic shapes,
where each voice has its own note. A patch can then give an oscillator its pitch back through the mod matrix:
P004 WITH DELAY holds osc 2 and feeds it the key through M-ACCU and M-DELAY, a second oscillator that follows late.

## 32. The arpeggiator in the engine
With Arp Active on, keys go to the arpeggiator (p2Arp) rather than the voice, and it plays the voice through the
same note-on and note-off a key would, a step's Glide forcing a glide. It always runs at the host's tempo - 120 BPM until
the host gives one, and the last it gave once it stops - and follows the host's position while the host plays; the
sound's own Arp Tempo is kept with the sound but not used; the Global "clock" setting of the
instrument has no equivalent. The accent reads the mod sources as the last control tick left them.

## 33. Oversampling
The engine (oscillators, filter, drive) runs at 1, 2 or 4 times the host's rate, the Oversampling setting on the
Global page (default 2 since 2026-10-24: real patches measure no different from 4, and 2 gets nearly all of 4's
gain on a bright saw or pulse high up and on drive - findings 2026-10-24), and a 64-tap windowed-sinc decimator brings it back down; at 1 there is none. Changing it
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
Osc Reset (§76), off by default, starts them at fixed phases instead.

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
inverted in the mix, and the DCO hands the pulse over the other way up (p2Dco notes §6) so it comes out right;
the noise, the FB loop and osc 3's control paths (LEVEL2, VCF, DRIVE - their directions measured) are not
inverted.

The polarity audit (2026-10-24, findings; `tools/polarity_session.py`, `polarity_sync_session.py`): each source
alone against the instrument's waveform, the symmetric shapes against sync's restart. Osc 2's pulse and triangle
are the other way up from osc 1's (its saw is not), and APW was upside down for both (p2Dco notes §7) - fixed. Osc 1
PWM/SAW/PARA, osc 2 SAW, osc 3 SAW/TRI and X1/X3-PWM were right; EXT IN does not invert on the instrument. Open: osc
3's square against a synced osc 2 matches neither way (its edges' place against the sync, not its sign).

## 40. The filter input's slew
A saw through the open filter darkens with its level on the instrument: at level 127 its 20th harmonic is 1.9 dB and
its 60th 3.4 dB down on level 63's, more than the filter's saturation gives. A slew limit of 15000 per second (filter
input units) on the mix fits saws at levels 32, 63, 95 and 127 to 1.0 dB rms over 60 harmonics (1.2 without).
Left: the instrument's small overshoot right at each jump, and level 32's top octave 2-3 dB dark.

## 41. Link: the instrument following the sound
With Link on, `link_tick()` (`synthlibIdle`: the main thread, window or not, since 2026-12-24) compares every sound parameter with what the instrument was last given. A change to one the instrument
takes by CC goes as that CC, on the Hardware MIDI Channel setting - the value is the parameter's sound byte, as the
measurement rig sends it; a change to one without (the mod matrix, LFOs, bend range, arp steps), or more than 8 at
once (a new sound), sends the whole sound as one edit-buffer dump, at most every 0.1 s. Switching Link on sends the
sound. A sound from a preset (Load Preset, Prev/Next, a program change) is also sent as its bank select
(CC 32) and program change, so the instrument's display shows the same number; the dump follows 0.4 s later, once
the instrument has loaded that program, and carries any edits. Link stays on when the instrument does not answer (2026-12-24; it switched itself off before, which
lost it from a project opened with the instrument off): it tries again every 2 s and sends all of the sound, the button
reads NO PORT or NO REPLY, and the reason is told once, only with the window open. Engine Off (`HwEngine`) starts no notes in the plug-in and mutes its output, while Link is on; everything else runs as always, so program changes still land. File > Send Sound to Pulse 2 sends it once. Both paths checked
on the instrument (the dump read back byte for byte; a cutoff CC read back).

## 42. Pitch goes on moving in the release
The oscillators' pitches are recomputed every control tick whether or not a key is held: the instrument keeps
modulating them through the release (CT, P004 with osc 1 down: its osc 2 follows the keyboard through
PITCH FLW -> M-ACCU -> M-DELAY (224 ms) -> OSC2 PITCH, and steps to the new note even after a short note is let go).
The engine had frozen them at the key-up, so a note shorter than the delay never got there. Before the first note
they run at the reference note, as the instrument's never stop: started only by the first note, they began
abruptly and the mix's coupling turned that into a one-sided thump decaying over ~40 ms (seen in a render). M-DELAY's 16 ms per step of amount stands: the matrix runs once per 1 ms tick,
the tick the glide law was measured on.

## 43. The mixer's levels follow the control tick; the thump (open)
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
-0.35 at Cutoff 0, -0.32 at 64). In the filter's feedback k (p2Filter notes §2): LP12 1 + 0.64 k / (1.07 + k), LP24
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
  input, as an OTA ladder does, not a stage after it. The stage is removed; the filter's ladder stages (p2Filter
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

The host's Stop (2027-01-01) ends the arpeggio and forgets every key, HOLD's included (SynthLib synthlibPlugin.h §32). Keys
played while the host is stopped arpeggiate as before.

## 46. The Pulse 2's MIDI channel is remembered
The channel Link sends on belongs to the rig, not to a project, so it is kept in the plug-in's settings file
(`synthlibPanelUi`; key `pulse2Channel`, 1-16). Changing the Channel dial saves
it; each instance takes it before Link sends anything, or when its editor first opens, over whatever a project saved.
Link waits five ticks after it is switched on, as a project's state may still be arriving. Before anything is saved the default is still 1.

## 47. The fault guard
Hiss switched on once broke the engine live (2026-10-21): off brought it back, on again was fine. Nothing offline
reproduces it - 3,663 renders (every library sound, 44.1/48/96 kHz, 1/2/4x, Hiss switched on and off during
notes) gave no invalid or runaway sample - and no stage can make an invalid value from a finite input. So each
output frame is checked: a value that is not finite, or more than 24 dB over full scale, is replaced with silence,
and the signal path's state (filter, drive, couplings, noise and hiss band limits, decimator history) is put back
to rest so the sound recovers by itself. The first fault per instance logs that state, to say which part went
bad; later ones only count. Enable the log with `touch /tmp/pulse2alike-log`, read `/tmp/pulse2alike.log`.

## 48. Presets
The sound remembers the preset it came from (0 for none: a file, or Init), and the panel shows it as P012 - P012*,
in white, once any byte the sound would store differs from the preset's (its address and checksum aside). Loading
a preset (by number, Prev/Next, Revert) goes through the host like loading a file (§16); a program change does the
same from the audio thread, from the cache (§20), and the panel takes the preset's dump as the base a save keeps.
Store writes the sound as it is now into a preset, through p2Patch's write-through (p2Patch notes §6).
A new instance loads P001, whichever comes first of its first audio block and its editor's first frame (a host
need not process before playback), exactly once (an atomic exchange). A restored project does not - its state
carries its own sound - and an offline render plays what it is given. The project state is `P2S2` (2026-10-23):
`P2S1` plus the preset number, so a reopened project shows its number. A `P2S1` state (a project saved before
the presets) takes its number from the sound's file name ("004 WITH DELAY.syx" is P004), or else from the slot its
stored dump is addressed to, so Prev/Next carry on from where that project was (CT, 2026-10-23).
Another process's store is noticed within a second: the editor's frame looks at the file's time once a second.

## 49. One instance owns the instrument
Everything that talks to the Pulse 2 goes through the instance holding its lock (p2Hardware notes §3; design §7.7).
Link takes it while on and gives it back when off. Link on while another instance holds it leaves Link on but
idle: the panel's button reads "Link busy" in amber, and the instance takes over - sending its whole sound - as
soon as the lock is free, without the Link setting being changed behind the host's back. A one-off Send takes the
lock only while it sends, and is refused with a message if another instance has it. Destroying an instance gives
the lock back (closing its descriptor), as does its host quitting or crashing.

## 50. Backup Pulse 2 to Presets
The instance takes the lock for the whole run (or keeps Link's), starts p2Hardware's backup thread, and polls it
from the editor's frame: progress to the panel, and when it finishes, the 500 dumps stored at once
(`p2_presets_store_all`). Link sends nothing while it runs and sends the whole sound afterwards. Cancelling stores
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
p2Drive notes §5: through BP12 (the gate open) the drive's output does not fall with a quieter input (p2Drive §7).
Low notes (2026-12-22): keytrack is in the cutoff sum, so a driven sound with a low cutoff fades out going down the keyboard.
Of the library's 119 driven sounds nine lose more than 3 dB to the gate, all of it below about note 36 but for P003 (P003,
P192, P256, P267, P277, P278, P325, P360, P388). The instrument does the same as far as it was recorded: P003 falls to its
floor at note 48 and holds at 60, 65 and 72, as here, and with the engine's keytrack taken out 48 holds too. Nothing below
note 48 has been recorded with a drive on.
GLOBAL's Drive Fade (2026-12-22, owner) Off holds the gate open; On, the default, is the instrument. A plug-in setting, not part of
a sound, so it holds for every preset.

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
the mixer. The sum of the voices goes through a one-pole at 9 kHz (PARA_LOWPASS_HZ); with the pulses' edge (p2Dco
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
(both exclusion lists). p2_midi_mapping takes that controller to the hidden Control X Value ahead of the table, as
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
  neighbours: that take was flipped, p2Dco notes §12). Osc 3's square needed nothing. Read at the oscillator's own
  pitch (its period), so semitone offsets and modulation count. Unison, para and X-PWM keep 1 - not measured.
- kLevelTrimDb: 0 to Level 64, then down to -0.8 dB at 127 (osc 1, 2); osc 3 the same x 1.25. Applied to the mix's
  levels, not the VCA feedthrough (§43), which was fitted with the untrimmed law.
Result: every shape within +-0.4 dB at both Levels and every note (was up to 2.8 dB); the law sweep flat at +0.2 to
+0.4 dB from Level 16 to 127 (was +0.1 rising to +1.0); the cycles closer too (osc 1 TRI at 40: 5.7 -> 1.3%, osc 3
SAW at 40: 9.9 -> 4.3%). P001-P015: no patch worse by 0.5 in patch_regress (55.79 -> 55.20); sustain level error
1.42 -> 1.19 dB mean (P003 aside).
Still open: the squeeze is a saturation, and its shape in the cycle (the error still grows a little with Level)
is not modelled - only its level.

## 64. The noise's level law and its darkening (2026-11-06)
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
- A change of Voices (a preset brings its own, §57 and p2Patch notes §6): one voice keeps every key in a list, the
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
AllAlike's `./do-mpc Pulse2Alike` builds Pulse2Alike for the Akai MPC and Force (its flags in that script's table) through SynthLib's VST2 wrapper,
with `P2_NO_EDITOR` (the offline renderer's switch: no panel, no instrument link, no preferences). SynthLib's
`hardwareLink` sends nothing there. Oversampling defaults to 1x there (`P2_DEFAULT_OVERSAMPLE`): the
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
LFOs go on, the extra engines' too (2026-12-29; a synced one waits with its clock), and the oscillators' phases stand
still; the next note starts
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
`p2_param_units()` gives a dial's value in its unit, from the engine's own laws and never a copy of them: the
semitones as set; Detune in cents (§9, `DETUNE_PITCH_PER_STEP` 1/256-semitone units a step from 64); Unison Detune in
cents between neighbouring copies (§21); Cutoff in hertz (`p2_filter_oscillation_hz()`, where the filter self-oscillates);
the envelope times from `p2_env_attack_seconds()` (to -1 dB) and `p2_env_decay_seconds()` (to -40 dB, release the
same); Filter Env Sustain as a percentage of the envelope, Amp Env Sustain and Volume in decibels through the VCA curve
(§15) against its level at full; Master in decibels as its square (§19); the LFO speeds from `p2_lfo_hz()`; LFO 2's
Delay as its 2 x Delay^2 ms wait (§14); Bend in semitones; Master Tune in hertz.

The same function serves the host's parameter text (through `p2_param_text()`) and the panel (`p2_draw_init()`'s
units hook), so the two cannot disagree, and the panel shows the unit while a dial is dragged too. Left as numbers,
because the law is not settled enough to name a unit: Glide Rate (`glide_pull()` is a divisor per control tick, not yet
expressed as a time), the keytracks and velocities, the drive, Resonance, the levels and the modulation amounts.

## 75. Receive CCs (2026-12-16)
GLOBAL > HARDWARE > CC In, Off by default (SynthLib synthlibCcIn notes). With it On the instrument's knobs play the
plug-in: the instrument takes every sound parameter on its own controller, the value being the parameter's stored
value, so each controller lands as that byte of a sound dump would (`kCcSoundByte`, the instrument's CC map). Control X
still takes its controller first. A move from the instrument is sent back with the sound when Link is On, as any edit
is.

## 76. Osc Reset (2026-12-19)
GLOBAL > PLUG-IN > Osc Reset, Off by default; Off is the instrument, its oscillators free-running (§35), and renders
bit-identical to the build before it (14 renders, float output: saw, sync, Voices 4, unison, PARA-8, X1-/X3-PWM, 1x/2x
oversampling, filter open and closed). It is a plug-in setting, not part of a sound (its id is past Receive CCs).

**When.** On a note the amp envelope triggers (`triggers()` returns it): every note with RET1-3, a note from no key
held with SNG1/SNG2, so a legato note under SNG never resets and a return to a held key never does. A Piano restrike
of a sounding voice resets that voice's engine; the arpeggiator's notes follow the same rule.

**What.** `reset_oscillators()` puts osc 1-3 at phase 0 together (p2Dco notes §13, a sample on, so the main edge is
made rather than half made): osc 3's start is the edge that restarts a synced osc 2, so the slave's first cycle is a
normal synced one, and the X1-PWM half-rate gate and APW start on their first cycle. The eight unison oscillators
start at fixed places a golden-ratio step apart (0, 0.618, 0.236, ...), the same every note but not in step, so
the stack is not one loud pulse at the start. A paraphonic voice's pulse(s) start at 0 when that voice is given
a note (`para_note_on()`), whether or not the amp envelope triggers. Noise, osc 3's EXT and FB, and the pulse flip
are left alone.

**Declick.** Each oscillator path runs through SynthLib's `synthlibDeclick.h` at the oversampled rate, re-made
when the rate or the oversampling changes: osc 1's and osc 2's terms as they enter the mix (osc 2's after its
X-PWM gate, so a gate that jumps is softened too), osc 3's output (before EXT replaces it, so its routings see the
softened value), the unison sum and the paraphonic sum. A path not sounding runs at 0, so one a reset brings in
starts from silence. The declick is marked only by a reset, and only when the VCA is over -60 dB
(`CLICK_HEARD_VCA`, above the closed VCA's leak): from silence the jump is hidden and a declick would only make
each note's first millisecond depend on the last one's.

**Measured** (offline, 48 kHz, 4x oversampling unless said, note 48 struck five times 0.45 s apart, Amp Release
100 so each lands in the last one's tail; numbers are the four in-tail notes; steps against the waveform's own
largest step in a steady window 100-200 ms in; HF is the energy above 8 kHz in the 2 ms after the note against the
steady window):

| | largest step within 2 ms, Off / On / On undeclicked | steady largest | HF in 2 ms, Off / On / On undeclicked |
|---|---|---|---|
| saw, filter open | 0.274 / 0.262 / 0.377 | 0.563 | -11.5 / -22.6 / -6.9 dB |
| triangle, filter open | 0.009 / 0.012 / 0.307 | 0.009 | +3.8 / +20.9 / +54.4 dB |
| sync saw, filter open | 0.135 / 0.372 / 0.409 | 0.406 | -11.2 / +1.2 / +6.8 dB |
| X3-PWM, filter open | 0.236 / 0.151 / 0.308 | 0.369 | -10.7 / -33.1 / -19.1 dB |
| Voices 4 Piano, filter open (the key gets its voice back, so as mono) | 0.194 / 0.186 / 0.266 | 0.398 | -11.5 / -22.6 / -6.9 dB |
| PARA-4, wide pulses | 0.061 / 0.059 / 0.094 | 0.065 | -0.3 / -6.3 / +2.0 dB |

Undeclicked, the reset is a step up to the full swing of the wave (33 times the triangle's own largest step);
declicked, no note's step is above the wave's own. The triangle, which has no edge of its own, shows what is left:
the declick's corner, +17 dB of HF over Off against a wave with almost none, 33 dB under the undeclicked step. The
synced saw starts with the slave's own wrap 0.6 ms in (it reads 0.88 round its cycle, §22), which is the HF On has
over Off there - the wave's edge, not the reset's.

Repeatability: the same note from silence at 0.1 s and 3.11 s, first 50 ms, difference against level: Off +1.8 dB
(free phases), On -25.0 dB. Struck in the tail (saw, triangle, sync, Voices 4), note 2 against notes 3-5: Off +1.8 to +6.0 dB, On -13 to -38 dB
(what is left is the declick's first millisecond, the control tick's phase and the noise floor).

## 77. Dials turned while it plays (2026-12-23)

A host may set a parameter from a thread of its own while the audio thread renders: an Audio Unit's window does.
`p2_set_param()` used to set the oscillators, and with Oversample the filters and drives, on that thread. A filter being
rebuilt has a sample rate of zero for a moment, and a block that met it gave NaN from there on. It now stores the value and
leaves a mark in `edits`; `take_edits()` does the work on the audio thread, before the next note or block. The extra voices'
engines are followed on the audio thread already, and take theirs at once.

## 78. What the host plays, to the instrument
GLOBAL > Notes (`HwNotes`, off by default; 2026-12-24). The host's callbacks go through `p2_host_...`, which hand notes, bend, wheel,
pedals and pressure to SynthLib's `synthlibHardwareNotes` and then on as before; `link_tick()` lets them out only while this
instance has the instrument. They are the host's own, before the plug-in's arpeggiator, for the instrument runs its own.

## 79. The effect

Pulse2Alike FX, a second variant in the same bundle: SynthLib's `synthlibThrough` passes the input unchanged. `engine_off()` is always
true in it, so notes reach only the instrument.

## 80. The Anomalies dial (2026-12-27)
Anomalies was a switch and is a dial, 0 to 100, 50 by default. At 0 every quirk it covers is off (§45, p2Dco notes §12, the FX
curve, the 1 ms steps); over 0 they are all on, as each is either there or not. The Pulse 2's oscillators are timed digitally
and hold their pitch, so up to 50 nothing is added. Over 50 each of the three drifts by itself (`drift_tick`), a random walk pulled
back over DRIFT_SECONDS, growing with the square of what is over 50 to 9 cents rms at 100; unison's eight take the three in turn.
PARA's voices do not drift. The dial is a new parameter; the switch stays as a hidden one, and a project saved with it Off opens with
the dial at 0 (`link_tick`).
