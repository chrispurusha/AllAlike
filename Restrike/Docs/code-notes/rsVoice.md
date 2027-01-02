# rsVoice.c

## 1. The modes
Each is a pair of numbers turned and shrunk once a sample, so its cost is a few multiplications. One above the limit at its highest
(with the bend), or too soft to hear, is not started: nothing is folded back.

## 2. The noise
White noise through `RS_STAGES` band-passes in a row for each band, its level following the table. A band-pass started from rest
takes a few cycles to come up, which for a low band is most of the hit, so each starts from one of `RS_RUNNING` states
caught in a long noise. Started like that it clicks, so each band leans in over `LEAN` of a cycle. Two bands beside each
other are given different noises.

## 3. Tuning the noise
Tuned up, a band is wider and lets more through, so it is turned down by the same. One above the limit is silent.

## 4. Curves
The bend and the swell move once a chunk of 32 frames, and are read in the middle of it: read at its start, a fast fall is always
late. The place in the curve is kept from one chunk to the next.
