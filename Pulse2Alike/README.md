# Pulse2Alike

A synthesizer inspired by the Waldorf Pulse 2, as a VST3 and Audio Unit instrument.
Not affiliated with or endorsed by Waldorf.

The analogue parts are modelled from captures of a real Pulse 2: the oscillator wave shapes, the
filter (LP24 / LP12 / BP12 / HP12), and the drive and VCA. Captures are taken through the instrument's
external input and MIDI control.

In the code: three oscillators with every wave and voice mode (Unison, Unison APW, PARA-8 and PARA-4), osc 2's sync,
osc 3's routings (MIX, LEVEL2, VCF, DRIVE) and an external side-chain input as EXT; the filter's four types; Drive
(Tube, Fuzz); two looping envelopes, two LFOs and the eight-slot mod matrix with its maths sources; glide; the
arpeggiator on the host's tempo; extra voices (1-32); oversampling 1x-4x. 500 presets and `.syx` sounds, program
changes, Link to a Pulse 2 and Store to a Pulse 2 slot, Receive CCs. Not yet: Arp Pattern (on the panel, does nothing),
the CV OUT modulation target, restoring presets to the instrument; Tube and Fuzz are not yet close. See
[`Docs/todo.md`](Docs/todo.md).

With the real instrument connected, Link makes the plug-in its editor. Pulse2Alike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). Pulse2Alike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).

## Working with LLMs

Development started as a solo project. As the project has evolved, I've recently incorporated LLM-assisted development into the workflow, using it as a tool for research, coding, debugging, and experimentation.

## Relationship to the sibling projects

One of a family that shares [SynthLib](https://github.com/chrispurusha/SynthLib) and its format-free
plug-in wrappers:

- **G2Alike**: editor for the Nord G2, and the G2Alike plug-in, including an optional recreation of the sound engine. The capture and analysis tools used here
  live in its `tools/`.
- **SynthPatchLibEdit**: generic multi-synth editor
- **EmuUtility**: E-mu EOS sampler utility
- **GenBridge**, **MidiSyncTool**, **MidiSeqTool**: plug-ins using the same SynthLib library.

## Installing

From a release's `.dmg`: copy `Pulse2Alike.vst3` into `/Library/Audio/Plug-Ins/VST3` and `Pulse2Alike.component`
into `/Library/Audio/Plug-Ins/Components` (Finder: Go > Go to Folder...). The builds are not notarized, so clear
the quarantine before a host will load them:

    sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/VST3/Pulse2Alike.vst3
    sudo xattr -dr com.apple.quarantine /Library/Audio/Plug-Ins/Components/Pulse2Alike.component

Then restart the host or rescan its plug-ins; an Audio Unit host may need a log-out and in first. Built from
source, `./do-plugin` installs both for you. The plug-in's Help menu explains the panel, sounds, program
changes and linking a Pulse 2.

## Building

```
./do-plugin            # VST3, Audio Unit and application, and installs them
./do-plugin au         # one format: vst3, au or app
./do-plugin --no-install
tools/do-dcocheck      # offline check of the oscillator law
./do-uncrustify        # after editing sources
```

The VST3 half needs the VST3 SDK at `~/Documents/vst3sdk` (or `$VST3_SDK`); the Audio Unit needs none.

## Licence

GPLv3 - see [`LICENSE`](LICENSE). Third-party components and their redistribution obligations are in
[`THIRD_PARTY.md`](THIRD_PARTY.md).

Portions of this software are copyright (C) The FreeType Project (www.freetype.org). All rights reserved. This
software is based in part on the work of the FreeType Team.

## Releasing

Released with the other plug-ins by AllAlike's `./do-release` (see [`../README.md`](../README.md)).
