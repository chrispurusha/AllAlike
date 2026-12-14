# UltraAlike to test

Built but not yet checked in a host or against the instrument. Confirmed: delete the line. Failed: move it to todo.md.

- The skeleton (2026-11-14): loads in a host as UltraAlike, plays a sample as OneShot did, and sits beside OneShot without either replacing the other
- Bank presets (plugin notes §12): load an Emulator X .exb, Prev/Next through its presets, play across the keyboard - zones by key and velocity, loops held, the project reopening on the same preset
- Loop ends one frame earlier (SynthLib emuBank notes §3): Soul Oohs held - no tick on each loop
- Shift-drag a dial: a quarter of the movement, in each dial mode but Rotary
- Bank amplifier envelopes (uaBankVoice notes §3): plucked and held presets against Emulator X3 - stage times and the shape of each segment
- Panel tidied (uaParams notes §12): PITCH, PLAY, OUTPUT, ENVELOPE only; nothing a bank preset ignores
- One preset or sample an instance (uaPlugin notes §13): no tabs; a project reopens on its bank and preset
- Bank envelopes in the E5000's shape (11-16, uaBankVoice notes §5): decays and releases straight in dB, levels on the measured law (50% is ~44 dB down, not 6) - play a few Emulator X presets, especially pads with low sustains, and say whether they now sit right or fall too quiet
- Anti-alias Off and Polarity on the GLOBAL section (11-16): play a bank preset high and low with Anti-alias Off and listen for the E5000's air; Polarity Inverted flips the output
- ENVELOPE dials on a bank preset (11-16, uaBankVoice §6, uaPlugin §15): loading or stepping a preset moves Attack/Decay/Sustain/Release to its envelope (Hold Inf, AHDSR); turning one changes that stage of every voice in proportion; reopening a project keeps an edited dial's sound; the preset line reads P000...
- The E5000 panel (11-16): PITCH/PLAY/OUTPUT/AMP ENV RATE/LEVEL/GLOBAL - a preset's rates and levels land on the dials, and turning one moves every voice; a loose WAV plays through the same voice with the dials' envelope; Solo plays one note at a time
- Emulator X envelopes read as rates (11-16, uaEosEnv §5, SynthLib emuBank §7): 9ft Grand Piano decays over ~20 s and releases in ~1 s; check pads, plucks and drums sound the right length - the x254 scale is inferred from the library, not confirmed against Emulator X
- Sustain pedal (11-16, uaBankVoice §9, uaPlugin §17): CC 64 holds released notes on the piano until the pedal lifts, in the VST3 and the AU
- Pitch bend and mod wheel (11-16, uaBankVoice §10, uaParams §16): the wheel bends held and releasing notes by Bend Range (default 2); the mod wheel is received but drives nothing yet
- Output headroom (11-16, uaPlugin notes §18): the plug-in plays 6 dB quieter than before, as the other Alikes; Polarity still flips it
- Voice Limit, Steal, Same Note on GLOBAL (11-16, uaBankVoice notes §11): a pedalled repeated note stops at the limit (CPU levels off); lower the limit and the CPU falls; Steal Released takes faded tails before held notes; Same Note Piano keeps a repeated key to one voice without a click; a pedalled chord's CPU falls as its tail dies away (voices under -100 dB let go)
- Page tabs (11-16, uaDraw notes §22): OSC / AMP / GLOBAL under the waveform switch on release; each page shows its sections (AMP: Output and both envelope rows; GLOBAL: Anti-alias, Polarity, Voices, Steal, Same Note)
- Fast wheel/bend/aftertouch moves (11-16, SynthLib synthlibCtlPoints.h): smooth, not stepping once a host block
- Panel colours (11-17, ../Docs/panel-layout.md Colours): Off buttons dimmed in their section's colour, not grey; OUTPUT sage, PLAY rose; greyed controls still read as unavailable
- `.E4B` banks (2026-11-21): load several from the library and play them; on the E5000, the same preset side by side - pitch especially: a sample plays at its recorded rate plus any retuning in its pitch word (SynthLib emuBank §8), and some one-step (1.6 cent) retunings may be rounding
- SFZ instruments (2026-11-21): the Culture Library kits - velocity layers by playing softly and hard, one-shot hits ringing past the key's release, the layered regions' levels
- Prev / Next past a bank's end (2026-11-21, uaPlugin §20): through a folder of SFZs and across the E4B folders, back landing on the previous bank's last preset
- SFZ envelopes (uaEosEnv §13): an SFZ with ampeg_attack/decay/sustain/release against another player
- Release samples (2026-11-21, uaBankVoice §13): a Culture "& note off" instrument (congas triple set fibre m1 & note off) - the lift-off sounds when the key is let go, softer with a soft note; is its level as Independence plays it?
- Buttons of two options flip on a click instead of opening a list (2026-11-22, ../Docs/panel-layout.md)
- Tails (Controls > Tails): with it On, change sound mid-note with a long release - the old sound should play out under the new one with no click, and stop a few seconds after it falls silent
- Mod wheel saved and picked up (2026-12-07, SynthLib state notes §7): a project saved with the wheel up reopens with the wheel's effect still on; moving the real wheel changes nothing until it reaches or passes that position, from above or below
- Panel now SynthLib's synthlibPanelUi (2026-12-13): dials drag in each mode, double-click resets, lists and toggles, layer and page tabs, Mute/Clear, Prev/Next/Load/Play/Reset, arrows and Space, Controls menu (shared items and this product's); a greyed control does nothing; editor otherwise pixel-identical
- Modulated filters (2026-12-13): play the owner's list of modulated-filter presets on UltraAlike and the E5000 - cords to the cutoff and Q are in (12-13): filter envelope, LFOs, key, velocity, wheels, pressure; and velocity, key and DC to level and pan (§18) - check that velocity-switched and velocity-faded presets feel right
- UltraAlike waveform for the note played (2026-12-13): load a bank preset, play notes at several velocities - the lanes should follow (C1 vel 100 before any note); not yet seen in a host
- UltraAlike cords to pitch and envelope rates (2026-12-13): EOS presets with mod-wheel vibrato (ModWl -> C02Amt), the pitch wheel through its cord, velocity-slowed attacks - by ear against the E5000
- UltraAlike modulation pages (2026-12-13): hold a note and turn Freq, Q and a cord amount - the sound should follow at once, with no zipper on Q (uaFilter notes §6); a WAV, SFZ or .exb: turn Freq and Q - it filters now - patch FEnv+ -> FilFreq and hear the envelope, and an LFO cord, and turn Tune on a held note (uaBankVoice notes §26-27); an .exb whose bank holds a filter (Synth Mania X, Saw Basses X) now plays it, and its fine tuning (SynthLib emuBank §11); choose an EOS preset with a filter envelope (OBe Lead, Orbit 4Ka P160), check the FILTER/ENV/LFO/CORDS dials show its first voice, that moving Freq or the FEnv cord's amount changes the sweep, and that a project saved and reopened keeps both the preset's modulation and any dial edits
- UltraAlike waveform (2026-12-13): a bank lane and a loose sample centred on their zero lines; a stereo sample as two strips
- UltraAlike Headroom dial (2026-12-13): 0 to -30 dB in eight steps on GLOBAL
- [ ] UltraAlike on the MPC (2026-12-14): the Bank list shows the three example banks; each plays (Drums on the GM drum keys, Keys, Pads looping); a saved project reopens on its own bank; how long a bank takes to load there
- [ ] UltraAlike on the MPC (2026-12-14): the shorter resampling kernel (uaResample notes §6) - one pad voice's CPU against the 15% before, and no dulling heard
