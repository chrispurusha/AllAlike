/*
 * Restrike - the sounds it comes with, worked out from formulas.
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
// Notes: Docs/code-notes/rsSounds.md - "// notes §k" refers there.

#include <math.h>
#include <string.h>

#include "rsSounds.h"
#include "rsVoice.h"

#define RATE    (48000.0)

typedef enum {
    eHead = 0,      // a stretched skin: the zeros of the Bessel functions
    eTuned,         // a skin over air, its modes drawn towards whole multiples
    eBar,           // free at both ends
    eBlock,         // a hollowed block: a few, wide apart
    eBell,          // a bent plate
    eCloud          // notes §2: a cymbal, a jingle: many, as they come
} tShape;

typedef struct {
    const char * name;
    int          group;
    tShape       shape;
    int          modes;
    float        hz, ms, damp;              // the lowest mode, its fall, and how much sooner the higher go
    float        bright;                    // dB an octave from the lowest
    float        body;                      // the modes against the noise: dB
    float        glide, glideMs;            // semitones, ms
    float        low, high, slope;          // the noise's edges, Hz, and its tilt, dB an octave
    float        click, clickMs;            // a contact over it: dB, ms
    float        rise, noiseMs;             // the noise's way up, and its fall
    int          strokes;                   // of a clap or a jingle, and how far apart
    float        gap;
    float        alike;
} tRecipe;

// *INDENT-OFF*
static const tRecipe kRecipe[] = {
    // name, group, shape, n, hz, ms, damp, bright, body, glide, ms, low, high, slope, click, ms, rise, noise ms, strokes, gap, alike
    {"Tight Kick", 0, eHead, 6, 58, 260, 1, -11, 0, 20, 14, 400, 5000, -5, -6, 3, 0, 35, 1, 0, 1},
    {"Deep Kick", 0, eHead, 4, 46, 650, 0.9f, -14, 0, 26, 22, 400, 2500, -7, -9, 4, 0, 25, 1, 0, 1},
    {"Long Kick", 0, eHead, 3, 42, 1500, 1, -18, 0, 17, 40, 350, 1500, -8, -16, 3, 0, 15, 1, 0, 1},
    {"Punch Kick", 0, eHead, 5, 54, 340, 1, -12, 1, 30, 18, 500, 6000, -4, -2, 2, 0, 18, 1, 0, 1},
    {"Club Kick", 0, eHead, 4, 50, 420, 1, -13, 1, 36, 12, 800, 9000, -2, 0, 2, 0, 22, 1, 0, 1},
    {"Hard Kick", 0, eHead, 6, 52, 480, 0.8f, -6, 2, 40, 24, 600, 8000, -2, 2, 3, 0, 40, 1, 0, 1},
    {"Soft Kick", 0, eHead, 3, 55, 300, 1.1f, -16, 2, 9, 30, 200, 1200, -9, -18, 5, 2, 40, 1, 0, 1},
    {"Felt Kick", 0, eHead, 8, 62, 220, 0.8f, -9, 0, 7, 22, 250, 2200, -7, -6, 5, 0, 70, 1, 0, 0.9f},
    {"Room Kick", 0, eHead, 8, 56, 380, 0.8f, -10, -1, 12, 20, 150, 4000, -6, -4, 4, 0, 220, 1, 0, 0.5f},
    {"Jazz Kick", 0, eHead, 12, 72, 420, 0.6f, -8, 2, 4, 30, 300, 3000, -6, -8, 4, 0, 60, 1, 0, 0.8f},
    {"Sub Kick", 0, eHead, 1, 36, 2200, 1, -20, 3, 14, 55, 300, 900, -9, -22, 3, 0, 10, 1, 0, 1},
    {"Snappy Kick", 0, eHead, 5, 66, 180, 1, -9, 0, 28, 9, 1000, 10000, -1, 4, 2, 0, 16, 1, 0, 1},
    {"Snare", 1, eTuned, 9, 185, 210, 0.7f, -7, -4, 4, 12, 250, 12000, 0, 0, 3, 0, 230, 1, 0, 0.7f},
    {"Tight Snare", 1, eTuned, 8, 230, 130, 0.7f, -6, -3, 3, 10, 400, 14000, 1, 2, 3, 0, 130, 1, 0, 0.7f},
    {"Deep Snare", 1, eTuned, 9, 150, 300, 0.7f, -8, -3, 5, 16, 200, 9000, -2, 0, 3, 0, 300, 1, 0, 0.7f},
    {"Piccolo Snare", 1, eTuned, 10, 310, 120, 0.5f, -4, -3, 2, 8, 700, 16000, 2, 3, 2, 0, 150, 1, 0, 0.7f},
    {"Ringing Snare", 1, eTuned, 12, 205, 520, 0.5f, -5, 1, 3, 12, 500, 12000, 0, 0, 3, 0, 200, 1, 0, 0.7f},
    {"Dry Snare", 1, eTuned, 6, 195, 90, 0.8f, -8, -1, 5, 9, 350, 8000, -1, 1, 2, 0, 75, 1, 0, 0.9f},
    {"Fat Snare", 1, eHead, 8, 165, 240, 0.8f, -9, -2, 7, 18, 180, 8000, -3, 2, 3, 0, 260, 1, 0, 0.6f},
    {"Wire Snare", 1, eTuned, 5, 220, 80, 0.9f, -9, -9, 2, 8, 900, 16000, 2, -4, 2, 0, 280, 1, 0, 0.5f},
    {"Room Snare", 1, eTuned, 9, 190, 260, 0.7f, -7, -5, 4, 12, 250, 10000, -1, 1, 3, 0, 520, 1, 0, 0.3f},
    {"Brush", 1, eTuned, 6, 170, 140, 0.8f, -10, -14, 2, 12, 500, 11000, -1, -9, 6, 35, 240, 1, 0, 0.5f},
    {"Brush Sweep", 1, eTuned, 0, 170, 140, 0.8f, -10, -40, 0, 10, 700, 12000, -1, -30, 6, 140, 320, 1, 0, 0.4f},
    {"Rim", 1, eBlock, 4, 520, 60, 0.5f, -2, 3, 1, 5, 600, 9000, 0, 3, 2, 0, 25, 1, 0, 1},
    {"Side Stick", 1, eBlock, 4, 410, 85, 0.5f, -3, 4, 0, 5, 700, 7000, -1, 4, 2, 0, 45, 1, 0, 0.9f},
    {"Flam Snare", 1, eTuned, 8, 200, 170, 0.7f, -7, -5, 4, 12, 300, 12000, 0, -2, 3, 0, 210, 2, 24, 0.7f},
    {"Clap", 2, eBlock, 0, 500, 50, 0.5f, 0, -40, 0, 10, 600, 9000, -3, -9, 2, 0, 190, 4, 11, 0.6f},
    {"Tight Clap", 2, eBlock, 0, 500, 50, 0.5f, 0, -40, 0, 10, 800, 9000, -2, -6, 2, 0, 90, 3, 8, 0.7f},
    {"Big Clap", 2, eBlock, 0, 500, 50, 0.5f, 0, -40, 0, 10, 500, 8000, -3, -9, 2, 0, 420, 5, 13, 0.3f},
    {"Loose Clap", 2, eBlock, 0, 500, 50, 0.5f, 0, -40, 0, 10, 600, 10000, -2, -9, 2, 0, 160, 6, 19, 0.3f},
    {"Finger Snap", 2, eBlock, 3, 1350, 45, 0.5f, -5, -2, 0, 10, 1400, 9000, -1, 1, 2, 0, 60, 1, 0, 0.9f},
    {"Foot Stomp", 2, eHead, 6, 64, 160, 0.8f, -7, -5, 3, 14, 80, 1800, -7, -4, 6, 0, 110, 2, 15, 0.7f},
    {"Closed Hat", 3, eCloud, 48, 2600, 90, 0.2f, 2, -6, 0, 10, 4000, 17000, 3, 0, 1, 0, 60, 1, 0, 0.6f},
    {"Tight Hat", 3, eCloud, 40, 3400, 45, 0.2f, 2, -7, 0, 10, 5000, 17000, 3, 2, 1, 0, 28, 1, 0, 0.7f},
    {"Pedal Hat", 3, eCloud, 44, 1900, 110, 0.3f, 0, -6, 0, 10, 2500, 13000, 1, -6, 3, 3, 80, 1, 0, 0.6f},
    {"Half Hat", 3, eCloud, 56, 2400, 380, 0.3f, 2, -4, 0, 10, 3500, 17000, 3, 0, 1, 0, 280, 1, 0, 0.5f},
    {"Open Hat", 3, eCloud, 60, 2300, 900, 0.3f, 2, -4, 0, 10, 3500, 17000, 3, 0, 1, 0, 650, 1, 0, 0.5f},
    {"Dark Hat", 3, eCloud, 44, 1500, 80, 0.4f, -2, -4, 0, 10, 1800, 9000, -1, -2, 2, 0, 60, 1, 0, 0.7f},
    {"Thin Hat", 3, eCloud, 24, 5200, 70, 0.2f, 1, -3, 0, 10, 7000, 18000, 4, -2, 1, 0, 45, 1, 0, 0.7f},
    {"Crash", 4, eCloud, 64, 420, 2600, 0.4f, 0, -5, 0, 10, 600, 16000, 1, 2, 3, 4, 1700, 1, 0, 0.3f},
    {"Dark Crash", 4, eCloud, 64, 280, 3400, 0.5f, -3, -4, 0, 10, 350, 9000, -1, 0, 4, 8, 2200, 1, 0, 0.3f},
    {"Splash", 4, eCloud, 60, 900, 900, 0.3f, 1, -4, 0, 10, 1500, 17000, 2, 2, 2, 1, 600, 1, 0, 0.4f},
    {"Ride", 4, eCloud, 56, 480, 3200, 0.4f, -1, -2, 0, 10, 2500, 15000, 1, 2, 2, 0, 700, 1, 0, 0.5f},
    {"Ride Bell", 4, eBell, 10, 780, 2400, 0.4f, -4, 5, 0, 10, 2500, 14000, 0, 0, 2, 0, 300, 1, 0, 0.6f},
    {"China", 4, eCloud, 64, 350, 1500, 0.3f, 2, -5, 0, 10, 500, 15000, 2, 3, 3, 3, 1100, 1, 0, 0.3f},
    {"Gong", 4, eCloud, 64, 92, 3600, 0.7f, -4, 0, 0, 10, 150, 5000, -3, -9, 8, 30, 2600, 1, 0, 0.3f},
    {"Sizzle", 4, eCloud, 60, 1400, 2600, 0.3f, 2, -7, 0, 10, 3500, 18000, 3, -2, 2, 0, 2400, 1, 0, 0.3f},
    {"Low Tom", 5, eHead, 9, 82, 700, 0.6f, -9, 3, 5, 45, 400, 4000, -5, -6, 4, 0, 70, 1, 0, 0.9f},
    {"High Tom", 5, eHead, 9, 150, 480, 0.6f, -9, 3, 5, 35, 450, 5000, -5, -5, 4, 0, 60, 1, 0, 0.9f},
    {"Mid Tom", 5, eHead, 9, 112, 580, 0.6f, -9, 3, 5, 40, 420, 4500, -5, -5, 4, 0, 65, 1, 0, 0.9f},
    {"Floor Tom", 5, eHead, 10, 64, 1000, 0.6f, -9, 3, 4, 55, 300, 3500, -5, -7, 5, 0, 110, 1, 0, 0.8f},
    {"Dead Tom", 5, eHead, 7, 96, 170, 0.7f, -9, 1, 7, 18, 350, 4500, -4, -2, 3, 0, 60, 1, 0, 0.9f},
    {"Roto Tom", 5, eHead, 12, 205, 620, 0.4f, -6, 4, 3, 24, 600, 7000, -3, -4, 3, 0, 50, 1, 0, 0.8f},
    {"Big Drum", 5, eHead, 10, 48, 1600, 0.6f, -8, 1, 4, 60, 120, 1800, -6, -6, 8, 0, 240, 1, 0, 0.6f},
    {"Timbale", 5, eTuned, 12, 265, 460, 0.3f, -2, 2, 1, 10, 900, 11000, 0, 3, 2, 0, 90, 1, 0, 0.8f},
    {"Conga", 6, eTuned, 9, 198, 420, 0.7f, -8, 4, 1.5f, 20, 500, 6000, -4, -3, 3, 0, 35, 1, 0, 0.9f},
    {"Low Conga", 6, eTuned, 9, 142, 560, 0.7f, -8, 4, 1.5f, 25, 400, 5000, -4, -4, 3, 0, 40, 1, 0, 0.9f},
    {"Conga Slap", 6, eTuned, 12, 330, 120, 0.4f, -2, 1, 1, 8, 800, 9000, -1, 4, 2, 0, 45, 1, 0, 0.9f},
    {"Conga Mute", 6, eTuned, 7, 215, 75, 0.7f, -8, 2, 1, 12, 500, 5000, -4, 0, 3, 0, 40, 1, 0, 0.9f},
    {"Bongo", 6, eTuned, 8, 395, 190, 0.6f, -6, 4, 1, 12, 800, 8000, -3, 0, 2, 0, 25, 1, 0, 0.9f},
    {"Low Bongo", 6, eTuned, 8, 290, 240, 0.6f, -7, 4, 1, 14, 700, 7000, -3, -1, 2, 0, 28, 1, 0, 0.9f},
    {"Frame Drum", 6, eHead, 16, 98, 950, 0.5f, -7, 2, 2, 30, 400, 7000, -4, -2, 3, 0, 90, 1, 0, 0.8f},
    {"Goblet Low", 6, eTuned, 7, 92, 520, 0.8f, -12, 4, 3, 30, 400, 4000, -5, -6, 4, 0, 40, 1, 0, 0.9f},
    {"Goblet High", 6, eTuned, 12, 410, 130, 0.3f, 0, 0, 0, 8, 1500, 12000, 1, 5, 1, 0, 45, 1, 0, 0.9f},
    {"Tabla High", 6, eTuned, 6, 350, 900, 0.3f, -3, 5, 0, 10, 900, 7000, -3, -1, 2, 0, 20, 1, 0, 0.95f},
    {"Tabla Low", 6, eTuned, 4, 88, 700, 0.9f, -14, 5, -5, 70, 300, 2500, -7, -8, 4, 0, 30, 1, 0, 0.95f},
    {"Talking Drum", 6, eTuned, 6, 165, 380, 0.7f, -8, 4, 7, 80, 500, 5000, -4, -3, 3, 0, 35, 1, 0, 0.9f},
    {"Box Drum Low", 6, eHead, 8, 78, 190, 0.7f, -8, 1, 4, 20, 200, 3500, -5, -1, 4, 0, 70, 1, 0, 0.9f},
    {"Box Drum High", 6, eBlock, 4, 290, 70, 0.5f, -4, -3, 1, 8, 500, 10000, 0, 3, 2, 0, 130, 1, 0, 0.8f},
    {"Clay Pot", 6, eBlock, 3, 240, 330, 0.8f, -9, 5, -4, 35, 500, 4000, -5, -5, 3, 0, 30, 1, 0, 0.95f},
    {"Wood Block", 7, eBlock, 4, 830, 85, 0.5f, -4, 5, 0, 10, 800, 8000, -3, 0, 2, 0, 12, 1, 0, 1},
    {"Low Block", 7, eBlock, 4, 520, 120, 0.5f, -5, 5, 0, 10, 500, 6000, -3, -1, 2, 0, 15, 1, 0, 1},
    {"Claves", 7, eBar, 3, 2450, 105, 0.9f, -12, 6, 0, 10, 1500, 10000, -4, -5, 1, 0, 8, 1, 0, 1},
    {"Log Drum", 7, eBar, 3, 175, 360, 1, -12, 5, 1, 15, 400, 3500, -6, -4, 3, 0, 25, 1, 0, 0.95f},
    {"Castanet", 7, eBlock, 4, 1650, 38, 0.4f, -2, 2, 0, 10, 1500, 11000, 0, 3, 1, 0, 18, 2, 13, 0.9f},
    {"Temple Block", 7, eBlock, 3, 640, 190, 0.7f, -9, 6, 0, 10, 600, 5000, -5, -4, 2, 0, 12, 1, 0, 1},
    {"Stick Click", 7, eBar, 5, 1150, 34, 0.4f, -3, 2, 0, 10, 1200, 12000, 0, 4, 1, 0, 10, 1, 0, 0.95f},
    {"Ratchet", 7, eBlock, 4, 1300, 24, 0.3f, -1, -1, 0, 10, 1200, 10000, 0, 2, 1, 0, 14, 8, 22, 0.8f},
    {"Cowbell", 8, eBell, 9, 562, 360, 0.3f, -3, 5, 0, 10, 1000, 10000, -2, -4, 2, 0, 30, 1, 0, 1},
    {"Muted Cowbell", 8, eBell, 8, 610, 90, 0.3f, -3, 4, 0, 10, 1000, 10000, -2, 0, 2, 0, 25, 1, 0, 1},
    {"Agogo", 8, eBell, 10, 910, 750, 0.4f, -4, 6, 0, 10, 1500, 11000, -2, -6, 2, 0, 20, 1, 0, 1},
    {"Low Agogo", 8, eBell, 10, 680, 850, 0.4f, -4, 6, 0, 10, 1300, 10000, -2, -6, 2, 0, 22, 1, 0, 1},
    {"Triangle", 8, eCloud, 22, 1250, 3800, 0.5f, 0.5f, 6, 0, 10, 3000, 15000, 0, -9, 1, 0, 30, 1, 0, 0.8f},
    {"Muted Triangle", 8, eCloud, 22, 1250, 140, 0.3f, 0.5f, 5, 0, 10, 3000, 15000, 0, -6, 1, 0, 25, 1, 0, 0.8f},
    {"Anvil", 8, eCloud, 30, 780, 900, 0.3f, 1, 4, 0, 10, 1500, 14000, 1, 4, 2, 0, 60, 1, 0, 0.9f},
    {"Metal Pipe", 8, eBar, 6, 385, 1500, 0.6f, -3, 5, 0, 10, 1000, 10000, -2, -2, 2, 0, 35, 1, 0, 0.9f},
    {"Hand Bell", 8, eBell, 8, 1180, 3200, 0.7f, -7, 7, 0, 10, 2500, 12000, -3, -10, 1, 0, 15, 1, 0, 0.9f},
    {"Finger Cymbal", 8, eBell, 5, 2650, 2600, 0.5f, -4, 7, 0, 10, 4000, 15000, 0, -6, 1, 0, 20, 1, 0, 0.8f},
    {"Brake Drum", 8, eBell, 10, 465, 480, 0.2f, -1, 4, 0, 10, 1200, 12000, 0, 3, 2, 0, 40, 1, 0, 0.95f},
    {"Tin Can", 8, eBlock, 4, 720, 140, 0.2f, 0, 1, 0, 10, 900, 12000, 1, 3, 1, 0, 70, 1, 0, 0.9f},
    {"Marimba", 9, eBar, 4, 262, 750, 1.3f, -11, 6, 0, 10, 600, 4000, -6, -9, 3, 0, 20, 1, 0, 1},
    {"Low Marimba", 9, eBar, 4, 131, 1300, 1.3f, -12, 6, 0, 10, 400, 3000, -6, -10, 4, 0, 25, 1, 0, 1},
    {"Xylophone", 9, eBar, 4, 1047, 260, 1, -7, 6, 0, 10, 1500, 9000, -3, -4, 2, 0, 12, 1, 0, 1},
    {"Vibraphone", 9, eBar, 3, 392, 3600, 1.1f, -12, 7, 0, 10, 800, 5000, -6, -14, 3, 0, 12, 1, 0, 0.95f},
    {"Glockenspiel", 9, eBar, 3, 1568, 2600, 0.9f, -9, 7, 0, 10, 2500, 12000, -3, -9, 1, 0, 10, 1, 0, 0.95f},
    {"Thumb Piano", 9, eBar, 3, 330, 900, 1, -16, 6, 0.3f, 15, 900, 6000, -4, -5, 2, 0, 18, 1, 0, 1},
    {"Steel Pan", 9, eTuned, 6, 415, 900, 0.5f, -6, 6, 0.3f, 25, 900, 7000, -4, -6, 2, 0, 25, 1, 0, 0.9f},
    {"Shaker", 10, eCloud, 0, 4000, 100, 0.2f, 0, -40, 0, 10, 3200, 15000, 1, -40, 2, 38, 75, 1, 0, 0.7f},
    {"Short Shaker", 10, eCloud, 0, 4000, 100, 0.2f, 0, -40, 0, 10, 4200, 16000, 2, -40, 2, 12, 40, 1, 0, 0.7f},
    {"Cabasa", 10, eCloud, 0, 5000, 100, 0.2f, 0, -40, 0, 10, 4800, 17000, 2, -40, 2, 14, 45, 2, 23, 0.7f},
    {"Maraca", 10, eCloud, 0, 5000, 100, 0.2f, 0, -40, 0, 10, 3800, 13000, 1, -14, 1, 4, 32, 1, 0, 0.9f},
    {"Egg", 10, eCloud, 0, 5000, 100, 0.2f, 0, -40, 0, 10, 5500, 15000, 1, -40, 2, 20, 35, 1, 0, 0.9f},
    {"Tambourine", 10, eCloud, 48, 3900, 210, 0.2f, 1, -5, 0, 10, 4500, 16000, 2, 0, 2, 0, 120, 3, 17, 0.6f},
    {"Sleigh Bells", 10, eCloud, 52, 3300, 420, 0.2f, 1, 1, 0, 10, 5000, 15000, 1, -9, 2, 6, 160, 4, 21, 0.3f},
    {"Guiro", 10, eBlock, 0, 2000, 20, 0.2f, 0, -40, 0, 10, 1800, 9000, 0, -40, 2, 1, 26, 9, 15, 0.9f},
    {"Rain Stick", 10, eCloud, 0, 5000, 100, 0.2f, 0, -40, 0, 10, 2500, 11000, 0, -40, 2, 240, 1400, 1, 0, 0.2f},
    {"Zap", 11, eHead, 1, 110, 160, 1, -10, 4, 44, 22, 1500, 9000, -2, -9, 1, 0, 10, 1, 0, 1},
    {"Laser Drop", 11, eHead, 1, 70, 420, 1, -10, 5, 52, 70, 1500, 9000, -2, -14, 1, 0, 10, 1, 0, 1},
    {"Synth Tom", 11, eHead, 2, 120, 520, 1, -14, 4, 14, 90, 900, 7000, -3, -3, 2, 0, 60, 1, 0, 0.9f},
    {"Synth Snare", 11, eHead, 2, 210, 150, 1, -6, -2, 9, 14, 1200, 15000, 1, 1, 2, 0, 210, 1, 0, 0.9f},
    {"Synth Cowbell", 11, eCloud, 2, 540, 330, 0, 0, 6, 0, 10, 2000, 9000, -3, -8, 2, 0, 20, 1, 0, 1},
    {"Blip", 11, eBar, 1, 880, 70, 1, -10, 7, 0, 10, 2000, 9000, -4, -14, 1, 0, 8, 1, 0, 1},
    {"Noise Burst", 11, eCloud, 0, 900, 100, 0.2f, 0, -40, 0, 10, 300, 16000, 2, -40, 2, 0, 130, 1, 0, 0.3f},
    {"Reverse Hiss", 11, eCloud, 0, 900, 100, 0.2f, 0, -40, 0, 10, 2500, 16000, 2, -40, 2, 420, 40, 1, 0, 0.3f},
    {"Metal Hit", 11, eCloud, 20, 260, 700, 0.2f, 1, 2, 6, 40, 800, 12000, 0, 2, 3, 0, 120, 1, 0, 0.7f},
    {"Glass", 11, eCloud, 26, 2100, 700, 0.3f, 1, 4, 0, 10, 4500, 17000, 2, 2, 1, 0, 70, 1, 0, 0.6f},
};
// *INDENT-ON*

static const char *const kGroup[RS_GROUPS]        = {
    "Kicks", "Snares", "Claps", "Hi-Hats", "Cymbals", "Toms", "Hand Drums", "Wood", "Bells and Metal", "Mallets", "Shakers", "Electronic"
};
static const char *const kKitGroup[RS_KIT_GROUPS] = {"Acoustic", "Dance", "World", "Character"};

#define SOUNDS    ((int)(sizeof(kRecipe) / sizeof(kRecipe[0])))

static const float       kHead[16]                = {1.0f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 3.600f, 3.652f, 4.060f, 4.154f, 4.231f, 4.601f, 4.832f, 4.903f};
static const float       kTuned[12]               = {1.0f, 1.51f, 1.99f, 2.44f, 2.89f, 3.33f, 3.77f, 4.21f, 4.65f, 5.09f, 5.52f, 5.96f};
static const float       kBar[6]                  = {1.0f, 2.756f, 5.404f, 8.933f, 13.345f, 18.638f};
static const float       kBlock[4]                = {1.0f, 1.78f, 2.91f, 4.37f};
static const float       kBell[10]                = {1.0f, 1.504f, 2.13f, 2.67f, 3.35f, 4.16f, 5.05f, 6.21f, 7.44f, 8.96f};

static float any(uint32_t * seed) {                      // 0..1
    *seed = (*seed * 1664525u) + 1013904223u;
    return (float)(*seed >> 8) / 16777216.0f;
}

static float ratio(const tRecipe * r, int k, uint32_t * seed) {
    switch (r->shape) {
        case eHead:  return kHead[k % 16];

        case eTuned: return kTuned[k % 12];

        case eBar:   return kBar[k % 6];

        case eBlock: return kBlock[k % 4];

        case eBell:  return kBell[k % 10];

        default:     return powf(15500.0f / r->hz, ((float)k + (0.9f * any(seed))) / (float)r->modes);    // notes §2
    }
}

static float noise_db(const tRecipe * r, float ms, float hz) {
    float edge = 0.0f, best = RS_SILENT;

    edge -= (hz < r->low) ? (14.0f * log2f(r->low / hz)) : 0.0f;
    edge -= (hz > r->high) ? (18.0f * log2f(hz / r->high)) : 0.0f;
    edge += fminf(r->slope * log2f(hz / 1000.0f), 12.0f);     // or a dark noise drowns the tones, and no two hits agree

    for (int k = 0; k < r->strokes; k++) {               // each but the last is short
        float at = ms - ((float)k * r->gap), falls = (k < (r->strokes - 1)) ? (r->gap * 1.3f) : r->noiseMs, up = fmaxf(r->rise, 0.3f);
        float db = (at < 0.0f) ? RS_SILENT : (((at < up) ? (20.0f * log10f(fmaxf(at / up, 0.03f))) : (-60.0f * (at - up) / (falls * 1.6f))) - (2.0f * (float)(r->strokes - 1 - k)));

        best = fmaxf(best, db);
    }

    float click = r->click - (60.0f * ms / (r->clickMs * 3.0f));

    return fmaxf(fmaxf(best, click) + edge, RS_SILENT);
}

// What each group peaks at, so that a kit sits together without touching its levels
static const float kPeak[RS_GROUPS] = {0.80f, 0.72f, 0.60f, 0.36f, 0.45f, 0.72f, 0.62f, 0.52f, 0.42f, 0.56f, 0.32f, 0.56f};

// Brought to its peak, from a hit of it
static void settle(tRsModel * m, float to) {
    static _Thread_local tRsEngine e;
    static _Thread_local float     l[14400], r[14400];
    float                          peak = 1e-6f;
    tRsHit                         h    = {.model = m, .velocity = 1.0f, .spread = 1.0f, .decay = 1.0f, .noiseDecay = 1.0f, .body = 1.0f, .noise = 1.0f, .level = 1.0f};

    rs_engine_init(&e, RATE);
    rs_engine_hit(&e, &h);
    memset(l, 0, sizeof(l));
    memset(r, 0, sizeof(r));
    (void)rs_engine_render(&e, l, r, 14400);

    for (int i = 0; i < 14400; i++) {
        peak = fmaxf(peak, fmaxf(fabsf(l[i]), fabsf(r[i])));
    }

    float                          by = to / peak, db = 20.0f * log10f(by);

    for (int k = 0; k < m->modes; k++) {
        m->mode[k].level *= by;
    }

    for (int p = 0; p < RS_POINTS; p++) {
        for (int b = 0; b < RS_BANDS; b++) {
            m->noise[p][b] = fmaxf(m->noise[p][b] + db, RS_SILENT);
        }
    }
}

void rs_sound_make(int index, tRsModel * out) {
    const tRecipe * r     = &kRecipe[(index < 0) ? 0 : ((index >= SOUNDS) ? (SOUNDS - 1) : index)];
    uint32_t        seed  = 1237u;
    float           lasts = fmaxf((r->rise + (r->noiseMs * 1.6f) + ((float)(r->strokes - 1) * r->gap)), 110.0f);

    for (const char * c = r->name; *c != '\0'; c++) {       // by its name, so that its place in the table does not matter
        seed = (seed * 16777619u) ^ (uint32_t)(uint8_t)*c;
    }

    rs_model_clear(out, r->name);
    out->span  = (lasts - 100.0f) / 1400.0f;
    out->span  = fmaxf(out->span, 0.05f);
    rs_glide(out, r->glide, r->glideMs);
    out->alike = r->alike;
    out->modes = r->modes;

    for (int k = 0; k < r->modes; k++) {
        float     x = ratio(r, k, &seed), octaves = log2f(x);
        bool      few = r->shape != eCloud;
        tRsMode * m   = &out->mode[k];

        m->hz    = r->hz * x;
        m->level = 0.35f * powf(10.0f, 0.05f * (r->body + (r->bright * octaves) + (few ? 0.0f : ((14.0f * any(&seed)) - 20.0f))));
        m->ms    = r->ms * powf(x, -r->damp) * (few ? 1.0f : (0.5f + any(&seed)));
        m->phase = few ? -1.5707963f : (6.2831853f * any(&seed));
        m->side  = few ? (0.5f + (0.08f * (any(&seed) - 0.5f) * (float)(k > 0))) : (0.25f + (0.5f * any(&seed)));
    }

    for (int p = 0; p < RS_POINTS; p++) {
        for (int b = 0; b < RS_BANDS; b++) {
            out->noise[p][b] = noise_db(r, rs_point_ms(out, p), rs_band_hz(b)) - 26.0f;
        }
    }

    settle(out, kPeak[r->group]);
}

int rs_sound_count(void) {
    return SOUNDS;
}

const char * rs_sound_name(int index) {
    return kRecipe[index].name;
}

int rs_sound_group(int index) {
    return kRecipe[index].group;
}

const char * rs_group_name(int group) {
    return kGroup[group];
}

const char * rs_kit_group_name(int group) {
    return kKitGroup[group];
}

int rs_sound_find(const char * name) {
    for (int i = 0; i < SOUNDS; i++) {
        if (strcmp(kRecipe[i].name, name) == 0) {
            return i;
        }
    }

    return -1;
}

// *INDENT-OFF*
static const tRsKit kKit[] = {
    {"Studio", 0, {{"Tight Kick", NULL, 0, 0, 0}, {"Snare", "Clap", 0, 0, 0}, {"Closed Hat", NULL, 0, 0.15f, 1}, {"Open Hat", NULL, 0, 0.15f, 1},
        {"Low Tom", NULL, 0, 0.25f, 0}, {"High Tom", NULL, 0, -0.25f, 0}, {"Rim", "Side Stick", 0, 0, 0}, {"Crash", NULL, 0, -0.2f, 0}}},
    {"Dry Studio", 0, {{"Felt Kick", NULL, 0, 0, 0}, {"Dry Snare", NULL, 0, 0, 0}, {"Tight Hat", NULL, 0, 0.15f, 1}, {"Half Hat", NULL, 0, 0.15f, 1},
        {"Dead Tom", NULL, -4, 0.25f, 0}, {"Dead Tom", NULL, 3, -0.25f, 0}, {"Side Stick", NULL, 0, 0, 0}, {"Splash", NULL, 0, -0.2f, 0}}},
    {"Big Room", 0, {{"Room Kick", NULL, 0, 0, 0}, {"Room Snare", NULL, 0, 0, 0}, {"Closed Hat", NULL, 0, 0.2f, 1}, {"Open Hat", NULL, 0, 0.2f, 1},
        {"Floor Tom", NULL, 0, 0.35f, 0}, {"Mid Tom", NULL, 0, -0.35f, 0}, {"Big Clap", NULL, 0, 0, 0}, {"Dark Crash", NULL, 0, -0.25f, 0}}},
    {"Jazz Brushes", 0, {{"Jazz Kick", NULL, 0, 0, 0}, {"Brush", NULL, 0, 0, 0}, {"Brush Sweep", NULL, 0, 0, 0}, {"Pedal Hat", NULL, 0, 0.2f, 1},
        {"Ride", NULL, 0, -0.25f, 0}, {"Ride Bell", NULL, 0, -0.25f, 0}, {"Side Stick", NULL, 0, 0, 0}, {"Sizzle", NULL, 0, 0.25f, 0}}},
    {"Garage", 0, {{"Punch Kick", NULL, 0, 0, 0}, {"Ringing Snare", NULL, 0, 0, 0}, {"Dark Hat", NULL, 0, 0.15f, 1}, {"Half Hat", NULL, 0, 0.15f, 1},
        {"Floor Tom", NULL, 0, 0.3f, 0}, {"Roto Tom", NULL, 0, -0.3f, 0}, {"Cowbell", NULL, 0, 0, 0}, {"China", NULL, 0, -0.2f, 0}}},
    {"House", 1, {{"Club Kick", NULL, 0, 0, 0}, {"Clap", "Snare", 0, 0, 0}, {"Closed Hat", NULL, 0, 0.1f, 1}, {"Open Hat", NULL, 0, 0.1f, 1},
        {"Shaker", NULL, 0, -0.3f, 0}, {"Conga", NULL, 0, 0.25f, 0}, {"Rim", NULL, 0, 0, 0}, {"Ride", NULL, 0, -0.15f, 0}}},
    {"Deep House", 1, {{"Soft Kick", NULL, 0, 0, 0}, {"Finger Snap", "Clap", 0, 0, 0}, {"Short Shaker", NULL, 0, 0.2f, 0}, {"Half Hat", NULL, 0, 0.1f, 1},
        {"Low Conga", NULL, 0, -0.25f, 0}, {"Conga Mute", NULL, 0, 0.25f, 0}, {"Claves", NULL, 0, 0.3f, 0}, {"Cabasa", NULL, 0, -0.3f, 0}}},
    {"Techno", 1, {{"Hard Kick", NULL, 0, 0, 0}, {"Tight Clap", "Noise Burst", 0, 0, 0}, {"Thin Hat", NULL, 0, 0.1f, 1}, {"Open Hat", NULL, 3, 0.1f, 1},
        {"Rim", NULL, -3, 0, 0}, {"Sub Kick", "Deep Kick", 0, 0, 0}, {"Metal Hit", NULL, 0, -0.2f, 0}, {"Ride", NULL, -2, 0.2f, 0}}},
    {"Minimal", 1, {{"Snappy Kick", NULL, 0, 0, 0}, {"Side Stick", "Blip", 0, 0, 0}, {"Tight Hat", NULL, 0, 0.2f, 1}, {"Thin Hat", NULL, 0, 0.2f, 1},
        {"Blip", NULL, -12, -0.3f, 0}, {"Wood Block", NULL, 5, 0.3f, 0}, {"Egg", NULL, 0, -0.35f, 0}, {"Muted Triangle", NULL, 0, 0.35f, 0}}},
    {"Electro", 1, {{"Long Kick", "Deep Kick", 0, 0, 0}, {"Synth Snare", "Clap", 0, 0, 0}, {"Closed Hat", NULL, 4, 0, 1}, {"Open Hat", NULL, 4, 0, 1},
        {"Synth Tom", NULL, 0, 0, 0}, {"Synth Cowbell", NULL, 0, -0.2f, 0}, {"Zap", NULL, 0, 0.2f, 0}, {"Cabasa", NULL, 0, 0.3f, 0}}},
    {"Garage Shuffle", 1, {{"Snappy Kick", NULL, 0, 0, 0}, {"Tight Snare", "Finger Snap", 0, 0, 0}, {"Tight Hat", NULL, 0, 0.15f, 1}, {"Half Hat", NULL, 0, 0.15f, 1},
        {"Rim", NULL, 4, -0.2f, 0}, {"Log Drum", NULL, 0, 0, 0}, {"Tin Can", NULL, 0, 0.3f, 0}, {"Short Shaker", NULL, 0, -0.3f, 0}}},
    {"Half Time", 1, {{"Sub Kick", "Hard Kick", 0, 0, 0}, {"Fat Snare", "Big Clap", 0, 0, 0}, {"Thin Hat", NULL, 0, 0.1f, 1}, {"Open Hat", NULL, 0, 0.1f, 1},
        {"Synth Tom", NULL, -7, 0, 0}, {"Finger Snap", NULL, 0, 0.25f, 0}, {"Reverse Hiss", NULL, 0, 0, 0}, {"Dark Crash", NULL, 0, 0, 0}}},
    {"Hands", 2, {{"Conga", "Conga Slap", 0, -0.2f, 0}, {"Conga Slap", NULL, 0, -0.2f, 0}, {"Bongo", NULL, 0, 0.25f, 0}, {"Low Bongo", NULL, 0, 0.25f, 0},
        {"Frame Drum", NULL, 0, 0, 0}, {"Shaker", NULL, 0, 0.35f, 0}, {"Tambourine", NULL, 0, -0.35f, 0}, {"Clap", NULL, 0, 0, 0}}},
    {"Latin", 2, {{"Low Conga", NULL, 0, -0.2f, 0}, {"Conga", "Conga Slap", 0, -0.1f, 0}, {"Conga Slap", NULL, 0, -0.1f, 0}, {"Timbale", NULL, 0, 0.25f, 0},
        {"Cowbell", NULL, 0, 0.3f, 0}, {"Claves", NULL, 0, -0.35f, 0}, {"Guiro", NULL, 0, 0.4f, 0}, {"Maraca", NULL, 0, -0.4f, 0}}},
    {"Samba", 2, {{"Big Drum", NULL, 0, 0, 0}, {"Tambourine", NULL, 0, 0.3f, 0}, {"Agogo", NULL, 0, -0.3f, 0}, {"Low Agogo", NULL, 0, -0.3f, 0},
        {"Roto Tom", NULL, 3, 0.2f, 0}, {"Shaker", NULL, 0, 0.4f, 0}, {"Snare", NULL, 2, 0, 0}, {"Ratchet", NULL, 0, -0.2f, 0}}},
    {"Desert", 2, {{"Goblet Low", NULL, 0, 0, 0}, {"Goblet High", "Conga Slap", 0, 0, 0}, {"Frame Drum", NULL, 0, -0.2f, 0}, {"Tambourine", NULL, 0, 0.3f, 0},
        {"Finger Cymbal", NULL, 0, 0.35f, 0}, {"Clay Pot", NULL, 0, -0.3f, 0}, {"Clap", NULL, 0, 0, 0}, {"Castanet", NULL, 0, 0.2f, 0}}},
    {"Raga", 2, {{"Tabla Low", NULL, 0, -0.15f, 0}, {"Tabla High", NULL, 0, 0.15f, 0}, {"Goblet High", NULL, 2, 0.15f, 0}, {"Clay Pot", NULL, 0, -0.25f, 0},
        {"Talking Drum", NULL, 0, 0.25f, 0}, {"Finger Cymbal", NULL, 0, 0.35f, 0}, {"Hand Bell", NULL, 0, -0.3f, 0}, {"Shaker", NULL, 0, 0.4f, 0}}},
    {"Box and Stomp", 2, {{"Foot Stomp", NULL, 0, 0, 0}, {"Box Drum High", "Clap", 0, 0, 0}, {"Box Drum Low", NULL, 0, 0, 0}, {"Egg", NULL, 0, 0.35f, 0},
        {"Finger Snap", NULL, 0, -0.3f, 0}, {"Tambourine", NULL, 0, 0.3f, 0}, {"Loose Clap", NULL, 0, 0, 0}, {"Stick Click", NULL, 0, -0.2f, 0}}},
    {"Wood", 3, {{"Frame Drum", "Deep Kick", -3, 0, 0}, {"Brush", NULL, 0, 0, 0}, {"Wood Block", NULL, 0, -0.3f, 0}, {"Low Block", NULL, 0, 0.3f, 0},
        {"Marimba", NULL, 0, 0, 0}, {"Claves", NULL, 0, 0.2f, 0}, {"Temple Block", NULL, 0, 0, 0}, {"Cabasa", NULL, 0, -0.3f, 0}}},
    {"Metal", 3, {{"Deep Kick", "Brake Drum", 0, 0, 0}, {"Anvil", "Cowbell", 0, 0, 0}, {"Agogo", NULL, 0, -0.3f, 0}, {"Brake Drum", NULL, 0, 0.3f, 0},
        {"Triangle", NULL, 0, 0.2f, 2}, {"Muted Triangle", NULL, 0, 0.2f, 2}, {"Metal Pipe", NULL, 0, -0.2f, 0}, {"Gong", NULL, 0, 0, 0}}},
    {"Mallets", 3, {{"Low Marimba", NULL, 0, 0, 0}, {"Marimba", NULL, 0, 0, 0}, {"Marimba", NULL, 4, 0, 0}, {"Marimba", NULL, 7, 0, 0},
        {"Xylophone", NULL, 0, 0, 0}, {"Vibraphone", NULL, 5, 0, 0}, {"Glockenspiel", NULL, 0, 0, 0}, {"Thumb Piano", NULL, 0, 0, 0}}},
    {"Orchestra", 3, {{"Big Drum", NULL, 0, 0, 0}, {"Flam Snare", NULL, 0, 0, 0}, {"Triangle", NULL, 0, 0.3f, 2}, {"Muted Triangle", NULL, 0, 0.3f, 2},
        {"Floor Tom", NULL, 0, 0, 0}, {"Castanet", NULL, 0, -0.3f, 0}, {"Sleigh Bells", NULL, 0, 0.3f, 0}, {"Gong", NULL, 0, 0, 0}}},
    {"Morphs", 3, {{"Tight Kick", "Gong", 0, 0, 0}, {"Snare", "Glass", 0, 0, 0}, {"Closed Hat", "Shaker", 0, 0, 0}, {"Cowbell", "Hand Bell", 0, 0, 0},
        {"Low Tom", "Steel Pan", 0, 0, 0}, {"Conga", "Vibraphone", 0, 0, 0}, {"Wood Block", "Triangle", 0, 0, 0}, {"Clap", "Rain Stick", 0, 0, 0}}},
    {"Glass and Tin", 3, {{"Foot Stomp", "Metal Hit", 0, 0, 0}, {"Tin Can", "Glass", 0, 0, 0}, {"Finger Cymbal", NULL, 0, 0.3f, 0}, {"Glass", NULL, 0, -0.3f, 0},
        {"Metal Pipe", NULL, -5, 0, 0}, {"Thumb Piano", NULL, 0, 0, 0}, {"Sleigh Bells", NULL, 0, 0.3f, 0}, {"Rain Stick", NULL, 0, 0, 0}}},
};
// *INDENT-ON*

int rs_kit_count(void) {
    return (int)(sizeof(kKit) / sizeof(kKit[0]));
}

const tRsKit * rs_kit(int index) {
    return &kKit[((index < 0) || (index >= rs_kit_count())) ? 0 : index];
}
