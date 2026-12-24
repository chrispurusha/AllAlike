# sn2Store.c - the sounds in the Supernova II's memory

Built into the application only; the plug-in touches the edit buffer and nothing else. How sounds are moved is SynthLib's
`hardwareStore.md` and `synthlibLibrarian.md`.

## 1. Banks
Its messages number banks A-H from 5.

## 2. Reading
A bank can be asked for and a single program cannot, so checking one program reads its whole bank. Each program comes as two
messages, and counts once both are in.
