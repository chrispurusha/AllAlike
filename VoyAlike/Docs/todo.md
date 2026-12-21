# VoyAlike - todo

One line per item.

## Measure
- Filter: self-oscillation falls at the top alike at every tap (-0.4/-0.7/-1.1/-1.9 dB at 3.6/5.4/7.8/11.1 kHz), the open filter does not - a loss in the loop, not modelled (vyPlugin notes §96)
- Filter: Env Amount is centred on 64 in the code, a Voyager preset's middle (8192) arrives as 63.5 - 0.05 octave low
- Filter: the cutoff-dependent level (+0.7 dB at 6144, -0.6 dB at 16383) - rig or filter?
- Filter keyboard tracking under glide: the owner's Voyager is modified so the cutoff follows the gliding pitch - check, and whether to offer it as an option
- Glide: rate law built (vyPlugin notes §80); check settings below 8192; glide from the last pitch after a program change (design §13); mode 7 against the Voyager (modes 1-6 match, §82)
- Busses (built 12-16, vyPlugin notes §79; pitch depth and dead zone measured): measure the depths into filter, wave, LFO rate; the Mod Wheel bus dead zone; Pot Map destinations not yet wired (§81: octaves, osc 3 Wave and Ext as destinations, phones); osc 3 as an audio-rate source; the PGM shapers; Mod 2; MIDI LFO sync
- Filter Bubbles (preset 1): the bubble's peak is 0.2 octave above the Voyager's and falls 39 octaves a second against 50 (vyPlugin notes §109, §111); Filt Env shaping at full amount does more than squeeze the gain
- Osc 3 on a bus at Wave 4332: the Voyager's jump takes about an eighth of a LO cycle (vyPlugin notes §111)
- Preset 60: the Voyager's amp decay is faster than the plug-in's (vyPlugin notes §108)
- Osc 1/2: the Pulse 2's pitch gains (kPitchGainDb) and osc 3's +1.6 dB full level (notes §36) are not measured on the Voyager - check level against pitch
- Chris Lead at full wheel: 2471 against 2976 Hz centroid (the sums stay in cutoff steps: keyboard tracking flattens near the top as steps predict)
- Idea (owner, 2026-12-16): the Voyager's CV and gate jacks (Pitch, Filter, Volume, Wave, Mod busses, Env Gate, Mix Out/Filter In and the rest) as extra modulation inputs and audio inserts inside the plug-in
- Osc 1 at Wave 11776: the Voyager's h3/h5 are -10.3/-16.4 dB, the plug-in's -13.4/-26.6 (levels agree) - fold and compare the wave shapes across Wave
- Chris Lead at wheel 0: plug-in centroid 173 Hz; the Voyager take p009 (wheel as left) reads 914 Hz - capture the Voyager at wheel 0 and 127 to compare
- Touch Surface: check on the Voyager that an untouched axis does nothing and what its memory holds after a touch (vyPlugin notes §88); the Touch Gate (control, polarity, LFO restart); the PGM bus sources Touch X/Y
- Neutral-panel captures before 2026-12-16 evening had the filter envelope at work (vyFilter notes §11): the scratch neutral panel now sets Env Amount 8192; refit anything else fitted on the old captures
- Preset A/B against the hardware (owner 12-16): program change both, same notes, compare pitch, level, spectrum, envelopes
- Round-trip latency (MIDI note-on to audio) for KB sync and the attack's start
- Osc 3's own triangle (lopsided), and its SQR/SAW Wave points
- Oscillator edge times (15-30 us), the narrow pulse's level (Wave above 15000 is 1.5-4 dB out)
- Filter envelope: its own times and the overshoot (the amp envelope's are read, vyVoyager notes §10)
- Dials: the inherited 128-step controls become continuous with the Voyager's control set (vyPlugin notes §77)
- Envelopes (times, curves), LFO amount law and S&H (rate built, design §10), modulation busses, glide - 14-bit where the Voyager is

- 3-1 FM (vyPlugin notes §101): the Voyager stays high longer than the plug-in's symmetric swing, and goes through zero - measure osc 3's triangle as a CV and FM at a few depths of osc 1
- Bus Filter Env shaping (vyPlugin notes §79): the Voyager limits at +47.7 semitones at amount 8192 (plug-in +53.3) and gives 0.46/0.31 of full at half/quarter Sustain (plug-in 0.5/0.25)
- Thump (vyPlugin notes §103): fitted through the Fireface, whose own ~2.5 Hz high-pass may be one of the two couplings - check through the QU-24 when the Voyager is on it; the left output's thump is 0.79 of the right's against 0.91 for ordinary audio
- VCA overshoot (vyPlugin notes §102): its slow tail, +2-3% from 20 to 60 ms after a fast attack, is not modelled
- Attack shape (vyVoyager notes §10): the Voyager's rise bends over near the top, the engine's ramp is straight
- Release with the switch on (vyVoyager notes §10): -40 dB within 6-13% at 4096-12288 - read it across the dial as was done for off
- The envelopes' gate sources (F.Env Gate / V.Env Gate in the dump, SynthPatchLibEdit's layout): 0 in 111 presets, 1 in 12 (P067, P073, P074 ...), S&H in P038/P049, MIDI Clock for the filter in P007/P008, 6/7 in P124 - none modelled; what each value does on the Voyager is to measure (the TM-1 sends clock)
- The PGM sources noise, smoothed S&H, osc 1 and osc 2: their bus scale is unmeasured (On and the envelopes are, vyPlugin notes §100)
- The preset A/B (private tools): rerun the bank and the blame after each change; the worst left are in the private rank file

## Candidates to try against the captures (2026-12-21), most likely first
- 3-1 FM: osc 3's voltage reaches osc 1 through a one-pole low-pass near 106 Hz and an AC coupling near 1.7 Hz - the law in vyPlugin notes §101 was read with osc 3 at 2 Hz, where neither shows; try them on presets 59 and 128 (osc 3 at audio rate)
- Bus sources: every source passes one soft limit before the amount - tanh(k s)/tanh(k), k about 1.27, fits the envelope curve of vyPlugin notes §100 (rms 0.0075 against 0.0092 for the power law); apply it to the LFO, S&H, osc 3, touch and On as well and recheck On's 1.70 and kOsc3Bus's bow
- Osc 1 and osc 2 as PGM bus sources: take osc 3's bus voltage (kOsc3Bus) at their own Wave - the same stage gives all three
- Envelopes: before changing the law, check the shape of a decay and a release in envelope terms (the take's gain through the inverse of the VCA curve, vyPlugin notes §15): the envelope's charging stage works on a third of the distance to its target, so each stage should be a straight ramp that rounds off only in its last tenth of a volt - if the takes agree, the attack's bend (vyVoyager notes §10) lies in the VCA curve, not the envelope, and DECAY_BELOW_TARGET may be a ramp in disguise
- Smoothed S&H: its two-pole lag follows the LFO rate (the same rate current sets both), so the fixed 50 ms of vyPlugin notes §79 should scale with 1/LFO rate - check with smoothed S&H takes at two LFO rates
- Noise colour: the fitted sections (vyPlugin notes §97) should flatten above about 5 kHz; check the 9.4 kHz pole against a take to 20 kHz
- Glide: the last semitone or so eases in exponentially rather than stopping dead (vyPlugin notes §80)
- Osc wave: the triangle's tip rounding (vyVco notes §3) is a soft limit on the whole shape after the fold - try tanh on the cycle in place of u - k u^3; osc 3's lopsided triangle is this instrument's trim, not a law

## Off the Pulse 2 (owner 2026-12-17: the Voyager's own mechanisms wherever the Pulse 2's are still there), in order
- Bus into WAVE: the On source reads 87 dial units on the Voyager, the bank's LFO and osc 3 sounds prefer 63.5 - find which source level is off; whether modulation stops short of Wave's top (vyPlugin notes §104)
- Spacing bus at full amount: the Voyager goes 280 cents past the dial's top, the plug-in does not (notes §104)
- Osc 2's centre sits 6.5 cents off osc 1 on the Voyager (notes §105) - the rig's Voyager plays about 34 cents flat of A440, its own tuning, not a law
- Touch pad, with the owner touching the Voyager's pad and Link on (the same sound on both): an axis at 25/50/100%, memory on and off, the Touch Gate's switch, LFO restart and polarity (vyPlugin notes §107)
- Backup Voyager to Presets over the Voyager's own All Presets Dump request; Store Sound to Voyager Slot as a Single Preset Dump (vyHardware notes §5: both were the Pulse 2's)
- Touch Gate: ENV GATE as the switch it turns over, and Touch Gate as an envelope's gate source (notes §107)
- Envelopes: the Pulse 2's generator (dials 0-127, its time tables, sustain curve, volume table) with the Voyager's times mapped onto it - a generator of the Voyager's own, in its 14-bit times
- LFO: the Pulse 2's generator still runs underneath (its shapes and phases off the panel, vyPlugin notes §125); the Voyager's LFO gives triangle, square and S&H to the busses, its rate law and sync
- Filter modes: LP12/BP12/HP12 are the Pulse 2's mixes (vyFilter notes §5); the Voyager has its pole switches and HP/LP mode
- Oscillators: the Pulse 2's pitch gains (kPitchGainDb); its unison, para and gated pulse code, the drive and the arpeggiator are off the panel and held off (vyPlugin notes §125) but still in the engine - remove the code
- The engine's 0-127 modulation scale: on the Voyager's 14-bit values (vyPlugin notes §77); the matrix is gone (§124)
- Hardware link, Backup, Store to Slot and the sound format still speak the Pulse 2 (vyHardware notes, vyPatch notes §10); the MIDI channel pref is still `pulse2Channel`

## Build
- 1-2 Sync's restart is not band-limited (vyPlugin notes §101)
- 1-2 Sync and 3-1 FM switches on the panel (the parameters exist, appended)
- Replace the inherited engine part by part: filter and oscillators done (design §5, §7)
- IDEA (owner 2026-12-21): an Analogue filter option, the Voyager's ladder filters by circuit emulation, beside today's fitted ladder; the same file as G2Alike's engine-only Voyager filter module (G2AlikeMaths, as ModAlike uses it), checked against the captures
- 14-bit dials beyond Cutoff, Resonance and Wave as each law is measured
- Panel: the Voyager's sections (Oscillators, Mixer, Filters, Envelopes, Modulation)
- Presets: built 12-16 (design §12). Still to do: carry the mod busses, Spacing, poles, Ext In once the plug-in has them (vyVoyager notes §5); redo Import/Export/backup for Voyager dumps (vyPatch notes §10); measure Filter Env Amount polarity and KB Amount law
- Hardware link to the Voyager over MIDI
- Help text: still Pulse2Alike's
- Add to AllAlike's do-plugins and do-release once it plays something of its own
- Undo/Redo: bring in the shared Undo/Redo once it works in the other Alikes (owner 12-16)
