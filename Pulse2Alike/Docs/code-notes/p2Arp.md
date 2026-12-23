# p2Arp.c - notes

The arpeggiator, from the values the instrument's panel names, the manual's description of the modes, and timing
measured on the instrument (findings, "arpeggiator").

## 1. Clock and Step Duration
Clock values are the note lengths the panel names (1/1, 3/4, 2/3 ... 1/96), as steps in ticks at 96 to a quarter
note: 384 (1/1), 288, 256, 192, 144, 128, 96 (1/4), 72, 64, 48, 36, 32, 24 (1/16), 18, 16, 12, 9, 8, 6, 4 (1/96).
Step Duration is the percentage the panel shows, as the note's length in 32nds of the step: 4 (12.5%), 6, 8, 12,
16, 24, 32 (100%), 48 ... 512 (1600%), and a step's Time (25/50/75/100%) multiplies it.

## 2. A step's byte
Event in bits 0-3 (OFF, SOFT, NORM, HARD, EVEN, ODD, OCT+, 1ST, RESET), Time in bits 4-5, Glide in bit 6. The
initial pattern is 50 throughout: NORM, 100%, no glide (it is 50 in 6078 of the library's 6512 step bytes).
Events 9-15 play as NORM (a random sound's steps hold any byte; P022 has six of them, which the plug-in had
silenced - CT heard the instrument's arpeggio higher). Arp Pattern only chooses which stored pattern the panel
copies in; playing reads the step bytes alone.

## 3. The next key
There is no sequence worked out in advance: each step moves on from the key that last played, so a key added or let go
takes its place at once, and a chord whose keys land a millisecond apart does not play its first note twice.
- **UP, DOWN, ALT:** through the keys in the order they were played, forwards, backwards, or there and back without
  repeating the ends. The manual's "note list" is this list.
- **#UP, #DWN, #ALT:** the nearest key above or below in pitch. (The manual says these three follow the incoming order.
  The instrument has it the other way round; October's captures played every chord from the bottom up, which cannot tell.)
- **RAND:** any key, any octave; the lowest and highest octaves of three or more come up half as often.
Every mode starts at the first key played. Range is how many octaves; a note past the top of the keyboard is a silent
step. At most 16 keys, the oldest giving way; a key already in the list is not added again.

## 4. Keys
ON: the held keys are the list, and it stops when they are all up - the note playing still runs out its length (§10).
HOLD: the list stays when the keys are released, and the next key after that starts a new one, on the same step grid.

## 5. Events
OFF plays nothing; SOFT −32 and HARD +64 on the velocity (127 at most); EVEN and ODD play on alternate passes of the
pattern only; OCT+ an octave up; 1ST the first key played, at its own velocity; RESET goes back to the first key and
plays it. Every step moves on to the next key, even one that plays nothing or 1ST (measured: with step 2 OFF over 48 52 55 the
passes are 48·55·48, 52·48·52, 55·52·55). The velocity is the key's own.

## 6. Accent
Accent Control names a mod source; when it is higher than the step's velocity it replaces it, before SOFT/HARD.
A silent step (OFF, or EVEN and ODD on their off passes) has a velocity of 0, so a source above that sounds it.
A bipolar source (the LFOs, keytrack, pitch follow, bend) is centred on 64, as the instrument scales them.

## 7. The clock
Its tempo is always the host's (120 BPM until the host gives one, then the last it gave): the instrument's Tempo is
only a BPM (46 + 2 per step, measured), so the host's replaces it - it is kept with the sound, off the panel and
hidden from the host; Clock still divides it. With the host stopped, the
arp starts with the first key, but its steps count from the MIDI clock tick (24 to a quarter) before it, so the second
step can come up to 21 ms early at 120 BPM; a negative Delay shows from the second step. Following a host that is playing, it keeps to the
host's grid: the first step on the next grid step, Delay moving the grid either way, and the pattern counted from
the host's position so it keeps to its bars. A jump in the host's position realigns it.

## 8. Swing
The first step of each pair takes Swing's share of the two (measured: (Swing − 14)%; 64 is straight, 80 the
manual's 66% triplet feel). At the ends one step of the pair has no length. The pairs are counted within the pattern, so
an odd Length has two long steps, or two short, side by side where it comes round.

## 9. #ALT
On the instrument #ALT goes up through the keys once and then swings between the top two for good (measured, with
the default steps: 48 52 55 60 64 67 64 67 64 67 ...). With Anomalies on the plug-in does the same; off, #ALT is
ALT in the order played.

## 10. Notes that outlast their step
A step's length (Step Duration × its Time) can run past the next step, up to 16 steps at 1600%, and Swing makes
the second step of a pair shorter than the first, so even 100% overlaps there. Every note playing is kept with its
own end until it ends; the next step's note starts before a due note ends, so the join is legato for glide. If the
host's position jumps they all end, as their own ends might not come. (Only
one note used to be kept: a note still sounding when the next began was forgotten, never ended, and hung in the
voice's key stack after the arp stopped - into the next sound.)

## 11. Keys held and keys kept
The arp knows every key, whether it is on or not, and which of them are physically down. Turning it ON keeps only
the keys that are down; a chord HOLD kept after its keys were let go is dropped.
