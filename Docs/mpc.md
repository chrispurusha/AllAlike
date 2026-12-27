# AllAlike on the Akai MPC and Force

The plug-ins built by `./do-mpc` run on the MPC and Force as their own VST2 plug-ins (MPC OS 3.10.1 or later, with External Plugin Support switched on under Preferences > Enhancements). `./do-release` packs them, last, into `AllAlike-<version>-mpc.zip` (`./do-release-mpc` alone does just that; `ALLALIKE_RELEASE_SKIP_MPC=1` leaves it out), with a shorter version of this page as its Read Me.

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
   | Z1Alike | `Z1Alike.syx` | `~/Library/Application Support/Z1Alike/Presets.syx` |
   | VoyAlike | `VoyAlike.syx` | `~/Library/Application Support/VoyAlike/Presets.syx` |

   A bank is a SysEx file of the instrument's sound dumps: the desktop plug-in's presets file (copy and rename it), a bank dumped from the instrument, or one from the web. Upper or lower case does not matter.
4. Put the drive back, and reload the plug-in on its track (or restart the MPC). Its preset list now shows the first bank of the file.

Remove the file to go back to Init. Updating a plug-in never touches `AllAlike Presets`. Sounds you edit and save on the MPC itself are the MPC's own presets, saved from the plug-in's screen as usual; they do not change the bank file.

101Alike, 303Alike, 808Alike, 909Alike and PpgAlike come with their own presets. Copy the desktop plug-in's files from
`~/Library/Application Support/<Plug-in>/` into `AllAlike Presets/<Plug-in>/` to have yours as well.

## PpgAlike's ROM

PpgAlike is silent without a Wave 2.3 V6 ROM of your own: put it in `AllAlike Presets` as `PpgAlike.bin`, then reload the
plug-in.

## 909Alike's hats and cymbals: AllAlike Samples/909Alike

The closed and open hats, the crash and the ride play samples of your own; until they are there those four are silent
and the other drums play. If they already work in 909Alike on your computer, you have the files: they are in
`~/Library/Application Support/909Alike/Samples` on a Mac, `%APPDATA%\909Alike\Samples` on Windows.

1. Load 909Alike once on the machine. It makes the folder `AllAlike Samples/909Alike` at the top of the drive it is
   installed on, with a read-me in it. (Or make the folder yourself.)
2. Get the drive onto a computer: Computer mode over USB, or take out its SSD, SD card or USB stick.
3. Copy into that folder either

   | Drum | A WAV or AIFF of your own | or a dump of the TR-909's ROM (32 KB) |
   |---|---|---|
   | Closed hat | `Closed Hat.wav` | `hn61256p__c43.ic69`, which holds both hats |
   | Open hat | `Open Hat.wav` | |
   | Crash | `Crash.wav` | `hn61256p__c42.ic62` |
   | Ride | `Ride.wav` | `hn61256p__c44.ic54` |

   Any sample rate, 8 to 32 bits, mono or stereo. A drum's audio file is used before a dump. There is room for 0.25 s of
   the closed hat, 0.74 s of the open hat and 0.95 s of the crash and ride.
4. Give the drive back and **switch the machine off and on**: the files are read once, when 909Alike first loads.

From a Mac on the same network, `./mpc-install <address> samples 909Alike` copies the ones on that Mac, and
`./mpc-install /Volumes/STICK samples 909Alike` puts them on a drive. Updating 909Alike never touches the folder.

## OneShot's samples: AllAlike Samples

OneShot plays the WAV and AIFF files in a folder called `AllAlike Samples/OneShot` at the top of the drive it is
installed on, made (with a read-me) the first time it loads. Its preset list is those files, in name order - the
first 128, counting files in folders directly inside it too, which show as `Folder/File.wav`. Choosing one loads it.
Copy files in the way the presets above go, or from a Mac with `./mpc-install <address> samples <folder>`; the list
picks up new files within a few seconds. Updating OneShot never touches the folder.

## UltraAlike's banks: AllAlike Samples/UltraAlike

UltraAlike's preset list is the same idea in `AllAlike Samples/UltraAlike`: SFZ, E4B and EXB banks and WAV or AIFF
files, in name order, the first 128, counting those in folders directly inside it. Keep a bank's samples one folder
further down (`Drums/Example Drum Kit.sfz` beside `Drums/Samples/`), so they stay out of the list. Choosing one loads
it at its first preset, which takes a few seconds for a large bank. Copy them with
`./mpc-install <address> samples <folder> UltraAlike`.

## Settings worth knowing

- **Aftertouch** (TiAlike, Pulse2Alike, Nl3Alike; on the plug-in's parameter list): Off stops the pads' pressure moving a sound. The MPC's pads send pressure as soon as they are touched, so a sound with pressure in it can jump straight there.
- **Program changes**: a program change inside a clip picks the plug-in's sound, before the clip's first note (tried on a Force, OS 3.11). One sent to the machine's MIDI input does not reach the plug-in.
- **Voices**: fewer voices is less work for the MPC's processor. A sound with unison uses several voices for each note.
- **Headroom** (every instrument but 808Alike, 909Alike and VoyAlike, which are at -3 dB): 0 dB by default on the MPC (2026-12-14), where
  the desktop default is -6 dB. A project saved before keeps the setting it was saved with.
- **Same Note** (Nl3Alike, TiAlike): Piano by default on the MPC (2026-12-14), where the desktop default is Stack: a key struck
  again takes its own sounding voice back rather than another, so repeated pads and note repeat do not use up the
  voices. A project saved before keeps the setting it was saved with.
- **Anti-alias** (Sn2Alike, Nl3Alike, ProphAlike, Z1Alike): Off by default on the MPC, about half the work for each note. The
  oscillators then alias as the instruments' own do. Turn it on for a sound that needs it. TiAlike keeps it On, where
  Off is the more work.
- **VoyAlike** runs at 1x Oversampling on the MPC, where the desktop default is 4x: a quarter of the work. Headroom is -3 dB.
- **ModAlike** runs at the MPC's own rate, where the desktop default is 96 kHz: a third of the work, and no latency. It is an
  effect, so the MPC Sample may load it too (not tried).
- **808Alike and 909Alike** play recordings the plug-in makes of its own circuits, since the circuits are too much work to run live there.
  They are made as you play: for the first few seconds after loading a drum may be silent, and after a dial or kit change it plays
  its nearest recording until the new one is ready. The Sample Sets switch does nothing.
- **303Alike** is the heaviest for one note, about as much work as four held notes of TiAlike on top of TiAlike's own four.
- The MPC builds also convert to the MPC's rate with a shorter filter than the desktop's (flat to 17 kHz, -2 dB at
  18 kHz), and Nl3Alike, which runs at the MPC's own 44.1 kHz, skips the conversion altogether.

The pages on the machine's screen: `mpc-screens.md`.
