# tiStore.c - the sounds in the Virus TI's memory

Built into the application only; the plug-in touches the edit buffer and nothing else. How sounds are moved is SynthLib's
`hardwareStore.md` and `synthlibLibrarian.md`.

## 1. Places
Banks A-D are its RAM and can be written; the others are read only. A Single takes about a second to send.
