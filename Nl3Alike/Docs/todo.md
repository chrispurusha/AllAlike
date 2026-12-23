# Nl3Alike todo

## First
- Dual Sine restarts its phases on every note, a sounding voice too, as the instrument does: declicked with Osc Reset On (2026-12-22, voices notes §56), a naked step with it Off - owner's call whether to soften it there too
- Priority (CT 2026-11-14): programs 2-4 (String Pad, Happy ending, Ethereality) - Unison done; multi types 1, 4, 5 and the Sine's Shape done (filter notes §15-16, osc notes §12) - vibrato BUILT 11-14 (voices notes §31; source 1 = aftertouch, 2 = wheel); what reaches the second cutoff (Filter 2 Env, key track, LFO to Filter 2) measured, then the Sine's Shape (program 4); vibrato later
- Modulation (CT 2026-11-14: first): LFO 2 to Resonance and Pan, Invert on the positive-only destinations, LFO to Osc Mod once Osc Mod exists (pitch, filter, Shape, Osc Mix and Amp done, voices notes §21-22); keyed start phase (Env single cycle BUILT 11-20, voices notes §37)
- Modulation: what the Mod Env's Amount 127 does to pitch (the offset reads zero); its destinations are built bar FILT 2 (OSCMOD is built: voices notes §39)
- Morph: aftertouch BUILT 11-14 (channel pressure, the wheel's law assumed - measure it); the Control Pedal as a source; whether a morphed knob is clamped to its range before or after the groups add
- Check the switch names against the instrument (stored value = panel position is measured; the names follow the
  manual's order)
- Replace the placeholder engine section by section: oscillators, envelopes, LFOs, then FM, sync, morph
- Filter: Classic BUILT 11-14 (filter notes §13; its resonant peak ~6 dB high at Resonance 100); Early lead (Classic, Freq 13) still 18 dB dull from h3 up - its filter envelope / key track lift, not the filter; Distorted LP 12/24; the multi modes (LP/HP 6, BP 12/24, BR done, notes §9-14)
- The host's block size changes the modulation's steps (they follow the block): a few programs with fast modulation differ by some dB in one octave band between blocks of 17, 64 and 512 (found 2026-12-23, older than that); step on a fixed grid of the voices' own
- Filter, FLOAT arithmetic: the 6 dB modes and band-reject part from FIXED at cutoff 127 with a near-full-scale input, where the stage saturates chaotically - check by ear whether it matters, else find the step
  (HP-LP series/parallel, LP-BP, BP-BP, Multi Peak, Multi Notch) with the second cutoff
- Filter: check against the instrument on the rig (QU-24 9/10) - responses and self-oscillation level
- Fixed point beyond the filter, per the Arithmetic parameter
- Oscillators: sync BUILT 11-14 (osc notes §13, saw measured; check pulse, triangle and sine against the instrument); Osc 1 Noise BUILT 11-16 (osc notes §15, matches the instrument); Osc 2 Noise BUILT 11-20 (§20; synced Osc 2 Noise, routine not read), Noise 3's colour (noiseSoften never set), Dual Sine
- Pulse width modulation (osc notes §11): the LFO and modulation-envelope depth on the width word is a placeholder
- Pitch (osc notes §8): fractions of a semitone - their resolution
- Unison (voices notes §26) built; still to match: the 6-tap kernel's correction term, the reads' start on a new note, and whether Unison off really bypasses the ring (no fixed fractional delay)
- Remove Q Normalise (Sn2Alike's; does nothing now); replace the Dist dial's placeholder saturator with the
  Distortion the instrument has (Flt Dist, and the Distorted LP modes)
- The MIDI link: knobs (11-16) and switches and Filter Type (11-20) go as CCs (plugin notes §14) - check by ear on the instrument that a sounding note follows a switch change
- Panel: the pages for the Nord Lead 3's sections
- `Docs/code-notes/` came across from Sn2Alike with the code: rewrite each as its file changes
- Octave Shift with Filter Keyboard Track on: check the track follows the shifted note (voices notes §33, assumed)
- Rank against the reference (11-21; the blame tool now averages wheel 0/64/127 and scores envelope and waveform too; lower is closer): 1:43 Icisematta 31 and 1:46 Arp 29 (both arpeggios: the arpeggiator is BUILT 11-21, arp notes - re-rank them), 1:35 Tonewheel 13 (chord voices at free phases; envelope 4-7 dB off), 1:20/1:23 Hard Wind 12, 1:32 TB Bass 12, 1:29 Angeles 10, 1:40 VoiceSound 11, 1:28 DXexpress 5, 1:37 IonoSPHERE 6.5, 1:5 Mod Wheel Sweep 5.7 (14 at wheel 0, under 2 at 64 and 127)
- Owner A/B 11-21b: 1:22 matches the hardware on average (its two oscillators' free-running phases move h3 by 17 dB note to note, on the hardware too). 1:27 FIXED: the keyboard morph takes the octave-shifted note (voices notes §33) - simplified 1:27 within 1.0 dB of the hardware (was 5.7), as stored 2.2 (was 4.6); the rest: Unison
- Owner A/B 11-21: Dist LP darker - FIXED by the filter's input scale (voices notes §19; 1:8 within 0.4-0.7 dB of the hardware). Still open: 1:17/1:18 multi mode (+3-6 dB brighter above 1-4 kHz on the hardware; the instrument runs $1228/$1262 there), 1:14 (5 dB off over harmonics: its Dual Sine/DFM), 1:26 maybe missing modulation, 1:21 very slightly different
- Blame round 3 (11-21): morphs follow the knob's field (voices notes §45, 1:28 36.7 -> 8.8), Mod Env AR plain on one-way destinations (§41, 1:28 -> 5.3), LFO 2 to Resonance and Pan (§46), Chord Memory (§47, 1:35 25 -> 13.4)
- Blame round 2 (11-20): synched noise (osc notes §22, 1:18 36.3 -> 2.2), Noise3 (voices notes §44), envelope Invert (§43), multi types 0, 2, 3 (filter notes §20, 1:17 21.8 -> 1.6), Dual Sine FM depth confirmed right (non-harmonic test within 1 dB). 1:8 is right bar Dist LP (score 0.1 with it off)
- Blame (11-20, private tool against the instrument's arithmetic; score = octave-band shape + level): 1:15 11.5 -> 2.7 (LFO Invert, slope-0 band pass), 1:1 7.5 -> 1.8 (Shape modulation as the sync pitch), 1:14 21.5 -> 4.3 (Mod Env AR, LFO Env mode one-way, Osc Mod FM/DFM half depth), 1:11 -> 4.1 (Dual Sine FM depth left), 1:9 6.5 is mostly two same-pitch saws' free phases. Next: 1:8 (blame with Dist LP off: the tap is unreliable with distortion), 1:14 and 1:11's remaining Dual Sine FM depth, Mod Env and Filter Env Invert
- Owner A/B 11-20, bank 1 (what each uses that is not built):
  - Dual Sine BUILT 11-20 (osc notes §19) - recheck 1:1 TD Style Lead, 1:11 IonoSPHERE, 1:14 ElecGit, 1:22 FMorgan2; Dual Sine FM's depth still 1-4 dB apart from the instrument's arithmetic - trace the phase words sample for sample
  - Dist LP BUILT 11-20 (filter notes §17) - recheck 1:8 Distorted Lead and 1:14 ElecGit
  - 1:8 Distorted Lead (CT 11-20): mod wheel tracking not quite right - its wheel morphs Freq 1 by +98 from 39; the instrument's cutoff rises straight on past knob 127 where ours jumped fully open: FIXED 11-20 (filter notes §4), recheck
  - 1:11 IonoSPHERE: DFM into Dual Sine now agrees with the instrument's arithmetic wherever the result does not hang on the oscillators' start phase (osc notes §17) - listen again against the hardware
  - 1:11 IonoSPHERE (CT 11-20): Osc 2 out of tune, ours about an octave off - Carrier with Partial is a partial ratio (9x the note here, ours played +9 semitones), FIXED 11-20 (osc notes §19); recheck
  - 1:9 Early lead (CT 11-20): glide missing - Glide Mode 2 = Auto (legato only) confirmed on the instrument; the glide is now the instrument's constant rate (voices notes §12, BUILT 11-20) where ours was a near-instant fixed time: recheck legato
  - Osc 2 Noise BUILT 11-20 (osc notes §20) - 1:20 Hard Wind is noise now but quiet (-53 dB): recheck its level against the instrument
  - Osc Bypass BUILT 11-20 (voices notes §38) - recheck 1:22 FMorgan2
  - 1:1 TD Style Lead (CT 11-20, after glide): still glides less than the hardware - its Osc 2 has Keyboard Track off (fixed at C3, the DFM modulator), which was not built; BUILT 11-20 (osc notes §21): recheck
  - 1:1 TD Style Lead (CT 11-20, after Dual Sine): sounds as if ours is missing some modulation - it has Mod Env to Osc Mod (DFM, Amount 11) on a Dual Sine FM Osc 2, and vibrato: check both
  - 1:1 closer than 11-16 but "the hardware has some extra filtering" (LP 12, Freq 85, Res 0) - after Dual Sine, compare the top octaves
  - 1:9 Early lead close, the hardware's attack softer (Amp Attack 27, Filter Env Attack 38, Classic filter): check the attack laws
  - 1:15 Open Air (CT 11-20, after Env mode): still sounds as if our filter is more closed - band pass at slope 0 is its own routine, BUILT 11-20 (filter notes §19), was playing as the much steeper 12 dB band pass: recheck; and LFO Invert on one-way destinations flips the wave (voices notes §40) - blame score 11.5 -> 2.7. Check Mod Env and Filter Env Invert the same way
  - 1:15 Open Air: LFO 2 in Env mode (one cycle, then held) BUILT 11-20 (voices notes §37) - CT heard ours sweeping like a repeating saw; recheck, and the instrument's cycle about 8% shorter than ours at Rate 27
- Owner A/B 11-16, bank 1 against the instrument:
  - 1:2 String Pad: louder on the instrument (unison?); 1:3 Happy ending explained by the Osc Mix law, FIXED 11-16 - recheck both
  - 1:7 Self Mod Filter: louder in Nl3Alike
  - 1:15 Open Air: very different - a missing feature?
  - 1:17 Icisematta: tonally different
  - 1:18 Albatross: zipper/tick in Nl3Alike
  - 1:19 ChimeOrch: louder on the instrument
  - 1:21 SawLead: detuning FIXED 11-16 (Osc 2 Partial, osc notes §16) - recheck the ticking; 5-7 dB quiet against the other programs (Classic filter, Distortion 100?)
- Osc Mod: all six types BUILT and checked against the instrument's arithmetic 11-22 (FM/DFM within 0.7 dB at 64-127 once the modulated increment wraps, osc notes §17; DIST and RM within 0.6 dB; DM within 0.8 dB off unison). Still: fixed-point forms of DM/DIST/RM (§18) for Maths FIXED, and a check against the hardware
- Arpeggiator BUILT 11-21 (arp notes): still open - with Chord Memory and Unison; nl3render does not run it
- Read the reference's own words before fitting: find the oscillator's clock, phase and stream words, fold the stream on the master's logged phase, and compare sample by sample with a fixed start phase (the method that brought TiAlike's synced oscillator to sample level, 2026-12-02)
- Tails: a tail still ringing when another change of sound replaces it is cut, a tick; fade its last 5 ms out under the new sound, as ProphAlike's `tail_drop()` does (2026-12-22). Its let-go should also skip notes already released
