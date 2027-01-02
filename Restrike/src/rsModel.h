/*
 * Restrike - a sound as numbers: ringing modes and bands of noise.
 *
 * Copyright (C) 2027 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/rsModel.md - "// notes §k" refers there.

#ifndef RS_MODEL_H
#define RS_MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RS_MODES     (64)
#define RS_BANDS     (24)
#define RS_POINTS    (32)
#define RS_NAME      (40)
#define RS_SILENT    (-120.0f)   // dB

typedef struct {
    float hz, level;
    float ms;                    // to fall 60 dB
    float phase;                 // of a cosine, radians, as it starts
    float start;                 // ms
    float side;                  // the right's part of it: 0..1, 0.5 in the middle
} tRsMode;

// Floats and a name only, so it is saved as it is: notes §1
typedef struct {
    char    name[RS_NAME];
    int32_t modes;
    float   span;                       // notes §2: how far the points after 100 ms are stretched
    float   bend[RS_POINTS];            // notes §4: semitones the modes stand above where they end
    float   swell[RS_POINTS];           // dB, the first mode's level against an even fall
    float   attack;                     // ms the modes take to speak: notes §5
    float   left, right, alike;         // the noise's sides, and how much they share
    tRsMode mode[RS_MODES];
    float   noise[RS_POINTS][RS_BANDS]; // dB, each band's own level
} tRsModel;

float rs_point_ms(const tRsModel * m, int point);
float rs_band_hz(int band);
float rs_curve_at(const tRsModel * m, const float curve[RS_POINTS], float ms);         // 0 past the end
void rs_glide(tRsModel * m, float semitones, float ms);                                // the bend of an even glide: ms to fall to a third
void rs_model_clear(tRsModel * m, const char * name);
bool rs_model_sound(const tRsModel * m);                                               // every number usable: a file may hold anything
void rs_model_morph(tRsModel * out, const tRsModel * a, const tRsModel * b, float at); // notes §3

#endif
