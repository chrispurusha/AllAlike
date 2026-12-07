# tiUpgrade.c

Bringing a Single from an older format up to the current one, format 12 (page A byte 0). The instrument does the
same to every Single it loads, and these are its steps: checked byte for byte against what the instrument holds
after loading Singles of formats 0 to 11 whose every byte was set to a value marking its own place (2026-12-06).
The only byte that differs there is page A 1, the Modulation Wheel, which the instrument clears on any load,
whatever the format; that is not part of the upgrade.

## 1. What it changes
Only Singles below format 12, in place, ending with byte 0 set to 12; a current Single is left exactly as it is.
Pages are passed separately (A, B, C, D, 128 bytes each), so the plug-in and the offline renderer share it.

## 2. A ladder of steps
Each step takes the format below it up by one, so a format 3 Single goes through steps 4 to 12 in order. Most steps
give the parameters that arrived in that format their default value; some move or reshape what was there. Where a
step tests a byte, it tests it as the earlier steps have left it, which is why the order matters.

## 3. Formats 1-7
New parameters at their defaults, a few cleared. Below 2, page A 4 becomes 3 if its two low bits are clear, and page A
109 is halved and moved up by 64. Below 5, the soft knobs' destinations (page B 62, 63) move up by 13 and wrap at 82,
and page A 71 and 83 go to 64 unless page A 68 and 80 are 1. Below 6, page B 17 becomes 4 where page B 15 is 0, or
where it was 3 (page B 2 then 1).

## 4. Format 8
Pages C and D begin empty. LFO 3's rate (page B 7) becomes 48 unless LFO 3 is in use: page B 12 set, a matrix slot
taking source 23, or one moving destination 58. The reverb leaves the delay: a delay mode 2-4 (page A 112) becomes
reverb mode 1-3 (page C 1) with its settings carried from page A 113-119 and page B 20 to page C 2-9, and the delay
goes back to its defaults; a mode above 4 is moved down by 3; otherwise the reverb starts at its defaults.

## 5. Formats 9-11
Below 9: page B 127 cleared if 2 or more, page C 42 and 62 to 64 where page C 30 and 35 are below 4, and the new page C
settings at their defaults. Below 10: page B 127 again, page C 73 to 127 and 74 to 64 where Distortion's curve (page B
100) is below 18 and 20, page C 25 to 64 where page C 19 is below 3. Below 11: Ring moves from page A 38 to 50, Unison
from page A 97-102 to page D 120-125, Arp Mode from page B 1 to 15; page A 103 to 1, 104 to 127, page B 0 to 64.

## 6. Format 12
Envelopes 3 and 4 (page C 80-89) at their defaults: 20, 70, 0, 64, 70 for each.
