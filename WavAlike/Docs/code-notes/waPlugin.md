# waPlugin.c

## 1. Programs

The banks are shown as the instrument has them, Bank 1 first; the user's own programs come last, and hold our starters until
they are replaced. `gLists` keeps its own order. A bank imported later is joined by every instance at the next call.

## 2. Level

One voice is quiet, so that eighteen fit. The output is raised by 5.5 (`MAKEUP`); Headroom and Volume follow it.

## 3. Latency

Anti-alias delays the sound by a few samples. The host is told when it is switched.

## 4. Tails

An instance has two whole instruments (`tPart`). With Tails on a change of program lets go the notes of the one playing and
leaves it to end them in its own sound, while the other takes the new program. It stops after 3 s under -100 dB, longer than
the longest delay. If a third comes first, the oldest fades in 5 ms. With Tails off everything fades and is silenced.

A change comes on the audio thread (a program change) or the main one (a load: `wa_before_load`, which waits up to 100 ms for
the audio thread to swap). `synthlib_swap_fade_begin` waits too and is never called on the audio thread.
