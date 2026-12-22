# uaModEnv - notes

The E5000's filter envelope, as a generator of whole numbers that moves once every 10 ms. Measured against the
E5000 (2026-12-13): with it driving the cutoff through a cord, a 3 s attack and a 2 s decay matched the instrument's
output within 0.7 dB and 0.25 dB over a swept sine, and five held levels landed on the predicted cutoff step exactly.

## 1. The tick
Nothing moves between ticks. Every 10 ms the cords read the envelope as it stood, then the envelope moves one tick,
then the cutoff is set from the cords (uaBankVoice notes §16). Checked against the gliding alternative on the E5000's
ramps: the two matched it equally well, and a step every 10 ms is the simpler.

## 2. Rates and levels
A stage's rate is 0-127 and its level a signed byte, -127..127, which the instrument shows as -100..100 %: a level
entered as p % is stored as round(p x 127 / 100), so 50 % is 64. The bank's percentages (emuBank notes §10) come
back to the same bytes. A bank with no filter envelope, or an SFZ's, leaves every level at 0.

## 3. The stages
The value is the level shifted left by 9. A stage moves the value towards its level by a fixed step a tick, taken from
the rate (`kStep`: 65535 at rate 0, which lands at once, down to 4 at 127, about 163 s for the full range). The step
does not depend on how far the stage has to go, so a stage covering half the range takes half the time. A stage that
arrives snaps to its level, and the next stage begins in the same tick with a whole step of its own. Decay 2 holds
until the note is let go; a release moves to Release 1 from wherever the envelope is, unless it is already releasing.
Release 2 ends it. The attack starts from 0 on every note.

## 4. The output
The value shifted right by 4: -4064..4064 for -100..100 %. E-mu's three filter envelope sources read it as it is (FEnv+),
less 2048 (FEnv~) and less 4096 (FEnv<).

## 5. Triggered by a cord (2026-12-22)
A cord to an envelope's trigger, rising above 0, starts it again at Attack 1 from wherever it stands.
