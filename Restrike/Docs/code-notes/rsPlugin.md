# rsPlugin.c

## 1. Models the audio thread may be reading
A pad's model is a pointer. A new one is put in its place and the old one kept until two blocks have passed, or none is being made;
`blocks` is odd while one is.

## 2. Keys
The pads are on 36 to 43. With Keys on a pad, that pad also plays from 48 up, its own pitch at 60.

## 3. Learning
One worker thread, a queue of files. The panel reads how far it has come. Stopping gives up on the one in hand and those waiting.
A failure is kept until the panel shows it. Playing an original uses the same thread to read it.

## 4. What is saved
`RSK1`, then for each pad its two sounds - a name for one of ours, the whole model for a learned one - and the kit's name; then the
parameters, which SynthLib keeps. Every length is checked on reading, and what is cut short is left empty.

## 5. Files
A `.restrike` is the same with the parameters, after a line that says what it is. An `.rsound` is one model, one of ours too, so
that it stays the same if ours are changed.
