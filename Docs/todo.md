# AllAlike - to do

Work that spans the plug-ins. One line per item; each product's own list is in its `Docs/todo.md`.

## Distribution

- Update check (CT 2026-11-14): ask GitHub's releases API for the newest tag at start (opt-out in prefs, at most daily), compare with the build's version, show "Update available" with a link; shared in SynthLib so every app and plug-in gets it
- Auto-install updates (CT 2026-11-14): investigate whether it is possible - download the .dmg/.zip, verify it, replace the app or the installed plug-ins; unsigned builds mean quarantine to clear, /Library plug-in folders may need admin, a plug-in cannot be replaced while a host has it loaded, and a public repo must never fetch and run anything unverified
- MPC/Force plug-ins (CT 2026-11-14): inMusic's official SDK (MIT) is cloned at GitHub/mpc-plugin-builder-sdk - a VST2-ABI .so (arm32 for Live/X/One/Key/Force, arm64 for Live III/XL), MPC OS 3.10.1+, 44.1 kHz fixed, no GUI (UI from ui.json skins + 16 Q-Links), state as a chunk, glibc 2.31, a few % of one core per instance (10-40x slower than a laptop). Route: a SynthLib wrapper from tSynthLibPluginDesc to its mpc::Plugin, and ui.json generated from our page/section tables; candidates OneShot and Pulse2Alike (measure first), ModAlike only once SOUND_ENGINE_MAX_ENGINES is settable (the MPC checks free memory before loading)

## Presets and sound files

- Browse folder (SynthLib, then every Alike): one root folder, remembered in prefs, listed as every single in every `.syx`/`.mid` beneath it, subfolders included; loading from it never writes the presets
- Browse folder: rows show name, category and source (`Subfolder/File #12`), sortable A-Z, by category and by source - the bank browser needs the source column
- Browse folder: Prev/Next step through the browse list while browsing; program changes and the hardware link still address the presets only
- Browse folder: an index (path, modification time, names, categories) beside the presets, rescanned only when the folder changes
- Store to next empty slot, beside Store Preset, so a kept sound never lands on an occupied one
- Import no longer replaces the presets: becomes "Replace All Presets..." (confirmed, the presets file backed up first) once the browse folder exists
- If import stays as an add: append from the first empty bank, a file per bank, skip singles identical apart from their address, report what was added - and the fixed preset counts (TiAlike 23 banks) would have to grow

## Controllers, every Alike

- Performance controllers per frame (owner 11-16): BUILT 11-16 in Nl3Alike (wheel, bend, pressure), Sn2Alike (wheel, bend), TiAlike (bend through Sostenuto), UltraAlike (bend, wheel, pedal) - SynthLib synthlibCtlPoints.h; Pulse2Alike still takes a block's last value (its engines render a whole block each - the loop needs splitting at the points); each instrument's own smoothing measured only for the NL3 (8 steps over 6.5 ms)

## Panels, every Alike
- A small live oscilloscope on each Alike (owner 2026-11-22): the output, steady on a rising zero crossing near the lowest sounding note's period; fed by a lock-free tap of the last few blocks, drawn only while the panel is visible. One shared piece for all
- Level meters on each Alike (owner 2026-11-22), as G2Alike's if its meter can be shared: output first, then voices / filter / effects where a panel has the stages (Sn2Alike's todo has the list); peak with a hold, clip as now
- Dial values in their units wherever the law is known (owner 2026-11-22): volume in dB, times in ms and s, rates in Hz, cutoff in Hz, pitch in semitones and cents - on the panel and in the host's parameter text alike. Sn2Alike, Nl3Alike and TiAlike BUILT 11-22 (`*_param_units`, shown while dragging too); next Pulse2Alike and ModAlike (their todos ask for it). One place per plug-in (`param_text`), from the engine's own law, never a second copy of it
- Dial text overlapping the next control's: BUILT 2026-11-22 in all eight panels - labels and values shrink to fit (`fitted_text`); seen on a first or a busy page of each, look again at extremes
- HARDWARE: Channel is a list in Nl3Alike, Pulse2Alike and Sn2Alike, and Nl3Alike's Device is SysEx ID, a list (2026-11-22)
- Panel layout (CT 2026-11-17, `panel-layout.md`): the four synths follow it; check UltraAlike, OneShot and ModAlike against it (Voices, Same Note, Anti-alias, Link in the same places and names); release notes: projects saved before 11-17 load the moved plug-in settings wrongly

- Double-click to default BUILT 11-14 in every Alike panel; keyboard tracking's 1:1 marked and the double-click target in Pulse2Alike and Sn2Alike (TiAlike has no fixed point)

## AllAlike and SynthEdit
- Converge (CT, 2026-11-20): every Alike learns its instrument's parameters exactly - program layout, CCs, switch
  positions, ranges and laws (Nl3Alike's fields, CC and switch tables; TiAlike's pages; Pulse2Alike's and Sn2Alike's
  dumps). SynthEdit edits and librarian-manages instruments from `layouts/*.txt`; feed it from the same descriptions
  (a layout per instrument generated from, or shared with, the Alike), so one parameter map serves both the editor
  and the reproduction
- SynthEdit's panels to follow `panel-layout.md` (CT, 2026-11-23): sn2.txt rebuilt from Sn2Alike first, the other layouts restyled, its renderer brought to the Alike style - the items are in `SynthEdit/Docs/todo.md`; not started, another priority first

## Akai MPC and Force (parked 11-21: TiAlike and Pulse2Alike load and play on the owner's MPC Live)
- `tools/do-mpc <Product>` builds, `tools/mpc-install` installs; SynthLib `plugin/synthlibPluginVst2.c` is the wrapper
- Presets: offer each product's presets as VST2 programs (the MPC lists and selects them), shipped in the folder's `Content/`; and a way to load a sound file (.syx) on the machine
- Screen: generate `Plugin Skins` (TUI.json pages, Q-Links.json) from each panel table, in place of the MPC's generic parameter list
- CPU, measured on the Live (11-21): TiAlike 12% idle, about +4.5% per note; Pulse2Alike 20% idle with nothing playing. Profile: per-sample pow/exp/tan/tanh and coefficient updates. Fix in the MPC build only: control-rate coefficients and envelope shapes, cheaper per-sample saturation, Pulse2Alike skipping silence
- Old-style community plug-ins on the Live are in /sdcard/VST2 Plugins (internal card, not shared in computer mode) and registered in MPC.settings pluginList-arm; ours need neither

## New plug-ins

- ModAlike: started 2026-11-13 - its own list is ModAlike/Docs/todo.md


## New plug-ins

- Send effects plug-in (CT, 2026-12-03): a new AllAlike effect plug-in carrying the Alikes' delays and reverbs on their own, for use on a DAW send/return
