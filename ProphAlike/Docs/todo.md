# ProphAlike todo

## Paused 2026-12-23: where it stands
Scored on a phrase (a chord built up and let go, a soft short note, a hard high one) as well as a held note; each program as six of our
takes against two of the reference's, so that chance phase drops out.

- Banks A and B (128): best take median 2.35 dB, 90 % under 4.4; the reference against itself 2.0 and 4.3 over the same phrase
- Built this round: the EGs step as the instrument's (modulators notes §2a, §8, §8a), a slurred string keeps the struck key's decay (pluckOsc §10), the reed's pressure follows OSC 1's own key (reedOsc §3b), its bore sounds between notes (reedOsc §11), the brass's gate word
- Next, furthest above chance: Prophecy Organ (6.6), FrenchHorn's first note (13 dB too loud in its first 0.3 s: the bore speaks at once, the reference's swells), Airworks and Reedfife (4.4; their Wah), TenorSax2's soft-to-hard restart (-12 dB), Tablann (modulated string loss), JazzGtr, Groove Kit, Grungy, Not UnLucky
- Trumpbone 3.5 -> 4.4, Euroreed 2.1 -> 3.3, Arko Celloish and Fluteish 0.5 worse with the new EG steps: look for what the old timing hid
- SQ Bass, The Sine, SunriseSyncLead, Mini 700s: any small change to either side closes the gap, so chance phase between their oscillators
- Z1Alike shares this modulator, reed and brass code: check on the hardware before carrying the steps, the key law and the resting reed over

## The list

- Program A000 first (owner 2026-12-15): built so far OSC 1, OSC 2 (MOD), the sub and the mixer's Output1, matching the reference with the rest switched off. EG 1-4 and LFO 1-4 with OSC pitch modulation built 2026-12-15. Filter 1's modulation built 2026-12-15, and Filter 2, the routing and Amp 1/2 the same day. Wah, Chorus and Delay built 2026-12-15, the 2-band EQ and output pan the same day. OSC 1's Wave Form LFO built the same day. A000 is complete as far as the reference can tell: it routes the Pitch EG nowhere, and its wave shapers change it less than two identical notes differ. Next: A001
- State of the match (2026-12-22, 450 programs): level 1.1 dB, spectrum 2.3, envelope 2.1 from the reference on average, the median level 0.0. Most of the worst left depend on what played before on the instrument itself (free phases, noise bursts, strings with Release 99); check repeatability before chasing one
- Where OSC 1 and the Sub share a pitch, ours start in phase, the loudest case (voices notes §8): decide whether a free start should sit a quarter cycle apart instead
- Bank-wide A/B (2026-12-15, all 128 programs, key 60, controllers at rest; level ours-reference, spectrum = mean band gap in dB). Mixer rebuilt the same day (prophVoices notes §31-32): every input's two levels with their modulation, the Noise filter, so A05 A10 A12 A50 B35 B45 B61 (silent before) play. By oscillator model, mean |level| / spectrum: Brass 15.2 / 12.6 (4 programs), Pluck 7.3 / 10.7 (23), Reed 3.3 / 7.1, Comb 3.4 / 6.0, VPM 2.4 / 7.6, Std+Mod 2.7 / 5.3, Std+Std 2.9 / 3.6. In order:
  3. Release tails - they were the Reverb, BUILT 2026-12-16 with the Distortion (fx notes §8-§13): envelope A03 10.1 -> 2.7, A05 20.6 -> 4.0, A19 14.7 -> 3.9, A53 12.3 -> 0.6; Distortion B52 B11 B06 spectrum 23.4 / 17.2 / 9.6 -> 0.9 / 3.6 / 0.6; the bank 3.1 / 5.6 / 4.8 -> 2.7 / 4.9 / 3.2 (level / spectrum / envelope). With the reverb on both sides the reverb programs' level column now shows their voices' own error: Reed A10 A17 B01 -6 to -8, A39 Neo Bell +15, B25 Neo Clav -9.5
  6. Waterphone and bell programs (A07 B23 A39 A55): Comb/VPM with Mod, levels 5-15 dB off
- A001 Airworks (checked 2026-12-22): its delay is within about 1 dB of the reference alone and with feedback; what differs is where the free LFO has the chorus, and the Wah, 1 dB loud in the note and up to 3 in the echoes
- Brass and Reed: Pressure EG selector was one off (fixed 2026-12-15: 0 Off, 1-4 EG1-EG4, 5 P.EG); check the Comb's feedback EG +1 the same way
- Brass Noise Level sits at byte 193 in the page table: check it against a readback, as the Reed's 192 was wrong (190)
- Then the ranked list from the Bank A 0-23 A/B (2026-12-15), re-rendered with the controllers parked at zero (below): the mixer's noise and feedback bus; EG/LFO/mod routings in general; Filter 2; the effects; Brass, Reed and Pluck; pan modulation and the output level
- EG/LFO details not built (EG time key tracking, both resonance modulations, the Amp EG's key time and the Pitch EG built 2026-12-16): the instrument starts a voice ~38 ms after the note-on (not reproduced); LFO Mode BOTH's difference from ON (none found; LFOs otherwise built exact 2026-12-16, modulators notes §3-§6)
- Pitch section built 2026-12-16 from the reference's pitch words (voices notes §34-§40): bender ranges and steps, After Touch bend, Frequency Offset, Pitch Slope, the pitch limits, scales, the program's portamento. Scale types named 2026-12-22 (voices notes §39); was: types 9-13 read as nothing or almost nothing; CC#5 moves the portamento Time on the instrument (centre = none), not read here
- Std+Std basses (2026-12-15): Output Level, wave shapers and mixer Feedback built; ten of eleven within 3.6 dB in level and 6.7 in spectrum. Open: A58 reads -6 dB because its OSC 1 and Sub beat (a few cents apart on both sides, so the sum depends on when the note lands - compare it over several notes); B42 1.5 dB loud with its effects off; B04, B20, B36 lows +4-5 dB
- Controllers (2026-12-15): every CC source and After Touch read from the host, unipolar, checked on B52 (CC#16) against the reference; every source from 13 up checked against its controller 2026-12-22; still to check: the foot switch and damper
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
- Read the reference's own words before fitting: find the oscillator's clock, phase and stream words in the reference, fold the stream on the master's logged phase, and compare sample by sample with a fixed start phase (the method that brought TiAlike's synced oscillator to sample level, 2026-12-02)
- B037 Greasy Comb (Comb+Mod) silent here, -53 dB on the reference: its comb rests at Feedback 99, which lets nothing in (combOsc notes §7); find what the instrument's comb holds there
- Comb priming (2026-12-16, combOsc notes §7) fixed Kentar (-30 -> -3 dB) and Feedback 99; B33 OUTBACK-HoldLowC got 2 dB louder in the bank render, though it matches within 1.5 dB at key 60: check it at its low key
- The older effects section (Chorus Send, Delay, Reverb, Distortion Level, EQ Bass/Treble, Pan) no longer reaches the sound: remove its parameters, or map them onto the program's
- Check the stored offsets of the remaining source selectors (Pressure LFO, Pressure EG): Chorus LFO Select held 7-10, like Mod.LFO
- A000 has some sub-50 Hz/DC content the instrument lacks (0 Hz frame peaks); find which stage makes it
- A000's pan swings about 4 dB wider than the reference's at Intensity +78 (+50 and +99 agree): check the intensity law and LFO2's range
- Pan 0 sounds right, as in the reference, and its chorus sides follow it: confirm the sides on an instrument
- Wave shapers and the mixer's Feedback built 2026-12-15 (voices notes §29, §30). Still to do: the shapers' modulation checked against the reference (Input Gain and Shape Mod.Source) ; anti-alias does not oversample the shapers
- Program parameter numbers for the reference: plain params are the dump index - 147; OSC-specific ones 1<<12 | id, and the Standard OSC's Wave Form LFO/mod are ids 393-396
- OSC 2 Standard (voices notes §33) made a few presets brighter while improving the rest: A14 Slowaway / D010 Slow Away Poly (Square, Edge 99, Wave Form mod), D007 Silk Winds (Ramp 99 + Wave, Form mod by LFO) - compare OSC 2's words with OSC 1's for the same settings
- Negative reed modulation on the Reed wraps in the instrument (reedOsc notes §10): not reproduced, no factory program uses it
- Hardware link BUILT 2026-12-21 (hardware notes): sends the sound to the edit buffer, reads A00-B63, identifies the global channel; the messages were checked against the reference's replies only, never against an instrument
- Found by Z1Alike, checked against the reference 2026-12-21 - all done or not applying: mixer levels (linear words, voices notes §31), DC blocker (a DSP2 coefficient, before the effects as here), amp glide (the reference's own word), Octave/Semi after the Pitch Slope (as here), the filter ceiling after key tracking (one clamp of the sum, as here), Pluck excitation and loss (the reference's own words, pluckOsc notes §10), free LFOs run through silence and restart when a program arrives (BUILT, voices notes §50, checked on a render of ours), Standard, Sub, MOD and VPM oscillators run free (Osc Trigger ENSEMBLE by default, voices notes §8: the instrument never writes a phase at a note-on), Sync follows OSC 1's phase only when OSC 1 is a Standard (as here, read from OSC Sets 3, 6 and 8), the Feedback tap (one saturation of the summed Amps, as here; each mixer output now saturates too, voices notes §30)
- Undo of a performance knob changed in one quick click (a double click to its default) may bring back the knob but not the dials it moved: they move a block later, after the undo step has closed
- User Scale 2, a value for each key, has no editor; whether the Scale Key turns User Scale 1 is taken, not traced (voices notes §39)
- MPC: the SDK's checker says Arp Step, Step Velocity and Step Gate do not come back from a saved chunk (2026-12-22). Expected: Arp Step only chooses the step shown and is not saved, the patterns are; save the step too if a clean report is wanted
