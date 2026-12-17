# VoyAlike tools

| Tool | What it does |
|---|---|
| `vyrender` (`./do-vyrender` builds it) | The plug-in's engine offline: a Voyager Panel Dump, Single Preset Dump or one of the plug-in's own sounds, notes held for a time, a 32-bit float WAV at the plug-in's own level. Parameters can be set by title (`cutoff=8192`), the side-chain fed from a WAV (`ext=`), both outputs written (`stereo`), a parameter changed during the note (`@0.6:touchgate=1`). Usage at the top of `vyrender.c` |
