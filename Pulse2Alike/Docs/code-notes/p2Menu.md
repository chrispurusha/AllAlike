# p2Menu.c - notes

The panel's menu bar, modelled on SynthPatchLibEdit's, with only the items that make sense without the instrument
connected (no Device, Backup or Restore; those talk to the hardware).

- **File, Presets, Sort:** SynthLib's presetPanel (§3).
- **Controls:** dial drag direction (rotary is not offered yet: a drag hides and holds the pointer). Anomalies
  stays on the Global page only.
- **Help:** About.

## 1. Load Patch by Number
(Removed.) The Load Preset browser took its place.

## 2. Help
Five topics (Anomalies has its own since 2026-10-26), each one SynthLib alert (word-wrapped; the alert takes up to
32 lines, but in the 320-high panel about 11 fit with the title and OK button - a longer text runs off it): the
panel, sounds and program changes, linking a Pulse 2, and the plug-in's own settings. They describe what the
plug-in does now; the sounds topic changes with the presets file (design §7).

## 3. Presets
File, Presets and Sort are SynthLib's presetPanel (its notes §6).

## 4. Pulse 2
What talks to the instrument: Send Sound to Pulse 2 (its edit buffer), Store Sound to Pulse 2 Slot... (one slot's
flash, P001-P499, after a confirm; p2Draw notes §13) and Backup Pulse 2 to Presets... - Cancel Backup in its place
while one runs, and the other two disabled meanwhile. Restore Presets to Pulse 2 waits (CT).

## 5. Sort
presetPanel notes §3, §6.
