/*
 * TiAlike - bringing a Single from an older format up to the current one.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the
 * GNU General Public License as published by the Free Software Foundation, either version 3 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If
 * not, see <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/tiUpgrade.md

#include <string.h>

#include "tiUpgrade.h"

#define LFO3_SOURCE       (23)    // matrix source
#define LFO3_RATE_DEST    (58)    // matrix destination

static void set_all(uint8_t * page, const uint8_t * at, int count, uint8_t value) {
    for (int i = 0; i < count; i++) {
        page[at[i]] = value;
    }
}

// notes §3: the soft knobs' destination list grew by 13 below its end
static uint8_t shifted_up(uint8_t x) {
    int v = x;

    if (v > 0) {
        v += 13;
    }

    if (v > 82) {
        v -= 82;
    }
    return (uint8_t)v;
}

// notes §4: LFO 3 counts as used if it modulates the oscillators or any slot takes it or moves its rate
static int lfo3_used(const uint8_t * b) {
    static const uint8_t kSources[6] = {64, 67, 72, 103, 106, 109};
    static const uint8_t kDests[11]  = {65, 68, 70, 73, 75, 77, 79, 81, 104, 107, 110};

    if (b[12] != 0) {
        return 1;
    }

    for (int i = 0; i < 6; i++) {
        if (b[kSources[i]] == LFO3_SOURCE) {
            return 1;
        }
    }

    for (int i = 0; i < 11; i++) {
        if (b[kDests[i]] == LFO3_RATE_DEST) {
            return 1;
        }
    }

    return 0;
}

// notes §4: the reverb leaves the delay's modes for page C of its own
static void reverb_moves(uint8_t * a, uint8_t * b, uint8_t * c) {
    int mode = a[112];

    if ((mode >= 2) && (mode <= 4)) {
        c[1]   = (uint8_t)(mode - 1);
        c[2]   = a[113];
        c[7]   = a[114];
        c[9]   = a[115];
        c[4]   = a[116];
        c[3]   = a[117];
        c[5]   = a[118];
        c[6]   = a[119];
        c[8]   = b[20];
        a[112] = 1;
        a[118] = 1;
        a[113] = 0;
        a[115] = 0;
        b[20]  = 0;
        a[114] = 64;
        a[116] = 40;
        a[117] = 6;
        a[119] = 64;
        return;
    }
    a[112] = (uint8_t)((mode > 4) ? (mode - 3) : mode);
    c[1]   = 1;
    c[2]   = 0;
    c[3]   = 2;
    c[4]   = 80;
    c[5]   = 20;
    c[6]   = 49;
    c[7]   = 28;
    c[8]   = 0;
    c[9]   = 0;
}

void ti_single_upgrade(uint8_t * a, uint8_t * b, uint8_t * c, uint8_t * d) {
    int version = a[0];

    if (version >= TI_SINGLE_FORMAT) {
        return;
    }

    // notes §2: each step brings the format before it up by one, so an old Single passes through all of them
    if (version < 1) {
        static const uint8_t kZero[] = {18, 19, 20, 13, 62};

        b[16] = 57;
        b[33] = 36;
        a[21] = 96;
        set_all(b, kZero, sizeof(kZero), 0);
        a[4]  = (uint8_t)((((b[123] & 7) << 5) + b[126]) & 0x63);
    }

    if (version < 2) {
        if ((a[4] & 3) == 0) {
            a[4] = 3;
        }
        a[109] = (uint8_t)((a[109] >> 1) + 64);
    }

    if (version < 3) {
        a[50] = 0;
        b[21] = 0;
        b[79] = 0;
        b[81] = 0;
        b[80] = 64;
        b[82] = 64;
    }

    if (version < 4) {
        b[25] = 1;
        b[97] = 0;
        b[98] = 32;
    }

    if (version < 5) {
        static const uint8_t kZero[] = {41, 34, 38, 99, 123, 124};

        set_all(b, kZero, sizeof(kZero), 0);
        b[42]  = 64;
        b[43]  = 64;
        b[44]  = 40;
        a[119] = 64;
        a[39]  = 64;
        a[112] = 1;

        if (a[68] != 1) {
            a[71] = 64;
        }

        if (a[80] != 1) {
            a[83] = 64;
        }
        b[84]  = 3;
        b[85]  = 0;
        b[86]  = 36;
        b[87]  = 112;
        b[88]  = 48;
        b[89]  = 64;
        b[90]  = 127;
        b[62]  = shifted_up(b[62]);
        b[63]  = shifted_up(b[63]);
    }

    if (version < 6) {
        a[11] = 127;
        b[58] = 0;
        b[2]  = 0;
        b[6]  = 0;
        b[5]  = 64;

        if (b[15] == 0) {
            b[17] = 4;
        } else if (b[17] == 3) {
            b[17] = 4;
            b[2]  = 1;
        }
    }

    if (version < 7) {
        static const uint8_t k64[]    = {92, 95, 96, 105, 108, 111};
        static const uint8_t kThree[] = {103, 106, 109};
        static const uint8_t kZero[]  = {104, 107, 110, 51, 52};

        set_all(b, k64, sizeof(k64), 64);
        set_all(b, kThree, sizeof(kThree), 3);
        set_all(b, kZero, sizeof(kZero), 0);
        b[45] = 43;
        b[46] = 85;
        b[93] = 71;
        b[94] = 51;
    }

    if (version < 8) {   // notes §4: pages C and D start empty
        memset(c, 0, 128);
        memset(d, 0, 128);

        if (!lfo3_used(b)) {
            b[7] = 48;
        }
        reverb_moves(a, b, c);
    }

    if (version < 9) {
        static const uint8_t kZero[] = {10, 17, 19, 26, 70, 71};
        static const uint8_t k64[]   = {11, 21, 22};
        static const uint8_t kFull[] = {20, 23, 24, 72};

        if (b[127] >= 2) {
            b[127] = 0;
        }

        if (c[30] < 4) {
            c[42] = 64;
        }

        if (c[35] < 4) {
            c[62] = 64;
        }
        c[12] = 3;
        c[13] = 4;
        c[14] = 2;
        set_all(c, kZero, sizeof(kZero), 0);
        set_all(c, k64, sizeof(k64), 64);
        set_all(c, kFull, sizeof(kFull), 127);
    }

    if (version < 10) {
        if (b[127] >= 2) {
            b[127] = 0;
        }

        if (b[100] < 18) {
            c[73] = 127;
        }

        if (b[100] < 20) {
            c[74] = 64;
        }

        if (c[19] < 3) {
            c[25] = 64;
        }
    }

    if (version < 11) {   // notes §5: Ring, Unison and Arp Mode move to where the current format has them
        a[103] = 1;
        a[104] = 127;
        b[0]   = 64;
        a[50]  = a[38];
        memcpy(&d[120], &a[97], 6);
        b[15]  = b[1];
    }
    // notes §6: envelopes 3 and 4 arrive
    c[80] = 20;
    c[85] = 20;
    c[81] = 70;
    c[84] = 70;
    c[86] = 70;
    c[89] = 70;
    c[82] = 0;
    c[87] = 0;
    c[83] = 64;
    c[88] = 64;
    a[0]  = TI_SINGLE_FORMAT;
}
