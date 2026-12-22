/*
 * Sn2Alike - Singles: reading them out of .syx and .mid files, and writing one back.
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
// Notes: Docs/code-notes/sn2Patch.md - "// notes §k" refers there.

#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "sn2Patch.h"
#include "presetBanks.h"

#include <sys/stat.h>

#define SOUNDS_FOLDER       "Library/Mobile Documents/com~apple~CloudDocs/Patches/Supernova2"    // under $HOME
#define PRESETS_FOLDER      "Library/Application Support/Sn2Alike"                               // beside prefs.txt
#if defined (__linux__) && !defined (SYNTHLIB_NO_EDITOR)   // a Linux desktop, not the MPC: beside prefs.txt there
#undef PRESETS_FOLDER
#define PRESETS_FOLDER    ".config/Sn2Alike"
#endif
#define PRESETS_FILE        "Presets.syx"

// notes §1: where things sit in the two messages
#define MAIN_LENGTH         (297)
#define EXT_LENGTH          (99)
#define EXT                 (MAIN_LENGTH)
#define DEVICE_AT           (6)
#define COMMAND_AT          (7)
#define BANK_AT             (8)
#define PROGRAM_AT          (9)
#define FIELDS_AT           (10)
#define NAME_AT             (FIELDS_AT)
#define MAIN(field)     (FIELDS_AT + (field))
#define EXTRA(field)    (EXT + FIELDS_AT + (field))
#define FADE_AT             EXTRA(3)

#define MAIN_DUMP           (0x02)
#define EXT_DUMP            (0x1F)
#define DEVICE              (0x01)
#define OSC_SQUARE          (0)
#define OSC_SAW             (1)
#define OSC_IN_1            (2)
#define OSC_IN_2            (3)
#define OSC_DOUBLE_SAW      (4)

#define MAX_FILE_BYTES      (16 * 1024 * 1024)
#define MAX_FOLDER_FILES    (4096)

static const uint8_t kHeader[6] = {0xF0, 0x00, 0x20, 0x29, 0x01, 0x24};

// notes §3: the bits of a byte a parameter takes; the rest of the byte is kept when it is written back
static const struct {
    uint32_t paramId;
    uint16_t at;
    uint8_t  mask;
    int8_t   stored;  // notes §7: the byte's value at parameter value 0
}                    kCarried[] = {
    {kSn2ParamCutoff,             MAIN(211), 0x7F,   0},
    {kSn2ParamResonance,          MAIN(221), 0x7F,   0},
    {kSn2ParamFilterType,         MAIN(207), 0x7F,   3},
    {kSn2ParamFilterSlope,        MAIN(208), 0x7F,   0},
    {kSn2ParamOscSoften,          MAIN(35),  0x7F,   0},
    {kSn2ParamOscLevel,           MAIN(124), 0x7F,   0},
    {kSn2ParamVolume,             MAIN(236), 0x7F,   0},
    {kSn2ParamOsc2Soften,         MAIN(69),  0x7F,   0},
    {kSn2ParamOsc2Width,          MAIN(75),  0x7F,   0},
    {kSn2ParamOsc2Level,          MAIN(130), 0x7F,   0},
    {kSn2ParamOsc3Soften,         MAIN(103), 0x7F,   0},
    {kSn2ParamOscSync,            MAIN(47),  0x7F,   0},
    {kSn2ParamOsc2Sync,           MAIN(81),  0x7F,   0},
    {kSn2ParamOsc3Sync,           MAIN(115), 0x7F,   0},
    {kSn2ParamOsc1SyncEnv2,       MAIN(49),  0x7F,   0},
    {kSn2ParamOsc2SyncEnv2,       MAIN(83),  0x7F,   0},
    {kSn2ParamOsc3SyncEnv2,       MAIN(117), 0x7F,   0},
    {kSn2ParamOsc1SyncLfo1,       MAIN(51),  0x7F,   0},
    {kSn2ParamOsc2SyncLfo1,       MAIN(85),  0x7F,   0},
    {kSn2ParamOsc3SyncLfo1,       MAIN(119), 0x7F,   0},
    {kSn2ParamOsc1SyncLfo2,       MAIN(52),  0x7F,   0},
    {kSn2ParamOsc2SyncLfo2,       MAIN(86),  0x7F,   0},
    {kSn2ParamOsc3SyncLfo2,       MAIN(120), 0x7F,   0},
    {kSn2ParamOsc1PitchEnv2,      MAIN(29),  0x7F,   0},
    {kSn2ParamOsc2PitchEnv2,      MAIN(63),  0x7F,   0},
    {kSn2ParamOsc3PitchEnv2,      MAIN(97),  0x7F,   0},
    {kSn2ParamOsc1PitchEnv3,      MAIN(30),  0x7F,   0},
    {kSn2ParamOsc2PitchEnv3,      MAIN(64),  0x7F,   0},
    {kSn2ParamOsc3PitchEnv3,      MAIN(98),  0x7F,   0},
    {kSn2ParamOsc1SyncSkew,       MAIN(54),  0x7F,   0},
    {kSn2ParamOsc2SyncSkew,       MAIN(88),  0x7F,   0},
    {kSn2ParamOsc3SyncSkew,       MAIN(122), 0x7F,   0},
    {kSn2ParamOsc1SyncFormant,    MAIN(55),  0x7F,   0},
    {kSn2ParamOsc2SyncFormant,    MAIN(89),  0x7F,   0},
    {kSn2ParamOsc3SyncFormant,    MAIN(123), 0x7F,   0},
    {kSn2ParamOsc1SyncEnv3,       MAIN(50),  0x7F,   0},
    {kSn2ParamOsc2SyncEnv3,       MAIN(84),  0x7F,   0},
    {kSn2ParamOsc3SyncEnv3,       MAIN(118), 0x7F,   0},
    {kSn2ParamOsc1SyncWheel,      MAIN(48),  0x7F,   0},
    {kSn2ParamOsc2SyncWheel,      MAIN(82),  0x7F,   0},
    {kSn2ParamOsc3SyncWheel,      MAIN(116), 0x7F,   0},
    {kSn2ParamOsc1SoftenEnv2,     MAIN(37),  0x7F,   0},
    {kSn2ParamOsc1HardEnv3,       MAIN(38),  0x7F,   0},
    {kSn2ParamOsc1HardLfo1,       MAIN(39),  0x7F,   0},
    {kSn2ParamOsc1HardLfo2,       MAIN(40),  0x7F,   0},
    {kSn2ParamOsc1HardWheel,      MAIN(36),  0x7F,   0},
    {kSn2ParamOsc2SoftenEnv2,     MAIN(71),  0x7F,   0},
    {kSn2ParamOsc2HardEnv3,       MAIN(72),  0x7F,   0},
    {kSn2ParamOsc2HardLfo1,       MAIN(73),  0x7F,   0},
    {kSn2ParamOsc2HardLfo2,       MAIN(74),  0x7F,   0},
    {kSn2ParamOsc2HardWheel,      MAIN(70),  0x7F,   0},
    {kSn2ParamOsc3SoftenEnv2,     MAIN(105), 0x7F,   0},
    {kSn2ParamOsc3HardEnv3,       MAIN(106), 0x7F,   0},
    {kSn2ParamOsc3HardLfo1,       MAIN(107), 0x7F,   0},
    {kSn2ParamOsc3HardLfo2,       MAIN(108), 0x7F,   0},
    {kSn2ParamOsc3HardWheel,      MAIN(104), 0x7F,   0},
    {kSn2ParamResEnv2,            MAIN(224), 0x7F,   0},
    {kSn2ParamResEnv3,            MAIN(225), 0x7F,   0},
    {kSn2ParamResLfo1,            MAIN(226), 0x7F,   0},
    {kSn2ParamResLfo2,            MAIN(227), 0x7F,   0},
    {kSn2ParamEnv2Delay,          MAIN(193), 0x7F,   0},
    {kSn2ParamEnv3Delay,          MAIN(187), 0x7F,   0},
    {kSn2ParamLfo1Sync,           MAIN(167), 0x7F,   0},
    {kSn2ParamLfo2Sync,           MAIN(177), 0x7F,   0},
    {kSn2ParamOsc1WidthWheel,     MAIN(42),  0x7F,   0},
    {kSn2ParamOsc1WidthEnv2,      MAIN(43),  0x7F,   0},
    {kSn2ParamOsc1WidthEnv3,      MAIN(44),  0x7F,   0},
    {kSn2ParamOsc2WidthWheel,     MAIN(76),  0x7F,   0},
    {kSn2ParamOsc2WidthEnv2,      MAIN(77),  0x7F,   0},
    {kSn2ParamOsc2WidthEnv3,      MAIN(78),  0x7F,   0},
    {kSn2ParamOsc3WidthWheel,     MAIN(110), 0x7F,   0},
    {kSn2ParamOsc3WidthEnv2,      MAIN(111), 0x7F,   0},
    {kSn2ParamOsc3WidthEnv3,      MAIN(112), 0x7F,   0},
    {kSn2ParamArpBank,            MAIN(240), 0x7F,  76}, // sn2Arp notes §1: the values are a list's, from where it starts
    {kSn2ParamArpPattern,         MAIN(241), 0x7F,   0},
    {kSn2ParamArpVelocity,        MAIN(242), 0x7F,  86},
    {kSn2ParamArpFill,            MAIN(244), 0x7F, 122},
    {kSn2ParamArpQuantise,        MAIN(245), 0x7F,  81},
    {kSn2ParamArpOctaves,         MAIN(246), 0x07,   1},
    {kSn2ParamArpLatch,           MAIN(247), 0x7F,   0},
    {kSn2ParamArpLatchType,       MAIN(248), 0x7F,  79},
    {kSn2ParamArpSync,            MAIN(252), 0x7F,   0},
    {kSn2ParamArpGate,            MAIN(253), 0x03,   0},
    {kSn2ParamArpZoneHigh,        EXTRA(10), 0x7F,   0},
    {kSn2ParamArpZoneLow,         EXTRA(11), 0x7F,   0},
    {kSn2ParamArpZoneTune,        EXTRA(12), 0x7F,   0},
    {kSn2ParamAmpKeyTime,         EXTRA(4),  0x7F,   0},
    {kSn2ParamEnv2KeyTime,        EXTRA(5),  0x7F,   0},
    {kSn2ParamEnv3KeyTime,        EXTRA(6),  0x7F,   0},
    {kSn2ParamAmpRepeats,         EXTRA(13), 0x7F,   0},
    {kSn2ParamEnv2Repeats,        EXTRA(14), 0x7F,   0},
    {kSn2ParamEnv3Repeats,        EXTRA(15), 0x7F,   0},
    {kSn2ParamLfo1Soften,         EXTRA(0),  0x7F,   0},
    {kSn2ParamLfo2Soften,         EXTRA(1),  0x7F,   0},
    {kSn2ParamOsc1KeySync,        MAIN(53),  0x7F,   0},
    {kSn2ParamOsc2KeySync,        MAIN(87),  0x7F,   0},
    {kSn2ParamOsc3KeySync,        MAIN(121), 0x7F,   0},
    {kSn2ParamUnisonDetune,       EXTRA(2),  0x7F,   0},
    {kSn2ParamNoiseHardEnv2,      MAIN(203), 0x7F,   0},
    {kSn2ParamNoiseHardEnv3,      MAIN(204), 0x7F,   0},
    {kSn2ParamNoiseHardLfo1,      MAIN(205), 0x7F,   0},
    {kSn2ParamNoiseHardLfo2,      MAIN(206), 0x7F,   0},
    {kSn2ParamNoiseHardWheel,     MAIN(202), 0x7F,   0},
    {kSn2ParamOsc3Width,          MAIN(109), 0x7F,   0},
    {kSn2ParamOsc3Level,          MAIN(136), 0x7F,   0},
    {kSn2ParamOsc1Octave,         MAIN(23),  0x7F,  30},
    {kSn2ParamOsc1Semitone,       MAIN(24),  0x7F,  45},
    {kSn2ParamOsc1Fine,           MAIN(25),  0x7F,   0},
    {kSn2ParamOsc2Octave,         MAIN(57),  0x7F,  35},
    {kSn2ParamOsc2Semitone,       MAIN(58),  0x7F,  70},
    {kSn2ParamOsc2Fine,           MAIN(59),  0x7F,   0},
    {kSn2ParamOsc3Octave,         MAIN(91),  0x7F,  40},
    {kSn2ParamOsc3Semitone,       MAIN(92),  0x7F,  95},
    {kSn2ParamOsc3Fine,           MAIN(93),  0x7F,   0},
    {kSn2ParamFilterTrack,        MAIN(220), 0x7F,   0},
    {kSn2ParamFilterDrive,        MAIN(210), 0x7F,   0},
    {kSn2ParamAmpVelocity,        MAIN(198), 0x7F,   0},
    {kSn2ParamEnv2Attack,         MAIN(188), 0x7F,   0},
    {kSn2ParamEnv2Decay,          MAIN(189), 0x7F,   0},
    {kSn2ParamEnv2Sustain,        MAIN(190), 0x7F,   0},
    {kSn2ParamEnv2Release,        MAIN(191), 0x7F,   0},
    {kSn2ParamEnv2Velocity,       MAIN(192), 0x7F,   0},
    {kSn2ParamEnv2Cutoff,         MAIN(214), 0x7F,   0},
    {kSn2ParamEnv3Attack,         MAIN(182), 0x7F,   0},
    {kSn2ParamEnv3Decay,          MAIN(183), 0x7F,   0},
    {kSn2ParamEnv3Sustain,        MAIN(184), 0x7F,   0},
    {kSn2ParamEnv3Release,        MAIN(185), 0x7F,   0},
    {kSn2ParamEnv3Velocity,       MAIN(186), 0x7F,   0},
    {kSn2ParamEnv3Cutoff,         MAIN(215), 0x7F,   0},
    {kSn2ParamNoiseLevel,         MAIN(154), 0x7F,   0},
    {kSn2ParamNoiseSoften,        MAIN(201), 0x7F,   0},
    {kSn2ParamRing13,             MAIN(142), 0x7F,   0},
    {kSn2ParamRing23,             MAIN(148), 0x7F,   0},
    {kSn2ParamFilterQ,            MAIN(230), 0x7F,   0},
    {kSn2ParamEffectsDry,         MAIN(260), 0x7F,   0},
    {kSn2ParamChorusSend,         MAIN(270), 0x7F,   0},
    {kSn2ParamChorusSpeed,        MAIN(272), 0x7F,   0},
    {kSn2ParamChorusDepth,        MAIN(273), 0x7F,   0},
    {kSn2ParamChorusFeedback,     MAIN(274), 0x7F,   0},
    {kSn2ParamDelaySend,          MAIN(276), 0x7F,   0},
    {kSn2ParamDelayTime,          MAIN(278), 0x7F,   0},
    {kSn2ParamDelayFeedback,      MAIN(279), 0x7F,   0},
    {kSn2ParamDelayDamp,          MAIN(280), 0x7F,   0},
    {kSn2ParamDelayRatio,         MAIN(281), 0x7F,  96},
    {kSn2ParamDelayWidth,         MAIN(282), 0x7F,   0},
    {kSn2ParamDelaySync,          MAIN(283), 0x7F,   0},
    {kSn2ParamGlideTime,          MAIN(231), 0x7F,   0},
    {kSn2ParamGlideType,          MAIN(232), 0x7F,  42},
    {kSn2ParamGlideStyle,         MAIN(233), 0x7F, 120},
    {kSn2ParamGlideCurve,         MAIN(234), 0x7F, 122},
    {kSn2ParamReverbSend,         MAIN(265), 0x7F,   0},
    {kSn2ParamReverbDecay,        MAIN(267), 0x7F,   0},
    {kSn2ParamReverbDamp,         MAIN(268), 0x7F,   0},
    {kSn2ParamOscTrigger,         MAIN(237), 0x01,   0},
    {kSn2ParamDistLevel,          MAIN(254), 0x7F,   0},
    {kSn2ParamEffectsOrder,       MAIN(284), 0x1F,   0},
    {kSn2ParamEffectsMorph,       MAIN(285), 0x7F,   0},
    {kSn2ParamDistWheel,          MAIN(255), 0x7F,   0},
    {kSn2ParamCombFrequency,      MAIN(258), 0x7F,   0},
    {kSn2ParamCombBoost,          MAIN(259), 0x7F,   0},
    {kSn2ParamCombSpread,         EXTRA(63), 0x7F,   0},
    {kSn2ParamCombSpeed,          EXTRA(64), 0x7F,   0},
    {kSn2ParamCombDepth,          EXTRA(65), 0x7F,   0},
    {kSn2ParamCombBoostWheel,     EXTRA(61), 0x7F,   0},
    {kSn2ParamCombFrequencyWheel, EXTRA(62), 0x7F,   0},
    {kSn2ParamChorusWheel,        MAIN(271), 0x7F,   0},
    {kSn2ParamChorusDelay,        EXTRA(66), 0x7F,   0},
    {kSn2ParamChorusWave,         EXTRA(67), 0x7F,   0},
    {kSn2ParamChorusWidth,        EXTRA(68), 0x7F,   0},
    {kSn2ParamChorusSpeed2,       EXTRA(69), 0x7F,   0},
    {kSn2ParamChorusInertia,      EXTRA(70), 0x7F,   0},
    {kSn2ParamChorusSync,         EXTRA(73), 0x7F,   0},
    {kSn2ParamDelayWheel,         MAIN(277), 0x7F,   0},
    {kSn2ParamReverbWheel,        MAIN(266), 0x7F,   0},
    {kSn2ParamReverbEarly,        MAIN(269), 0x07,   0},
    {kSn2ParamPanType,            MAIN(264), 0x7F,  55},
    {kSn2ParamPanSync,            EXTRA(72), 0x7F,   0},
    {kSn2ParamDistComp,           EXTRA(59), 0x7F,   0},
    {kSn2ParamDistOutput,         EXTRA(58), 0x7F,   0},
    {kSn2ParamEqBass,             MAIN(256), 0x7F,   0},
    {kSn2ParamEqTreble,           MAIN(257), 0x7F,   0},
    {kSn2ParamPulseWidth,         MAIN(41),  0x7F,   0},
    {kSn2ParamAmpAttack,          MAIN(194), 0x7F,   0},
    {kSn2ParamAmpDecay,           MAIN(195), 0x7F,   0},
    {kSn2ParamAmpSustain,         MAIN(196), 0x7F,   0},
    {kSn2ParamAmpRelease,         MAIN(197), 0x7F,   0},
    {kSn2ParamFilterWidth,        EXTRA(7),  0x7F,   0}, // sn2Filter notes §7
    {kSn2ParamAmpSustainTime,     EXTRA(16), 0x7F,   0},
    {kSn2ParamEnv2SustainTime,    EXTRA(17), 0x7F,   0},
    {kSn2ParamEnv3SustainTime,    EXTRA(18), 0x7F,   0},
    {kSn2ParamAmpSustainRate,     EXTRA(19), 0x7F,   0},
    {kSn2ParamEnv2SustainRate,    EXTRA(20), 0x7F,   0},
    {kSn2ParamEnv3SustainRate,    EXTRA(21), 0x7F,   0},
    {kSn2ParamOsc1BendRange,      MAIN(26),  0x7F,  52},
    {kSn2ParamOsc2BendRange,      MAIN(60),  0x7F,  52},
    {kSn2ParamOsc3BendRange,      MAIN(94),  0x7F,  52},
    {kSn2ParamOsc1WheelPitch,     MAIN(28),  0x7F,   0},
    {kSn2ParamOsc2WheelPitch,     MAIN(62),  0x7F,   0},
    {kSn2ParamOsc3WheelPitch,     MAIN(96),  0x7F,   0},
    {kSn2ParamOsc1WheelLevel,     MAIN(125), 0x7F,   0},
    {kSn2ParamRing13WheelLevel,   MAIN(143), 0x7F,   0},
    {kSn2ParamRing23WheelLevel,   MAIN(149), 0x7F,   0},
    {kSn2ParamNoiseWheelLevel,    MAIN(155), 0x7F,   0},
    {kSn2ParamOsc1Env2Level,      MAIN(126), 0x7F,   0},
    {kSn2ParamOsc2Env2Level,      MAIN(132), 0x7F,   0},
    {kSn2ParamOsc3Env2Level,      MAIN(138), 0x7F,   0},
    {kSn2ParamRing13Env2Level,    MAIN(144), 0x7F,   0},
    {kSn2ParamRing23Env2Level,    MAIN(150), 0x7F,   0},
    {kSn2ParamNoiseEnv2Level,     MAIN(156), 0x7F,   0},
    {kSn2ParamOsc1Env3Level,      MAIN(127), 0x7F,   0},
    {kSn2ParamOsc2Env3Level,      MAIN(133), 0x7F,   0},
    {kSn2ParamOsc3Env3Level,      MAIN(139), 0x7F,   0},
    {kSn2ParamRing13Env3Level,    MAIN(145), 0x7F,   0},
    {kSn2ParamRing23Env3Level,    MAIN(151), 0x7F,   0},
    {kSn2ParamNoiseEnv3Level,     MAIN(157), 0x7F,   0},
    {kSn2ParamOsc1Lfo1Level,      MAIN(128), 0x7F,   0},
    {kSn2ParamOsc2Lfo1Level,      MAIN(134), 0x7F,   0},
    {kSn2ParamOsc3Lfo1Level,      MAIN(140), 0x7F,   0},
    {kSn2ParamRing13Lfo1Level,    MAIN(146), 0x7F,   0},
    {kSn2ParamRing23Lfo1Level,    MAIN(152), 0x7F,   0},
    {kSn2ParamNoiseLfo1Level,     MAIN(158), 0x7F,   0},
    {kSn2ParamOsc1Lfo2Level,      MAIN(129), 0x7F,   0},
    {kSn2ParamOsc2Lfo2Level,      MAIN(135), 0x7F,   0},
    {kSn2ParamOsc3Lfo2Level,      MAIN(141), 0x7F,   0},
    {kSn2ParamRing13Lfo2Level,    MAIN(147), 0x7F,   0},
    {kSn2ParamRing23Lfo2Level,    MAIN(153), 0x7F,   0},
    {kSn2ParamNoiseLfo2Level,     MAIN(159), 0x7F,   0},
    {kSn2ParamOsc2WheelLevel,     MAIN(131), 0x7F,   0},
    {kSn2ParamOsc3WheelLevel,     MAIN(137), 0x7F,   0},
    {kSn2ParamWheelCutoff,        MAIN(212), 0x7F,   0},
    {kSn2ParamWheelResonance,     MAIN(222), 0x7F,   0},
    {kSn2ParamPan,                MAIN(261), 0x7F,   0},
    {kSn2ParamPanSpeed,           MAIN(262), 0x7F,   0},
    {kSn2ParamPanDepth,           MAIN(263), 0x7F,   0},
    {kSn2ParamLfo1Shape,          MAIN(161), 0x7F,  16},
    {kSn2ParamLfo1Speed,          MAIN(163), 0x7F,   0},
    {kSn2ParamLfo1Range,          MAIN(180), 0x7F,  28},
    {kSn2ParamLfo1Delay,          MAIN(160), 0x7F,   0},
    {kSn2ParamLfo1Offset,         MAIN(162), 0x7F,   0},
    {kSn2ParamLfo1Trigger,        MAIN(168), 0x7F,  24},
    {kSn2ParamLfo1Cutoff,         MAIN(216), 0x7F,   0},
    {kSn2ParamLfo2Shape,          MAIN(171), 0x7F,  20},
    {kSn2ParamLfo2Speed,          MAIN(173), 0x7F,   0},
    {kSn2ParamLfo2Range,          MAIN(181), 0x7F,  31},
    {kSn2ParamLfo2Delay,          MAIN(170), 0x7F,   0},
    {kSn2ParamLfo2Offset,         MAIN(172), 0x7F,   0},
    {kSn2ParamLfo2Trigger,        MAIN(178), 0x7F,  26},
    {kSn2ParamLfo2Cutoff,         MAIN(217), 0x7F,   0},
    {kSn2ParamOsc1Lfo1Pitch,      MAIN(31),  0x7F,   0},
    {kSn2ParamOsc1Lfo1Width,      MAIN(45),  0x7F,   0},
    {kSn2ParamOsc1Lfo2Pitch,      MAIN(32),  0x7F,   0},
    {kSn2ParamOsc1Lfo2Width,      MAIN(46),  0x7F,   0},
    {kSn2ParamOsc2Lfo1Pitch,      MAIN(65),  0x7F,   0},
    {kSn2ParamOsc2Lfo1Width,      MAIN(79),  0x7F,   0},
    {kSn2ParamOsc2Lfo2Pitch,      MAIN(66),  0x7F,   0},
    {kSn2ParamOsc2Lfo2Width,      MAIN(80),  0x7F,   0},
    {kSn2ParamOsc3Lfo1Pitch,      MAIN(99),  0x7F,   0},
    {kSn2ParamOsc3Lfo1Width,      MAIN(113), 0x7F,   0},
    {kSn2ParamOsc3Lfo2Pitch,      MAIN(100), 0x7F,   0},
    {kSn2ParamOsc3Lfo2Width,      MAIN(114), 0x7F,   0},
    {kSn2ParamOsc1Lfo1Wheel,      MAIN(33),  0x7F,   0},
    {kSn2ParamOsc2Lfo1Wheel,      MAIN(67),  0x7F,   0},
    {kSn2ParamOsc3Lfo1Wheel,      MAIN(101), 0x7F,   0},
    {kSn2ParamOsc1Lfo1Pressure,   MAIN(34),  0x7F,   0},
    {kSn2ParamOsc2Lfo1Pressure,   MAIN(68),  0x7F,   0},
    {kSn2ParamOsc3Lfo1Pressure,   MAIN(102), 0x7F,   0},
    {kSn2ParamLfo1SpeedEnv3,      MAIN(164), 0x7F,   0},
    {kSn2ParamLfo1SpeedWheel,     MAIN(165), 0x7F,   0},
    {kSn2ParamLfo1SpeedPressure,  MAIN(166), 0x7F,   0},
    {kSn2ParamLfo2SpeedEnv3,      MAIN(174), 0x7F,   0},
    {kSn2ParamLfo2SpeedWheel,     MAIN(175), 0x7F,   0},
    {kSn2ParamLfo2SpeedPressure,  MAIN(176), 0x7F,   0},
    {kSn2ParamAmpWheel,           MAIN(199), 0x7F,   0},
    {kSn2ParamAmpPressure,        MAIN(200), 0x7F,   0},
    {kSn2ParamPressureCutoff,     MAIN(213), 0x7F,   0},
    {kSn2ParamPressureResonance,  MAIN(223), 0x7F,   0},
    {kSn2ParamLfo2CutoffWheel,    MAIN(218), 0x7F,   0},
    {kSn2ParamLfo2CutoffPressure, MAIN(219), 0x7F,   0},
    {kSn2ParamLfo2ResWheel,       MAIN(228), 0x7F,   0},
    {kSn2ParamLfo2ResPressure,    MAIN(229), 0x7F,   0},
    {kSn2ParamLfo1DelayTrigger,   MAIN(169), 0x7F, 124},
    {kSn2ParamLfo2DelayTrigger,   MAIN(179), 0x7F, 126},
    {kSn2ParamOscStartPhase,      EXTRA(28), 0x7F,   0},
    {kSn2ParamEnvTrigger,         MAIN(235), 0x7F,  34},
};

static bool is_message(const uint8_t * m, size_t len, size_t want, uint8_t command) {
    return (len == want) && (memcmp(m, kHeader, sizeof(kHeader)) == 0) && (m[COMMAND_AT] == command) && (m[want - 1] == 0xF7);
}

static void fresh_header(uint8_t * m, size_t len, uint8_t command) {
    memcpy(m, kHeader, sizeof(kHeader));
    m[DEVICE_AT]  = DEVICE;
    m[COMMAND_AT] = command;
    m[len - 1]    = 0xF7;
}

// notes §1: a main dump starts a program, and the extension with its address completes it
static int add_if_single(const uint8_t * m, size_t len, uint8_t(*singles)[SN2_SINGLE_LENGTH], int count, int capacity) {
    if ((count < capacity) && is_message(m, len, MAIN_LENGTH, MAIN_DUMP)) {
        uint8_t * out = singles[count++];

        memset(out, 0, SN2_SINGLE_LENGTH);
        memcpy(out, m, MAIN_LENGTH);
        fresh_header(out + EXT, EXT_LENGTH, EXT_DUMP);
        out[EXT + BANK_AT]    = m[BANK_AT];
        out[EXT + PROGRAM_AT] = m[PROGRAM_AT];
    } else if (  (count > 0) && is_message(m, len, EXT_LENGTH, EXT_DUMP)
              && (singles[count - 1][BANK_AT] == m[BANK_AT]) && (singles[count - 1][PROGRAM_AT] == m[PROGRAM_AT])) {
        memcpy(singles[count - 1] + EXT, m, EXT_LENGTH);
    }
    return count;
}

static int from_syx(const uint8_t * d, size_t n, uint8_t(*singles)[SN2_SINGLE_LENGTH], int capacity) {
    int count = 0;

    for (size_t i = 0; i < n; i++) {
        if (d[i] != 0xF0) {
            continue;
        }
        size_t end = i + 1;

        while ((end < n) && (d[end] != 0xF7)) {
            end++;
        }

        if (end >= n) {
            break;
        }
        count = add_if_single(&d[i], end + 1 - i, singles, count, capacity);
        i     = end;
    }

    return count;
}

static bool vlq(const uint8_t * d, size_t n, size_t * i, uint32_t * value) {
    *value = 0;

    for (int k = 0; (k < 4) && (*i < n); k++) {
        uint8_t b = d[(*i)++];

        *value = (*value << 7) | (b & 0x7Fu);

        if ((b & 0x80u) == 0) {
            return true;
        }
    }

    return false;
}

// notes §2: every SysEx event of every track; an F7 event continues the message before it
static int from_mid(const uint8_t * d, size_t n, uint8_t(*singles)[SN2_SINGLE_LENGTH], int capacity) {
    static uint8_t pending[SN2_SINGLE_LENGTH + 1];
    int            count = 0;
    size_t         i     = 14;

    while ((i + 8 <= n) && (count < capacity)) {
        uint32_t length = ((uint32_t)d[i + 4] << 24) | ((uint32_t)d[i + 5] << 16) | ((uint32_t)d[i + 6] << 8) | d[i + 7];
        size_t   j      = i + 8;
        size_t   end    = (j + length <= n) ? (j + length) : n;
        size_t   have   = 0;
        bool     open   = false;
        uint8_t  status = 0;

        if (memcmp(&d[i], "MTrk", 4) != 0) {
            i = end;
            continue;
        }

        while (j < end) {
            uint32_t delta, size;

            if (!vlq(d, end, &j, &delta) || (j >= end)) {
                break;
            }
            uint8_t  b = d[j];

            if (b == 0xFF) {
                j += 2;

                if (!vlq(d, end, &j, &size)) {
                    break;
                }
                j += size;
            } else if ((b == 0xF0) || (b == 0xF7)) {
                j++;

                if (!vlq(d, end, &j, &size) || (j + size > end)) {
                    break;
                }

                if (b == 0xF0) {
                    pending[0] = 0xF0;
                    have       = 1;
                    open       = true;
                }

                for (uint32_t k = 0; open && (k < size); k++) {
                    if (have >= sizeof(pending)) {
                        open = false;   // too long for a Single
                    } else {
                        pending[have++] = d[j + k];
                    }
                }

                j += size;

                if (open && (have > 0) && (pending[have - 1] == 0xF7)) {
                    count = add_if_single(pending, have, singles, count, capacity);
                    open  = false;
                }
            } else {
                if ((b & 0x80u) != 0) {
                    status = b;
                    j++;
                }
                j += (((status & 0xF0u) == 0xC0u) || ((status & 0xF0u) == 0xD0u)) ? 1 : 2;
            }
        }
        i = end;
    }
    return count;
}

int sn2_patch_read_file(const char * path, uint8_t(*singles)[SN2_SINGLE_LENGTH], int capacity) {
    FILE *    f = fopen(path, "rb");
    uint8_t * d;
    long      n;
    int       count;

    if (f == NULL) {
        return 0;
    }

    if ((fseek(f, 0, SEEK_END) != 0) || ((n = ftell(f)) <= 0) || (n > MAX_FILE_BYTES) || (fseek(f, 0, SEEK_SET) != 0)) {
        fclose(f);
        return 0;
    }
    d     = (uint8_t *)malloc((size_t)n);

    if ((d == NULL) || (fread(d, 1, (size_t)n, f) != (size_t)n)) {
        free(d);
        fclose(f);
        return 0;
    }
    fclose(f);
    count = ((n >= 14) && (memcmp(d, "MThd", 4) == 0)) ? from_mid(d, (size_t)n, singles, capacity) : from_syx(d, (size_t)n, singles, capacity);
    free(d);
    return count;
}

// notes §8: a shape's type in a program, in the panel's order
static const uint8_t kShapeType[] = {OSC_SAW, OSC_SQUARE, OSC_DOUBLE_SAW, OSC_IN_1, OSC_IN_2};

#define SHAPES    (sizeof(kShapeType) / sizeof(kShapeType[0]))

static double shape_from_type(int type) {
    for (size_t s = 0; s < SHAPES; s++) {
        if (kShapeType[s] == type) {
            return (double)s / (SHAPES - 1);
        }
    }

    return 0.0;
}

void sn2_patch_from_single(const uint8_t single[SN2_SINGLE_LENGTH], double normalized[kSn2ParamCount]) {
    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gSn2Params[kCarried[k].paramId].stepCount;
        int32_t value = (single[kCarried[k].at] & kCarried[k].mask) - kCarried[k].stored;

        value                           = (value < 0) ? 0 : ((value > steps) ? steps : value);
        normalized[kCarried[k].paramId] = (double)value / steps;
    }

    normalized[kSn2ParamPanEffects]      = ((single[MAIN(275)] >> 4) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamChorusType]      = ((single[EXTRA(57)] > 0) ? fmin(4.0, single[EXTRA(57)] + 2.0) : fmin(2.0, single[MAIN(275)] & 0x03)) / 4.0;
    normalized[kSn2ParamChorusWheelMode] = ((single[EXTRA(56)] >> 1) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamLfo1Fade]        = ((single[FADE_AT] >> 3) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamLfo2Fade]        = ((single[FADE_AT] >> 4) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamFm13]            = ((single[FADE_AT] >> 0) & 1) ? 1.0 : 0.0; // the FM switches share the byte
    normalized[kSn2ParamFm23]            = ((single[FADE_AT] >> 1) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamFmNoise]         = ((single[FADE_AT] >> 2) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamOneShot]         = ((single[MAIN(237)] >> 2) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamOscsBypass]      = ((single[FADE_AT] >> 5) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamPolyMode]        = ((single[MAIN(238)] & 0x03) == 1) ? 1.0 : 0.0;
    normalized[kSn2ParamUnison]          = ((single[MAIN(238)] & 0x20) != 0) ? (fmin(7.0, ((single[MAIN(238)] >> 2) & 7) + 1.0) / 7.0) : 0.0; // sn2Voices notes §24
    normalized[kSn2ParamConstantGate]    = ((single[MAIN(237)] >> 3) & 1) ? 1.0 : 0.0;                                                        // sn2Plugin notes §27
    normalized[kSn2ParamSameVoice]       = ((single[MAIN(237)] >> 1) & 1) ? 1.0 : 0.0;                                                        // sn2Voices notes §21
    normalized[kSn2ParamReverbType]      = (double)((single[MAIN(269)] >> 3) & 0x0F) / 15.0;                                                  // shares its byte with Early Reflections
    normalized[kSn2ParamOscShape]        = shape_from_type(single[MAIN(22)]);
    normalized[kSn2ParamOsc2Shape]       = shape_from_type(single[MAIN(56)] - 10);
    normalized[kSn2ParamOsc3Shape]       = shape_from_type(single[MAIN(90)] - 20);
    normalized[kSn2ParamArpOn]           = (single[MAIN(250)] == 72) ? 1.0 : 0.0; // sn2Arp notes §1: On before Off in its list
    normalized[kSn2ParamArpKeysync]      = (single[MAIN(243)] == 74) ? 1.0 : 0.0;
    normalized[kSn2ParamArpTranspose]    = (single[MAIN(251)] == 92) ? 1.0 : 0.0;
    normalized[kSn2ParamArpConstant]     = ((single[MAIN(209)] >> 5) & 1) ? 1.0 : 0.0;
    normalized[kSn2ParamArpMute]         = (single[MAIN(249)] & 1) ? 1.0 : 0.0;
}

// sn2Plugin notes §24: a controller's value as the byte a Single stores for the parameter
bool sn2_patch_from_controller(uint32_t paramId, int value, double * normalized) {
    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        if (kCarried[k].paramId == paramId) {
            int32_t steps = gSn2Params[paramId].stepCount;
            int32_t v     = (value & kCarried[k].mask) - kCarried[k].stored;

            *normalized = (steps > 0) ? ((double)((v < 0) ? 0 : ((v > steps) ? steps : v)) / steps) : 0.0;
            return true;
        }
    }

    return false;
}

void sn2_patch_name(const uint8_t single[SN2_SINGLE_LENGTH], char name[SN2_SINGLE_NAME_LENGTH + 1]) {
    int n = SN2_SINGLE_NAME_LENGTH;

    for (int i = 0; i < SN2_SINGLE_NAME_LENGTH; i++) {
        uint8_t c = single[NAME_AT + i];

        name[i] = ((c >= 32) && (c < 127)) ? (char)c : ' ';
    }

    while ((n > 0) && (name[n - 1] == ' ')) {
        n--;
    }
    name[n] = '\0';
}

// notes §9: where a byte with no control of its own does nothing, for a sound that came from no program
static const struct {
    uint16_t at;
    uint8_t  value;
} kNeutral[] = {
    {MAIN(27),  127}, {MAIN(61),  127}, {MAIN(95),  127}, {MAIN(33),   64}, {MAIN(34),   64}, {MAIN(67),   64},
    {MAIN(68),   64}, {MAIN(101),  64}, {MAIN(102),  64}, {MAIN(164),  64}, {MAIN(165),  64}, {MAIN(166),  64},
    {MAIN(174),  64}, {MAIN(175),  64}, {MAIN(176),  64}, {MAIN(199),  64}, {MAIN(200),  64},
    {MAIN(209),  64}, {MAIN(213),  64}, {MAIN(218),  64},
    {MAIN(219),  64}, {MAIN(223),  64}, {MAIN(228),  64}, {MAIN(229),  64}, {MAIN(255),  64}, {MAIN(258),  64},
    {MAIN(259),  64}, {MAIN(266),  64}, {MAIN(271),  64}, {MAIN(277),  64}, {MAIN(169), 124}, {MAIN(179), 126},
    {MAIN(240),  76}, {MAIN(242),  89}, {MAIN(243),  75}, {MAIN(244), 127}, {MAIN(245),  85}, {MAIN(246),   1},
    {MAIN(248),  79}, {MAIN(249),   4}, {MAIN(250),  73}, {MAIN(251),  93}, {MAIN(252),   4}, {MAIN(253),   2},
    {MAIN(264),  55}, {EXTRA(9),   64}, {EXTRA(10),  60}, {EXTRA(11),  36}, {EXTRA(12),  76}, {EXTRA(22),  64},
    {EXTRA(23),  64}, {EXTRA(24),  64}, {EXTRA(25),  60}, {EXTRA(26),  60}, {EXTRA(27),  60}, {EXTRA(29),  60},
    {EXTRA(30),  64}, {EXTRA(60),  64}, {EXTRA(61),  64}, {EXTRA(62),  64}, {EXTRA(63),  64}, {EXTRA(64),  30},
    {EXTRA(65),  64}, {EXTRA(67),  88}, {EXTRA(68), 127}, {EXTRA(69),  60}, {EXTRA(70),  64},
};

void sn2_patch_to_single(const double normalized[kSn2ParamCount], const uint8_t * base, const char * name, uint8_t out[SN2_SINGLE_LENGTH]) {
    size_t len                                 = (name != NULL) ? strlen(name) : 0;
    double was[kSn2ParamCount];
    char   wasName[SN2_SINGLE_NAME_LENGTH + 1] = "";

    if (base != NULL) {
        sn2_patch_from_single(base, was);
        sn2_patch_name(base, wasName);
    }

    if (base != NULL) {
        memcpy(out, base, SN2_SINGLE_LENGTH);
    } else {
        memset(out, 0, SN2_SINGLE_LENGTH);

        for (size_t i = 0; i < sizeof(kNeutral) / sizeof(kNeutral[0]); i++) {
            out[kNeutral[i].at] = kNeutral[i].value;
        }
    }
    fresh_header(out, MAIN_LENGTH, MAIN_DUMP);
    fresh_header(out + EXT, EXT_LENGTH, EXT_DUMP);

    for (size_t k = 0; k < sizeof(kCarried) / sizeof(kCarried[0]); k++) {
        int32_t steps = gSn2Params[kCarried[k].paramId].stepCount;
        long    value = lround(fmin(1.0, fmax(0.0, normalized[kCarried[k].paramId])) * steps);

        // notes §4: a byte is kept as it came unless its parameter changed - it may hold more than the panel shows
        if ((base != NULL) && (value == lround(was[kCarried[k].paramId] * steps))) {
            continue;
        }
        out[kCarried[k].at] = (uint8_t)((out[kCarried[k].at] & ~kCarried[k].mask) | ((uint8_t)(value + kCarried[k].stored) & kCarried[k].mask));
    }

    long reverbType = lround(fmin(1.0, fmax(0.0, normalized[kSn2ParamReverbType])) * 15.0);

    if ((base == NULL) || (reverbType != lround(was[kSn2ParamReverbType] * 15.0))) {
        out[MAIN(269)] = (uint8_t)((out[MAIN(269)] & 0x07) | ((uint8_t)reverbType << 3));
    }
    out[MAIN(275)] = (uint8_t)((out[MAIN(275)] & ~0x10) | ((normalized[kSn2ParamPanEffects] > 0.5) ? 0x10 : 0));
    long chorusType = lround(fmin(1.0, fmax(0.0, normalized[kSn2ParamChorusType])) * 4.0);

    if ((base == NULL) || (chorusType != lround(was[kSn2ParamChorusType] * 4.0))) {   // the last two are the extra dump's
        out[EXTRA(57)] = (uint8_t)((chorusType > 2) ? (chorusType - 2) : 0);
        out[MAIN(275)] = (uint8_t)((out[MAIN(275)] & ~0x03) | ((chorusType > 2) ? 1 : chorusType));
    }
    out[EXTRA(56)] = (uint8_t)((out[EXTRA(56)] & ~0x02) | ((normalized[kSn2ParamChorusWheelMode] > 0.5) ? 0x02 : 0));
    out[MAIN(237)] = (uint8_t)((out[MAIN(237)] & ~0x0E) | ((normalized[kSn2ParamConstantGate] > 0.5) ? 0x08 : 0) | ((normalized[kSn2ParamOneShot] > 0.5) ? 0x04 : 0) | ((normalized[kSn2ParamSameVoice] > 0.5) ? 0x02 : 0));
    out[FADE_AT]   = (uint8_t)((out[FADE_AT] & ~0x3F) | ((normalized[kSn2ParamOscsBypass] > 0.5) ? 0x20 : 0) | ((normalized[kSn2ParamLfo1Fade] > 0.5) ? 0x08 : 0) | ((normalized[kSn2ParamLfo2Fade] > 0.5) ? 0x10 : 0)
                               | ((normalized[kSn2ParamFm13] > 0.5) ? 0x01 : 0) | ((normalized[kSn2ParamFm23] > 0.5) ? 0x02 : 0) | ((normalized[kSn2ParamFmNoise] > 0.5) ? 0x04 : 0));

    if ((base == NULL) || ((normalized[kSn2ParamPolyMode] > 0.5) != (was[kSn2ParamPolyMode] > 0.5))) {
        out[MAIN(238)] = (uint8_t)(((base != NULL) ? (out[MAIN(238)] & 0x7C) : 0x40) | ((normalized[kSn2ParamPolyMode] > 0.5) ? 1 : 2));
    }

    for (int o = 0; o < 3; o++) {   // notes §8: the shape, unless the program's own type plays as it
        static const uint32_t kShape[3] = {kSn2ParamOscShape, kSn2ParamOsc2Shape, kSn2ParamOsc3Shape};
        long                  shape     = lround(fmin(1.0, fmax(0.0, normalized[kShape[o]])) * (SHAPES - 1));

        if ((base == NULL) || (shape != lround(was[kShape[o]] * (SHAPES - 1)))) {
            out[MAIN(22 + (34 * o))] = (uint8_t)(kShapeType[shape] + (10 * o));
        }
    }

    long unison = lround(normalized[kSn2ParamUnison] * 7.0);

    if ((base == NULL) || (unison != lround(was[kSn2ParamUnison] * 7.0))) {
        out[MAIN(238)] = (uint8_t)((out[MAIN(238)] & 0x43) | ((unison > 0) ? (0x20 | ((unison - 1) << 2)) : (out[MAIN(238)] & 0x1C)));
    }

    if ((base == NULL) || ((normalized[kSn2ParamArpOn] > 0.5) != (was[kSn2ParamArpOn] > 0.5))) {
        out[MAIN(250)] = (normalized[kSn2ParamArpOn] > 0.5) ? 72 : 73;
    }

    if ((base == NULL) || ((normalized[kSn2ParamArpKeysync] > 0.5) != (was[kSn2ParamArpKeysync] > 0.5))) {
        out[MAIN(243)] = (normalized[kSn2ParamArpKeysync] > 0.5) ? 74 : 75;
    }

    if ((base == NULL) || ((normalized[kSn2ParamArpTranspose] > 0.5) != (was[kSn2ParamArpTranspose] > 0.5))) {
        out[MAIN(251)] = (normalized[kSn2ParamArpTranspose] > 0.5) ? 92 : 93;
    }
    out[MAIN(209)] = (uint8_t)((out[MAIN(209)] & ~0x20) | ((normalized[kSn2ParamArpConstant] > 0.5) ? 0x20 : 0));
    out[MAIN(249)] = (uint8_t)((out[MAIN(249)] & ~0x01) | ((normalized[kSn2ParamArpMute] > 0.5) ? 0x01 : 0));

    for (size_t i = 0; (base == NULL || strcmp(wasName, (name != NULL) ? name : "") != 0) && (i < SN2_SINGLE_NAME_LENGTH); i++) {
        char c = (i < len) ? name[i] : ' ';

        out[NAME_AT + i] = ((c >= 32) && (c < 127)) ? (uint8_t)c : ' ';
    }

    sn2_patch_address(out, 0);
}

void sn2_patch_address(uint8_t single[SN2_SINGLE_LENGTH], int number) {
    uint8_t bank    = (number > 0) ? (uint8_t)((number - 1) / SN2_BANK_SIZE) : 0;
    uint8_t program = (number > 0) ? (uint8_t)((number - 1) % SN2_BANK_SIZE) : 0;

    single[BANK_AT]          = bank;
    single[PROGRAM_AT]       = program;
    single[EXT + BANK_AT]    = bank;
    single[EXT + PROGRAM_AT] = program;
}

void sn2_patch_init_single(uint8_t out[SN2_SINGLE_LENGTH]) {
    double values[kSn2ParamCount];

    for (uint32_t id = 0; id < kSn2ParamCount; id++) {
        values[id] = gSn2Params[id].defaultNormalized;
    }

    sn2_patch_to_single(values, NULL, "Init", out);
}

bool sn2_patch_save_file(const char * path, const uint8_t single[SN2_SINGLE_LENGTH]) {
    FILE * f = fopen(path, "wb");
    bool   ok;

    if (f == NULL) {
        return false;
    }
    ok = fwrite(single, 1, SN2_SINGLE_LENGTH, f) == SN2_SINGLE_LENGTH;
    return (fclose(f) == 0) && ok;
}

const char * sn2_patch_sounds_folder(void) {
    static char folder[1024];

    snprintf(folder, sizeof(folder), "%s/%s", getenv("HOME") ? getenv("HOME") : "", SOUNDS_FOLDER);
    return folder;
}

static bool patch_file_name(const char * name) {
    size_t n = strlen(name);

    return (name[0] != '.') && (n > 4) && ((strcasecmp(name + n - 4, ".syx") == 0) || (strcasecmp(name + n - 4, ".mid") == 0));
}

static int by_name(const void * a, const void * b) {
    return strcasecmp(*(const char *const *)a, *(const char *const *)b);
}

// ---- the presets - notes §5 ---------------------------------------------------------------------------------


#if defined (__linux__) && defined (SYNTHLIB_NO_EDITOR)
#include "synthlibPluginFiles.h"

// on the MPC: the user's AllAlike Presets/Sn2Alike.syx at the top of the drive, else Content/ in the plug-in's own folder
// (the library is <drive>/VST2 Plugins/<folder>/VST/) - SynthLib's synthlibPluginFiles notes
const char * sn2_presets_path(void) {
    static char path[1024];
    char        dir[1024];

    if (synthlib_plugin_user_bank((const void *)sn2_presets_path, 4, "AllAlike Presets", "Sn2Alike", path, sizeof(path))) {
        return path;
    }

    if (!synthlib_plugin_library_dir((const void *)sn2_presets_path, 2, dir, sizeof(dir))) {
        return "";
    }
    snprintf(path, sizeof(path), "%s/Content/%s", dir, PRESETS_FILE);
    return path;
}
#else

const char * sn2_presets_path(void) {
    static char path[1024];

    snprintf(path, sizeof(path), "%s/%s/%s", getenv("HOME") ? getenv("HOME") : "", PRESETS_FOLDER, PRESETS_FILE);
    return path;
}
#endif

// slots past what was found are Init, and each is addressed to its own place
static void fill_and_address(uint8_t singles[SN2_PRESETS][SN2_SINGLE_LENGTH], int found) {
    for (int i = 0; i < SN2_PRESETS; i++) {
        if (i >= found) {
            sn2_patch_init_single(singles[i]);
        }
        sn2_patch_address(singles[i], i + 1);
    }
}

// notes §6: in file order from A000; what is left over is Init
int sn2_presets_read_file(const char * path, uint8_t singles[SN2_PRESETS][SN2_SINGLE_LENGTH]) {
    int count = sn2_patch_read_file(path, singles, SN2_PRESETS);

    fill_and_address(singles, count);
    return count;
}

// notes §6: every .syx and .mid in the folder, in name order, one after the other
int sn2_presets_read_folder(const char * folder, uint8_t singles[SN2_PRESETS][SN2_SINGLE_LENGTH]) {
    const char *    names[MAX_FOLDER_FILES];
    int             files = 0, count = 0;
    DIR *           dir = opendir(folder);
    struct dirent * e;
    char            path[2048];

    if (dir == NULL) {
        return 0;
    }

    while (((e = readdir(dir)) != NULL) && (files < MAX_FOLDER_FILES)) {
        if (patch_file_name(e->d_name)) {
            names[files++] = strdup(e->d_name);
        }
    }
    closedir(dir);
    qsort(names, (size_t)files, sizeof(names[0]), by_name);

    for (int i = 0; i < files; i++) {
        if ((names[i] != NULL) && (count < SN2_PRESETS)) {
            snprintf(path, sizeof(path), "%s/%s", folder, names[i]);
            count += sn2_patch_read_file(path, &singles[count], SN2_PRESETS - count);
        }
        free((void *)names[i]);
    }

    fill_and_address(singles, count);
    return count;
}

// ---- the presets - notes §5: SynthLib's presetBanks holds them -------------------------------------------

static const char * (*gStartFolder)(void);
static void         (*gChanged)(int bank, int to);

static const char * start_folder(void) {
    return (gStartFolder != NULL) ? gStartFolder() : sn2_patch_sounds_folder();
}

static void banks_changed(int bank, int to) {
    if (gChanged != NULL) {
        gChanged(bank, to);
    }
}

static void init_single(uint8_t * out) {
    sn2_patch_init_single(out);
}

static void address_single(uint8_t * single, int number) {
    sn2_patch_address(single, number);
}

static void name_single(const uint8_t * single, char * out) {
    sn2_patch_name(single, out);
}

static int read_singles(const char * path, uint8_t * singles, int capacity) {
    return sn2_patch_read_file(path, (uint8_t(*)[SN2_SINGLE_LENGTH]) singles, capacity);
}

tPresetBanks * sn2_presets(void) {
    static tPresetBanks * pb;

    if (pb == NULL) {
        pb = preset_banks_create(&(tPresetBanksDesc){
            .title         = "Sn2Alike",
            .singleLength  = SN2_SINGLE_LENGTH,
            .nameLength    = SN2_SINGLE_NAME_LENGTH,
            .bankSize      = SN2_BANK_SIZE,
            .minBanks      = SN2_FACTORY_BANKS,
            .maxBanks      = SN2_MAX_BANKS,
            .numberedBanks = false,
            .path          = sn2_presets_path,
            .initSingle    = init_single,
            .address       = address_single,
            .name          = name_single,
            .readFile      = read_singles,
            .startFolder   = start_folder,
            .changed       = banks_changed,
        });
    }
    return pb;
}

void sn2_presets_set_hooks(const char * (*startFolder)(void), void (*changed)(int bank, int to)) {
    gStartFolder = startFolder;
    gChanged     = changed;
}

void sn2_preset_label(int number, char * out, size_t len) {
    char letters[8];

    preset_banks_letters(((number - 1) / SN2_BANK_SIZE) + 1, letters, sizeof(letters));
    snprintf(out, len, "%s%03d", letters, ((number - 1) % SN2_BANK_SIZE));   // the instrument counts from 000
}

int sn2_presets_banks(void) {
    return preset_banks_banks(sn2_presets());
}

int sn2_presets_count(void) {
    return preset_banks_count(sn2_presets());
}

bool sn2_presets_refresh(void) {
    return preset_banks_refresh(sn2_presets());
}

const uint8_t * sn2_presets_single(int number) {
    return preset_banks_single(sn2_presets(), number);
}

const char * sn2_presets_name(int number) {
    return preset_banks_name(sn2_presets(), number);
}

bool sn2_presets_store(int number, const uint8_t single[SN2_SINGLE_LENGTH]) {
    return preset_banks_store(sn2_presets(), number, single);
}

bool sn2_presets_store_all(const uint8_t singles[][SN2_SINGLE_LENGTH], int count) {
    return preset_banks_store_all(sn2_presets(), (const uint8_t *)singles, count);
}

bool sn2_presets_write_file(const char * path) {
    return preset_banks_write_file(sn2_presets(), path);
}
