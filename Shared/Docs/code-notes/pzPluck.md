# pzPluck.c / .h notes

The plucked string both products share. The push that plucks it, its lengths and its controls are each product's own.

## §1 The string
Two delay lines, the string on either side of the place it is struck. Between them they hold the note's period, less
what the string's own filters take (§5). They glide to a new length over 2.7 ms, but a voice's first note starts on its lengths.

## §2 The attack
The oscillator's noise through a two-pole filter (low-, high- or band-pass) and the plain push, whose edge is rounded by
a one-pole. `pz_pluck_strike()` adds the result at both sides of the striking place.

## §3 Round the string
- The near side is read between two samples by an all-pass, which keeps the highs.
- A one-pole takes the highs away as the string rings (`brightness`), and `loop` is what is left after once round.
- Four all-passes in a row make the string stiff: high partials come round sooner than low ones and sound sharp.
- The far side is read along a straight line.
Every value going into the string is held to full scale.

## §4 The output
Half the sum of the two sides at the striking place, through a high-pass at 180 Hz and a lift below 300 Hz.

## §5 What the filters add to the length
Each filter's phase delay, taken at one low frequency, comes off the period so that the string sounds the note. What that
leaves on a very stiff string, each product trims (their Pluck notes §10).
