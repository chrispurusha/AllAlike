# PpgAlike: design

Started 2026-12-22 (owner).

- `src/wvRom.c`: reads the user's ROM, checks it is the supported one, and builds a wavetable from it.
- `src/wvControl.c`: the control law - envelopes, LFO, modulation, pitch, voice choice.
- `src/wvFilter.c`: the four-pole filter, the control converters' laws, the amplifier.
- `src/wvEngine.c`: oscillators at 183823.5 Hz, the shared converter, eight voices, the resampler to the host's rate.
- `plugin/wvPlugin.c`, `wvEditor.c`, `wvFactory.h`, `wvBanks.c`: parameters, ROM choice, panel, our own presets, banks out of files.

**Not checked against an instrument.** Open: the filter's top cutoff and the resonance trimmer (GLOBAL's CALIBRATION), and the
converter's 8:9 share between the two oscillators (inferred).
