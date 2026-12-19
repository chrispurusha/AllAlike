# z1Params.c notes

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
GLOBAL (the plug-in's own). `z1ProgramIds.inc`, `z1ProgramParams.inc` and `z1ProgramPages.inc` are
written by a generator from the instrument's parameter list, so they are not edited by hand: regenerate them.
Their ids follow every earlier one (`kZ1ParamFirstProgram`), so no saved project's ids move; a parameter
Z1Alike already had keeps its own id and its hand-written control.

Labels are short names read with their section's title (the section says "OSC 1", the control "Fine").

A parameter at or after `kZ1ParamFirstProgram` is drawn dimmed until the engine plays it. It still edits,
loads from a program and saves back into one, so a program passes through Z1Alike whole.
`z1_program_text()` gives the host the same text the control shows: a name for a list, a signed number for a
bipolar value.

## §20 The OSC Set decided which model pages were shown (2026-12-15; replaced by §24)

The Prophecy has two oscillator slots, and its OSC Set (12 choices) puts a model in each: Standard, Comb, VPM,
Mod (slot 2 only), or Brass, Reed or Pluck alone in slot 1. Each model has its own parameters, and the OSC 1 and
OSC 2 pages show only the sections of the model the OSC Set puts in that slot - changing the Set changes the
page. `z1_osc_set_model()` is the table; `gZ1ModelSections` names the sections each model owns; the
`shown` hook in z1Draw.c asks the one for each section of the other. The parameters of the models not shown
keep their values and are still saved in a project; only the program's own bytes follow the Set (z1Patch §10).

## §21 The CONTROL page (owner 2026-12-15)
The instrument's own controllers, to play the sound with from the panel or the host, as macros: Wheel 2 (the Mod
Wheel, CC#1), Wheel 3 up and down (CC#2, CC#3), Ribbon X and Z (CC#16, CC#17), the Foot Pedal (CC#18) and the key
pressure (After Touch) - the controllers as every factory program assigns them (COMMON, Controllers). Each is a
parameter a host can automate and its MIDI controller of the same number drives, saved with the project and taken
over from MIDI only once the controller reaches it (SYNTHLIB_PARAM_PICKUP). A sound is the instrument's Single and
nothing more (owner 2026-12-15: no format of our own), so loading one puts every controller at rest, 0. The other CCs a program may name (z1Voices notes §28) stay hidden: their MIDI still plays them.
Pitch bend is not here: it springs back, and is not saved.

## §22 The defaults are the instrument's Init Program (2026-12-16)
Every program parameter's default is the instrument's own Init Program (the first program of its Template bank),
so a fresh instance, Init Patch and a host's reset all play it. Before, the defaults were each range's zero or
centre, which left both oscillators' Pitch Slope at 0 with the keys at 0: every key played C-1. The Init Program has
Low and High Key 60 and both slopes +50 (the keyboard at unity), both oscillators at 16', Amp 1 at 99, Filter 1 LPF
with Resonance 40, and every EG at 20 with full levels. The parameters of the other oscillator models keep their
range's centre; the Init Program is a Standard pair and says nothing about them.

## §23 Each type's own settings (2026-12-17)

The Z1 types the Prophecy does not have (Resonance, Ring and Cross and Sync in either slot, Organ, E.Piano, Bowed)
each get a parameter for every setting in their block, in the Z1's own units and lists. The tables are generated
(z1BlockIds.inc, z1BlockParams.inc, z1BlockPages.inc, z1BlockFields.inc); `gZ1BlockFields` says where each sits in
the program, which slot and type it belongs to, and its place among that type's settings. A source setting uses the
Z1's 49-entry list; `z1_engine_source()` turns it into the engine's source number (0 for the effect switches, which
the engine does not have). Ring in OSC 2 used the Prophecy MOD's parameters until this date; it now has its own like
the rest.

## §24 A type per slot (2026-12-17)

OSC1 Type and OSC2 Type replace the OSC Set: any of the 13 types in OSC 1, the first nine in OSC 2, as on the Z1.
`z1_type_model()` gives the engine model that plays a type, `z1_slot_model()` the one in a slot (Brass, Reed and
Pluck in OSC 1 leave OSC 2 to Standard), and the OSC pages show that model's sections. `z1_model_built()` names the
models the engine has; the rest play as a Standard saw until they are built - since 2026-12-18 only the Bowed.
The E.Piano is played in either slot (z1EPianoOsc), all its settings lit but the Click Level. Ring, Cross and Sync are the MOD
oscillator in either slot: in OSC 1 it hears OSC 2's sample of the frame before, as the VPM does. Its settings come
from the slot's block: Input OSC (the other oscillator), Sub, Noise, or Filter 1 or 2 (both the filtered feedback,
z1ModOsc §4); the carrier or slave wave; the depth and its two modulators. Ring's Type and Wave Edge, and Cross's
and Sync's Wave Edge, do nothing yet.

## §25 Parameters added after the rest (2026-12-17)
The sub oscillator's own pitch (z1Patch §12) came after every other parameter, so its ids go after OSC2 Type, from
`z1LateIds.inc` and `z1LateParams.inc`, and no earlier id moves. Its controls are on the OSC MOD page as SUB PITCH and
SUB PITCH MODULATION. The Prophecy's Sub relative semitone and fine tune are no longer on the panel.

## §26 The Comb's own settings (2026-12-17)
The Z1's Comb has its own block in each slot - Input Select, Wave Level, Noise Level, Width, Input Level Mod source and
intensity, Feedback, two Feedback Mods, High Damp and its Mod (z1CombOsc §11-§14) - and the Prophecy's Comb, with its
own wave, a single noise level and a loop LPF, is not the Z1's. So the Comb gets parameters like the other Z1 types
(§23), and the Prophecy Comb's page sections are no longer shown and its program rows are no longer read. Being
added after the rest, its ids come from `z1BlockLateIds.inc` and `z1BlockLateParams.inc` and go after the sub's
(§25), and no earlier id moves.

A program change applies every parameter from `kZ1ParamFirstOwn` on to the engine; before this the Z1's own settings
- the types' blocks and the sub's pitch - reached it only when a control was moved.

## §27 The controllers: X-Y pad, knobs, switches (2026-12-17)

The Prophecy's ribbon is gone; the Z1 has an X-Y pad, five knobs, two switches and a foot switch and pedal. The host
controllers keep their ids and change their names: CC#16 and 17 are the pad's X and Y, resting at 64; CC#19-23 are
Knobs 1-5; the foot pedal is CC#4, as the Z1 sends it; CC#18 is a plain hidden controller. SW1, SW2 and the foot
switch are parameters of their own on CC#80, 81 and 82, added after every other id, and are not part of a sound.
A sound loads with each controller at its own default, so the pad comes back to its centre.

The program's controller settings are four bytes, placed by the program map: 479 SW1 Function (bits 0-6) and Mode
(bit 7), 480 the same for SW2, 481 Foot SW Function and Mode, 482 Pedal Function (bits 0-2) and Pad Hold (bit 3).
Their lists are the Z1's own labels; what each function does is §35.

The CONTROL page draws the pad right of the controller sections. A press on it is the pad's until released, as one
undo step; on release X and Y spring back to the centre unless the program's Pad Hold is on.

The EFFECTS page is laid out in four rows so it fits: DISTORTION and EQ, WAH and SELECT, DELAY and REVERB, then
CHORUS / FLANGER and OUTPUT. The section order is set in z1ProgramPages.inc; a regeneration must keep it.



## §28 The Standard oscillator's wave shaper bytes (2026-12-17)

The Z1's parameter list leaves OSC 1's byte 184 and OSC 2's byte 236 blank where the Standard oscillator's Wave Shape
sits, and the map generator named nothing there, so Wave Shape was never read; its Balance (187, 239) was meant to
become Output Gain = Balance and Thru Gain = 99 - Balance but failed on a lookup. Both are placed now, for the
Standard model only (the same bytes are other models' settings). Against the Z1's shaper takes (Clip 50 and 99,
Balance 50, Input 50, Reso 50) the cycle now matches at 0.93-0.999 and the level within 0.3 dB; before, ours played the
plain saw. Reso 99 still differs (cycle 0.43-0.90 by key), and the Balance's modulation (188-189, 240-241) is not read.

## §29 The Reed, Brass and Pluck's own stages (2026-12-17)
The three models Z1Alike plays with the Prophecy's programs each end in stages the Prophecy has not: the Reed in a
high-pass (Fc, Resonance), a peaking EQ (Freq, Q, Gain) and a wave shaper (Offset, Shape, its table in the top bit of
the Shape byte, a Shape modulation); the Brass in a peaking EQ and Strength, an overdrive; the Pluck in a Harmonics
position, a Pickup (switch, position, modulation), a Low EQ and a Low Boost, and a modulation of its Dispersion (the
Prophecy's Inharmonicity). Their bytes (Reed 196-205, Brass 196-199, Pluck 180-181 and 189-198) are block settings
(§23), shown in each model's own sections on OSC 1 and gated on its type, and their ids go after every other
parameter, the controllers included, so no earlier id moves. They load and save with a program. The Reed's and
the Brass's are played (z1Voices notes §60) and lit with their model, and so are the Pluck's pickup switch, Low EQ
and Low Boost; the pickup's position and the Harmonics are not yet, and are drawn dim.

## §30 Triangle Phase Shift (2026-12-18)
`kZ1ParamStdTriPhase` and `kZ1ParamStd2TriPhase`, at the end of the list, read the Standard oscillator's Triangle
Phase Shift (bytes 173 and 225, signed). A type the engine does not have resets them to 0 with the rest of the
oscillator. What they do: z1StdOsc notes §7.

## §31 VPM Wave Shape Type (2026-12-18)
`kZ1POsc1VPMOSCCarrierShapeType` and `kZ1POsc2VPMOSCCarrierShapeType`, at the end of the list, read the VPM carrier's
Wave Shape Type (bytes 179 and 231): TYPE1 or TYPE2, a value of 2 read as TYPE1. A new program starts at TYPE1, the
Z1's own INIT. What they do: z1VpmOsc notes §8.

## §32 The Z1's effects (2026-12-18)
`kZ1ParamFxSend`, `kZ1ParamFxSendModSource`, `kZ1ParamFxSendModIntensity`, `kZ1ParamFx1Type`, `kZ1ParamFx2Type` and
`kZ1ParamMasterFxType`, at the end of the list, read the Effect Send and its modulation (bytes 407-409) and each slot's
type (bytes 410, 433 and 456). A slot's "model" is its type (`z1_slot_model()`, slots 3-5), so the effect blocks'
parameters (§23) show and save only for the type selected, as the oscillators' do. The panel has a page for each
insert (FX 1, FX 2) and one for the send, the Master Effect, the 2-band EQ and the output (MASTER FX), which replaces
the Prophecy's EFFECTS page; the 2-band EQ left the NOISE page. Its gains are read at half the program's value
(z1Effect notes §17). What the effects do: z1Effect notes.

## §33 The Z1's settings beyond the first parameters
The first parameters (those up to `kZ1ParamFirstProgram`) were the Prophecy's. The Z1 has settings the Prophecy has not, and
they come after every earlier id (`kZ1ParamFirstOwn`), so no id moves. They are generated (`z1OwnIds.inc`, `z1OwnParams.inc`,
`z1OwnPages.inc`, and the later `z1LateIds.inc` and `z1LateParams.inc`): the common pitch and Portamento Time modulations, each
oscillator's pitch Mod1 controller and Mod2, Unison, the noise generator's filter, the mixer's switches, the EQ, each filter's
second band, the EGs' Level, Time and per-segment modulations, and the LFOs' second Frequency source and MIDI Sync. Each
has its place in the program through the field table (z1Patch §11), and the panel shows it on the page of its section.
Like the oscillator types' blocks (§23), a program change applies them to the engine (§26).

## §34 Filter Link (2026-12-18)
Bit 2 of the filter section's first byte (program byte 311, beside the Routing in bits 0-1 and the panel EG knob's
target in bits 4-5) is an Off/On, Filter 2's link to Filter 1; it is set in 54 of the 256 factory programs.
On, Filter 2 plays Filter 1's settings - type, Input Trim, Cutoff, Resonance and their modulation - so the two in
series make one four-pole filter, steeper and with a much taller resonance than either alone. Measured on the Z1: a
saw at key 36 through Filter 1 LPF at Cutoff 54, Trim 44, SERI1, at Resonance 0 and 77, the bit off and on. Off,
ours matched as it was (within 0.6 dB in level); on, the Z1 fell 7 dB in the passband and 19-26 dB more at 1-2 kHz
at Resonance 0, and stood 9 dB louder at Resonance 77 - exactly what Filter 2 given Filter 1's settings gives, within
0.2 dB in every octave to 2 kHz at Resonance 0 and 1-2 dB at 77. The plug-in reads the bit as Filter Link (ROUTING
page) and copies Filter 1's settings into Filter 2's when it is on. Filter 1 as 2BPF keeps Filter 2 its own.

The Z1 holds the panel knob's target to the link: sent with the bit off it rewrites the target to Filter 1&2, with it
on to Filter 1. Over the 54 linked programs (key 60, effects bypassed) 33 are within 3 dB of the Z1 at the start of the
note (was 29) and 40 held (was 32); X Out There (A009, B018) rose 12 dB and BPF Sweep 10.

## §35 What the switches and the pedal do (2026-12-18)
SW1, SW2 and the Foot SW each carry a Function and a Mode (§27), and the pedal a Function. The functions are the Z1's
own list, and each names the MIDI controller the switch sends on the instrument (its published MIDI implementation):
Mod.SW (CC#80-82), Master FX Off/On (CC#92), Effect 1 and 2 Off/On (CC#94, 95), Mono SW (CC#18), Unison (CC#75), and for
the Foot SW also Damper (CC#64), Portamento SW (CC#65), Sostenuto (CC#66), Arpeggio Off/On and Pad Hold; Octave Up and
Down have none. The pedal's are Foot Pedal (CC#4), Breath (CC#2), Portamento Time (CC#5), Volume (CC#7), Panpot (CC#10)
and Expression (CC#11). `z1_function_on()` says whether a function is on: a switch set to it and on, or its own
controller - CC#18 (host), 64, and the new hidden CC#65, 66, 75, 92, 94 and 95 (`kZ1ParamCc...`, at the end of the
list, not part of a sound). All of it is worked out where the sound is read from the parameters, so the host's
automation, a MIDI controller and the panel all act the same way.

- Mod.SW is a mod source only while its switch is set to Mod; set to anything else the source reads 0, as the instrument
  then sends another controller.
- An effect slot plays when its CC (default on) is on and every switch set to it is on (`z1_effect_on()`); the plug-in
  layer ANDs that into each slot's `on`, with the GLOBAL Effects Bypass (the slot then fades, below). A sound loads with an effect switch on (Latch)
  so a switch set to an effect starts as the effect plays, and off in Unlatch.
- Octave Up and Down move the note a key plays by 12 semitones, taken when the key goes down and kept until it goes up,
  so a switch pressed while a note holds does not leave it sounding. Both on cancel.
- Mono SW, Unison and Portamento SW force the setting on when on; off, the program's own setting stands. Arpeggio and
  Pad Hold likewise add to the panel's.
- Damper adds to the sustain pedal. Sostenuto holds the keys that were down as it went on: their key-ups wait until it
  goes off, and a key pressed after it is not held.
- The pedal sends the controller its function names, as a mod source: the CC#4 source is 0 unless the function is Foot
  Pedal, and Breath, Portamento Time, Volume, Panpot and Expression read as CC#2, 5, 7, 10 and 11. Portamento Time sets
  the program's time to the pedal times 99; Volume and Expression scale the output by the pedal squared; Panpot sets the
  output pan (0..127) in place of the program's. The plug-in applies the pedal's volume to the voices' sum one
  sample at a time through a one-pole (5 ms at 48 kHz), so a step in the pedal cannot zipper; the panpot goes through the effects section's own per-sample pan smoothing. A sound loads with a Volume or Expression pedal full and a Panpot pedal at the
  centre, so the sound is not silent until the pedal moves.
- Unlatch: pressing a switch on the panel turns it on and letting go turns it off (the pointer's release). Received
  CC#80-82 are states, whichever the Mode.

Measured on the Z1 (2026-12-18, edit buffer, over MIDI, a plain saw, level read in 0.4 s windows):
- CC#7 and CC#11 are each a level of (value / 127)^2: 100 gives 0.620, 64 0.254, 32 0.0635, 16 0.0159 (the square gives 0.620,
  0.254, 0.0635, 0.0159), and together they multiply (CC#11 32 then CC#7 64 gave 0.0164 = 0.0635 x 0.254). The plug-in takes
  host CC#7 and CC#11 as hidden parameters for that, and the pedal's Volume and Expression functions use the same law.
- CC#10 is an equal-power pan on the 0..127 scale with 64 the centre: left/right against the centre 1.423/0.003 at 0, 1.312/0.546
  at 32, 0.537/1.302 at 96 and 0.009/1.406 at 127; the pedal's Panpot gives 1.423/0, 1.313/0.542, 0.532/1.303, 0/1.406.
- CC#4 does nothing to the sound on the Z1 whatever the Pedal Function is (Volume, Foot Pedal): it is a mod source only. The
  pedal's function applies to the pedal itself, which the plug-in's Foot Pedal parameter stands for.
- CC#80 with SW1 set to Octave Up does nothing: the octave switches have no controller and answer to the panel alone.
- CC#94 at 0 switches Effect 1 off and 127 on (1 is still off). The Z1 does not cut: the effect fades in about 15 ms each way,
  read on a 1 kHz note through an Overdrive (peak 0.21 falling to the dry 0.05 over 15 ms with a time constant near 5 ms, and
  rising back over 14 ms). The plug-in fades the same way since 2026-12-18 (z1Effect notes §18).
- The pad (CC#16, 17) on a dry one-oscillator program agrees with (CC - 64) / 63 within 0.04 semitone (z1Voices notes §59a).

Not measured: whether an effect switch starts on or off (the panel's own state), that a switch's off leaves the program's Mono,
Unison and Portamento alone, and whether Octave Up and Down move the filter's key tracking too (they answer to the panel only);
those follow the instrument's list and the standard meaning of each controller.

## §36 Wave Shape Balance modulation (2026-12-18)
`kZ1POSC1WaveShapeBalanceModSource` and `...Intensity`, and OSC 2's pair, at the end of the list, read the Standard
oscillator's Balance Mod Source and Intensity (bytes 188-189 and 240-241, the intensity signed), on the shaper's page
beside Out Gain and Thru. What they do: z1Voices notes §45.

## §37 The second modulations (2026-12-19)
At the end of the list, the Mod2 Source and Intensity the Z1 has beside each Mod1: the VPM oscillator's Carrier Level,
Table Shape, Modulator Pitch and Modulator Level, for OSC 1 and 2 (bytes 172-173, 177-178, 185-186 and 191-192, and
52 on), and the Reed's and Brass's Pressure (174-175). The VPM's are a VPM MOD 2 section of each oscillator's page,
after the model's other sections, so no section before it moves; the Pressure's sit beside Pressure Mod1. In the factory
bank 46 VPM routes and 12 Reed and Brass programs use one. Mod1 and Mod2 measured alike on the Z1 (a Reed's pressure
by a 1 Hz triangle LFO, each route alone, 2026-12-19). What they do: z1VpmOsc notes §4b, z1ReedOsc §3, z1BrassOsc §4.

Until the same day these and §36's were drawn dim: `lit()` (z1Draw) took every id past the models' stages for one
of them. The Z1's own controls added last are all played, and `lit()` now says so first.
