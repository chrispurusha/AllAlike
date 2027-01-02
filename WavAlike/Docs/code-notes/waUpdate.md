# waUpdate.c

## 1. The instrument's own waves

The user may bring the instrument's OS update: `os.cab`, in the update's Contents/Resources. Nothing of it is in this
repository or in a release. Before anything is used:

- the file's MD5 is compared with those of updates that have been tried (v2.14: `86770d846b68edeae45f25bf01390a4a`);
- every part is looked for by its shape, not by a fixed place, and must be found once: 62 tables in a row, each with its
  header, its length, its cycles in order, and every cycle's ends repeating its start; then 22 sampled waves numbered in
  order, each decoding to its last byte.

A file with another checksum is taken only if all of that holds, and the plug-in says that it does not know it. A damaged
file fails as a whole: the waves are never half one and half the other.

## 2. Unpacking

The system is compressed with LZO1X. The decoder is our own and checks every read, write and look back.

## 3. The tables

A list of 62 entries: where, how long, its name. In a table each cycle has its length before it and four readings repeated
on either side.

## 4. The sampled waves

Each starts a slot of 96 KB and goes on in the next ones; joined, they are ordinary sample files (`waSample.md`).
