// Notes: Docs/code-notes/osParams.md - "// notes §k" refers there.
#ifndef __OS_PARAMS_H__
#define __OS_PARAMS_H__

#include "synthlibPlugin.h"
#include "synthlibPanelUi.h"
#include "samplerEnvelope.h"
#include "osBody.h"
#include "osDrum.h"
#include "osPerc.h"
#include "osMaster.h"

// notes §9: four layers, each with every parameter below; layer n's ids are n x OS_LAYER_STRIDE + the id here, so
// layer 1's are the ids a one-layer project saved
#define OS_LAYERS          (4)
#define OS_LAYER_STRIDE    (256)

// APPENDED TO, NEVER INSERTED INTO: the ids are what host projects save
enum {
    kOsParamVolume = 0,
    kOsParamPan,
    kOsParamTune,
    kOsParamFine,
    kOsParamVelocity,
    kOsParamKeyTrack,
    kOsParamRootKey,
    kOsParamMode,
    kOsParamVoices,
    kOsParamEnvMode,
    kOsParamAttack,
    kOsParamHold,
    kOsParamDecay,
    kOsParamSustain,
    kOsParamRelease,
    kOsParamAttackCurve,
    kOsParamDecayCurve,
    kOsParamReleaseCurve,
    kOsParamStart,
    kOsParamSnap,
    kOsParamReverse,
    kOsParamStretch,
    kOsParamSync,
    kOsParamBaseTempo,
    kOsParamProtect,
    kOsParamEnd,
    kOsParamDelay,
    kOsParamProtectSnap,
    kOsParamLowKey,
    kOsParamHighKey,
    kOsParamMute,
    kOsParamFilter,
    kOsParamLowCut,
    kOsParamHighCut,
    kOsParamSlope,
    kOsParamSaturate,
    kOsParamSatMode,
    kOsParamSatGain,
    kOsParamSatOutput,
    kOsParamSatWarmth,
    kOsParamSatHf,
    kOsParamNormalise,   // samplerSample notes §7: a share of the gain to full scale
    kOsParamSource,      // notes §12, §19: Sample, Perc, Drum or Body
    kOsParamBodyStart,   // osBody notes: the body's own controls
    kOsParamBodyEnd,
    kOsParamBodySweep,
    kOsParamBodyCurve,
    kOsParamBodyShape,
    kOsParamBodyChirp,
    kOsParamBodyDeep,
    kOsParamBodyAttack,
    kOsParamBodyHold,
    kOsParamBodyDecay,
    kOsParamBodyPhase,
    kOsParamBodyDrive,
    kOsParamBodyDriveMode,
    kOsParamBodyLowCut,
    kOsParamBodyFadeTime,
    kOsParamBodyFadeWidth,
    kOsParamBodyFadeCut,
    kOsParamBodyLevel,
    kOsParamDrumModel,   // notes §17: a Drum layer's controls, appended so saves keep their ids
    kOsParamDrumTune,
    kOsParamDrumTone,
    kOsParamDrumDecay,
    kOsParamDrumAccent,
    kOsParamDrumLevel,
    kOsParamDrumSweep,       // osDrum notes §6
    kOsParamDrumSweepTime,
    kOsParamPercMix,         // notes §19: a Perc layer's controls (osPerc notes)
    kOsParamPercFreq,
    kOsParamPercPartials,
    kOsParamPercStretch,
    kOsParamPercBright,
    kOsParamPercSweep,
    kOsParamPercSweepTime,
    kOsParamPercToneDecay,
    kOsParamPercDamping,
    kOsParamPercLow,
    kOsParamPercHigh,
    kOsParamPercRing,
    kOsParamPercDarken,
    kOsParamPercAttack,
    kOsParamPercDecay,
    kOsParamPercTail,
    kOsParamPercTailTime,
    kOsParamPercBursts,
    kOsParamPercBurstTime,
    kOsParamPercSeed,
    kOsParamPercLevel,
    kOsParamDrumGain,        // osDrum notes §8: 808Alike's Gain, then its bass drum's parts in tOsKickPart's order
    kOsParamDrumC41,
    kOsParamDrumC42,
    kOsParamDrumR167,
    kOsParamDrumR166,
    kOsParamDrum909Tune,     // osDrum notes §9: the 909 kick's own; Accent, Decay, Level and Gain serve both
    kOsParamDrumAttack,
    kOsParamDrumC14,
    kOsParamDrumR59,
    kOsParamDrumC9,
    kOsParamDrumC8,
    kOsParamLowCutVelocity,  // notes §20: how far velocity moves each cutoff
    kOsParamHighCutVelocity,
    kOsParamMaterial,        // notes §5: what kind of sound is stretched
    kOsParamCount
};

// notes §13: the Global tab - the instance's, after every layer; ids inside layer 1's stride, above its parameters
#define OS_GLOBAL_BASE    (200)
enum {
    kOsGlobalPunch = 0,
    kOsGlobalClip,
    kOsGlobalShelf,
    kOsGlobalEqGain,
    kOsGlobalEqFreq,
    kOsGlobalLevel,
    kOsGlobalAntiAlias,
    kOsGlobalPrecision,
    kOsGlobalSaturate,          // notes §15: the layer's saturation, on the sum - after the EQ, before Level
    kOsGlobalSatMode,
    kOsGlobalSatGain,
    kOsGlobalSatOutput,
    kOsGlobalSatWarmth,
    kOsGlobalSatHf,
    kOsGlobalCount
};

#define OS_SOURCES    (4)

extern const tSynthLibParam   gOsParams[kOsParamCount];
extern const tSynthLibParam   gOsGlobals[kOsGlobalCount]; // ids from OS_GLOBAL_BASE
extern const tSynthLibSection gOsBodySections[];          // notes §12: a Body layer's page
extern const uint32_t         gOsBodySectionCount;
extern const tSynthLibSection gOsDrum808Sections[];       // notes §17: a Drum layer's, by its model
extern const uint32_t         gOsDrum808SectionCount;
extern const tSynthLibSection gOsDrum909Sections[];
extern const uint32_t         gOsDrum909SectionCount;
extern const tSynthLibSection gOsPercSections[];          // notes §19: a Perc layer's
extern const uint32_t         gOsPercSectionCount;
extern const tSynthLibSection gOsGlobalSections[];        // notes §13
extern const uint32_t         gOsGlobalSectionCount;
extern const tSynthLibSection gOsSections[];              // the panel's layout
extern const uint32_t         gOsSectionCount;

// The text a host and the panel show for a parameter's value
void os_param_text(uint32_t id, double normalized, char * out, size_t len);
double os_volume_gain(double normalized);
double os_start_time(double normalized);                                         // notes §5: seconds into the sample
double os_stretch_multiple(double normalized);                                   // notes §6: x0.25 to x4
double os_base_tempo(double normalized);                                         // BPM
double os_protect_time(double normalized);                                       // seconds of the original; Start's law
double os_end_fraction(double normalized);                                       // notes §7: of the length as played, 0..1
double os_delay_time(double normalized);
double os_cut_hz(double normalized);                                             // notes §11: 20 Hz to 20 kHz
double os_hf_hz(double normalized);                                              // 1 to 20 kHz
double os_param_db(uint32_t id, double normalized);                              // Gain, Output, Warmth                               // notes §8: seconds a note waits; Start's law
void os_time_text(double seconds, char * out, size_t len);
bool os_hold_is_infinite(double normalized);                                     // the Hold dial's top position
bool os_is_gate(const double values[kOsParamCount]);                             // Mode is Gate: a note off releases
bool os_param_active(uint32_t id, const double values[kOsParamCount]);           // notes §4: false is drawn greyed
tSamplerEnvShape os_env_shape(const double values[kOsParamCount]);               // normalized values in
bool os_is_body(const double values[kOsParamCount]);                             // notes §12: Source is Body
bool os_is_drum(const double values[kOsParamCount]);                             // notes §17: Source is Drum
bool os_is_made(const double values[kOsParamCount]);                             // any but Sample: a sample made, not loaded
bool os_is_perc(const double values[kOsParamCount]);                             // notes §19: Source is Perc
void os_perc_settings(const double values[kOsParamCount], tOsPerc * perc);
bool os_perc_same(const double a[kOsParamCount], const double b[kOsParamCount]);
double os_cut_velocity_hz(uint32_t cut, const double values[kOsParamCount], double velocity); // notes §20: Low Cut or High Cut for a note's velocity, 0..1
double os_perc_level(double normalized);                                                      // linear
#define OS_DRUM_BOARD    (kOsParamCount)                                         // + a kick's first part: the panel's BOARD button, no parameter
double os_kick_part(double normalized);                                          // osDrum notes §8: its multiple of the board's value
bool os_drum_is_909(const double values[kOsParamCount]);
void os_drum_settings(const double values[kOsParamCount], tOsDrum * drum);
bool os_drum_same(const double a[kOsParamCount], const double b[kOsParamCount]);
double os_drum_level(double normalized);                                         // linear
extern const char *const gOsSources[OS_SOURCES];                                 // by Source's step
void os_body_settings(const double values[kOsParamCount], tOsBody * body);       // notes §12: the dials in plain units
bool os_body_same(const double a[kOsParamCount], const double b[kOsParamCount]); // every control the body is made from
double os_body_level(double normalized);                                         // linear
double os_param_plain(uint32_t id, double normalized);                           // notes §14: a continuous dial's value in its unit
double os_param_normalized(uint32_t id, double plain);                           // and back - what a converter writes
void os_global_text(uint32_t index, double normalized, char * out, size_t len);
void os_master_settings(const double global[kOsGlobalCount], tOsMaster * master);
uint32_t os_global_layer_id(uint32_t index);                                // notes §15: the layer control a Global one mirrors, or kOsParamCount
bool os_global_active(uint32_t index, const double global[kOsGlobalCount]); // lit on the panel
double os_global_plain(uint32_t index, double normalized);
double os_global_normalized(uint32_t index, double plain);

#endif // __OS_PARAMS_H__
