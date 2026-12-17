# VoyAlike - findings

What was measured on the Voyager and what it settled, newest last.

- 2026-12-16: first capture session through EXT IN - the cutoff responds over its 14-bit controller once the panel is neutral and both filters 4-pole (design §5.1).
- 2026-12-16: 57 sweeps (`filter-2026-12-16/`): cutoff law 1.19 octaves per 2048 steps from 180 Hz at 8192; resonance takes the bass down by up to 16.5 dB and self-oscillates from about 13000; the resonance saturates first at high input; the rig repeats within 0.04 dB (design §5.1-5.4). The note-on thump is there too (design §6).
- 2026-12-16: the filter built from the sweeps: a linear four-pole ladder fits each take within 0.15-0.25 dB rms; the saturation sits inside the loop (the passband compresses less with resonance up); 0.35 dB rms median for the built filter (design §5.5).
