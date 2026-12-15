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
