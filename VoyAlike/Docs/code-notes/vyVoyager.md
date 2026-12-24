# vyVoyager.c - notes

## 1. The Voyager's preset dumps
A Single Preset Dump is 154 bytes, F0 04 01 00 03 then the preset's number and its fields. Its fields are packed
seven bits to a byte after the F0, low bit first; a field is (byte, first bit, width, stored inverted), the same
terms the instrument's own MIDI documentation and SynthPatchLibEdit's `layouts/voyager.txt` use. A Panel Dump
carries the same fields one byte earlier (it has no preset number), so the offsets here are the layout's plus one.
The name is 24 eight-bit characters from byte 101: two 12-character lines, as the Voyager's display shows them,
each line's last character with its high bit set. They are read as "LINE ONE LINE TWO", trailing spaces dropped, so
a name is at most 25 characters. A base Voyager has one bank of 128 presets, numbered 1-128.
`vy_voyager_from_panel()` reads a Panel Dump (149 bytes, F0 04 01 00 02): the decode with its base one packed byte
(7 bits) earlier. Checked against the singles of presets 1 and 2 dumped as panels after a program change: every
parameter the same.

## 2. Where they come from
The user's own dumps: iCloud Drive's Patches/Voyager folder (vyPatch notes §2). Nothing of the instrument's is
shipped. Files named "NNN Name.syx" holding a single preset go to preset NNN.

## 3. The All Presets Dump
18734 bytes, F0 04 01 00 01, one stream of 128 x 1024 bits. Preset n's fields sit 17 + 1024 (n - 1) bits past
where the same field sits in a single preset. Checked against 127 singles field by field: all 12192 agree. Used
only for numbers no single was found for.

## 4. Envelope times
The engine's envelope is still the Pulse 2's (dials 0-127, its own time tables). A preset's 14-bit times are
turned into the engine dial giving the time measured on the Voyager (design §9): the attack's time to -1 dB,
0.0896 s x 3.3^((v - 8192)/2048) (§10), with no floor (design §9's 75 ms is not in the presets: at Attack 0 the
bank rises in 2-5 ms where the filter allows); the decay's time constant 0.104 s x 3.3^(...)
through its shape (vyEnv notes §7) and the release's 0.068 s x 3.2^(...) (at least 1.5 ms), x 40/6 to -40 dB. Sustain is linear in the
envelope's level. With the Release switch off the release follows a shorter law (§10).

## 5. Pitch and the rest
Octave switches 32' to 1' are -36 to +24 semitones: the Voyager's 8' sounds an octave below the standard MIDI pitch (design §7, 128 Hz at note 60). Osc 2 and 3's Frequency is +-7.26 semitones about a middle 6.5 cents above osc 1 (vyPlugin notes §113; osc 3 with KB Track off +-28.7), split into
whole semitones and the detune (1/128 semitone a step). Osc 3's Wave picks the nearest of its three shapes (vyPlugin
notes §76). Filter Env Amount is taken as bipolar about 8192, and KB Control Amount as 0 to 1:1 tracking - neither
measured yet. Glide off is glide OFF; the Normal mode NORM, the legato ones FNGR. Filter poles, Ext In and the touch
surface are not carried yet; the plug-in has no controls for them.

## 6. The busses and the left-hand controls (2026-12-16)
Mod Wheel and Pedal source, destination and shaping (stored inverted), their 14-bit amounts, the two PGM
source/destination choices, Glide on and its mode, KB Mode, the Release switch and LFO Sync go to the controls of
vyPlugin notes §79. The release times are carried as set; the switch is its own control now. Across the owner's 128
presets KB Mode is lower 73, last 52, higher 2; most Mod Wheel busses are triangle into pitch.

## 7. The Pot Maps (2026-12-16)
Four maps of source, destination (6 bits each), direction (1) and amount (2), packed from byte 5 of a single on (the
panel dump's byte 4), as SynthPatchLibEdit's layout gives them; carried to vyPlugin notes §81.

## 8. The panel's controllers (2026-12-16)

The Voyager sends each continuous knob as a 14-bit pair, the coarse byte on controller n (3-31) and the fine on
n + 32, and each switch as one byte. The numbers come from SynthPatchLibEdit's Voyager layout: Cutoff (19/51) and
Resonance (21/53) are confirmed on the instrument; the rest are from a published control map that agrees with
those two. The same layout gives the selectors' spacing: the six-way ones (octaves, the busses' source and
destination) step 16 apart up to 80, the four-way ones (shaping, LFO sync) 32 apart up to 96; a switch is On from
64. Confirmed on the instrument 2026-12-17 for every controller VoyAlike sends (§11), read back from its Panel Dump.

Each knob lands as the same field in a preset dump would (`decode()`): the envelopes through the same time laws,
Keyboard Amount onto the Keytrack dial, Osc 3's Wave onto its nearest shape. A coarse byte alone gives 128 steps;
the fine byte that follows completes it. An oscillator's pitch is its octave switch and, for 2 and 3, its
Frequency knob together, so whichever moves, both are applied; one not yet heard is read back from the pitch the
oscillator has. Likewise a level and its On switch. External input (the 1-2 Sync and FM switches, 77 and 78, since 2026-12-17 do), Osc 3's KB
Control and Freq range, and the Env Gate switch are not modelled and move nothing.

## 9. The pole switches (2026-12-16)

Each filter's pole switch is two bits, raw 0, 1, 2, 3 = 1, 3, 2, 4 poles (one bit engages the second stage, the other
the extra one). Filter A's bits are together; Filter B's are a byte apart. Read into Poles A and Poles B, 1-4 in order.

## 10. Attack, and the release with the switch off (2026-12-17)
Read on the Voyager with osc 1 at full level and the filter open, the gain taken as the RMS over one cycle
(`thump-2026-12-17/g-*`).

Attack: the time to -1 dB is 8.1, 10.5, 28, 90, 298 and 992 ms at 2048, 4096, 6144, 8192, 10240 and 12288 - x3.3
for every 2048 from 6144 up, 89.6 ms at 8192. The engine is now within 6% of each from 2048 up. The Voyager's rise
bends over a little near the top (at 8192 it climbs 0.0109 a millisecond from 0.1 to 0.25, 0.0085 from 0.75 to
-1 dB); the engine's ramp was straight, so its half-way point came 5% late there - an exponential since 2026-12-21 (vyEnv notes §8).

Release with the switch off: it still follows the Release dial, on a law of its own - a time constant of 2.2, 3.2,
5.1, 8.3, 13.3, 21.4, 34.4, 55.3 and 89 ms at 0, 2048, ... 16383, x1.61 for every 2048 from 2048 up. That is the
switch-on law (x3.2) to the power 0.4. vy_voyager_release_off() takes the engine's release dial back to the
Voyager's position on the switch-on law, and gives the dial whose time is this one's, scaled to 14.1 ms at 8192 so
-40 dB lands within 6% from 2048 up. At 0 the engine reaches -40 dB in 15 ms against the Voyager's 12. With the
switch on, -40 dB is within 6-13% at 4096-12288.

## 11. The panel's controllers, sent (2026-12-17)

`vy_voyager_cc_out()` is §8 the other way round, for Link: a knob as its coarse byte then its fine one, a switch at
its position's byte, a mixer channel as its level and its On switch, an oscillator's pitch as its octave switch
and (2 and 3) its Frequency knob. The octave keeps the switch where the dump has it when Frequency can reach the
pitch from there. The octave switch's position 3 is 0 semitones in the controllers as in the dump (`OCTAVE_8FT`):
checked on the instrument 2026-12-17, sending each and reading the Panel Dump back. Until then §8's incoming side
took position 2, putting the Voyager's octave switches an octave high in the plug-in.

## 12. A Panel Dump from the parameters (2026-12-17)

`vy_voyager_to_panel()` is `decode()` the other way round, written over a Panel Dump the Voyager sent, so that
every bit the plug-in does not model stays as the Voyager has it. Only a parameter that differs from what the dump
decodes to is written: several raw values decode to one parameter (the time laws' flat ends, an out-of-range
Touch Gate controller, the name's padding, the octave and Frequency pair), and rewriting one would change the
Voyager for nothing. The name is written only if it differs other than in case. Checked: each of the bank's 128
Panel Dumps written over itself comes back byte for byte, and each written over its neighbour decodes to its own
values (detune within 0.002 semitone); on the instrument, a dump sent read back identically.

## 13. The octave switches of osc 2 and osc 3 (2026-12-17)
A dump's Octave switch and Frequency knob for osc 2 and osc 3 are read into the pitch, and the switch is also kept as
a parameter of its own (vyPlugin notes §108), so a touch or a map on Frequency knows where the knob stands. Writing a
dump puts the switch back where the sound has it, if Frequency reaches the pitch from there; otherwise the nearest
switch. A controller for the switch sets the parameter too, so a controller may now set three values. Sending
controllers uses the same choice of switch. A Frequency at its very end can round just past it when written back, so
up to 64 steps past either end still counts as reachable and is held to the end. Checked again: the bank's dumps over
themselves come back byte for byte, over their neighbours to their own values (detune within 0.002 semitone), and
every controller sent reads back to the same values.

## 14. Osc 3's Freq range (2026-12-17)
Osc 3's Freq reaches 28.7 semitones either side with KB Track off and 7.26 with it on (vyPlugin notes §110, §113). The
range is chosen from the sound's KB Track when reading or writing a dump and when sending or taking controllers.
A KB Track controller sets the pitch too, from where the Freq knob stands, so one controller may set four values
(VY_VOYAGER_CC_MAX). Sending KB Track sends osc 3's octave switch and Freq first, for the new range.

## 15. The programmable shapers, and a Volume of 0 (2026-12-17)
Each programmable shaper has a source, 6 bits, and a fixed value, 17 bits: 0 to 131071, so both ends and the factory's
middle are told apart.

A preset stored with Volume at 0 is played at the plug-in's default. In one added bank 120 of 128 presets have it
at 0 and play as silence, while the same sounds in other banks have one set; over the other seven banks two more do. A
Panel Dump, what the instrument is doing now, keeps its 0.

## 16. The category (2026-12-17)
Byte 16, five bits from bit 3: 0-31 into the Voyager's own list of 32 (vyDraw notes §4). Read for the 128 presets and for
every added bank, and kept beside the sound, not as a parameter.

## 17. Trigger mode (2026-12-17)
Byte 129 bit 0: 0 Single, 1 Multi. 313 of 1,024 presets have Multi. Two overlapping notes on the Voyager, Amp Attack
6000: in Multi both envelopes attack again on the second key and again on the return to the first, from about where
they stand; in Single neither. That is the Trigger dials' RET1, so Multi sets both to it and Single to SNG1. With a slow
attack (10000) the level dips by about half for some 20 ms first, which is not modelled.

## 18. An octave or KB Track move with Frequency unheard (2026-12-22)
The first octave (or KB Track) controller used to read the Frequency knob back from the pitch after taking the new
switch, so the knob was thrown to its end and the pitch hardly moved. It is now read first, from the switch as it was.

## 19. A single preset from the parameters (2026-12-24)
`vy_voyager_to_single()` is §12 on a Single Preset Dump, for the stand-alone application's librarian: the same fields one
packed byte later. It is written over the dump the preset holds now, so what the plug-in does not model stays.
