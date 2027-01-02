/*
 * WavAlike - the presets it comes with.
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
#ifndef WA_FACTORY_H
#define WA_FACTORY_H

#include "synthlibPresets.h"

// *INDENT-OFF*
static const tSlpFactory kWaPrograms[] = {
    {"Init", "A Osc 1 Wave @ 1\nA On @ 1\n"},
    {"Warm Saws", "A Osc 1 Wave @ 1\nA Osc 1 Shape @ 40\nA Osc 2 Wave @ 1\nA Osc 2 Fine Tune @ 73\nA Osc Mix @ 64\nA Filter Freq @ 78\nA Filter Res/Vocal @ 18\nA Filter Env Amt @ 30\nA Filter Decay @ 88\nA Filter Sustain @ 40\nA Amp Attack @ 50\nA Amp Release @ 72\nA Chorus @ 2\nA On @ 1\n"},
    {"Glass Table", "A Osc 1 Wave @ 3\nA Osc 1 Wavetable @ 34\nA Osc 2 Wave @ 5\nA Osc 2 Sampled Wave @ 10\nA Osc Mix @ 50\nA Filter Freq @ 110\nA Amp Sustain @ 0\nA Amp Decay @ 92\nA Amp Release @ 80\nA Chorus @ 1\nReverb @ 1\nReverb Type @ 4\nReverb Dry/Wet @ 45\nA On @ 1\n"},
    {"Round Bass", "A Osc 1 Wave @ 0\nA Osc 1 Shape @ 20\nA Osc 2 Wave @ 2\nA Osc 2 Semi Tones @ 12\nA Osc Mix @ 60\nA Filter Freq @ 48\nA Filter Res/Vocal @ 35\nA Filter Env Amt @ 55\nA Filter Decay @ 62\nA Amp Decay @ 80\nA Amp Sustain @ 90\nA Amp Release @ 20\nA Mono Mode @ 1\nA Glide @ 30\nA Octave Shift @ 1\nA On @ 1\n"},
    {"Sync Lead", "A Output Level @ 120\nA Osc 1 Wave @ 1\nA Osc 1 Sync @ 1\nA Osc 1 Shape @ 35\nA Osc 2 Wave @ 1\nA Osc Mix @ 30\nA Mod Env Dest @ 4\nA Mod Env Amount @ 84\nA Mod Env Dec/Rel @ 75\nA LFO 1 Dest @ 3\nA LFO 1 Amount @ 25\nA LFO 1 Rate @ 38\nA Filter Freq @ 100\nA Mono Mode @ 1\nA Glide @ 40\nA Vibrato @ 4\nDelay @ 1\nDelay Amount @ 35\nA On @ 1\n"},
    {"FM Tines", "A Osc 1 Wave @ 4\nA Osc 1 FM @ 9\nA Osc 1 Shape @ 12\nA Osc 2 Wave @ 4\nA Osc 2 FM @ 1\nA Osc 2 Shape @ 25\nA Osc Mix @ 64\nA Amp Decay @ 95\nA Amp Sustain @ 0\nA Amp Release @ 58\nA Vel Osc 1 Shape @ 172\nA Vel Output Level @ 147\nA Output Level @ 90\nA Chorus @ 1\nA On @ 1\n"},
    {"FM Bell", "A Output Level @ 72\nA Osc 1 Wave @ 4\nA Osc 1 FM @ 25\nA Osc 1 Shape @ 55\nA Osc 2 Wave @ 2\nA Osc Mix @ 30\nA Amp Decay @ 105\nA Amp Sustain @ 0\nA Amp Release @ 100\nReverb @ 1\nReverb Type @ 4\nReverb Dry/Wet @ 60\nA On @ 1\n"},
    {"Organ Table", "A Output Level @ 88\nA Osc 1 Wave @ 3\nA Osc 1 Wavetable @ 3\nA Osc 2 Wave @ 5\nA Osc 2 Sampled Wave @ 21\nA Osc Mix @ 25\nA LFO 1 Rate @ 62\nA LFO 1 Dest @ 1\nA LFO 1 Amount @ 40\nA Chorus @ 3\nA Amp Release @ 12\nTube Amp @ 1\nTube Amp Drive @ 35\nA On @ 1\n"},
    {"Clav Pick", "A Output Level @ 127\nA Osc 1 Wave @ 3\nA Osc 1 Wavetable @ 29\nA Osc 2 Wave @ 5\nA Osc 2 Sampled Wave @ 5\nA Osc Mix @ 64\nA Filter Type @ 2\nA Filter Freq @ 80\nA Filter Env Amt @ 45\nA Filter Decay @ 60\nA Filter Velocity @ 1\nA Filter Slope @ 1\nA Amp Decay @ 82\nA Amp Sustain @ 0\nA Amp Release @ 18\nA On @ 1\n"},
    {"Vowel Choir", "A Output Level @ 78\nA Osc 1 Wave @ 0\nA Osc 1 Shape @ 60\nA Osc 2 Wave @ 1\nA Osc 2 Fine Tune @ 76\nA Osc Mix @ 64\nA Filter Type @ 5\nA Filter Freq @ 64\nA Filter Res/Vocal @ 50\nA LFO 2 Dest @ 1\nA LFO 2 Amount @ 30\nA LFO 2 Rate @ 22\nA Amp Attack @ 60\nA Amp Release @ 80\nA Chorus @ 3\nReverb @ 1\nReverb Type @ 3\nReverb Dry/Wet @ 50\nA On @ 1\n"},
    {"Comb Pluck", "A Output Level @ 127\nA Osc 1 Wave @ 5\nA Osc 1 Misc @ 0\nA Osc 1 Shape @ 60\nA Filter Type @ 3\nA Filter Freq @ 64\nA Filter Res/Vocal @ 112\nA Filter KB Track @ 3\nA Amp Decay @ 70\nA Amp Sustain @ 0\nA Amp Release @ 64\nDelay @ 1\nDelay Stereo @ 1\nDelay Amount @ 30\nA On @ 1\n"},
    {"Bowed", "A Osc 1 Wave @ 1\nA Osc 2 Wave @ 5\nA Osc 2 Sampled Wave @ 18\nA Osc Mix @ 80\nA Filter Freq @ 88\nA Filter Res/Vocal @ 20\nA Amp Attack @ 46\nA Amp Release @ 55\nA Vibrato @ 3\nA Chorus @ 2\nReverb @ 1\nReverb Type @ 1\nReverb Dry/Wet @ 40\nA On @ 1\n"},
    {"Slow Sweep", "A Output Level @ 127\nA Osc 1 Wave @ 3\nA Osc 1 Wavetable @ 20\nA Osc 2 Wave @ 1\nA Osc 2 Fine Tune @ 56\nA Osc Mix @ 50\nA Filter Freq @ 50\nA Filter Res/Vocal @ 60\nA LFO 1 Rate @ 4\nA LFO 1 Amount @ 55\nA Amp Attack @ 75\nA Amp Release @ 92\nA Chorus @ 3\nDelay @ 1\nDelay Amount @ 40\nDelay Stereo @ 1\nA On @ 1\n"},
    {"Two Slots", "A Osc 1 Wave @ 1\nA Osc 1 Shape @ 30\nA Filter Freq @ 70\nA Filter Env Amt @ 25\nA Amp Attack @ 55\nA Amp Release @ 75\nA Chorus @ 2\nB On @ 1\nB Osc 1 Wave @ 4\nB Osc 1 FM @ 2\nB Osc 1 Shape @ 30\nB Amp Decay @ 88\nB Amp Sustain @ 0\nB Amp Release @ 60\nB Octave Shift @ 3\nB Output Level @ 85\nReverb @ 1\nReverb Dry/Wet @ 35\nA On @ 1\n"},
    {"Steam", "A Osc 1 Wave @ 5\nA Osc 1 Misc @ 1\nA Osc 1 Shape @ 90\nA Filter Type @ 4\nA Filter Freq @ 75\nA Filter Res/Vocal @ 70\nA LFO 1 Wave @ 4\nA LFO 1 Rate @ 40\nA LFO 1 Amount @ 50\nA Amp Attack @ 70\nA Amp Release @ 90\nReverb @ 1\nReverb Type @ 4\nReverb Dry/Wet @ 60\nA On @ 1\n"},
};
// *INDENT-ON*

#endif // WA_FACTORY_H
