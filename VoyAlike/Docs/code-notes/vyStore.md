# vyStore.c - the sounds in the Voyager's memory

Built into the application only; the plug-in touches the edit buffer and nothing else. How sounds are moved is SynthLib's
`hardwareStore.md` and `synthlibLibrarian.md`.

## 1. The dump
One preset's dump, asked for by number. It holds more than VoyAlike has parameters for.

## 2. The presets' form
VoyAlike's presets are in a form of its own. A preset goes to a place by changing what VoyAlike knows in the dump already there,
so that place must have been read.

## 3. Comparing
The Voyager keeps some settings in coarser steps than the plug-in, and has no place for others. A preset is therefore compared as
the Voyager would give it back; without that, every sound copied there and read again would look changed.
