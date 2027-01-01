# AllAlike - to do

Work that spans the plug-ins. One line per item; each product's own list is in its `Docs/todo.md`.

## Remaining work at the 2026-12-22 check-in (each product's own `Docs/todo.md` has the detail)

- Listen first: everything built since 12-20 is checked by measurement only - each product's `Docs/to-test.md`
- ProphAlike: single programs still off (A05 Comb feedback, A07 B23 A39 A55 bells, B037); User Scale 2
- Z1Alike (needs the Z1): the rest of the 256 programs over 3 dB (same-pitch start phases), Low Lip Character in the top keys, Cutting test's timing, User Scale 2; then the owner's A/B list
- Pulse2Alike: FUZZ needs a new model, not another fit (p2Drive notes §15); LP12's stopband; the mod matrix's arithmetic sources; Restore Presets to the instrument (writes its memory: owner's go-ahead)
- VoyAlike (needs the Voyager): the busses' other depths, LFO amount and S&H, the filter envelope's own times, osc 3's triangle and 3-1 FM's depth, the filter's other modes
- UltraAlike (needs the E5000): the filters and effects built 2026-12-22 compared with the instrument
- Sn2Alike: Performances
- Nl3Alike: glide in plain Poly - confirm on the instrument
- Level meters on the pages: not started
- Transition assist (owner 2026-12-22): help building the last bars of a 16-bar phrase - kick and bass cuts, filter and echo throws, risers, a drop back on the one - after the way the owner's reference albums do it

## 64-bit audio (owner, 2026-12-31)

- Every plug-in: check its audio path for 32-bit floats and move it to 64-bit where the sound is carried or fed back (filters, delays' feedback, reverbs, mix buses, saturation); samples in memory can stay 32-bit. Measure the cost before and after; the Akai builds keep 32-bit where it costs too much

## The top of the panel (proposed 2026-12-23, owner to decide)

- Pads: a row of one pad a drum under the tabs, shared through SynthLib - the name strip picks the drum, the face strikes it (harder further down) and lights whenever it is hit; for 808Alike and 909Alike
- Play: an audition button in one place on every instrument, right of the preset bar - only OneShot has one
- Copy, Paste and Load for one drum on the tab row: for 808Alike and 909Alike, where they apply to the picked pad

## Distribution

- MPC/Force plug-ins (CT 2026-11-14): inMusic's official SDK (MIT) is cloned at GitHub/mpc-plugin-builder-sdk - a VST2-ABI .so (arm32 for Live/X/One/Key/Force, arm64 for Live III/XL), MPC OS 3.10.1+, 44.1 kHz fixed, no GUI (UI from ui.json skins + 16 Q-Links), state as a chunk, glibc 2.31, a few % of one core per instance (10-40x slower than a laptop). Route: a SynthLib wrapper from tSynthLibPluginDesc to its mpc::Plugin, and ui.json generated from our page/section tables; candidates OneShot and Pulse2Alike (measure first), ModAlike only once SOUND_ENGINE_MAX_ENGINES is settable (the MPC checks free memory before loading)

## Presets and sound files

- Browse folder (SynthLib, then every Alike): one root folder, remembered in prefs, listed as every single in every `.syx`/`.mid` beneath it, subfolders included; loading from it never writes the presets
- Browse folder: rows show name, category and source (`Subfolder/File #12`), sortable A-Z, by category and by source - the bank browser needs the source column
- Link without the window, Engine On/Off, Notes On/Off (built 2026-12-24, checked against a stand-in MIDI port only): try each on its instrument - Nord Lead 3, Prophecy, Pulse 2, Supernova II, Virus TI, Voyager, Z1 - a project opened with no window, then with the instrument switched on after it
- The FX version of each (built 2026-12-24, its sound checked bit for bit in a test host): try it in Ableton on the audio track of the real instrument, with Link on
- The applications and their librarian (built 2026-12-24, checked against simulated instruments only; [applications.md](applications.md)): on each real instrument, first Read Bank and Read All, then with the owner's word one sound written to a place that can be spared, and its backup put back
- The applications: Windows and Linux; following MIDI clock
- Browse folder: Prev/Next step through the browse list while browsing; program changes and the hardware link still address the presets only
- Browse folder: an index (path, modification time, names, categories) beside the presets, rescanned only when the folder changes
- Store to next empty slot, beside Store Preset, so a kept sound never lands on an occupied one
- Import no longer replaces the presets: becomes "Replace All Presets..." (confirmed, the presets file backed up first) once the browse folder exists
- Add Banks / Move / Remove Bank (owner 2026-12-11): BUILT 12-11 in TiAlike, Sn2Alike, Nl3Alike and ProphAlike through SynthLib's presetBanks (banks past the instrument's run on AA, AB ... or 9, 10 ..., up to 128); Pulse2Alike left as it is for now (owner 12-11: needs thought - P001-P500 has no banks). Still open: skip sounds identical apart from their address

## Oscillator reset (owner 2026-12-19)

- Osc Reset through SynthLib's declick (`synthlibDeclick.h`): BUILT in all seven synths (Pulse2Alike, VoyAlike, ProphAlike, Z1Alike 2026-12-19; Sn2Alike, TiAlike, Nl3Alike 2026-12-22, survey §5) - left: whether the instruments' own jumps with the switch Off should be softened too (TiAlike's Init Phase, Nl3Alike's Dual Sine): owner's call, it moves away from the instrument

## Controllers, every Alike

- Performance controllers per frame (owner 11-16): BUILT 11-16 in Nl3Alike (wheel, bend, pressure), Sn2Alike (wheel, bend), TiAlike (bend through Sostenuto), UltraAlike (bend, wheel, pedal) - SynthLib synthlibCtlPoints.h; Pulse2Alike still takes a block's last value (its engines render a whole block each - the loop needs splitting at the points); each instrument's own smoothing measured only for the NL3 (8 steps over 6.5 ms)

## Host on/off (owner 2026-12-20), every Alike
- Switched off and on by the host: BUILT in both wrappers (SynthLib synthlibOnOff notes; VST3 2026-12-20, Audio Unit 2026-12-22): a 10 ms fade-in when the host starts calling again. In a plug-in from its next build; check a device switched off and on in Live for a click
- Confirm what Live sends when a device is switched off (reported: it just stops calling process()) - touch /tmp/<name>-log, switch it off and on, read /tmp/<name>.log
- Bypass for hosts with a bypass button (`wantsBypass`, synthlibPlugin.h notes §31): in every Alike since 2026-12-22; try it in Bitwig, Cubase or Reaper and in Logic
- After a bypass a delay's or reverb's old tail comes back where it stopped, in the synths whose effects are not cleared with their voices (Sn2Alike, TiAlike, Nl3Alike): hear whether it matters
- Idle when silent: an instrument with no voice sounding and its effects' tails gone skips its render and reports silence, which most hosts never switch off; each engine's tail test differs (delays, reverbs)

## The look (owner 2026-12-11), every Alike and G2Alike; drawn in SynthLib so all share it
- Design for alternatives: a new kind of dial, button, meter etc. is added as another drawing beside the old (as the dials with and without skirts are), never by replacing one
- Buttons: slightly rounded corners, not so round that the text no longer fits; try them without the black rectangle round them
- Buttons: a 3D look when up; while held down, look pressed (shadows; move the text if that helps)
- Consistent lighting: one light source for dials, buttons, LEDs and meters; textured window backgrounds, maybe with a choice of colour schemes
- Smoother animation between dial values where a dial has few discrete steps
- Envelopes drawn wherever there are envelopes, curves included, with draggable points as shaded (3D) circles, dials kept beside them; Korg's envelopes have more stages. Start from G2Alike's EnvADSR drawing and improve on it; look in the reference repo for anything useful. Layouts may need to change, even a tab of their own for envelopes
- Waves drawn for the oscillators, and LFO shapes, in the Alikes

## Panels, every Alike
- UltraAlike has no PANEL tab; perhaps not (owner, 12-22). The drawn panels are to serve SynthPatchLibEdit too: their tables still carry plug-in hooks
- GUI refresh (owner 2026-12-22), after the Z1's Brass and the missing features, planned with the hardware panel tab: a more rational layout and a more contemporary look on every Alike, in the manner of the owner's newer editors; one plug-in mocked up for the owner to judge first. Some knobs become sliders - to try first: envelope stages, mixer and oscillator levels, drawbars; cutoff, resonance, tuning and modulation amounts stay knobs
  - One shared piece in SynthLib: the parts (knob, slider, button, LED, wheel, ribbon, display, printed legend) in the new look, and a table per product placing them, each naming a parameter or an action. Drawn, not pictures, so it is sharp at any size and needs no file in the bundle
  - Controls follow the hardware's behaviour: pages and shift states, and what each knob edits on the page shown. ProphAlike's five knobs with their four pages (PE 1-4), wheels, ribbon and arpeggiator buttons are in the plug-in already
  - The layout is measured off the front panel drawing in the instrument's own manual (owner), which stays out of the repo, as do the makers' logos
- Undo and redo of a file dropped on a panel (SynthLib synthlibUndo notes §7)
- Receive CCs (owner 2026-12-16): the instrument's own controllers moving the plug-in, a HARDWARE On/Off. BUILT 12-16 in VoyAlike, Pulse2Alike, Nl3Alike, TiAlike and Sn2Alike on SynthLib synthlibCcIn; Sn2Alike's NRPN knobs wait for the NRPN table (record the panel's output); ProphAlike and Z1Alike: the instruments send panel edits as SysEx, which a VST3 host does not pass - needs a SysEx path
- A small live oscilloscope on each Alike (owner 2026-11-22; 12-11: single cycles, at the end of the chain but before delay and reverb, maybe G2Alike too, in the new look): the output, steady on a rising zero crossing near the lowest sounding note's period; fed by a lock-free tap of the last few blocks, drawn only while the panel is visible. One shared piece for all. BUILT 2026-12-12 on all five (SynthLib synthlibTap + meterView): the voices before the effects; G2Alike BUILT 12-12 too (top bar, the output, cycle found without a note)
- Level meters on each Alike (owner 2026-11-22; 12-11: at key points, in the new look): output and voices BUILT 2026-12-12 on all five
- Level meters at the other key places, on the tabs, to watch for clipping (owner 2026-12-22), nothing built yet. To settle: the places - the oscillators' mix into the filter, after the filter and drive, each effect in and out, the output; beside the section they belong to. The meter and its peak-with-hold in a new SynthLib file, not in synthlibPanelUi; peaks passed from the audio thread as atomics; a clip mark that stays until clicked; the same places and look in every Alike (Sn2Alike's todo has its list)
- Dial values in their units wherever the law is known (owner 2026-11-22): volume in dB, times in ms and s, rates in Hz, cutoff in Hz, pitch in semitones and cents - on the panel and in the host's parameter text alike. Sn2Alike, Nl3Alike and TiAlike BUILT 11-22 (`*_param_units`, shown while dragging too); Pulse2Alike and ModAlike BUILT 12-16 (ModAlike through `g2am_param_text()`). One place per plug-in (`param_text`), from the engine's own law, never a second copy of it
- Dial text overlapping the next control's: BUILT 2026-11-22 in all eight panels - labels and values shrink to fit (`fitted_text`); seen on a first or a busy page of each, look again at extremes
- HARDWARE: Channel is a list in Nl3Alike, Pulse2Alike and Sn2Alike, and Nl3Alike's Device is SysEx ID, a list (2026-11-22)
- Panel layout (CT 2026-11-17, `panel-layout.md`): the four synths follow it; check UltraAlike, OneShot and ModAlike against it (Voices, Same Note, Anti-alias, Link in the same places and names); release notes: projects saved before 11-17 load the moved plug-in settings wrongly

- Double-click to default BUILT 11-14 in every Alike panel; keyboard tracking's 1:1 marked and the double-click target in Pulse2Alike and Sn2Alike (TiAlike has no fixed point)

## AllAlike and SynthPatchLibEdit
- Converge (CT, 2026-11-20): every Alike learns its instrument's parameters exactly - program layout, CCs, switch
  positions, ranges and laws (Nl3Alike's fields, CC and switch tables; TiAlike's pages; Pulse2Alike's and Sn2Alike's
  dumps). SynthPatchLibEdit edits and librarian-manages instruments from `layouts/*.txt`; feed it from the same descriptions
  (a layout per instrument generated from, or shared with, the Alike), so one parameter map serves both the editor
  and the reproduction
- SynthPatchLibEdit's panels to follow `panel-layout.md` (CT, 2026-11-23): sn2.txt rebuilt from Sn2Alike first, the other layouts restyled, its renderer brought to the Alike style - the items are in `SynthPatchLibEdit/Docs/todo.md`; not started, another priority first
- Apply the work done here to SynthPatchLibEdit (CT, 2026-12-08): each Alike's tables, dump map and hardware link as a SynthPatchLibEdit layout and librarian - Sn2Alike, TiAlike (Virus TI, new), Pulse2Alike, Nl3Alike, ProphAlike; the items are in `SynthPatchLibEdit/Docs/todo.md`

## Shared code into SynthLib (survey 2026-12-08, in order; moving any of it is CT's call)

- Drawn panel: `*Draw.c` + `*Menu.c` + `*Prefs.c`, 8 copies (~490 / ~100 / ~24 lines shared) - a SynthLib panel UI driven by each product's page / section / control tables (flow layout, value menus, drag modes, double-click reset and toggles from OneShot, fitted text, the Controls menu, dial-mode prefs); products add their own widgets (arp steps, table step, presets bar); start from ModAlike's cut
- Note expression (Channel / Poly / MPE pressure, per-note bend, per-note CC): TiAlike only so far, wanted by Nl3Alike, Sn2Alike, UltraAlike - make it a SynthLib router (hidden per-channel params, the `midiMapping` callback, per-voice lookup) before the second copy
- Host render loop in `*Plugin.c`, 8 copies (~220 lines shared): event queue with controller points, host-rate resampling, tails, swap fade - a shared "voices host" around an engine's render / note / control callbacks
- Band-limited edges: in `Shared/edgeCurve` since 2026-12-24, with the other parts several of the synths compile (`Shared/Docs/code-notes/`)
- Leave: `*Params.c`, `*Arp.c` and envelopes are each product's own

## Akai MPC and Force (parked 11-21: TiAlike and Pulse2Alike load and play on the owner's MPC Live)
- On the Live's SSD (MpcLive, `MPC_DRIVE=4`) since 2026-12-14: TiAlike, Pulse2Alike, ProphAlike, Sn2Alike, Nl3Alike, OneShot, UltraAlike (all at their 12-14 builds). On a Force (OS 3.11, 2026-12-27) TiAlike, Pulse2Alike, Sn2Alike, Nl3Alike, ProphAlike, Z1Alike, VoyAlike, 101Alike and 303Alike load, play four notes and take turns on a track; measured, not listened to. Not yet on a machine: ModAlike, PpgAlike, 808Alike, 909Alike
- MPC: 303Alike takes about 80% of a Force's core and 101Alike 36%, playing or not (2026-12-27): make them sleep when silent
- MPC: 303Alike costs 4.8% of an M4 core for its one voice (TiAlike's four notes 1.1%), the circuit at twice the rate - find a cheaper step, or renders as 808Alike has
- MPC: Pulse2Alike - profiled 2026-12-14: its filter's G and k are now kept while cutoff and resonance hold (p2Filter notes §14: bit-identical, -16% of a held note); left: the drive's tanh on the signal, and the gains under a moving cutoff
- MPC: ProphAlike - profiled 2026-12-14: ~25% is pow/log, almost all the distortion curve (`Shared/pzEffects.c`, two pow() a sample on the signal itself, and the distortion is always in the path), so a kept value cannot help; only a cheaper curve would, which changes the sound slightly - measure the difference before deciding. The resampler (48 kHz to 44.1) is its largest single cost
- MPC: Nl3Alike and TiAlike - profiled 2026-12-14: maths-library calls are ~5% of a note in each; nothing worth reusing
- MPC: Sn2Alike still works its stretch out again under vibrato, glide, a moving Soften or Skew (sn2Voices notes §26) - a cheaper exact form of sn2_osc_stretch() would cover those
- MPC: try single-precision maths in the voices for the ARM32 machines (Live, X, One, Force); measure on the MPC itself before keeping it
- MPC: with Anti-alias Off, a sounding note's time is now mostly the effects and the resampler - profile them in Sn2Alike and ProphAlike
- MPC: UltraAlike's Bank list (uaPlugin notes §25) reaches only a bank's first preset - list each preset of an E4B/EXB as its own entry, or add a Preset parameter; and a bank takes 1-5 s to load (Mac), silent meanwhile - measure on the MPC
- MPC: UltraAlike's voice is still mostly its resampler after the 8-tap-a-side kernel (uaResample notes §6) - vectorise the weights and both channels' sums (NEON on the ARM32 machines), or share one set of weights across a block when the pitch holds; pitched-up notes widen the kernel up to 4x
- MPC: idle is ~10% on the Live for every product (the host's own cost, 2026-12-14) - nothing left to take out of a silent plug-in
- Voices cut short on the MPC builds (CT 2026-12-08: TiAlike): find out why. Leads: (1) the MPC sets parameter 0 to 1.0 or 0.0 and back on every prepare, and TiAlike's parameter 0 was Voices (0.0 = one voice) - every MPC build now has a spare parameter 0 (2026-12-08, SynthLib synthlibPluginVst2.c notes §10), so retest; (2) the VST2 wrapper answers 0 ("unknown") to effGetTailSize where the VST3 says infinite; (3) CC 120 and 123 both call reset(), so All Notes Off cuts releases instead of releasing
- `./do-mpc [Product...]` builds (each product's flags in its table; `tools/do-mpc <Product>` builds one), `./mpc-install <address or drive> [Product...]` installs every build or those named (2026-12-13; the per-product `do-mpc` scripts and `tools/mpc-install` are gone); SynthLib `plugin/synthlibPluginVst2.c` is the wrapper
- Voice stealing sounds abrupt on the MPC (CT 2026-12-08): check how a stolen voice is faded out in each product (the MPC builds have fewer voices, so they steal more often); compare with the desktop plug-in at the same voice count
- User banks: `AllAlike Presets/<Plug-in>.syx` at the top of the drive, read before the packed bank (2026-12-08; SynthLib synthlibPluginFiles); the user's instructions are `Docs/mpc.md`, to go into an MPC release's Read Me
- Pad pressure: DONE 2026-12-08 - GLOBAL Aftertouch Off/On in TiAlike, Pulse2Alike and Nl3Alike (Sn2Alike and ProphAlike take no pressure). Still open: a dead zone or curve, so a light touch does nothing while a firm press still works
- Presets on the MPC: DONE 2026-12-08 - builds pack none (every program Init); a bank goes in `AllAlike Presets/<Plug-in>.syx` (`./mpc-install <address> bank <Product> [file]`). A shorter list than 128 would need the wrapper to take its program count from the plug-in
- Presets: offer each product's presets as VST2 programs (the MPC lists and selects them), shipped in the folder's `Content/`; and a way to load a sound file (.syx) on the machine
- CPU, measured on the Live (11-21): TiAlike 12% idle, about +4.5% per note; Pulse2Alike 20% idle with nothing playing. Profile: per-sample pow/exp/tan/tanh and coefficient updates. Fix in the MPC build only: control-rate coefficients and envelope shapes, cheaper per-sample saturation, Pulse2Alike skipping silence
- Old-style community plug-ins on the Live are in /sdcard/VST2 Plugins (internal card, not shared in computer mode) and registered in MPC.settings pluginList-arm; ours need neither

## New plug-ins

- ModAlike: started 2026-11-13 - its own list is ModAlike/Docs/todo.md


## New plug-ins

- VoyAlike (CT 2026-12-15): a synthesizer inspired by the Moog Voyager, as a SynthLib plug-in (VST3 + AU) from the shared skeleton - the owner has the instrument (SynthPatchLibEdit already edits it: its dump map and layout are the parameter list to start from); measured from captures, as an analogue instrument's sound can only be measured
- A wavetable synth (owner 2026-12-22, idea, nothing started): PPG-style first - digital wavetable oscillators into an analogue filter and VCA modelled from the circuit, if schematics can be had - then a Blofeld-style one
- G2 player (CT 2026-12-12): a plug-in that plays G2 patches and performances without the modular editing - a panel like the Alikes' (patch browser, the eight morphs / variation, volume, Voices), on G2AlikeMaths' engine; light enough for the MPC and Force (do-mpc, no editor) and similar hosts. G2Alike's plug-in already plays the engine; what is new is the small panel, a preset list from patch folders, and the editor-less build
- Send effects plug-in (CT, 2026-12-03): a new AllAlike effect plug-in carrying the Alikes' delays and reverbs on their own, for use on a DAW send/return
- Next week (CT 2026-12-10): optimisations and architecture across the Alikes; hardware-patch mode (Pulse2Alike first: Link sending presets on host program change, editor-closed Link); GUI (filmstrip dials, ideas only from JUCE - AGPLv3); ProphAlike; UltraAlike filters; OneShot compressor/EQ
- Hardware-patch plug-ins (CT 2026-12-10, idea): separate variants built from each Alike's sources (e.g. Pulse2Alike HW: same panel, parameters and presets, no engine; MIDI port per instance, sends the sound on load and program change; later the instrument's audio from an input, GenBridge-style), rather than a mode inside the instrument; instruments with no Alike (Minitaur, Z1) via SynthPatchLibEdit's layouts, once that code is in SynthLib
- Linux: import presets in a desktop host (Pulse2Alike and one other), reopen it and confirm they are kept in `~/.config/<plug-in>` (moved there from the MPC's place 2026-12-22; built, not run)
