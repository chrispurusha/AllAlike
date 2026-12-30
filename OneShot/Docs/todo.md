# TODO

One line per item.

## Next
- Same Note: Stack / Piano (CT 2026-11-17, for the sustain pedal; as UltraAlike's, same name and help text): with Voices Poly, Piano cuts a note's own last hit when the same note comes again, other notes still overlap; default Stack (today's Poly)
- Wave display: a view-only zoom on its own button - the display scaled to fill the view whatever Normalise is, the sound unchanged (Normalise itself BUILT 11-16 and the display follows it, samplerSample notes §7)
- Level meter in the space right of Trim and Curve: peak hold as well as the running level
- Pitch automation: a sounding note follows Tune/Fine (live resampler for that note; stretched notes cannot without a rebuild) - osPlugin notes §11
- Load a sample by dragging it onto the panel, from the file manager and from REAPER's Media Explorer, on Mac, Windows and Linux (asked for in issue 18, 2026-12-30)
- A browser in the panel: one click plays a file, a double-click or a drag loads it (issue 18, 2026-12-30); with the category browser below
- Category browser: Prev/Next within a category (Snare, Closed HH, Open HH...), search, library filter, favourites - from an index of sample folders built from file and folder names, read by the plug-in (a plain file it does not write)
- OGG Vorbis (159 files in Lilac Glare alone): a decoder, e.g. stb_vorbis (public domain)
- Option to keep the sample inside the project (portable, larger)
- Perc: presets (hat, snare, clap, shaker, tom) to start from; velocity to Noise Decay or Mix
- Drum Source (CT 2026-12-15; the 808 and 909 kicks BUILT, osDrum.c, from 808Alike's and 909Alike's circuits): then snare, toms, rim, clap, cowbell, hats and cymbal where the original made them in circuits. A voice that differs hit to hit (noise, free-running oscillators, the 909 kick's small variance) is synthesised live on every hit by default; a deterministic one (the 808 kick) may use the cached render
- Hz and time dials: a host's own readout maps them in a straight line while the panel uses the dial's law, so automation shows other numbers (Drum Tune reads 51.9 Hz in the host for 49.4 Hz)
- Drum part tolerance (CT 2026-12-15): Unit (a number seeding each part's deviation, saved with the preset, so a unit is repeatable) and Tolerance (0 = the schematic's nominal values, up to the originals' 5% resistors and 20% capacitors); optionally a small drift per hit
- Program change (CT 2026-12-15): Bank (CC 0) and Program parameters as Nl3Alike's, the Program list showing preset names; a plain map file in the preset folder (bank.program = preset path), and with none, banks are the preset folders and programs their presets by name; a Programs page to assign the current preset to a number and to freeze the by-name numbering; a program change loads on the loader thread and swaps with a fade, the old sound playing until the new one is ready
- Dynamic mode for synthesised sources (Body, drum models) (CT 2026-12-15): each hit synthesised live, so dials and automation change a sounding hit and can follow velocity or modulation - beside today's mode, which renders the sound once to a sample to save CPU (osPlugin notes §16)
- Waveform view: a dB scale, so a short hit's tail shows

## Later
- The file browser lists every file; a filter for audio would need SynthLib's fileBrowser to take one (a SynthLib change - affects every project)
