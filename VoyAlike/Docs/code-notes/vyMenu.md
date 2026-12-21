# vyMenu.c - notes

The panel's menu bar, modelled on SynthPatchLibEdit's: File, Presets, Sort, Voyager, Controls and Help.

- **File:** Open Patch..., Save Patch (over the current file, after a confirm; disabled with no file), Save Patch
  As..., Rename Patch..., Init Patch....
- **Controls:** SynthLib's (`synthlib_panel_ui_open_controls_menu()`): how a drag turns the dials, and the Classic
  or Shaded Look. Anomalies stays on the GLOBAL page.
- **Help:** the topics (§2), Check for Updates..., About VoyAlike....

## 1. Load Patch by Number (gone)
Pulse2Alike's three-level menu of numbered files. VoyAlike has no such menu: its sounds are the Voyager's 128
presets (§3), stepped through with Prev and Next or chosen in the preset browser.

## 2. Help
Five topics, each one SynthLib alert (word-wrapped; the alert takes up to 32 lines, but in the 320-high panel about
11 fit with the title and OK button - a longer text runs off it): the panel, sounds and program changes, linking a
Voyager, the plug-in's own settings, and Anomalies. They describe what the plug-in does now; the sounds topic changes
with the presets (vyPatch notes).

## 3. Presets
Load Preset..., Store Preset to P012 (back to the one it came from), Store Preset to..., Revert to Stored P012, and
import and export of all 128 (vyDraw notes §4, §10). Store and Revert are greyed with no preset.

## 4. Voyager
What talks to the instrument: Send Sound to Voyager (once, as a Panel Dump) and MIDI Port, the port it is on, by
name. Nothing here writes the Voyager's memory. The Link is on the GLOBAL page.

Pulse2Alike's Store Sound to Slot and Backup to Presets are still in vyDraw.c and vyPlugin.c but no menu reaches them;
their text is the Pulse 2's (500 slots), to be rewritten for the Voyager's 128 or removed if they come back.

## 5. Sort
The preset browser's order as a top-level menu - Bank / Location, Category, A-Z - shared with the other Alikes
through SynthLib (`bank_browser_sort_mode()`); Prev/Next follow it (vyDraw §15).
