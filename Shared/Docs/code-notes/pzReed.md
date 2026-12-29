# pzReed.c / .h notes

The blown reed both products share. The bore, the instrument types and the controls are each product's own.

## §1 The model
A reed opens and closes on the difference between the breath and the wave coming back down the bore, and so lets the
breath in in puffs. The puffs go into the bore, which each product keeps as one or two delay lines.

## §2 The body
`tPzReedBody` is what makes one instrument of another: the reed's own damping, how far it stands open at rest, where it is widest, how
much the pressure moves it, how much crosses at the hole, and what the bell absorbs and sends back.

## §3 The reed
The breath, with its noise as a share of the pressure, plus the arriving wave is the pressure across the reed. That goes through the
reed's own resonance (a two-pole filter, its high-pass), scaled by `strength`, and moves the opening from its rest.
`opening()` is shut at -1, widest at `widest`, and closes again beyond it as the reed meets the mouthpiece. The puff is
the pressure times the opening. Breath, pressure and strength glide over 2.7 ms.

## §4 The hole
A share of the difference of the two waves meeting there crosses over.

## §5 The bell
A low-pass, and the share it sends back, turned over.
