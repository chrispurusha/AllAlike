/*
 * WavAlike - sample instruments: recordings spread over the keyboard.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <https://www.gnu.org/licenses/>.
 */
// Notes: Docs/code-notes/waSample.md
#ifndef WA_SAMPLE_H
#define WA_SAMPLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WA_KEYS    (128)

typedef struct {
    float *  data;                      // channels interleaved; a loud one may pass 1, where its key turns it down
    int      channels;                  // 1 or 2
    uint32_t frames;                    // to the end of the loop, or of the recording
    uint32_t loop, skip;                // where it goes back to, and where it starts without its attack
    bool     looped;
    double   rate;                      // frames a second
    double   root;                      // the key that plays it as it is
    float    gain;
    int      top;                       // its highest key
    uint32_t id;
} tWaRecording;

typedef struct tWaInst tWaInst;

typedef struct {                        // what one key plays
    const tWaRecording * recording;
    double               tune;          // semitones from the key to the recording's own pitch
    float                gain;
    bool                 fixed;         // the key does not move the pitch
} tWaKey;

tWaInst * wa_inst_open(const uint8_t * bytes, size_t size, const char ** problem);   // decodes: not on the audio thread
tWaInst * wa_inst_build(const tWaRecording * from, int count);                       // takes the data over, in the order of their top keys
void wa_inst_free(tWaInst * inst);
bool wa_inst_key(const tWaInst * inst, int key, tWaKey * out);                       // false above the last recording
int wa_inst_count(const tWaInst * inst);
size_t wa_inst_bytes(const tWaInst * inst);

#endif // WA_SAMPLE_H
