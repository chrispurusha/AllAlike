/*
 * Restrike - the panel.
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

#ifndef RS_DRAW_H
#define RS_DRAW_H

#include "synthlibPlugin.h"

#define RS_CANVAS_W    (900.0)
#define RS_CANVAS_H    (516.0)

void * rs_create_view(const tSynthLibPluginDesc * desc, void * inst, double width, double height);

// The File menu's
void rs_draw_open_kit(void);
void rs_draw_save_kit(void);
void rs_draw_open_sound(void);
void rs_draw_save_sound(void);
void rs_draw_learn(void);

#endif
