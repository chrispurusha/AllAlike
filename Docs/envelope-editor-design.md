# Envelope editor - design

Owner, 2026-12-11: every envelope gets a drawing of its shape, curves included, with points that can be dragged in
the new look (shaded, raised circles), dials kept beside it. Living note: update it as the work proceeds.

## 1. What there is to draw

| Product | Envelopes | Stages |
|---|---|---|
| Pulse2Alike | Filter, Amp | A D S R; Loop, Trigger |
| TiAlike | Filter, Amp, Env 3, Env 4 | A D S R, Sustain Time (the sustain slopes up or down) |
| Sn2Alike | Amp, Env 2, Env 3 | (Delay on 2 and 3) A D S R, Sustain Rate / Time; Repeats |
| Nl3Alike | Filter, Amp, Mod | A D S R, Exp Attack; Mod is A then Dec/Rel, with Repeat |
| ProphAlike | Amp, Env 2, Env 3 | Attack Level, A D S R, Sustain Rate / Time (the Prophecy's own has more levels; ours draws what we model) |
| UltraAlike | Amp (and more to come) | Attack 1/2, Decay 1/2, Release 1/2 as rate and level each, plus curves |
| OneShot | Amp | A D S R with a curve for each |

All of them are a run of stages, each a time (a dial) going to a level (a dial, or fixed), with a held stage (the
sustain, flat or sloping) before the release. That is the one shape SynthLib draws.

## 2. SynthLib's part: `envelopeView.c`

A plug-in describes each envelope once, as data: the stages in order, each with its time parameter, its level (a
parameter or a fixed level), its curve (linear, exponential, or a parameter that picks), and which stage is held. It
passes a function giving a stage's time in seconds from its dial (the engine's own law, so the drawing is the sound),
and the parameters' values. SynthLib draws it and answers which point a press is on, and the parameters a drag sets.

- Time runs left to right on a compressed scale (a log of the seconds), the same for every stage and every patch, so a
  point does not jump as its neighbours move, and a millisecond and ten seconds are both visible. The held stage is a
  fixed width.
- A point dragged sideways sets its stage's time and up or down its level (where the level is a parameter): two
  parameters at once. Shift drags finely. The pointer stays visible and the point follows it.
- A drag snaps to the dial's own steps, found from the drawing, so the point lands where the pointer is.
- Points are shaded circles lit from the upper left, as the knobs and buttons are; the one under the pointer and the
  one held are lit.
- It knows no product: no engine, no parameter ids of its own.

## 3. Where it goes on a panel

The Alikes' panels flow sections left to right in columns (`panel-layout.md`). An envelope section gains columns at
its start for the drawing, the height of its row of dials and values; the dials stay, so nothing a user knows moves
away, and the section simply wraps as any wide section does. No tabs for now: a separate envelope page is the
fallback for a product whose sections stop fitting (UltraAlike's six stages, perhaps).

## 4. Order of work

1. SynthLib's envelope view, and Nl3Alike's three envelopes (ADSR, and an AD with Exp Attack) - **BUILT 2026-12-11**; the Mod envelope's AR mode still draws as AD.
2. Pulse2Alike, TiAlike, Sn2Alike, ProphAlike: the same panel code, each its own stage tables - **BUILT 2026-12-12**. TiAlike's ENV page split into ENV 1-2 and ENV 3-4 to make room; ProphAlike draws the instrument's amp EG, Start point included.
3. UltraAlike and OneShot: their own panels; the curves.
4. G2Alike's EnvADSR and other envelope modules: the module face draws the same view.

## 5. Not decided

- Sloping sustains (TiAlike's Sustain Time, Sn2Alike's Time and Rate) are drawn flat for now. Whether a sloping sustain is drawn by its slope's direction only or by the level it would reach in a fixed time.
- Repeat and Loop: perhaps a return arrow over the stages that repeat.
- Velocity and key tracking of times: drawn at a middle velocity, or not at all.
