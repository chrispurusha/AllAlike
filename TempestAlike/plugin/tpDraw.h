/*
 * TempestAlike - the main output's distortion and compressor.
 *
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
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

// What the pages the plug-in draws itself are made of
#ifndef TP_DRAW_H
#define TP_DRAW_H

#include <stdbool.h>

#include "geometry.h"
#include "synthlibTypes.h"

#define TPD_AMBER     ((tRgb){0.92, 0.55, 0.25})
#define TPD_GREEN     ((tRgb){0.40, 0.80, 0.40})
#define TPD_RED       ((tRgb){0.85, 0.26, 0.20})
#define TPD_YELLOW    ((tRgb){0.95, 0.85, 0.45})

tRectangle tpd_rect(double x, double y, double w, double h);
void tpd_slab(tRectangle r, tRgb c);
void tpd_centred(tRectangle r, const char * s, double h, tRgb c);
void tpd_button(tRectangle r, const char * text, bool lit, tRgb on);
void tpd_label(double x, double y, const char * s);

#endif // TP_DRAW_H
