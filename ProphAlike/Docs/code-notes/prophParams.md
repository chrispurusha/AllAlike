# prophParams.c notes

This source is temporary scaffold inherited from an AllAlike instrument template. The sections below preserve its code-comment references only; its behaviour has not been measured against or validated on the Korg Prophecy. Replace each section with Prophecy-specific findings as the corresponding code is implemented.

## §1

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §9

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §15

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §18

Placeholder implementation note: this code path is inherited scaffolding, not a measured Prophecy behaviour.

## §19 Every program parameter on the panel (2026-12-15)

The Prophecy's whole program - 594 parameters - is on the panel, on 16 pages in the instrument's own order:
PITCH, P.EG, OSC 1, OSC 2, SHAPE, MIXER, FILTER, AMP, EG 1/2, EG 3/4, LFO, EFFECTS, COMMON, PE 1/2, PE 3/4, then
GLOBAL (the plug-in's own). `prophProgramIds.inc`, `prophProgramParams.inc` and `prophProgramPages.inc` are
written by a generator from the instrument's parameter list, so they are not edited by hand: regenerate them.
Their ids follow every earlier one (`kProphParamFirstProgram`), so no saved project's ids move; a parameter
ProphAlike already had keeps its own id and its hand-written control.

Labels are short names read with their section's title (the section says "OSC 1", the control "Fine").

A parameter at or after `kProphParamFirstProgram` is drawn dimmed until the engine plays it. It still edits,
loads from a program and saves back into one, so a program passes through ProphAlike whole.
`proph_program_text()` gives the host the same text the control shows: a name for a list, a signed number for a
bipolar value.

## §20 The OSC Set decides which model pages are shown (2026-12-15)

The Prophecy has two oscillator slots, and its OSC Set (12 choices) puts a model in each: Standard, Comb, VPM,
Mod (slot 2 only), or Brass, Reed or Pluck alone in slot 1. Each model has its own parameters, and the OSC 1 and
OSC 2 pages show only the sections of the model the OSC Set puts in that slot - changing the Set changes the
page. `proph_osc_set_model()` is the table; `gProphModelSections` names the sections each model owns; the
`shown` hook in prophDraw.c asks the one for each section of the other. The parameters of the models not shown
keep their values and are still saved in a project; only the program's own bytes follow the Set (prophPatch §10).

## §21 The CONTROL page (owner 2026-12-15)
The instrument's own controllers, to play the sound with from the panel or the host, as macros: Wheel 2 (the Mod
Wheel, CC#1), Wheel 3 up and down (CC#2, CC#3), Ribbon X and Z (CC#16, CC#17), the Foot Pedal (CC#18) and the key
pressure (After Touch) - the controllers as every factory program assigns them (COMMON, Controllers). Each is a
parameter a host can automate and its MIDI controller of the same number drives, saved with the project and taken
over from MIDI only once the controller reaches it (SYNTHLIB_PARAM_PICKUP). A sound is the instrument's Single and
nothing more (owner 2026-12-15: no format of our own), so loading one puts every controller at rest, 0. The other CCs a program may name (prophVoices notes §28) stay hidden: their MIDI still plays them.
Pitch bend is not here: it springs back, and is not saved.

## §22 The defaults are the instrument's Init Program (2026-12-16)
Every program parameter's default is the instrument's own Init Program (the first program of its Template bank),
so a fresh instance, Init Patch and a host's reset all play it. Before, the defaults were each range's zero or
centre, which left both oscillators' Pitch Slope at 0 with the keys at 0: every key played C-1. The Init Program has
Low and High Key 60 and both slopes +50 (the keyboard at unity), both oscillators at 16', Amp 1 at 99, Filter 1 LPF
with Resonance 40, and every EG at 20 with full levels. The parameters of the other oscillator models keep their
range's centre; the Init Program is a Standard pair and says nothing about them.

## §23 One voice plays as Mono (owner 2026-12-17)
Poly at Voices 1 took the one voice for each new key and forgot the keys still held, so releasing the second of two
keys left silence where the first should sound again. One voice now plays as Mono - last-note priority with the
held keys remembered, the Prophecy's own way and what the arpeggiator already took one voice to mean (prophPlugin
notes §23) - with the sound's Trigger mode and Legato deciding whether the returning key restarts the envelopes.

## §24 Osc Reset (2026-12-19)
`kProphParamOscReset`, OFF/ON, default OFF, the last id so no saved one moves (prophVoices notes §49). A plug-in
setting, never part of a sound (ids from the arpeggiator on are not), on the GLOBAL page's PLUG-IN section after
Headroom - the shared controls first, then the plug-in's own (Tails, Amp Start; `../../Docs/panel-layout.md`). Its
names are OFF/ON, so the button flips on a click and dims on OFF.
