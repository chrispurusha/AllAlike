# ProphAlike to test

The current implementation is temporary scaffolding and has not been validated against the instrument.

- Open the VST3 and Audio Unit in a host; confirm each editor, audio render, note handling and saved state.
- Confirm the hardware link and preset import/export are clearly understood as inherited placeholder code before enabling either in a real session.
- Replace this list with checks against measured Prophecy behaviour as the engine is implemented.
- First playable version (2026-11-21): Filter 1 (THRU/LPF/HPF/BPF/BRF, Cutoff, Resonance) by ear against the Prophecy, in Maths FIXED and FLOAT; the Amp EG's eight controls
- Tails (GLOBAL > PLUG-IN > Tails): with it On, change sound mid-note with a long release and delay/reverb - the old sound should play out under the new one with no click, and stop a few seconds after it falls silent
- Mod wheel saved and picked up (2026-12-07, SynthLib state notes §7): a project saved with the wheel up reopens with the wheel's effect still on; moving the real wheel changes nothing until it reaches or passes that position, from above or below
- Panel now SynthLib's synthlibPanelUi (2026-12-13): page tabs, dials in each drag mode, double-click reset, Shift fine, lists and Off/On buttons, envelope points dragged (two-parameter points too), the patch bar (Prev/Next/Load, name edit), Link's NO PORT/BUSY amber, Controls menu; editor otherwise pixel-identical; the delay Sync menu now offers all 35 values in narrow cells (was cut at 32)
- Headroom dial (2026-12-13): GLOBAL's Headroom steps 0 to -30 dB, -6 the default; check the level changes by the steps it says
- Asleep when silent (2026-12-14): 3 s after the last sound the engine stops (MPC idle Sn2Alike 25% -> 10%, owner); check the first note after a pause plays at once and whole, a long delay/reverb tail is not cut, and a fresh instance plays its first note
- MPC build (2026-12-14): Anti-alias defaults Off and the resampler filter is half length (equal rates pass straight through); check the sound on the MPC is acceptable and turning Anti-alias On there still works
