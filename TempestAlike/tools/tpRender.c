/*
 * TempestAlike - the voices alone, for the tests: events in, sound out.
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tpVoices.h"

typedef struct {
    double at;
    char   what[8];
    int    a, b;
} tEvent;

int main(int argc, char ** argv) {   // "seconds set|sample|on|off|play|voices|tempo|pedal a b" a line, in order
    static tTpVoices v;
    static tEvent    e[8192];
    tTpTouch         touch  = {{0}, false};
    tTpDelay         delay  = {false, 0, 0, 24};
    int              n = 0, i = 0;

    if (argc != 5) {
        fprintf(stderr, "tpRender out.f32 rate oversample seconds < events\n");
        return 1;
    }
    double           rate   = atof(argv[2]);
    int              env[4] = {0};
    long             all    = (long)(atof(argv[4]) * rate);
    FILE *           f      = fopen(argv[1], "wb");

    tps_open();
    tps_wait();
    tpvs_init(&v, rate, atoi(argv[3]));

    for (char line[256]; (n < 8192) && (fgets(line, sizeof(line), stdin) != NULL);) {
        e[n].a = e[n].b = 0;
        n     += sscanf(line, "%lf %7s %d %d", &e[n].at, e[n].what, &e[n].a, &e[n].b) >= 2;
    }

    for (long s = 0; s < all; s++) {
        for ( ; (i < n) && (e[i].at * rate <= s); i++) {
            const tEvent * x = &e[i];

            if (strcmp(x->what, "set") == 0) {
                tpvs_set(&v, x->a, x->b);
            } else if (strcmp(x->what, "sample") == 0) {
                tpvs_set_sample(&v, x->a, x->b);
            } else if (strcmp(x->what, "clean") == 0) {
                tpvs_set_clean(&v, x->a > 0);
            } else if (strcmp(x->what, "on") == 0) {
                tpvs_on(&v, x->a, x->b, &touch);
            } else if (strcmp(x->what, "fx") == 0) {           // 0-3 a value, 10-13 where to, 20-23 how much; 4 reverse
                if (x->a == 4) {
                    touch.reverse = x->b > 0;
                } else if (x->a < 4) {
                    touch.fx[x->a] = (int8_t)x->b;
                } else {
                    const tTpControl * c = &v.voice[0].control;
                    int                k = x->a % 10;

                    tpvs_set_fx(&v, k, (x->a < 20) ? x->b : c->fxTo[k], (x->a < 20) ? c->fxAmount[k] : x->b);
                }
            } else if (strcmp(x->what, "random") == 0) {
                for (int i = 0; i < TP_VOICES_MAX; i++) {
                    v.voice[i].control.random += (uint32_t)x->a * 7919u;
                }
            } else if (strcmp(x->what, "bus") == 0) {
                tpvs_set_main(&v, true);
                tpvs_set_bus(&v, x->a, x->b);
            } else if (strcmp(x->what, "env") == 0) {          // the compressor's: 0-3 attack, hold, decay, amount
                env[x->a & 3] = x->b;
                tpvs_set_bus_envelope(&v, env[0], env[1], env[2], env[3]);
            } else if (strcmp(x->what, "pan") == 0) {
                tpvs_set_pan(&v, x->a);
            } else if (strcmp(x->what, "delay") == 0) {        // ticks, or 0 off; send x 1000 + repeats
                delay = (tTpDelay){
                    x->a > 0, x->b / 1000, x->b % 1000, (x->a > 0) ? x->a : 24
                };
                tpvs_set_delay(&v, &delay);
            } else if (strcmp(x->what, "off") == 0) {
                tpvs_off(&v, x->a);
            } else if (strcmp(x->what, "play") == 0) {
                tpvs_play(&v, x->a, x->b);
            } else if (strcmp(x->what, "voices") == 0) {
                tpvs_set_limit(&v, x->a);
            } else if (strcmp(x->what, "tempo") == 0) {
                tpvs_set_tempo(&v, x->a);
            } else if (strcmp(x->what, "pedal") == 0) {
                tpvs_pedal(&v, x->a > 0);
            }
        }

        float x[2];

        tpvs_render(&v, &x[0], &x[1], 1);
        fwrite(x, sizeof(x), 1, f);
    }

    fclose(f);
    return 0;
}
