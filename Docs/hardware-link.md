# Using a plug-in as the editor of the real instrument

Seven of the plug-ins can drive the instrument they are modelled on: Nl3Alike (Nord Lead 3), ProphAlike (Prophecy),
Pulse2Alike (Pulse 2), Sn2Alike (Supernova II), TiAlike (Virus TI), VoyAlike (Voyager) and Z1Alike (Z1). With **Link** on:

- opening a project sends its sound to the instrument, without the plug-in's window being open
- every change to the sound after that goes to the instrument as it is made, automation included
- **Engine** decides whether the plug-in plays as well, or only the instrument does
- **Notes** plays the instrument from the plug-in's own track

Each comes twice from the one install: as an instrument, and as an effect with FX after its name (Nl3Alike FX) that goes on
the audio track the real instrument comes in on. Both have the same sounds, controls and Link.

Link replaces only the sound being edited on the instrument. It never writes to the instrument's stored sounds. It works on
a Mac; on Windows and Linux the switch is there but nothing is sent.

The same instructions, shorter, are in each plug-in's Help menu: *Using the Hardware* and *Hardware in a Project*.

## Setting it up, once

1. Connect the instrument by USB or a MIDI interface, and switch it on.
2. Tell the plug-in where it is. This is remembered on this Mac for every project, except where the table says otherwise.

   | Plug-in | Port | Settings on the GLOBAL page |
   |---|---|---|
   | Nl3Alike | MIDI menu | Channel and SysEx ID, both as on the instrument |
   | ProphAlike | MIDI menu | Channel: its global MIDI channel. Set the instrument to take system-exclusive messages |
   | Pulse2Alike | found by itself | Channel, remembered |
   | Sn2Alike | MIDI menu | Channel: its Global MIDI channel |
   | TiAlike | its USB port is found by itself; another can be chosen in the MIDI menu | Channel: the instrument's global channel, used for Notes only |
   | VoyAlike | Voyager > MIDI Port. The Voyager's MIDI OUT must come back on the same port | Channel, remembered |
   | Z1Alike | MIDI menu | Channel: its global MIDI channel. Set the instrument to take system-exclusive messages |

   Except on Pulse2Alike and VoyAlike, the Channel and SysEx ID are saved with the project.
3. If the sound now being edited on the instrument is one you want, store it there first: the next step replaces it.
4. On the GLOBAL page, in HARDWARE, turn **Link** on. The plug-in's sound goes to the instrument at once.
5. Turn a dial in the plug-in, and play the instrument: it should follow. On some instruments a change is heard from
   the next note on.

## In a project

There are two ways to lay it out.

**With the effect.** Put the FX plug-in on the audio track that takes the instrument's sound from your audio interface, choose the
sound and turn Link on. The instrument's sound goes through it unchanged and with no delay. The effect has no engine of its own, so
Engine is grey, and there is no level meter. Play the instrument from a MIDI track sent to its port and channel. Notes works here only
if your host can send a MIDI track to an effect; as an Audio Unit it usually cannot.

**With the instrument.** Choose this one if you also want to hear the plug-in play. You need two tracks:

1. **The plug-in's track**, with the notes on it. Load the plug-in, choose the sound, turn Link and Notes on, and set Engine
   to Off to hear only the instrument.
2. **An audio track** taking the instrument's sound from your audio interface.

To hear the plug-in instead, with the instrument version - away from the instrument, say - turn Engine on.

**Notes** sends the track's notes to the instrument, with pitch bend, mod wheel, pedals and pressure, on the channel set in
HARDWARE. It is off by default, for you may prefer the notes on a MIDI track of their own that plays to the instrument's port
and channel. Use one or the other: with both, every note sounds twice. The instrument plays its own arpeggiator, not the
plug-in's.

**Playing from the instrument's own keyboard.** If its keyboard feeds the plug-in's track, set the instrument to Local Off.
Otherwise it hears each note from its own keys and again from the track.

**Saving and reopening.** Link, Engine and the sound are saved with the project. When it opens, the sound goes to the
instrument. The instrument can be switched on before or after: the plug-in looks for it, and sends the sound when it finds it.
If it is switched off and on again while the project is open, turn Link off and on to send
the sound again.

**Exporting.** An offline export runs faster than the instrument can play, and leaves it out. Record the instrument to an
audio track first, or use your host's real-time export.

**More than one track.** One copy of a plug-in, instrument or effect, has the instrument at a time, on the whole Mac. For a second part, record the
first to audio, turn its Link off, and turn on the other's. A copy that is waiting takes over as soon as the instrument is
free.

## When it does not work

| What you see | What it means |
|---|---|
| Link reads NO PORT, in amber | The port chosen is not there: the instrument is off or not connected, or no port has been chosen |
| Link reads NO REPLY (Pulse2Alike, VoyAlike) | The port is there but the instrument does not take or answer the messages. On a Voyager, check that its MIDI OUT is connected back |
| Link reads BUSY | Another copy of the plug-in, perhaps in another project or program, has the instrument |
| Link is on, but the instrument keeps its own sound | The channel or SysEx ID does not match, or the instrument is set to ignore system-exclusive messages |
| Neither the plug-in nor the instrument sounds | Engine is Off and the notes are on the plug-in's track. Turn Notes on, or Engine |
| Every note sounds twice | Both the plug-in and the instrument are playing: turn Engine off. Or the instrument gets the notes twice: from Notes and from a MIDI track, or from its own keyboard with Local on |
| Notes is on but the instrument is silent | Its MIDI channel is not the one set in HARDWARE, or another copy of the plug-in has it (Link reads BUSY) |

## Particular to an instrument

- **Pulse 2 and Voyager**: a sound chosen by its preset number also selects that number on the instrument, so its display
  agrees; the plug-in's own version of the sound then goes over it.
- **Nord Lead 3**: knobs that have a MIDI controller change a note already sounding; anything else is heard from the next note.
- **CC In** (called Receive CCs, or Receive Panel Edits, in the host's list) works the other way, letting the instrument's
  own knobs move the plug-in. It is a separate switch, off by default.
- Reading the instrument's stored sounds into the presets, and writing to them where a plug-in can, are separate commands in
  its menus. They always ask first.
