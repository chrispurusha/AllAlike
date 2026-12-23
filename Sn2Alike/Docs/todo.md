# Sn2Alike todo

## Known anomalies (2026-11-22, at the beta)
FLOAT against FIXED: 1421 programs compared, median 0.012 dB, 46 more than 3 dB apart in level or in tone. "Steady" checks
of short sounds mean nothing: look at the first 50 ms.
- Attack transients on short sounds: Jungle Sine (file entry 50) 9 dB low in FLOAT in its first 20 ms, entry 168 1.9 dB; the decays agree
- Jungle Sine is silent after 0.1 s in both, with the amp's Sustain at 127: check on the instrument
- Noise into a resonant filter: CHIRP 7 (1172) and REZ1 (1162) about 4 dB apart, level with the noise off; part may be the noise's own chance
- Sync: Geigerscape (441) 7 dB, 1.2 dB with Sync off
- Self-oscillation: Self Osc (213) worst on tone, no one feature explains it; Velo Spitz (289, 1107, 1157, one sound stored three times)
- Electo Koto (257): 49 dB apart, no one feature closes it
- Entries 83 and 108 worse in tone than in the run before (7.0 and 3.3 dB); 32 programs in all are more than 1 dB worse than that run, not looked into
- Tone or attack, cause not found: Pocket stylofone (191), Radar>Comms (230), Basse (320), Filter Sweep KHz (161), 223, 682
- FLOAT still on measured constants where FIXED has words: the filter-bypass level, the filter's frequency scale and top
- FLOAT starts a glide about 0.3 ms before FIXED (sn2Voices notes §12c)
- 2026-12-22, all 1424 again: median 0.011 dB, 15 more than 3 dB apart in level (74 in some octave); wheel and pressure up, 33
- The first half millisecond of a few hard notes is brighter in FLOAT (266, 403, 475, 1176): the filter there starts settled
- Noise shut by the wheel (1380, 1409, 1125): the oscillators' own hiss that is left is 7 dB lower in FLOAT, 15 dB under the noise
Against the instrument:
- Attack 127 reads 19.1 s by the law against about 13 s measured once

- 2026-12-23, a phrase: 38 of 1424 more than 3 dB apart, 14 with the LFOs keyed - Formula Spit (its tail, below -85 dB), CHIRP 3 and 7, CrystalSimmer, Burbler, REZ3, Wah 2, Breakdown Kick, DistortOrgan and Fuller Organ (FLOAT 1 dB low), Noise Sweep 5, Pulsebass, Pluck Knows
- A held note, 2026-12-23: 223, 356, 230, 1143, 1106 more than 3 dB apart in level
- Against the reference, still 3-6 dB after three takes: Self Osc (its start), String Shot; Rez FX 11 (its noise). Ensemble programs (U-no Bass 1, WidthBass) differ by chance: ours start each voice's oscillators scattered, a freshly started reference has them all at one phase, 3.5 dB louder on three oscillators in tune
- Not compared as phrases: effects, mono and stolen voices, unison beyond the programs that store it

## First
- Tails: swap two voice sets at a change of sound instead of copying about 1.4 MB (voices, the fixed set, the effects) on the audio thread - ProphAlike plugin notes §18 (2026-12-16); matters most on the MPC
- CPU on the MPC (owner 2026-12-11): Sn2Alike uses a lot of it there - profile and cut it
- **Fixed-point option** - BUILT 2026-11-22; its words are the instrument's own (sn2Twin notes §8). Still to do: VCO drift
- Oscillator Sync, Sync Skew, Formant Width and Env 3 / wheel to Sync BUILT in FLOAT 2026-11-22 (sn2Osc notes §5-§7, checked against FIXED; the wheel checked against FIXED). Still: the restart's softening above 8 kHz (ours up to 1.8 dB bright); square above Sync 120 (1.7 dB low at 127); A007's release tail stops sooner than FIXED's
- Converge FLOAT on FIXED (the reference; the instrument decides): 46 of 1421 programs more than 3 dB apart. A007 and A026 held are up to 5 dB out; A023 in the middle
- A001 (owner 11-22): FLOAT now within 2 dB of FIXED in every octave band (Skew); compare both with the instrument, arpeggiator off. It does not use unison (an earlier note misread its byte)
- A024 (owner 11-22): the voice vanishing in FIXED was not reproduced; FLOAT, FIXED and the instrument now agree to 1-2 dB dry. Osc 1 and 3 beat to near silence every 2-3 s on all three. Listen again
- A011: matches the instrument dry, 2026-11-22
- Envelope Delay BUILT 2026-11-22 in FLOAT (FIXED had it): check against the instrument (hw/envdelay captures, 11-08)
- Anti-alias (Global, built): find why more Soften aliases more (-84 dB at Soften 0, -66 at 64, A4)
- Oscillator: Hardness; the stretch law is exact since 2026-11-22 (sn2Osc notes §2)
- Performances not read
- `Docs/code-notes/` came across from TiAlike with the code: rewrite each as its file changes
- Panel: named drop-downs for modulation sources and destinations, waves and other numbered choices
- Resampler: uses SynthLib `audio/synthlibResample.c` for now; to merge with GenBridge's (SynthLib TODO)
- Envelopes: Env 2 and 3 Sustain Time and Rate are built on the amplifier's law, not checked on their own; then filter and pitch routes
- Release 0 ends about 4 ms later than the instrument's
- SuperStrings1 about 18 dB loud, sustain falling about 55 dB/s while held: cause not found (its Sustain Time and Rate are default)
- Glide: the start from the pitch reached and the rates are confirmed on the instrument (2026-11-22); Auto in poly built as Normal 2026-11-22 (notes §12b)
- Voice pool: UNISON BUILT 2026-11-22 (voices notes §24). The instrument has 24 voices (CT) and steals the lowest-ranked; the plug-in has its Voices setting, the oldest let go first. A setting of 24 as the instrument's pool, and its exact ranking, are left
- "Pass to effects" (an audio input straight into a program's effects): its place in the program is not found; an input through an open filter does nearly the same
- Output clip: placed last; whether the voice sum saturates at the same point before the effects is not known
- Peaks: one note reaches about twice our peak on the instrument's model at the same rms (A001 0.46 against 0.21): the attack or a phase
- Level meters at stages, as G2Alike's: voices, filter, effects, output; then the same on the other Alikes
- Master Volume's law on the instrument, and where it sits: built as plain dial/127 after the ceiling
- Volume 127 with Distortion on: the instrument is 2.5 dB up on 84, here level
- Crest factor: the instrument's chords peak about 1.7x ours at the same rms, so it reaches the ceiling sooner
- Voices peak about 3 dB above the instrument in A001: drives Distortion and the ceiling harder; look at oscillator start phases and the Osc mix law
- A001 voices: 22-26 dB dark above 3 kHz with Sync off; Sync, then whatever else
- Q Normalise: check again against the instrument (Overdrive is FIXED's own law since 2026-11-22, sn2Filter notes §5)
- Link: the SysEx ID from the identity reply (hardware notes §4, built 2026-11-08): check on the instrument that choosing the port sets it
- Outliers after the LFOs: Vanilla group -3 dB, TB1, BubbleArp, China Cymbal, Ride 2, A Syncy Feeling, RainPicks, Timpani
- FM built 2026-11-12 (voices notes §18). Still out: Elect Hi Tom 2 and Ride 2 (square modulators at 111 and 66) are no closer with FM on - look at what else they use; look at whether the level routes (voices notes §19) scale the depth as the level does
- Arpeggiator: A001 stores it Off though the instrument stepped a held C - check the instrument's own Arp switch; whether a new transpose key moves a step already sounding
- Mixer level routes (voices notes §19): checked on Env 2 to Osc 1 only; the LFO and Env 3 routes and the ring and noise slots take the same law untested
- Filter Oscs Bypass: whether the ring products go round the filter with the oscillators
- Free LFO restart: whether it restarts under held notes too, and S+H's start

- Same key again (11-16, Square Basics A16 against the reference, effects off, six C4s 0.2 s apart in the release): Osc Trigger Percussive's re-strikes carry 5-10 dB more above 8 kHz at the note-on than the reference's (-45..-47 against -52..-61 dB re peak); Ensemble within a few dB. The reference restarts something too - find what (phase, envelope from its level, voice) before changing it. Then declick what remains: FLOAT zeroes the phases and the 4x filter history on a sounding voice (a naked step), FIXED clears the whole voice (`../../Docs/osc-reset-survey.md`)
- Square Basics (A16) held: 19 dB less above 8 kHz than the reference (-100 against -81 dB re peak) - the oscillator's top end or the filter
- Aftertouch (11-16): no pressure parameter yet - the Supernova takes it as a modulation source; add it with the routes, poly pressure included (Nl3Alike/TiAlike/Pulse2Alike take it since 11-16)
- Tails: a tail still ringing when another change of sound replaces it is cut, a tick; fade its last 5 ms out under the new sound, as ProphAlike's `tail_drop()` does (2026-12-22). Its let-go should also skip notes already released
