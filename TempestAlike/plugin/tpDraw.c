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

#include "synthlibDefs.h"
#include "tpDraw.h"
#include "utilsGraphics.h"

tRectangle tpd_rect(double x, double y, double w, double h) {
    return (tRectangle){{
                            x, y
                        }, {
                            w, h
                        }
    };
}

void tpd_slab(tRectangle r, tRgb c) {
    set_rgb_colour(c);
    render_rectangle(mainArea, r);
}

void tpd_centred(tRectangle r, const char * s, double h, tRgb c) {
    double w = get_text_width(s, h, eNoCache);

    set_rgb_colour(c);
    render_text(mainArea, (tRectangle){{r.coord.x + ((r.size.w - w) / 2.0), r.coord.y + ((r.size.h - h) / 2.0)}, {0.0, h}}, s);
}

void tpd_button(tRectangle r, const char * text, bool lit, tRgb on) {
    tpd_slab(r, lit ? on : (tRgb){0.17, 0.17, 0.18});
    tpd_centred(r, text, 11.0, lit ? (tRgb){0.08, 0.08, 0.08}
                                                          : (tRgb){0.75, 0.75, 0.75});
}

void tpd_label(double x, double y, const char * s) {
    set_rgb_colour((tRgb)RGB_GREY_7);
    render_text(mainArea, tpd_rect(x, y + 5.0, 0.0, 12.0), s);
}
