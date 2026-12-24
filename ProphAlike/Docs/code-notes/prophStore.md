# prophStore.c - the sounds in the Prophecy's memory

Built into the application only; the plug-in touches the edit buffer and nothing else. How sounds are moved is SynthLib's
`hardwareStore.md` and `synthlibLibrarian.md`.

## 1. Two dumps
A stored program's dump has two bytes more than the current program's: its bank and number. Sounds are kept in the second form,
which is the presets' own. The byte after the command differs between the two and says how it was dumped, not what the sound
is, so it is left out when two are compared.
