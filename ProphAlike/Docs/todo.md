# ProphAlike todo

- Next is slow: a preset load sends every sound parameter to the host as an edit; send only those whose value changes, as Z1Alike, Nl3Alike, Sn2Alike and TiAlike do since 2026-12-18 (prophPlugin.c's load loop)
- Program A000 first (owner 2026-12-15): built so far OSC 1, OSC 2 (MOD), the sub and the mixer's Output1, matching the reference with the rest switched off. EG 1-4 and LFO 1-4 with OSC pitch modulation built 2026-12-15. Filter 1's modulation built 2026-12-15, and Filter 2, the routing and Amp 1/2 the same day. Wah, Chorus and Delay built 2026-12-15, the 2-band EQ and output pan the same day. OSC 1's Wave Form LFO built the same day. A000 is complete as far as the reference can tell: it routes the Pitch EG nowhere, and its wave shapers change it less than two identical notes differ. Next: A001
- Bank-wide A/B (2026-12-15, all 128 programs, key 60, controllers at rest; level ours-reference, spectrum = mean band gap in dB). Mixer rebuilt the same day (prophVoices notes §31-32): every input's two levels with their modulation, the Noise filter, so A05 A10 A12 A50 B35 B45 B61 (silent before) play. By oscillator model, mean |level| / spectrum: Brass 15.2 / 12.6 (4 programs), Pluck 7.3 / 10.7 (23), Reed 3.3 / 7.1, Comb 3.4 / 6.0, VPM 2.4 / 7.6, Std+Mod 2.7 / 5.3, Std+Std 2.9 / 3.6. In order:
  1. Pluck oscillator - BUILT 2026-12-15 (prophPluckOsc notes): the program word-exact, the host words' laws read off a sweep (§10); Pluck 7.3 / 10.7 -> 4.1 / 6.5. Still off: A11 A34 A43 B19 B50 B51 (wave-shaper feedback, mixer levels on EG4, CC#16/CC#3/LFO on Position and Loss); look at those mod routes next
  2. Brass oscillator - BUILT 2026-12-15 (prophBrassOsc notes): the program run instruction by instruction. A03 A09 A19 A35 spectrum 21.9 / 17.6 / 21.2 / 18.8 -> 0.8 / 5.1 / 1.1 / 4.3. Still off: A19 speaks 0.3 s late (pressure law with EG1 + source 3); A09 A35 pitch 20-40 cents sharp; A35 +4 dB; the Float path runs the fixed program too
  3. Release tails - they were the Reverb, BUILT 2026-12-16 with the Distortion (fx notes §8-§13): envelope A03 10.1 -> 2.7, A05 20.6 -> 4.0, A19 14.7 -> 3.9, A53 12.3 -> 0.6; Distortion B52 B11 B06 spectrum 23.4 / 17.2 / 9.6 -> 0.9 / 3.6 / 0.6; the bank 3.1 / 5.6 / 4.8 -> 2.7 / 4.9 / 3.2 (level / spectrum / envelope). With the reverb on both sides the reverb programs' level column now shows their voices' own error: Reed A10 A17 B01 -6 to -8, A39 Neo Bell +15, B25 Neo Clav -9.5
  5. Noise: the reference's noise has 1-2 dB more below 2 kHz and 1 dB less above 8 kHz than white; level within 0.2 dB at LPF 99, 2.4 dB low at LPF 3
  6. Waterphone and bell programs (A07 B23 A39 A55): Comb/VPM with Mod, levels 5-15 dB off
- A001 Airworks: the Reed oscillator built 2026-12-15 (pitch, envelope and level within a few dB of the reference; harmonics 2-4 6-12 dB low, right channel 8 dB low). mixer noise built 2026-12-15 (prophVoices notes §32); A/B again
- Brass and Reed: Pressure EG selector was one off (fixed 2026-12-15: 0 Off, 1-4 EG1-EG4, 5 P.EG); check the Comb's feedback EG +1 the same way
- Brass Noise Level sits at byte 193 in the page table: check it against a readback, as the Reed's 192 was wrong (190)
- Then the ranked list from the Bank A 0-23 A/B (2026-12-15), re-rendered with the controllers parked at zero (below): the mixer's noise and feedback bus; EG/LFO/mod routings in general; Filter 2; the effects; Brass, Reed and Pluck; pan modulation and the output level
- EG/LFO details not built (EG time key tracking, both resonance modulations, the Amp EG's key time and the Pitch EG built 2026-12-16): the mixer's Output2 modulation and its Noise and Feedback; the instrument starts a voice ~38 ms after the note-on (not reproduced); LFO Mode BOTH's difference from ON (none found; LFOs otherwise built exact 2026-12-16, modulators notes §3-§6)
- Pitch section built 2026-12-16 from the reference's pitch words (voices notes §34-§40): bender ranges and steps, After Touch bend, Frequency Offset, Pitch Slope, the pitch limits, scales, the program's portamento. Open: scale types 9-13 read as nothing or almost nothing; CC#5 moves the portamento Time on the instrument (centre = none), not read here
- Std+Std basses (2026-12-15): Output Level, wave shapers and mixer Feedback built; ten of eleven within 3.6 dB in level and 6.7 in spectrum. Open: A58 reads -6 dB because its OSC 1 and Sub beat (a few cents apart on both sides, so the sum depends on when the note lands - compare it over several notes); B42 1.5 dB loud with its effects off; B04, B20, B36 lows +4-5 dB
- Pitch bend moves the filters' key tracking on the instrument (+2 semitones of bend = +2 cutoff steps on B52); ours tracks the note only
- Performance Editor knobs: B52 moves its Filter 1 cutoff with CC#19 (0 = 10 steps down, 64 = 20 up from where it rests) though no source names it - find how the five knobs are received and what they edit (PE Knob Parameter / Left / Right / Curve, PE Nob values)
- Controllers (2026-12-15): every CC source and After Touch read from the host, unipolar, checked on B52 (CC#16) against the reference; still to check: Wheel 3 +/- (CC#2/#3), Ribbon Z (CC#17), Foot Pedal (CC#18) and After Touch on programs that use them, the foot switch and damper, and pitch bend moving the key tracking
- Reference renders must set the controllers first: the reference's wheel (CC#1) rests at the centre, which put A000's OSC 1 a tritone flat and moved every CC-modulated level. Recheck laws fitted from renders that did not (the VPM key track, MOD's Sync fade)
- Compare factory programs that use each oscillator model (Std, Comb, VPM, MOD, Brass, Reed, Pluck) against the reference's renders of the same programs (CT 2026-12-15)
- Decode the stages after Filter 1 (filter notes §9: FILTER_OUT stands for them); then compare loudness with the reference
- Read a bank dump (4C) once one is to hand; confirm its header (patch notes §2)

- Amp EG times and segment curves (approximate now: envelope notes §10)
- Filter 2, filter routing and Input Trim (Filter 1 is done: filter notes)
- Cutoff law at fine resolution for modulation (the instrument computes it; the 100-step table is interpolated now)
- Cutoff key tracking, EG, LFO and modulation-source inputs to the filters
- The mixer, the amp stage before it and the output stage
- Fixed-point and anti-aliased floating-point paths for each new stage, as the filter has (Maths, Anti-alias)
- Define a repeatable Prophecy capture set and document its calibration and signal path
- Replace inherited program handling with a Prophecy-appropriate state and patch workflow
- Rebuild the remaining panel pages around the Prophecy signal structure (OSC, FILTER, AMP EG and GLOBAL are up)
- Read the reference's own words before fitting: find the oscillator's clock, phase and stream words in the firmware probe, fold the stream on the master's logged phase, and compare sample by sample with a fixed start phase (the method that brought TiAlike's synced oscillator to sample level, 2026-12-02)
- B037 Greasy Comb (Comb+Mod) silent here, -53 dB on the reference: its comb rests at Feedback 99, which lets nothing in (combOsc notes §7); find what the instrument's comb holds there
- Comb priming (2026-12-16, combOsc notes §7) fixed Kentar (-30 -> -3 dB) and Feedback 99; B33 OUTBACK-HoldLowC got 2 dB louder in the bank render, though it matches within 1.5 dB at key 60: check it at its low key
- Brass: B088 Trumpbone and B083 Piggy Horn (type 3, pressure on EG2 at low intensity) 20 dB quiet. The words match; the bore's state before the note does not: the instrument rests it on a non-zero lip gain (0.26 x the type's for Trumpbone, 0.53 for Piggy Horn) whose law is still to find (brassOsc notes §6)
- Brass pitch drifts 15-68 cents by type (seen from another instrument's comparison, 2026-12-16): check against the reference
- A001 Airworks: echoes 6 dB louder than the reference (Delay Time 31, Feedback 50, High Damp 60); check the delay's feedback and balance laws
- Pluck spectrum outliers in the extra banks: D067 Plucked, D040 Wood Plucker, C046 Dancing Dust, B079 Mallet Bars, C123 Reso Pluck, B100 Zircron Marimba (30-37 dB); also B036 UK State, C070 Flashback
- The older effects section (Chorus Send, Delay, Reverb, Distortion Level, EQ Bass/Treble, Pan) no longer reaches the sound: remove its parameters, or map them onto the program's
- Check the stored offsets of the remaining source selectors (Pressure LFO, Pressure EG): Chorus LFO Select held 7-10, like Mod.LFO
- A000 has some sub-50 Hz/DC content the instrument lacks (0 Hz frame peaks); find which stage makes it
- A000's pan swings about 4 dB wider than the reference's at Intensity +78 (+50 and +99 agree): check the intensity law and LFO2's range
- Pan 0 sounds right, as in the reference, and its chorus sides follow it: confirm the sides on an instrument
- Wave shapers and the mixer's Feedback built 2026-12-15 (voices notes §29, §30). Still to do: the shapers' modulation checked against the reference (Input Gain and Shape Mod.Source); the Feedback levels' own modulation; anti-alias does not oversample the shapers
- Program parameter numbers for the reference: plain params are the dump index - 147; OSC-specific ones 1<<12 | id, and the Standard OSC's Wave Form LFO/mod are ids 393-396
- OSC 2 Standard (voices notes §33) made a few presets brighter while improving the rest: A14 Slowaway / D010 Slow Away Poly (Square, Edge 99, Wave Form mod), D007 Silk Winds (Ramp 99 + Wave, Form mod by LFO) - compare OSC 2's words with OSC 1's for the same settings
- Negative reed modulation on the Reed wraps in the instrument (reedOsc notes §10): not reproduced, no factory program uses it
- Found by Z1Alike, to check against the reference before carrying over (each a structural behaviour the Z1 showed, 2026-12-19):
  1. Mixer and Feedback levels: the Z1 squares the level word (z1 notes, a mixer at 35 was 9 dB loud on a linear law); ProphAlike's Noise at 50 matched linear - sweep 99/50/35/10 on one source; may explain the 5-15 dB level outliers
  2. LFO Key Sync Off: on the Z1 an idle voice's LFO runs on, a program's arrival restarts every LFO at phase 0, and the LFOs run while the plug-in sleeps; ProphAlike freezes them
  3. DC blocker after the effects, not before: before the Distortion's clip it tilted a saw and added a false 2nd harmonic on the Z1 (-26 dB against -39); re-check B52, B11, B06 after moving it
  4. The Sub's start phase: random per program arrival on the Z1, held across notes; bears on A58's -6 dB (OSC 1 and Sub beat) - compare across arrivals, not notes
  5. Amp gain from silence taken at once rather than gliding up from 0 over 128 samples (the Z1 is at full level within half a period at Attack 0)
  6. Feedback tap: each Amp's word saturated on its own and summed wide, rather than clamping the sum (PARA, both Feedbacks near 99)
  7. Sync master when OSC 1 is VPM or Comb: ours takes their sample, the modOsc notes say Sync follows OSC 1's phase
  8. VPM modulator start phase: random per note on the Z1, 0 here
  9. Octave and Semi Tone move the key before the Pitch Slope, Fine after (prophVoices.c's sloped_key takes the key alone): on the Z1 a slope of 0 plays the Center Key's own pitch whatever the Octave (key 60 at 16', Center Key 96: 2093 Hz; here an octave lower) - play a slope-0 sound at two Octaves on the reference
