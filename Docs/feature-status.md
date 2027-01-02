# Feature status

Where each plug-in stands: what is **missing**, what is **built but needs more work**, and what is **built but not
yet checked** in a host or against the instrument. Updated 2026-12-22. This overview covers every plug-in; detailed
per-product status is summarized below and the working lists remain in each product's `Docs/`.

This is a summary for planning. The working lists stay in each plug-in's `Docs/todo.md` (one line per item) and
`Docs/to-test.md`; reasoning and measurements live in `Docs/findings.md` where present and in `Docs/code-notes/`. Work spanning the
plug-ins is listed in `Docs/todo.md` beside this file. When an item here is done, change it there first, then here.

| Plug-in | Current state | Scope |
|---|---|---|
| Pulse2Alike | Out of beta (1.1.1): the whole instrument plays; model still has open measurement work | One sound per instance, optional extra voices |
| TiAlike | Out of beta (1.1.1): voice nearly complete, effects partly | One Single per instance, a voice limit, no Multi |
| Sn2Alike | Out of beta (1.1.1) | One program per instance (to confirm), no performances yet |
| Nl3Alike | Out of beta (owner, 2026-12-10) | One Program per instance |
| UltraAlike | Alpha (owner, 2026-11-22): `.E4B`, `.exb`, SFZ, WAV and AIFF play, measured against an E5000 Ultra; filters, envelopes, LFOs and most cords since 2026-12-13; every filter type, both effects, chorus and crossfades 2026-12-22, not yet checked against the instrument | One preset or loose sample per instance |
| OneShot | Work in progress: four-layer sample player with per-layer processing; host checks remain | Four sample layers per instance, each with a key range |
| Restrike | New (2027-01-02): a percussion synthesizer that learns from samples; not yet tried in a host | Eight pads per instance, two sounds a pad |
| ModAlike | Work in progress: Phaser, Chorus and Flanger effect; plays in Ableton Live, some checks remain | One effect per instance |
| ProphAlike | Work in progress (2026-12-21): the whole voice is built - every oscillator model, the mixer, both filters, envelopes, LFOs, pitch, effects and the arpeggiator - and the factory programs play; the bank is being matched program by program | One program per instance |
| Z1Alike | Work in progress, incomplete and approximate (may never be exact): every oscillator type, the effects, Unison and the arpeggiator play, most fitted to the Z1 (2026-12-21) | One program per instance |
| VoyAlike | Early (2026-12-21): oscillators, filter, envelopes and glide fitted to a Voyager, its presets load; busses, LFO and the rest still to measure | One sound per instance |
| PpgAlike | Early (2026-12-22): the whole voice plays from the user's own ROM; not yet compared with an instrument | One program per instance |
| WavAlike | Early (2027-01-02): the whole voice and effects, programs, backups and samples; waves of our own or from the user's OS update; compared with an instrument, some sounds still differ | One program (two sounds) per instance |
| TempestAlike | Early (2026-12-29): the whole voice, sequencer and output effects play, compared with a Tempest; stand-in samples of our own, or the user's files; needs testing in hosts, and on Windows and Linux | One sound per instance |
| 101Alike, 303Alike, 808Alike, 909Alike | Alpha plug-ins since 2026-12-21: circuit voices simulated from the service notes; step sequencers and randomizers of our own, presets, meters | - |

## Across all of them

Built across them since 2026-12-14:

- **Osc Reset** (2026-12-19, SynthLib `synthlibDeclick.h`): an option to start the oscillators together on each note,
  the jump softened, in Pulse2Alike, VoyAlike, ProphAlike and Z1Alike, and since 2026-12-22 Sn2Alike, TiAlike and
  Nl3Alike.
- **Switched off and on by the host** (2026-12-20, the VST3 wrapper): a 10 ms fade-in when processing resumes, and
  silence reported while it is; the Audio Unit's fade-in 2026-12-22.
- **Bypass** (2026-12-22, SynthLib `synthlibOnOff.h`): for a host's bypass button, a 10 ms fade and then no processing.
  In every Alike (ModAlike's to its dry input); not yet tried in a host with a bypass button.
- **Tails**: a change of sound lets the one before play out. On by default in Sn2Alike, TiAlike, Nl3Alike, ProphAlike,
  Z1Alike, PpgAlike and WavAlike; 101Alike, 303Alike, 808Alike and 909Alike have it since 2026-12-22 (SynthLib `synthlibTails.h`),
  Off by default. Not in Pulse2Alike, VoyAlike or UltraAlike.
- **Names in the host** (2026-12-22): a choice reads in a host's parameter list as it does on the panel (SynthLib
  `synthlib_panel_value_name()`): Sn2Alike, TiAlike, ProphAlike and Z1Alike.
- **Receive CCs** (2026-12-16): the instrument's own controllers move the plug-in, a HARDWARE On/Off - VoyAlike,
  Pulse2Alike, Nl3Alike, TiAlike and Sn2Alike; ProphAlike and Z1Alike send their panel edits as SysEx, which a VST3
  host does not pass.
- **VoyAlike in the builds and releases** (2026-12-21): `do-plugins`, `do-release` and the Windows zip.

Built 2026-12-14:

- **Asleep when silent**: Sn2Alike, Nl3Alike, ProphAlike and TiAlike stop the engine 3 s after the output falls below
  -100 dB with no voice or tail left (TiAlike: nor its arpeggiator running), and a fresh instance starts asleep; Pulse2Alike
  and OneShot already cost about 1 us a block silent. On the MPC Live, Sn2Alike's idle fell from 25% to 10% (the
  rest is the host's). Each product's `code-notes/<product>Plugin.md` has the details.
- **Cheaper held notes, sound unchanged**: Sn2Alike keeps each oscillator's stretch while its inputs hold (-16%),
  Pulse2Alike its filter coefficients (-16%); both bit-identical.
- **MPC builds** of all fifteen plug-ins (`./do-mpc`, `./mpc-install`; `Docs/mpc.md`; seven until 2026-12-25), with MPC-only defaults:
  Anti-alias Off (Sn2Alike, Nl3Alike, ProphAlike, Z1Alike), Headroom 0 or -3 dB, Same Note Piano, a shorter resampler, VoyAlike at 1x,
  ModAlike at the host's rate, 808Alike and 909Alike from renders only. OneShot and
  UltraAlike choose their sample or bank there from a program list read from the drive.

Missing everywhere, or built in one and wanted in the others:

- **Level meters at stages** (oscillators, filter, effects), to watch gain staging. G2Alike has them; the Alikes meter the voices and the output (2026-12-12), not yet each stage (`todo.md`).
- **External audio into the voices.** BUILT where the instrument has it: Pulse2Alike's osc 3 EXT (2026-11-06), Sn2Alike's Audio In oscillators and Constant Gate, and TiAlike's input modes, FM, follower, vocoder and Atomizer (2026-12-22, not yet tried in a host). SynthLib's synthlibInput converts it for an engine at its own rate.
- **Named drop-downs** for modulation sources and destinations, waves and other numbered choices: TiAlike has them; Sn2Alike to follow.
- **Value text in real units** where the laws are known: BUILT in Sn2Alike, Nl3Alike and TiAlike, while dragging too (2026-11-22), and in Pulse2Alike and ModAlike (2026-12-16); the other panels show raw values where the law is not yet known.
  Where a raw number means nothing to a player, a dial shows text or the converted value instead (CT 2026-11-08):
  a time in ms or s, a rate in Hz, a division as 1/16, an amount in semitones, Off/On at a switch-like extreme.
  A dial that moves between waves names them (CT 2026-11-08): TiAlike's Shape as the selected wave, Saw at 64 and
  Pulse at 127 with the blend between, its wavetable Index as the frame (3 of 7); Nl3Alike's Shape by waveform.
- **Keyboard tracking at 1:1, marked** (CT 2026-11-08): when a filter's key tracking is exactly one octave per
  octave, its dial shows it - a colour change, the same in every Alike - so the setting where the filter follows the
  keyboard like an oscillator can be found without reading numbers. Each Alike's 1:1 point comes from its own law.
  BUILT 2026-11-14 in Pulse2Alike (Keytrack 96) and Sn2Alike (Tracking 127), gold, a double-click going there;
  Nl3Alike's KBT is a switch whose On is 1:1; TiAlike has no fixed point (its cutoff runs through a measured table,
  not a semitone a step, so the Keyfollow that tracks 1:1 depends on the cutoff).
- **Writing sounds back to the instrument.** Pulse2Alike's Store to Slot is built (the store itself proven by a test dump to P450 that read back; the menu command not yet tried from a host), Restore Presets waits; TiAlike's bank write is built but untried; Sn2Alike only reads.
- **Link sends the sound only** (CT 2026-11-08), in every Alike: notes, bend, wheel and pedal reach the instrument from
  the host's own MIDI route, never from Link, so a key sounds once (forwarded both ways, every note played twice -
  two voices beating in Poly on the Virus TI). Pulse2Alike never forwarded them; TiAlike, Sn2Alike and Nl3Alike did
  until then.
- **Output headroom, 6 dB** (CT 2026-11-07/08), in every Alike: the output is half the instrument's own level, applied
  after the instrument's own ceiling or limit so its clipping is unchanged; each render tool keeps the instrument's
  level for comparisons (Pulse2Alike's doubles it back, the others render the engine directly). UltraAlike too since
  2026-11-16.
- **Tempo is always the host's** (CT 2026-11-07), in every Alike, with no tempo setting: 120 BPM until the host gives
  one, then the last it gave, kept when it stops giving one (a stopped transport). A sound's own tempo or arp tempo is
  kept with the sound but not used. Built in the four synths. Sync itself stays the sound's choice where the instrument has
  one: a delay or LFO with its clock off runs at its own manual time or rate (Sn2Alike's Delay Sync 0, TiAlike's Delay
  Clock Off), and only a clocked one follows the tempo.
- **Master Tune** (per instance, held by the host, not in the sound, on GLOBAL; A4 420-460 Hz): BUILT in every
  Alike instrument, the last six on 2026-12-22 (UltraAlike's not yet measured).
- **Headroom dial, for every Alike with the 6 dB** (TiAlike, Pulse2Alike, Sn2Alike, Nl3Alike, ProphAlike, UltraAlike;
  per instance, held by the host, not in the sound, on GLOBAL; a switch from owner 2026-12-02, a dial from 2026-12-13):
  0, -3, -6 (the default), -9, -12, -18, -24, -30 dB under the instrument's level, from SynthLib's synthlibHeadroom.h;
  0 dB is the instrument's level, for direct comparison.
- **Anti-alias switch, for every Alike** (Pulse2Alike included; per instance, held by the host, not in the sound, on
  GLOBAL; owner 2026-11-12): On (the default) is clean; Off plays the instrument's own band-limiting and its aliases.
  Nl3Alike has it for the Saw and Pulse (On about -90 dB at A4, -76 dB at C7); TiAlike has it for the classic oscillators (Off within about 1 dB of the instrument's alias lines at C7). UltraAlike has it for sample playback (Off = the E5000's own interpolation, measured). Measured on
  the plug-ins' own oscillators (2026-11-07): TiAlike's saw and square alias at -44 dB at A4 and -32 dB at C7 (44.1 kHz), so it
  would gain most; Sn2Alike's saw is at -57 to -84 dB, and more Soften aliases more - to check against the instrument;
  Pulse2Alike not measured. Clean's correction (a longer step, summed over every jump in reach) belongs in SynthLib once a
  second plug-in uses it.
- **Arithmetic option** (floating or fixed point, per instance): TiAlike has the filter's biquad, Nl3Alike every built filter mode and the Saw, Pulse, Triangle and Sine.
- **Preset browsers by category** (2026-11-09): Pulse2Alike (by each sound's CLASS), TiAlike and Nl3Alike sort Load/Store
  Preset by category - built, not yet tried in a host; Sn2Alike to follow. Planned for all (`Docs/todo.md`): a browse
  folder listing every single under one root, Store to the next empty slot, and import becoming a confirmed Replace
  All Presets.
- **Sort menu** (2026-11-12, all four 11-14): the preset browser's order (Bank / Location, Category, A-Z) as a top-level menu, and
  Prev/Next stepping in that order (SynthLib `bank_browser_sort_mode()`, `bank_browser_sorted_order()`). Built in all four;
  not yet tried in a host.
- **Double-click a dial for its default** (2026-11-14): every Alike panel, as OneShot's; through the host, so undoable.
- **Shift for fine adjustment** (2026-11-14): every Alike panel, OneShot and UltraAlike included - a dial dragged with
  Shift held moves a quarter as far, on the Mac and Windows; Rotary mode unchanged.
- **Panel buttons act on the release** (CT 2026-11-14), in every Alike with a panel (SynthLib `buttonPress.h`): Prev, Next, Load, the tabs, Link and the Off/On buttons light while held and act only when released on the same button; menus still open on the press. Built in Pulse2Alike, TiAlike, Sn2Alike, Nl3Alike and OneShot (whose toggles now flip on release too); Nl3Alike's Off/On choices are toggle buttons rather than menus. Not yet tried in a host.
- **Resizable editors in the Audio Unit** (2026-11-16, SynthLib): every Alike's editor resizes in an AU host that
  gives it no window corner (Ableton, Logic) by a grip in its bottom-right corner, with the system's diagonal resize
  cursor from macOS 15 (a crosshair before); the VST3 resizes as before. Not yet tried in Logic; the cursor to confirm
  in Ableton.
- **Host tempo in the Audio Unit** (2026-11-16, SynthLib): the AU now passes the host's tempo and transport as the
  VST3 does, so tempo-synced LFOs, delays and arpeggiators follow it there too (owner confirmed in Ableton).
  2026-12-16: it did not reach the Alikes: the wrapper takes the host's callbacks only from a plug-in whose descriptor
  sets `wantsTransport`, and none did, so every Alike's Audio Unit had no host tempo at all. Set in all seven (not
  ModAlike, which reads no tempo); each Audio Unit now accepts the callbacks and passes auval.
- **Performance controllers reset on load** (2026-11-16, SynthLib, owner): wheel, pitch bend, sustain and the other
  pedals, breath and aftertouch go back to their rest position whenever a project or state loads, in every Alike, so a
  wheel left up in a saved project cannot carry into the next session (it did in Nl3Alike, 1:4).
- **Performance controllers at their own frame** (2026-11-16, SynthLib `synthlibCtlPoints.h`): a fast wheel, bend or pressure is played point by point, not once a host block (3-10 ms in Live). Built in Nl3Alike, Sn2Alike, TiAlike and UltraAlike; Pulse2Alike to follow. Nl3Alike also steps to each new wheel value as its instrument does.
- **Windows releases** (2026-11-14): `./do-release` builds the Windows half too, one `.zip` with an `x64` and an `arm64` folder of every plug-in in `do-plugins` (Nl3Alike, OneShot and ModAlike added then, ProphAlike, Z1Alike and VoyAlike since; ModAlike's engine library builds for Windows). Untested on Windows.
- **Linux releases** (2026-12-22): `./do-release` builds the Linux half last, one `.tar.gz` of every plug-in the Windows zip has, x86_64 and aarch64 in each bundle. The aarch64 builds draw in REAPER in a VM; x86_64 has not been run. Presets are in `~/.config/<plug-in>` there; no hardware MIDI link yet. Check for Updates works from the next release (2026-12-25).
- **MPC releases** (2026-12-22): `./do-release` ends with one `.zip` of the plug-ins the Akai MPC runs (all fifteen since 2026-12-25), 32-bit and 64-bit ARM, no sounds in it. The first seven have been played on an MPC Live; the other eight and the 64-bit builds have not been run.
- **Panel pages, in common** (CT 2026-11-06): OSC, FILTER, AMP, ENV, LFO, MOD, then the instrument's own pages (ARP, TABLES beside OSC, the effects), GLOBAL always last, and before it PANEL, the instrument's own front panel (every instrument but UltraAlike, 2026-12-22). Short names as on the instruments' panels; a new Alike follows the same.
- **The panel code** (`p2Draw.c`, copied as `tiDraw.c` and `sn2Draw.c`) is three near-copies: a fix in one probably belongs in all three until it moves into SynthLib.

## Pulse2Alike

**Missing**
- Restore Presets to Pulse 2 (flash writes, waiting for a go-ahead). Store Sound to Pulse 2 Slot is built (2026-11-06, P001-P499; P500 is the random generator and is never written): a test store to P450 read back, the menu command not yet tried from a host.

**Needs more work**
- **Drive.** Mono, as on the instrument (one circuit ahead of the two VCAs; `code-notes/p2Plugin.md` §60). TUBE rebuilt
  2026-12-22 with ceilings that move (`code-notes/p2Drive.md` §15): waveform error about halved, for CT to hear. FUZZ is
  as refitted 2026-11-06; the same rebuild made real sounds worse, and needs the quiet takes in its fit.
- **Filter.** LP12's stopband 2.5 dB high at 1-2.5 kHz at cutoff 0; level sweeps for its nonlinearity and lower-level resonance sweeps still to take.
- **Oscillators.** Levels against pitch and Level now within 0.4 dB (2026-11-06); the toggle flip (an anomaly) built for the pulse. The triangle at full Level (too rounded at the top, low odd harmonics too strong); pulses at full Level 2.4 dB bright at 16 kHz; the noise now matches at every Level (2026-11-06); the saw's reset and ramp shape against pitch; APW mixed with other sources; X3-PWM with sync.
- **Osc 3 routings.** LEVEL2 1.5-4 dB loud below osc 2 Level 101; the VCF, DRIVE and FB depths are guesses beyond what was measured; FB alone does not sing as the instrument's does.
- **Envelopes and VCA.** Short filter-envelope attacks; the first ~4 ms of a note over a release; the release tail 3-4 dB low at low volume. The thump was refitted through the QU-24 (2026-11-09: P017's start, notch and
  tail now the instrument's shape), scaled by filter type, and has a Thump setting to switch it off; its filter-envelope
  part (0-1 dB) is not modelled, and other near-DC constants fitted through the earlier audio interface want the same recheck.
- **Voice modes.** Unison and PARA-8 levels refitted (2026-11-09): every unison case within 0.4 dB of the instrument,
  PARA-8 within 0.1 dB, which settles P017-P019's levels; PARA-4's voice gain unchecked.
- **Modulation.** The source and target lists match the instrument's; CONTROL-X is built (2026-11-06). The math sources (M-DELAY, M-SMOOTH, M-PRODUCT/MIN/MAX) want captures; the less-used targets want spot checks; Amp Velocity's law away from 64 and 127.
- **Arpeggiator.** What Arp Pattern selects; the SOFT and HARD velocity offsets. Step events 9-15 now play as NORM, as
  on the instrument (they were OFF, which put P022 out; 2026-11-07) - to check against a fresh take.
- **Sounds by ear:** P001-P015 close (CT 2026-11-06) apart from P003, the only one with drive on. P016-P029 heard
  (CT 2026-11-07): P021's fizz fixed; open are P016 (+15 dB fundamental, BP12 at resonance 103), P029's decay, the
  filter envelope's 1.08 time scale and P021's bright attack; P019 3 dB quiet (11-09). P030 onwards still to hear. A
  library-wide level check against fresh takes is still to do. The measured residues of the close ones are parked in
  `todo.md`.
- **Stray notes** (CT 2026-11-07): three causes found with `tools/notefuzz` and fixed (voices held across a change of
  Voices, the pedal retriggering held notes, the arpeggiator leaving voice 0 held) - CT to confirm they have gone.

**Built, not yet checked** - the full list is `to-test.md`. The big ones: the plug-in in a real host end to end (load, panel, menus, presets, program changes, project reopen); Drive by ear; the arpeggiator against the instrument; Link and the backup in Live; extra voices through one shared drive; the refitted thump by ear and by filter type.

## TiAlike

**Missing**
- **Soft knobs:** not offered.
- **Fixed point** beyond the filter (oscillators, envelopes, mix, saturation, ladder): a sample-exact null needs all of them.

**Needs more work**
- **Smooth Mode settled on the hardware (2026-11-06):** no mode glides; Off/On/Auto/Note act at once, the Quantise values hold a change to the next tempo division - built.
- **Next against the reference, bank C:** AnlogBD's tail (23.5 dB late), Acidica's LFOs, 3-Dumm's tail, Bombers'
  effects. Env Mode before Mono built (2026-11-08; CuttaD6's gap 11.4 -> 3.3 dB).
- **Oscillator models** (Wave PWM, Grain, Formant, built 2026-11-02): the Complex models' half-frequency energy with
  Detune matches the instrument within about 2 dB (checked 2026-11-08); high Formant or Sync on rich tables keeps up to
  2 dB too much at the top.
- **Wavetables:** the instrument's frames, versions and read built (2026-11-08). Still out: between frames a little of
  the next frame is mixed in where Smooth 127 should hold one alone; table 34 7.7 dB off at C2 and C5; tables 88 and 1
  on a few partials; the 8-, 4- and 2-partial versions not exact truncations on 11% of frames.
- **Portamento by key mode** (2026-11-08): every mode matches the reference, separated and legato; the glide's tail is
  a little slow, to check on the hardware.
- **Velocity routes:** to Pulse Width within 0.1 dB; to FM follows, about 15% short at full (checked 2026-11-08).
- **Bank A by ear** (CT 2026-11-09): about 30 Singles differ from the instrument, listed in `todo.md`; the ten without
  distortion first. Found so far: A006 to the pattern delay (rebuilt 2026-12-22), A021 to its LFO assigns acting on LFO 1 -> osc 2;
  A053's zipper fixed (the chorus's delay and depth now glide, and the phaser, delay and reverb glide their modulated
  settings too). Delay Colour to check is applied.
- **LFOs:** the sine's Symmetry refitted from captures (2026-11-09), to check against the reference; Symmetry on the saw,
  square and S&H against the instrument.
- **Oscillators generally:** Osc 2 Detune drift built (2026-11-08), to hear against the hardware; start phases (free-running and fixed) do not yet line up for a null; a cent flat when free-running and 0.3 cents sharp otherwise; Ring at the same pitch; HyperSaw's cross-sync frequency. The level drop at note 108 did not reproduce (2026-11-08: within 0.2 dB of the reference).
- **Filters:** Serial 6's second section carries no resonance (close but not exact above 64); the analog modes' self-oscillation pitch (0.9% low) and high-frequency floor; Osc Volume's upper half into the analog filter.
- **Saturation:** curves 6-14 approximate or blended, their key follow missing; the Rate and Bit Reducers at high drive.
- **Effects built but approximate:** Distortion Mint, Treble Booster, High Cut, Tone; the Phaser's Spread and feedback extremes; the Filter Bank's in-between shapes, Vowel at high resonance, Stereo Phase; EQ's mid cut too wide; the Reverb's top octave 4-6 dB hot.
- **Punch and note starts:** Punch's decay law and sign cases; the first millisecond of a note; late release.
- **Worst library Singles**, all now explained: Theory was the LFO rate law below 48 (fixed 2026-11-08, error 18.5 ->
  3.8; what is left is a free-running LFO's phase); RuffBelsBC is HyperSaw's cross-oscillator sync; DRY DRUM is the
  error measure, not the sound (it scores the instrument's noise floor above a 46 Hz sine).

**Built 2026-11-12:** Tape delay and Reverb Clock (Predelay corrected); user wavetables - Wave 100 on each oscillator, loaded from a PPG, Serum-style or Waldorf file and stepped through its folder with Prev/Next beside Wave, kept inside the project; delay modulation; Unison Pan Spread as the instrument's; Anti-alias Off for the HyperSaw.

**Built, not yet checked** - `to-test.md`: the first build in a host end to end; Link and Filter Link; patch loading and presets; the envelopes and Overdrives by ear; the Virus TI menu's bank backup and restore with the instrument connected; the chorus and effect glides, the pattern
delays, the sine LFO's Symmetry.

## Sn2Alike

**Missing**
- **Performances:** not read at all.
- **Voices:** VCO drift; the instrument's pool of 24.

**Built 2026-12-22, not yet heard in a host:** the effects rebuilt in fixed point, checked against the instrument (comb,
phaser and all
the chorus types, Pan Type, gated reverbs, morph, the wheel's routes); pressure; every wheel, pressure, Env and LFO
route with a dial (MOD, PITCH, SHAPE, LEVELS); LFO speed from Env 3, wheel and pressure; per-envelope triggers; LFO Delay
Trigger; Osc Start Phase; Poly 1 / Poly 2, which Same Note now follows.

**Built 2026-11-22:** Special Filter Width (float within 0.1 dB of the reference); Freewheel LFOs run on through silence and from note to note in both modes, as the hardware does. Checked on the hardware the same day: filter level within ~0.6 dB from cutoff 20 to 127, and LFO to cutoff in level and direction; open, the hardware's harmonics fall up to ~5.6 dB faster than ours - not in the digital sound, so the rig or its analogue output (to settle).

**Built 2026-11-12:** FM (Osc 1, Osc 2 or the noise modulating Osc 3, linear through zero, depth the level squared); the Anti-alias switch (GLOBAL page, On by default: the oscillators at four times the rate and filtered back, the instrument's aliases 7-22 dB down with the harmonics unchanged; Off is the instrument's own); the Sort menu with Prev/Next following it; a preset change stops the old notes and keeps the clip lamp out of the fade.

**Needs more work**
- **Known anomalies:** listed at the top of `Sn2Alike/Docs/todo.md` (2026-11-22).
- **Level and peaks:** voices peak about 3 dB over the instrument and chords about 1.7x lower in crest factor, so Distortion and the output ceiling are driven differently; A001 22-26 dB dark above 3 kHz; Volume 127 with Distortion on 2.5 dB short.
- **Envelopes:** the amp envelope's Sustain Rate measured (64 and up flat; below 64 it falls, doubling about every 4.7
  steps) and Time 127 holds; Sustain Time's curve still to measure. Env 2 Delay seen on the hardware (64 arrives
  between 0.1 and 1.2 s, 2026-11-08), its law not yet measured; the reference ignores it, so LFO Delay's law
  wants rechecking on the hardware too. The Trigger values beyond Retrigger and Legato; Glissando and the fixed Glide types.
- **Glide** (2026-11-02, from the instrument by ear): Normal glides with a note held and starts from the pitch reached, mid-glide or not - built. In poly each voice glides from its own last pitch, and Auto glides there as Normal does; FLOAT and FIXED share one law (2026-11-22).
- **Odd sounds:** SuperStrings1 about 18 dB loud and decaying while held; the Vanilla group 3 dB quiet; a handful of outliers (TB1, BubbleArp, China Cymbal, Ride 2, Timpani and others).
- **Voice pool:** Unison BUILT 2026-11-22; notes sum as on the instrument when unison is off (checked on the hardware, 2026-11-02), but the instrument has a fixed number of voices (24 on the unit measured) and heavy unison runs out of them, so its chords grow much less; this plug-in has no pool, so unison chords come out louder.
- **Checks owed:** Q Normalise against the instrument; EQ and Distortion now exact on the instrument (2026-11-22, sn2Effects notes §7b, §8a), so sounds with effects on changed - by ear.

**Built, not yet checked** - `to-test.md`: almost everything outside the filter and oscillators has only been run offline: the Filter page in a host, program changes, mono and legato, bend and wheel, the LFO page, Link (its SysEx ID now taken from the instrument's identity reply, 2026-11-08), and Read from Hardware.

## Nl3Alike

Started 2026-11-02 from Sn2Alike's skeleton. Everything below is measured on the instrument; the fixed-point paths reproduce the measured output exactly, and floating point takes the same steps.
**Built and measured**
- **Osc Mod**, all six types (2026-11-22, against the instrument): FM and DFM within 0.7 dB at Amount 64-127 once the modulated increment wraps as the instrument's does; DIST and RM within 0.6 dB; DM within 0.8 dB away from unison. Same-pitch oscillators depend on their free (or note-on, host-timed) phase, as on the instrument. Fixed-point forms of DM/DIST/RM and a check on the hardware remain.
- **Oscillators:** Saw, Pulse (Shape sets the width, 50% to almost nothing), Triangle, Sine (Shape is a feedback), Osc 1 Noise (Shape its colour, 2026-11-16); sync (saw measured, 2026-11-14); pitch, Osc 2's Coarse in semitones (-64 to +63) or partials (2026-11-16: 366 programs use Partial, all played mistuned before), Octave Shift (2026-11-16: 354 programs played in the wrong octave); the Anti-alias switch. Oscillators run free - no note sets their phase, as on the instrument (2026-11-16; resetting it ticked on repeated and mono notes).
- **Osc Mix** (2026-11-16): the instrument's own law, 1 - x² and 2x - x², each oscillator 2.5 dB down at the middle - within 0.1 dB of the instrument at every setting (a straight crossfade had left balanced programs up to 3.5 dB quiet).
- **Filter:** LP and HP at 6, 12 and 24 dB, BP 12 and 24, BR, Classic (a ladder as two stages), and multi mode types 1 (lowpass beside highpass on the two cutoffs), 4 and 5 (three all-pass stages with feedback - peaks or notches, Freq 2 setting their width); coefficient laws, level compensation, key tracking (a semitone a note above C2).
- **Envelopes:** one law for all three (the G2's (dial + 40.15)⁸ time form), Exp Attack, the Amp's squared sustain, the Mod envelope's AD, AR and Repeat.
- **Level:** Volume is a square law (2026-11-16: halving it costs 12 dB, measured 23-127; Volume 100 as loud as before).
- **LFOs:** rate (0.03 to 523 Hz), Saw, Triangle, Square and Random, and their depths to pitch (cubic), filter, Shape, Osc Mix and Amp.
- **Modulation:** the Filter envelope's Amount and velocity; the Mod envelope to pitch, filter, Shape, Osc Mix and LFO 1's Amount (2026-11-16: the vibrato SawLead fades in); all four morph groups by their measured sources, Output Level among their targets (2026-11-16), each morph's offsets gliding so a wheel sweep does not step.
- **Voices:** the instrument's own placement (2026-11-16): after every note event the voices are ranked - keys up quietest first, then held ones oldest first sparing the lowest held key - and the next notes take them in order; Mono is one voice. Every run tried places notes as the instrument does.
- **Unison:** the voice beside a mirrored pair of copies each side, one sharp and one as flat - the voices are stereo for it.
- **Vibrato:** one sine for every voice, a cent an Amount step, 3.98-8 Hz, by aftertouch or the wheel.
- **Program:** one parameter per field, programs read and written back byte for byte; the Sort menu; Off/On choices as toggle buttons.
- **Link:** a change to any of 45 knobs goes as the instrument's controller and a held note follows it; anything else as the whole program, which the instrument takes from the next note (2026-11-16).

- **Built 2026-12-22**, checked against the instrument: the LFOs' Smooth and Special waves, Clock with its 15 divisions, and Mono; Transpose; the arpeggiator's Keyboard Sync; Master Tune. All but the 115 of 1010 programs that use them play bit for bit as before.
- **Built 2026-11-20 to 22:** Dual Sine and its FM, Osc 2 Noise, Noise3, synched noise, Osc 2 without Keyboard Track; Distorted LP, the band pass at 6 dB and every multi mode; Osc Bypass; LFO 2 to Resonance and Pan, the LFOs' Env mode and Invert, LFO and Mod Env to Filter 2 and Osc Mod; Chord Memory; the arpeggiator with Sub and Mask.

- **Built 2026-12-22, second round:** Mono's fall-back key and note priority; Poly Legato's taking over of held voices; Chord Memory in Mono and Poly Legato, chords starting below the key, stacked notes' detune and levels; Shape on the Triangle (the Saw has none). Maths FLOAT now follows FIXED on 28 factory programs it played up to 17 dB off.

**Missing**
- Chord Memory with the arpeggiator and Unison is unchecked.
- **Level across the library:** a sweep of bank 1 against the instrument at three wheel positions, the worst narrowed by switching features off on both sides (owner, 2026-11-16) - 1:2, 1:7, 1:15, 1:17, 1:18 and 1:19 noted by ear; an A/B harness scoring renders against captures.
- Reading its 1024 programs is built but untried.

**Built, not yet checked** - `Nl3Alike/Docs/to-test.md`: nearly all of the above by ear in a host; the float path parts from fixed in the 6 dB modes and band-reject only with the filter fully open and a near-full-scale input.

## UltraAlike

Started 2026-11-14 from OneShot's skeleton (`aumu Ultr CPur`); a sampler inspired by the E-mu Ultra samplers, measured against the owner's E5000 Ultra since 2026-11-16 (rig, method and test bank in `UltraAlike/Docs/design.md`). One preset or sample an instance; EOS banks (`.E4B`), Emulator X banks (`.exb`, a bank folder or its file), SFZ instruments (`ampeg_*` envelopes, release samples, one-shots) and loose WAV or AIFF play. In `do-plugins` and the releases since 2026-11-22.

**Built**
- **The panel is the E5000's controls** (2026-11-16): PITCH (Transpose, Coarse, Fine in 1/64 semitones, Non-Transpose, Root, Low/High key), PLAY (Solo, Bend range), OUTPUT (Volume in dB, Pan, Velocity), AMP ENV RATE and LEVEL (the six stages Atk1-Rls2 as rates 0-127 and levels, and Depth), GLOBAL (Anti-alias, Polarity). OneShot's controls are gone from the panel.
- **The E5000's amplifier envelope** (`uaEosEnv.c`), measured: a rate is a speed (decay and release straight in dB, halving every ~12 steps), levels a fraction of a range Depth sets (96 dB to 48 dB), attack straight in gain. A bank's stored stage values are read as rates. A preset's envelope lands on the dials when chosen; turning one moves every voice by the same steps.
- **The E5000's interpolation** with Anti-alias Off (`uaEmuInterp.c`): seven fixed kernels chosen by playback ratio, matching the instrument to 0.1-0.4 dB in the passband and without bias in the images up to about +10 semitones. On (the default) is a clean resampler.
- **Polarity**: the E5000's main outputs are inverted (its sub outputs are not); Normal (default, corrected) or Inverted.
- **Sustain pedal** (CC 64), **pitch bend** (bends sounding notes; Bend range 0-12, default 2) and **mod wheel** (received, drives nothing yet).
- A loose WAV plays as a one-voice preset through the same voice.
- **Filter and modulation** (2026-12-13): 2-, 4- and 6-pole lowpasses with the filter envelope, LFOs, key,
  velocity, wheels and pressure on cutoff and Q; velocity, key and DC to level and pan (with a Pan Bug switch for
  EOS 4.70); cords to pitch, fine pitch, other cords' amounts and the amp envelope's rates; the auxiliary envelope,
  envelope-rate cords and lags. An Emulator X bank's filter and fine tuning are read (2026-12-14).
- **All 21 filter types** (2026-12-22): highpasses, bandpasses, swept EQs, phasers, flanger, vocal formants and the four
  morphing types with their six settings. Only the lowpasses are measured against the E5000.
- **The two effects** (2026-12-22, `uaEosFx.c`): 44 reverbs, delays and multitaps, 32 choruses, flangers, delays and
  distortions, one feeding the other; a preset brings its own. EFFECTS page.
- **The voice** (2026-12-22): Non-Transpose per voice, chorus, sample start, delay, a straight glide, key and velocity
  crossfades and AmpXfd; cords from MIDI A-P, noise, random, clocks, the amp envelope and the processors, and to LFO
  rates, triggers, chorus and sample start.
- **MPC build** (2026-12-14): a hidden Bank parameter, the MPC's program list, lists `AllAlike Samples/UltraAlike`
  on the drive; a shorter resampling kernel there (one pad voice about 60% cheaper).
- **Voices** (2026-11-16): Voice Limit (1-64, the E5000's 64 by default), Steal (Released - the quietest voice whose key is up - or Oldest) and Same Note (Piano by default, fading the key's last voice - the better choice with a sustain pedal; or Stack, as the E5000: a repeated key adds a voice, measured) on GLOBAL; voices decayed under -100 dB are let go. Which voice the E5000 itself steals is still to measure.

**Needs more work**
- Bank envelope scale: stored values read as rate / 254, inferred from the libraries, not yet confirmed against Emulator X.
- Attack curve (approximate; depends on Depth); kernels for +11 semitones and up (images 5-9 dB too loud); Anti-alias Off folds at the host rate rather than the E5000's 44.1 kHz; the output stage's own response (a -0.5 dB dip, the top-octave drop) not added.
- Solo: every mode but Off plays mono; the modes' differences and the glide's curves not built.
- The waveform's envelope overlay still draws from the old dials.

**Missing**
- The realtime window's pedals and the loop cords; an effect's sends to the sub outputs; an Emulator X bank's LFOs, level and pan, and the filter types only Emulator X has; drawing a bank's key ranges and velocity layers; on the MPC, a bank's presets past its first.

**Built, not yet checked in a host**: all of the above (checked with engine harnesses and the plug-in opened in a test host). `UltraAlike/Docs/to-test.md` lists what to try.

## OneShot

Started 2026-11-09: a layered sample player for drum pads and other stacked sounds. Four samples per instance can
play together or be split by key range; each layer has its own playback, envelope, filter and saturation settings.
Not a hardware reproduction; it shares SynthLib and the panel's look.
**Built:** WAV/AIFF loading; Prev/Next through the sample's folder with play-on-load; a band-limited windowed-sinc
interpolator (images and aliases near -88 dB); AHR or ADSR envelope with curves (Attack fine in its first 5 ms);
Start with snapping to zero crossings; tune, key tracking, velocity, pan and volume (smoothed); One Shot / Gate,
Poly / Mono; Reset; a hidden Sample parameter, the host's program list, stepping through the sample's folder (on the
MPC, `AllAlike Samples/OneShot` on the drive; 2026-12-14). **Missing**: a category browser (Snare, Closed HH...) with search; OGG; keeping the sample
inside the project. **Built, not yet checked**: everything in a real host - see `OneShot/Docs/to-test.md`.

## Restrike

Started 2027-01-02: percussion made of ringing tones and bands of noise, and a learner that makes such a sound from a recording of one
hit. Not a hardware reproduction. **Built:** eight pads, two sounds each with Morph; 116 sounds and 24 kits made by formula; learning
from a file or a drop; bend, spread, decay, tone, velocity, human, choke; one pad on the keyboard; kit and sound files.
**Missing**: learning from several hits in one file, separate outputs, an MPC build. **Not yet checked**: a real host, Windows
and Linux - `Restrike/Docs/to-test.md`.

## ModAlike

Started 2026-11-13: a Phaser, Chorus and Flanger as an effect, played by an engine library. **Built:** all three, one
chosen at a time, each keeping its settings; a module a side with their LFOs in step; Stereo Linked / Wide (LFO
offset) / Mid-Side; Chorus Input Stereo (a Chorus a side) or Mono; Mix with the dry path aligned; Output; latency
reported (31 samples below 88.2 kHz, none above); Engine Rate (96 kHz or the host's, no latency), Maths Float/Fixed,
output Stage, Anti-alias at the host rate; the panel, in the Alikes' look; `auval` passes and `tools/do-matest` checks
levels, movement, stereo, Mid/Side, Mix and latency. **Missing**: dial values in their units; a click-free effect
switch. Tried in Ableton Live (owner, 2026-11-22); the checks still to do are in `ModAlike/Docs/to-test.md`.


## ProphAlike

An instrument inspired by the Korg Prophecy, its programs read and played. **Built** (2026-12-15 to 21): both filters, their
routing and both amps; every oscillator model (Standard, Comb, VPM, MOD, Brass, Reed, Plucked String) and the sub; the mixer with its
wave shapers, noise and feedback; EG 1-4, LFO 1-4, the Amp and Pitch EGs; the pitch section (bender, After Touch bend,
offsets, scales, portamento); the effects; the arpeggiator; controllers read from the host; Add Banks.

**2026-12-22**: over 450 programs the level is 1.1 dB, the spectrum 2.3 dB and the envelope 2.1 dB from the instrument on
average. Brass and plucked strings, the noise, wah level, LFOs that
start with a program's first note; bender and portamento move the filters; the five performance knobs (CC#19-23) with
their four pages; chords and program changes without drop-outs or ticks.

**Needs more work** (`ProphAlike/Docs/todo.md`): a list of single programs still off, most of which vary on the instrument
itself; User Scale 2.

**Built, not yet checked** - `ProphAlike/Docs/to-test.md`: the above by ear, the arpeggiator in a host, the mod wheel
picked up after a reopen, effect balance and resonance following the wheel.

## Z1Alike

An instrument inspired by the Korg Z1, measured on a Z1 (started 2026-12-16 from ProphAlike, which shares its
oscillator models, filters and modulators). **Built**: every oscillator type in either slot (Standard, Comb, VPM,
Resonance, Ring, Cross, Sync, Organ, Electric Piano, Brass, Reed, Plucked String, Bowed String) and the sub; the
mixer; both filters; the envelopes and LFOs; Unison; the effects - every insert type and the master effects, each
fitted on the Z1 (the Ensemble measured 2026-12-21); the arpeggiator, measured on the Z1; Z1 programs and EXB-MOSS
`.PCG` programs load; a hardware link.

**Needs more work** - `Z1Alike/Docs/todo.md`: 178 of the 256 factory programs within 3 dB of the Z1 at key 60; the
rest by part (counted before the Reed was rebuilt on the Z1's own type values, 2026-12-22) - Resonance bands near the top, Cross on Cross, oscillator start phases where two
sound at one pitch; the factory arpeggio Cutting test, a few clocks off; User Scale 2; the owner's A/B list.

**2026-12-22**: the arpeggiator's Flam follows the Z1's at every resolution, late steps included; the scales by name, with User Scale 1 on GLOBAL.

**2026-12-22**: the six Brass types play their own values from the Z1 in place of four borrowed bores: every type within
6 cents (they were up to 54 out), level within 2 dB in the median, breath noise at the Z1's level (it was 28 dB short),
and notes that start as the Z1's do; the bender and portamento move the filters' key tracking. Low Lip Character at the
top keys is still off.

**Built, not yet checked** - `Z1Alike/Docs/to-test.md`.

## VoyAlike

A synthesizer inspired by the Moog Voyager, measured through its external audio input (started 2026-12-16 from
Pulse2Alike's skeleton). **Built**: the three oscillators, the filter and its keyboard tracking (following the glide),
the envelopes (the attack measured 2026-12-21), glide, the busses' pitch depth, the Voyager's 128 presets and added
banks of All Presets Dumps, Link and Receive CCs, Thump and Anomalies.

**2026-12-22**: 1-2 Sync's restart is band-limited, and 1-2 Sync and 3-1 FM have switches on the OSC page.

**Needs more work** - `VoyAlike/Docs/todo.md`: the busses' other depths, the LFO's amount and S&H, the filter envelope's
own times, osc 3's triangle and 3-1 FM, the filter's other modes, the dials as the Voyager's continuous controls.

## 101Alike, 303Alike, 808Alike, 909Alike

Started 2026-12-21: the voices of the SH-101, TB-303, TR-808 and TR-909 as circuits, simulated from the service notes
with SynthLib's circuit solver. Alpha plug-ins (VST3 + AU, and Windows VST3) since 2026-12-21, played from the host; each folder
has its `Docs/todo.md`.

| | Built (2026-12-21) | Missing |
|---|---|---|
| 101Alike | The whole voice: modulator, pitch and portamento, VCO and sub-oscillator, noise, mixer, VCF and its control, envelope and its triggers, VCA; the plug-in: the panel in signal order on six tabs (101, ARP, SEQ, EXTRAS, CIRCUIT, GLOBAL), bend and the mod wheel as the bender lever; the arpeggio with 2-octave types and Scatter, a step sequencer with a randomizer and CC 102 in dragged clips, presets, a CIRCUIT tab of parts with R196, a VCF ENV of its own, TB-303 slide and accent, velocity to VCF, its envelope and VCA, Osc Reset, Bend Range and Master Tune; effects: Tone, Crusher, Delay, Reverb | Factory sounds; some parts not printed in the service notes (its todo) |
| 303Alike | The voice: VCO, ladder filter, envelopes, accent, slide; a soft attack for the note start; the plug-in: the panel on four tabs (303, SEQ, CIRCUIT, GLOBAL), slide from held keys, accent from velocity; a step sequencer with a randomizer and CC 102 in dragged clips, presets, a CIRCUIT tab of parts; Condition (a unit of its own, saved), VCF Trim (TM3), Smooth Cutoff, Master Tune; effects: six drive types and six delay types with tempo sync | Factory sounds and patterns; a pattern plug-in |
| 808Alike | Every voice, the congas (the toms' switch), claves and maracas; one noise source, as on the board; a query for whether a voice still sounds; the plug-in: Level, Pan and an output per voice, Accent from velocity, Sample Sets (under 3 % of a core on a busy pattern); a step sequencer and a randomizer acting on the drums chosen, kit and pattern presets, a CIRCUIT tab of parts with a BOARD reset per drum, the snare's two boards (REV 2 / REV 1, flipped on the 808 and CIRCUIT tabs), Tune and Decay extras (Tune on the cowbell too), a Gain per drum (a drive into a soft ceiling, before its Level) | Kits and patterns of our own |
| 909Alike | Every voice: bass drum, snare, toms, rim shot, clap, and the hats, crash and ride (clocks, counters, 6-bit D/As, envelopes, filters); the plug-in: Level, Pan and an output per voice, Accent from velocity, Sample Sets (under 3 % of a core on a busy pattern), the user's own samples or ROMs from a folder, and without them hats and cymbals the plug-in generates (2026-12-30), with a notice saying so; a step sequencer and a randomizer acting on the drums chosen, kit and pattern presets, a CIRCUIT tab of parts with a BOARD reset per drum, Tune and Decay extras, a Gain per drum (a drive into a soft ceiling, before its Level) | Kits and patterns of our own; samples of our own for users without ROM dumps |
