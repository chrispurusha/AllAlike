# Nl3Alike

A synthesizer inspired by the Clavia Nord Lead 3, as a VST3 and Audio Unit instrument for macOS 12 or later.
Not affiliated with or endorsed by Clavia.

**Released (out of beta, 2026-12-10).** Built: Saw, Pulse, Triangle, Sine, Noise and Dual Sine, with sync, Osc 2's
partials and fixed pitch, and all six Osc Mod types; every filter type (Classic and Distorted LP among them) and the
multi modes; the envelopes, both LFOs and their destinations, the four morph groups, Unison, vibrato, glide, Chord Memory
and the arpeggiator with its Sub and Mask modes. Programs load, are written back byte for byte, and can follow on the instrument (Link).
The sound can be played in floating point or in fixed point matching the instrument, where a stage has it.

Not working yet: fixed point for the DM, DIST and RM Osc Mod types. See [`Docs/todo.md`](Docs/todo.md) and [`Docs/design.md`](Docs/design.md).

One of the plug-ins in [AllAlike](../README.md), built on [SynthLib](https://github.com/chrispurusha/SynthLib).

With the real instrument connected, Link makes the plug-in its editor. Nl3Alike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). Nl3Alike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).

## Building

```
git clone --recurse-submodules https://github.com/chrispurusha/SynthLib.git ../../SynthLib
./do-plugin            # VST3, Audio Unit and application, and installs them
./do-plugin au         # one format: vst3, au or app
./do-plugin --no-install
./do-uncrustify        # after editing sources
```

GPLv3. See [LICENSE](LICENSE).
