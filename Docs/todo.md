# AllAlike - to do

Work that spans the plug-ins. One line per item; each product's own list is in its `Docs/todo.md`.

## Distribution

- The Roland reproductions (owner 2026-12-21): 101Alike, 303Alike, 808Alike and 909Alike into `do-plugins`, `do-release`, `do-release-windows` and `tools/do-windows-plugin` (PRODUCTS, with a line each, and the README's table) once they are plug-ins - today each is its circuit voices only, with no `do-plugin`
- ProphAlike's line in `do-release`, `do-release-windows` and the README still says only Filter 1 is built
- MPC/Force plug-ins (CT 2026-11-14): inMusic's official SDK (MIT) is cloned at GitHub/mpc-plugin-builder-sdk - a VST2-ABI .so (arm32 for Live/X/One/Key/Force, arm64 for Live III/XL), MPC OS 3.10.1+, 44.1 kHz fixed, no GUI (UI from ui.json skins + 16 Q-Links), state as a chunk, glibc 2.31, a few % of one core per instance (10-40x slower than a laptop). Route: a SynthLib wrapper from tSynthLibPluginDesc to its mpc::Plugin, and ui.json generated from our page/section tables; candidates OneShot and Pulse2Alike (measure first), ModAlike only once SOUND_ENGINE_MAX_ENGINES is settable (the MPC checks free memory before loading)

## Presets and sound files

- Browse folder (SynthLib, then every Alike): one root folder, remembered in prefs, listed as every single in every `.syx`/`.mid` beneath it, subfolders included; loading from it never writes the presets
- Browse folder: rows show name, category and source (`Subfolder/File #12`), sortable A-Z, by category and by source - the bank browser needs the source column
- Browse folder: Prev/Next step through the browse list while browsing; program changes and the hardware link still address the presets only
- Browse folder: an index (path, modification time, names, categories) beside the presets, rescanned only when the folder changes
- Store to next empty slot, beside Store Preset, so a kept sound never lands on an occupied one
- Import no longer replaces the presets: becomes "Replace All Presets..." (confirmed, the presets file backed up first) once the browse folder exists
- Add Banks / Move / Remove Bank (owner 2026-12-11): BUILT 12-11 in TiAlike, Sn2Alike, Nl3Alike and ProphAlike through SynthLib's presetBanks (banks past the instrument's run on AA, AB ... or 9, 10 ..., up to 128); Pulse2Alike left as it is for now (owner 12-11: needs thought - P001-P500 has no banks). Still open: skip sounds identical apart from their address

## Oscillator reset (owner 2026-12-19)

- Osc Reset through SynthLib's declick (`synthlibDeclick.h`): BUILT 2026-12-19 in Pulse2Alike, VoyAlike, ProphAlike and Z1Alike (survey §5); still to do: Sn2Alike's restrike, TiAlike's Init Phase on a Piano restrike, Nl3Alike's Dual Sine - survey and order in `osc-reset-survey.md`; each product's item is in its own todo

## Controllers, every Alike

- Performance controllers per frame (owner 11-16): BUILT 11-16 in Nl3Alike (wheel, bend, pressure), Sn2Alike (wheel, bend), TiAlike (bend through Sostenuto), UltraAlike (bend, wheel, pedal) - SynthLib synthlibCtlPoints.h; Pulse2Alike still takes a block's last value (its engines render a whole block each - the loop needs splitting at the points); each instrument's own smoothing measured only for the NL3 (8 steps over 6.5 ms)

## Host on/off (owner 2026-12-20), every Alike
- Switched off and on by the host, CPU to a minimum and no clicks. BUILT 2026-12-20 in SynthLib's VST3 wrapper (synthlibPluginVst3.cpp notes §14): a 10 ms fade-in when process() comes back after a pause or setActive/setProcessing(true), silenceFlags on all-zero buses, the calls logged. Each Alike gets it on its next build; rebuild each and check a device switched off and on in Live for a click
- Confirm what Live sends when a device is switched off (reported: it just stops calling process()) - touch /tmp/<name>-log, switch it off and on, read /tmp/<name>.log
- The same fade-in in the AU wrapper (synthlibPluginAu.c), after its pending multi-bus changes land
- A bypass parameter (VST3 kIsBypass) on every Alike for hosts with a bypass button (Bitwig, Cubase, Reaper): a few ms fade-out, then no render and silence reported until it comes back; adds a parameter to each - owner's call
- ModAlike (an effect): bypass as a short crossfade to the dry input, not a cut; its AU bypass cuts at once today
- Idle when silent: an instrument with no voice sounding and its effects' tails gone skips its render and reports silence, which most hosts never switch off; each engine's tail test differs (delays, reverbs)

## The look (owner 2026-12-11), every Alike and G2Alike; drawn in SynthLib so all share it
- Design for alternatives: a new kind of dial, button, meter etc. is added as another drawing beside the old (as Classic / Shaded Look are), never by replacing one
- Buttons: slightly rounded corners, not so round that the text no longer fits; try them without the black rectangle round them
- Buttons: a 3D look when up; while held down, look pressed (shadows; move the text if that helps)
- Consistent lighting: one light source for dials, buttons, LEDs and meters; textured window backgrounds, maybe with a choice of colour schemes
- Smoother animation between dial values where a dial has few discrete steps
- Envelopes drawn wherever there are envelopes, curves included, with draggable points as shaded (3D) circles, dials kept beside them; Korg's envelopes have more stages. Start from G2Alike's EnvADSR drawing and improve on it; look in the reference repo for anything useful. Layouts may need to change, even a tab of their own for envelopes
- Waves drawn for the oscillators, and LFO shapes, in the Alikes

## Panels, every Alike
- A CONTROL tab on every Alike (owner 2026-12-21): the standard controllers (mod wheel, control wheel, bend, pressure, pedals) and every other controller the instrument itself has, in one place, in the same layout and names across all of them
- Undo and redo of a file dropped on a panel (SynthLib synthlibUndo notes §7)
- Receive CCs (owner 2026-12-16): the instrument's own controllers moving the plug-in, a HARDWARE On/Off. BUILT 12-16 in VoyAlike, Pulse2Alike, Nl3Alike, TiAlike and Sn2Alike on SynthLib synthlibCcIn; Sn2Alike's NRPN knobs wait for the NRPN table (record the panel's output); ProphAlike and Z1Alike: the instruments send panel edits as SysEx, which a VST3 host does not pass - needs a SysEx path
- A small live oscilloscope on each Alike (owner 2026-11-22; 12-11: single cycles, at the end of the chain but before delay and reverb, maybe G2Alike too, in the new look): the output, steady on a rising zero crossing near the lowest sounding note's period; fed by a lock-free tap of the last few blocks, drawn only while the panel is visible. One shared piece for all. BUILT 2026-12-12 on all five (SynthLib synthlibTap + meterView): the voices before the effects; G2Alike BUILT 12-12 too (top bar, the output, cycle found without a note)
- Level meters on each Alike (owner 2026-11-22; 12-11: at key points, in the new look), as G2Alike's if its meter can be shared: output first, then voices / filter / effects where a panel has the stages (Sn2Alike's todo has the list); peak with a hold, clip as now. Output and voices BUILT 2026-12-12 on all five; next per-stage (filter, effects)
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
- `do-plugin` / `do-release`: 8 copies differing only in names, ids and env-var prefixes - one script driven by a per-product config (name, AU type/subtype, bundle ids, sources, extra libs), usable by G2Alike too
- Note expression (Channel / Poly / MPE pressure, per-note bend, per-note CC): TiAlike only so far, wanted by Nl3Alike, Sn2Alike, UltraAlike - make it a SynthLib router (hidden per-channel params, the `midiMapping` callback, per-voice lookup) before the second copy
- Host render loop in `*Plugin.c`, 8 copies (~220 lines shared): event queue with controller points, host-rate resampling, tails, swap fade - a shared "voices host" around an engine's render / note / control callbacks
- Presets store `*Patch.c`, 5 copies (~205 lines shared): banks of fixed-size named records, files, import/export, the browser's data side; the record format stays per product
- Hardware MIDI link `*Hardware.c` / `*HardwareWin.c`, 5 copies: the CoreMIDI and Windows port layer (pick a port, send and receive SysEx); each instrument's dialogue stays in its product
- Band-limited edge tables `*Edge.c`: identical in Nl3Alike, ProphAlike, Sn2Alike - check where the coefficients came from before moving
- Sample-player core (OneShot / UltraAlike `*Fx.c`, `*Resample.c`, `*Stretch.cpp`, `*Cache.c`, 94-98% alike): one shared core before they drift
- Leave: `*Effects.c` in Nl3Alike / ProphAlike are copies of Sn2Alike's until each has its own effects (a fix in Sn2Alike's does not reach them); `*Params.c`, `*Arp.c` and envelopes are each product's own

## Akai MPC and Force (parked 11-21: TiAlike and Pulse2Alike load and play on the owner's MPC Live)
- On the Live's SSD (MpcLive, `MPC_DRIVE=4`) since 2026-12-14: TiAlike, Pulse2Alike, ProphAlike, Sn2Alike, Nl3Alike, OneShot, UltraAlike (all at their 12-14 builds). Not MPC-buildable yet: ModAlike (G2AlikeMaths would need building for ARM Linux)
- MPC: Pulse2Alike - profiled 2026-12-14: its filter's G and k are now kept while cutoff and resonance hold (p2Filter notes §14: bit-identical, -16% of a held note); left: the drive's tanh on the signal, and the gains under a moving cutoff
- MPC: ProphAlike - profiled 2026-12-14: ~25% is pow/log, almost all dist_curve() (prophEffects.c, two pow() a sample on the signal itself, and the distortion is always in the path), so a kept value cannot help; only a cheaper curve would, which changes the sound slightly - measure the difference before deciding. The resampler (48 kHz to 44.1) is its largest single cost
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
- Screen: generate `Plugin Skins` (TUI.json pages, Q-Links.json) from each panel table, in place of the MPC's generic parameter list
- CPU, measured on the Live (11-21): TiAlike 12% idle, about +4.5% per note; Pulse2Alike 20% idle with nothing playing. Profile: per-sample pow/exp/tan/tanh and coefficient updates. Fix in the MPC build only: control-rate coefficients and envelope shapes, cheaper per-sample saturation, Pulse2Alike skipping silence
- Old-style community plug-ins on the Live are in /sdcard/VST2 Plugins (internal card, not shared in computer mode) and registered in MPC.settings pluginList-arm; ours need neither

## New plug-ins

- ModAlike: started 2026-11-13 - its own list is ModAlike/Docs/todo.md


## New plug-ins

- VoyAlike (CT 2026-12-15): a reproduction inspired by the Moog Voyager, as a SynthLib plug-in (VST3 + AU) from the shared skeleton - the owner has the instrument (SynthPatchLibEdit already edits it: its dump map and layout are the parameter list to start from); measured from captures, as an analogue instrument has no firmware sound to read
- G2 player (CT 2026-12-12): a plug-in that plays G2 patches and performances without the modular editing - a panel like the Alikes' (patch browser, the eight morphs / variation, volume, Voices), on G2AlikeMaths' engine; light enough for the MPC and Force (do-mpc, no editor) and similar hosts. G2Alike's plug-in already plays the engine; what is new is the small panel, a preset list from patch folders, and the editor-less build
- Send effects plug-in (CT, 2026-12-03): a new AllAlike effect plug-in carrying the Alikes' delays and reverbs on their own, for use on a DAW send/return
- Next week (CT 2026-12-10): optimisations and architecture across the Alikes; hardware-patch mode (Pulse2Alike first: Link sending presets on host program change, editor-closed Link); GUI (filmstrip dials, ideas only from JUCE - AGPLv3); ProphAlike; UltraAlike filters; OneShot compressor/EQ
- Hardware-patch plug-ins (CT 2026-12-10, idea): separate variants built from each Alike's sources (e.g. Pulse2Alike HW: same panel, parameters and presets, no engine; MIDI port per instance, sends the sound on load and program change; later the instrument's audio from an input, GenBridge-style), rather than a mode inside the instrument; instruments with no Alike (Minitaur, Z1) via SynthPatchLibEdit's layouts, once that code is in SynthLib
