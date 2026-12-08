# AllAlike on the Akai MPC and Force

The plug-ins built by `tools/do-mpc` run on the MPC and Force as their own VST2 plug-ins (MPC OS 3.10.1 or later, with External Plugin Support switched on under Preferences > Enhancements). Not released yet; this is what a release's Read Me will say.

## Installing

Each plug-in is a folder named `Chris Purusha - VST - <Plug-in>`. Copy it into a folder called exactly `VST2 Plugins` at the top of one of the MPC's drives (an SSD, SD card or USB stick), then restart the MPC or open its plug-in browser: it is listed under External Plugins. Updating means replacing that folder.

## Your own sounds: AllAlike Presets

A plug-in comes with Init in every program. To play your own bank instead:

1. Get the drive onto a computer: put the MPC in Computer mode over USB, or take out its SSD, SD card or USB stick.
2. At the top of that drive is a folder called `AllAlike Presets`, made the first time a plug-in loads (make it yourself if it is not there yet).
3. Copy a bank into it, named after the plug-in:

   | Plug-in | File | The desktop plug-in's own presets (on a Mac) |
   |---|---|---|
   | TiAlike | `TiAlike.syx` | `~/Library/Application Support/TiAlike/Presets.syx` |
   | Pulse2Alike | `Pulse2Alike.syx` | `~/Library/Application Support/Pulse2Alike/presets.syx` |
   | Sn2Alike | `Sn2Alike.syx` | `~/Library/Application Support/Sn2Alike/Presets.syx` |
   | Nl3Alike | `Nl3Alike.syx` | `~/Library/Application Support/Nl3Alike/Presets.syx` |
   | ProphAlike | `ProphAlike.syx` | `~/Library/Application Support/ProphAlike/Presets.syx` |

   A bank is a SysEx file of the instrument's sound dumps: the desktop plug-in's presets file (copy and rename it), a bank dumped from the instrument, or one from the web. Upper or lower case does not matter.
4. Put the drive back, and reload the plug-in on its track (or restart the MPC). Its preset list now shows the first bank of the file.

Remove the file to go back to Init. Updating a plug-in never touches `AllAlike Presets`. Sounds you edit and save on the MPC itself are the MPC's own presets, saved from the plug-in's screen as usual; they do not change the bank file.

## Settings worth knowing

- **Aftertouch** (TiAlike, Pulse2Alike, Nl3Alike; on the plug-in's parameter list): Off stops the pads' pressure moving a sound. The MPC's pads send pressure as soon as they are touched, so a sound with pressure in it can jump straight there.
- **Voices**: fewer voices is less work for the MPC's processor. A sound with unison uses several voices for each note.
