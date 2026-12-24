# VoyAlike

A synthesizer inspired by the Moog Voyager, as a VST3 and an Audio Unit plug-in for macOS 12 or later, built on
SynthLib. Started 2026-12-16 from Pulse2Alike's skeleton. Not affiliated with or endorsed by Moog Music.

Early: the Voyager is measured through its external audio input (`Docs/design.md`). The oscillators, filter,
envelopes and glide are fitted to it, and its presets load; what is still to measure is in `Docs/todo.md`.

Build with `./do-plugin` (both formats, installed); see SynthLib's `Docs/build.md`. Licence: GPL version 3.

With the real instrument connected, Link makes the plug-in its editor. VoyAlike FX, an effect in the same bundle, does it from the audio track the
instrument comes in on. See [Using a plug-in as the editor of the real instrument](../Docs/hardware-link.md). VoyAlike is also
an application for the Mac, with a librarian for the sounds in the instrument's own memory. See
[The applications, and the librarian](../Docs/applications.md).
