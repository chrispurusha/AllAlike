// The Prophecy's program parameters - notes §19. Written from the instrument's parameter list; keep in step with it.

static const char *const kModSources[] = {"Off", "EG1", "EG2", "EG3", "EG4", "Pitch EG", "Amp EG", "LFO1", "LFO2", "LFO3", "LFO4", "Portamento", "Note No.", "Velocity", "Pitch Bender", "After Touch", "CC#0", "CC#1", "CC#2", "CC#3", "CC#4", "CC#5", "CC#6", "CC#7", "CC#8", "CC#9", "CC#10", "CC#11", "CC#12", "CC#13", "CC#14", "CC#15", "CC#16", "CC#17", "CC#18", "CC#19", "CC#20", "CC#21", "CC#22", "CC#23", "CC#24", "CC#25", "CC#26", "CC#27", "CC#28", "CC#29", "CC#30", "CC#31", "CC#32", "CC#33", "CC#34", "CC#35", "CC#36", "CC#37", "CC#38", "CC#39", "CC#40", "CC#41", "CC#42", "CC#43", "CC#44", "CC#45", "CC#46", "CC#47", "CC#48", "CC#49", "CC#50", "CC#51", "CC#52", "CC#53", "CC#54", "CC#55", "CC#56", "CC#57", "CC#58", "CC#59", "CC#60", "CC#61", "CC#62", "CC#63", "CC#64", "CC#65", "CC#66", "CC#67", "CC#68", "CC#69", "CC#70", "CC#71", "CC#72", "CC#73", "CC#74", "CC#75", "CC#76", "CC#77", "CC#78", "CC#79", "CC#80", "CC#81", "CC#82", "CC#83", "CC#84", "CC#85", "CC#86", "CC#87", "CC#88", "CC#89", "CC#90", "CC#91", "CC#92", "CC#93", "CC#94", "CC#95"};
static const char *const kLfoWaves[] = {"SIN 0", "SIN 180", "COS 0", "COS 180", "TRI 0", "TRI 90", "TRI 180", "TRI 270", "SAW UP 0", "SAW UP 180", "SAW DN 0", "SAW DN 180", "SQR 0", "SQR 180", "RANDOM 1", "RANDOM 2", "RANDOM 3", "RANDOM 4", "RANDOM 5", "RANDOM 6", "Growl", "Gtr Vibrato", "Step TRI", "Step SAW", "Step TRI4", "Step SAW6", "Exp SAW UP", "Exp SAW DN", "Exp TRI", "Str Vibrato"};
static const char *const kN_ProgramCategory[] = {"HardLeed", "SoftLeed", "SynthBss", "RealBass", "GtrPluck", "Brass", "Reed", "Wind", "Bell", "Keyboard", "Perc", "Motion", "SFX/etc.", "Arpeggio", "UserGrp1", "UserGrp2"};
static const char *const kN_UserCategory[] = {"HardLeed", "SoftLeed", "SynthBss", "RealBass", "GtrPluck", "Brass", "Reed", "Wind", "Bell", "Keyboard", "Perc", "Motion", "SFX/etc.", "Arpeggio", "UserGrp1", "UserGrp2"};
static const char *const kN_OscillatorMode[] = {"SOLO"};
static const char *const kN_Hold[] = {"OFF", "ON"};   // prophVoices notes §42
static const char *const kN_ScaleType[] = {"EQUAL", "PURE MAJ", "PURE MIN", "ARABIC", "PYTHAG", "WERCK", "KIRN", "SLENDRO", "PELOG", "USER 1", "USER 2"};   // prophVoices notes §39
static const char *const kN_KeyPriority[] = {"LAST", "HIGH", "LOW"};   // prophVoices notes §42
static const char *const kN_PitchBenderStep[] = {"OFF", "1/8", "1/4", "1/2", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"};   // prophVoices notes §36
static const char *const kN_TriggerModeRetriggerVelocityControl[] = {"MULTI", "SINGLE", "VELOCITY"};
static const char *const kN_AboveBelow[] = {"ABOVE", "BELOW"};
static const char *const kN_ScaleKey[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
#define kN_LFO1WaveForm kLfoWaves
static const char *const kN_LFO1KeySyncSW[] = {"OFF", "ON"};
static const char *const kN_LFO1Mode[] = {"ON", "OFF", "BOTH"};
#define kN_LFO1FrequencyModSource kModSources
#define kN_LFO1AmplitudeModSource kModSources
#define kN_LFO2WaveForm kLfoWaves
static const char *const kN_LFO2KeySyncSW[] = {"OFF", "ON"};
static const char *const kN_LFO2Mode[] = {"ON", "OFF", "BOTH"};
#define kN_LFO2FrequencyModSource kModSources
#define kN_LFO2AmplitudeModSource kModSources
#define kN_LFO3WaveForm kLfoWaves
static const char *const kN_LFO3KeySyncSW[] = {"OFF", "ON"};
static const char *const kN_LFO3Mode[] = {"ON", "OFF", "BOTH"};
#define kN_LFO3FrequencyModSource kModSources
#define kN_LFO3AmplitudeModSource kModSources
#define kN_LFO4WaveForm kLfoWaves
static const char *const kN_LFO4KeySyncSW[] = {"OFF", "ON"};
static const char *const kN_LFO4Mode[] = {"ON", "OFF", "BOTH"};
#define kN_LFO4FrequencyModSource kModSources
#define kN_LFO4AmplitudeModSource kModSources
static const char *const kN_OSCSet[] = {"SET1 Std+Std", "SET2 Std+Comb", "SET3 Std+VPM", "SET4 Std+Mod", "SET5 Comb+Comb", "SET6 Comb+VPM", "SET7 Comb+Mod", "SET8 VPM+VPM", "SET9 VPM+Mod", "SET10 Brass", "SET11 Reed", "SET12 Pluck"};
static const char *const kN_PortamentoFingeredMode[] = {"NORMAL", "FINGERED"};
static const char *const kN_OSC1PitchModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_OSC1PitchModSrource kModSources
static const char *const kN_OSC2Octave[] = {"32\"", "16\"", "8\"", "4\""};
static const char *const kN_OSC2PitchModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_OSC2PitchModSrource kModSources
static const char *const kN_SubOSCPitchSource[] = {"OSC1", "OSC2"};
static const char *const kN_SubOSCWaveForm[] = {"SIN", "SAW", "SQU", "TRI"};
#define kN_OSC1WaveShapeInputGainModSource kModSources
static const char *const kN_OSC1WaveShapeTableSelect[] = {"CLIP", "RESO"};
#define kN_OSC1WaveShapeModSource kModSources
#define kN_OSC2WaveShapeInputGainModSource kModSources
static const char *const kN_OSC2WaveShapeTableSelect[] = {"CLIP", "RESO"};
#define kN_OSC2WaveShapeModSource kModSources
#define kN_OSC1MixerOutput1LevelModSource kModSources
#define kN_OSC1MixerOutput2LevelModSource kModSources
#define kN_OSC2MixerOutput1LevelModSource kModSources
#define kN_OSC2MixerOutput2LevelModSource kModSources
#define kN_SubOSCMixerOutput1LevelModSource kModSources
#define kN_SubOSCMixerOutput2LevelModSource kModSources
#define kN_NoiseMixerOutput1LevelModSource kModSources
#define kN_NoiseMixerOutput2LevelModSource kModSources
#define kN_FeedbackMixerOutput1LevelModSource kModSources
#define kN_FeedbackMixerOutput2LevelModSource kModSources
static const char *const kN_FilterRouting[] = {"SERI1", "SERI2", "PARA"};
static const char *const kN_Filter1CutoffFrequencyModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
static const char *const kN_Filter1CutoffFrequencyModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_Filter1CutoffFrequencyModSource kModSources
#define kN_Filter1ResonanceModSource kModSources
static const char *const kN_Filter2FilterType[] = {"THRU", "LPF", "HPF", "BPF", "BRF"};
static const char *const kN_Filter2CutoffFrequencyModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
static const char *const kN_Filter2CutoffFrequencyModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_Filter2CutoffFrequencyModSource kModSources
#define kN_Filter2ResonanceModSource kModSources
static const char *const kN_Amp1AmplitudeModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Amp1AmplitudeModSource kModSources
static const char *const kN_Amp2AmplitudeModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Amp2AmplitudeModSource kModSources
#define kN_DistortionEffectBalanceModSource kModSources
#define kN_WahSweepSource kModSources
static const char *const kN_WahSweepDirection[] = {"+", "-"};
#define kN_WahEffectBalanceModSource kModSources
static const char *const kN_DelayReverbSelect[] = {"CHORUS&DELAY", "REVERB"};
static const char *const kN_ChorusFlangerLFOSelect[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_ChorusFlangerDepthModSource kModSources
#define kN_ChorusFlangerEffectBalanceModSource kModSources
#define kN_DelayEffectBalanceModSource kModSources
#define kN_ReverbEffectBalanceModSource kModSources
#define kN_OutputPanpotModSource kModSources
static const char *const kN_Osc2StdOSCWaveSelect[] = {"SAW", "PULSE"};
static const char *const kN_Osc1StdOSCWaveFormModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
static const char *const kN_Osc2StdOSCWaveFormModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_Osc1StdOSCWaveFormModSource kModSources
#define kN_Osc2StdOSCWaveFormModSource kModSources
static const char *const kN_Osc1CombFilterOSCInputWaveForm[] = {"SAW", "SQU", "TRI"};
static const char *const kN_Osc2CombFilterOSCInputWaveForm[] = {"SAW", "SQU", "TRI"};
static const char *const kN_Osc1CombFilterOSCFeedbackModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
static const char *const kN_Osc2CombFilterOSCFeedbackModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Osc1CombFilterOSCFeedbackModSource kModSources
#define kN_Osc2CombFilterOSCFeedbackModSource kModSources
static const char *const kN_Osc1VPMOSCCarrierWave[] = {"SIN", "SAW", "TRI", "SQU"};
static const char *const kN_Osc2VPMOSCCarrierWave[] = {"SIN", "SAW", "TRI", "SQU"};
static const char *const kN_Osc1VPMOSCCarrierLevelModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
static const char *const kN_Osc2VPMOSCCarrierLevelModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Osc1VPMOSCCarrierLevelModSource kModSources
#define kN_Osc2VPMOSCCarrierLevelModSource kModSources
static const char *const kN_Osc1VPMOSCCarrierTableShapeModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
static const char *const kN_Osc2VPMOSCCarrierTableShapeModLFO[] = {"LFO1", "LFO2", "LFO3", "LFO4"};
#define kN_Osc1VPMOSCCarrierTableShapeModSource kModSources
#define kN_Osc2VPMOSCCarrierTableShapeModSource kModSources
#define kN_Osc1VPMOSCModulatorPitchModSource kModSources
#define kN_Osc2VPMOSCModulatorPitchModSource kModSources
static const char *const kN_Osc1VPMOSCModulatorWave[] = {"SIN", "SAW", "TRI", "SQU", "OSC"};
static const char *const kN_Osc2VPMOSCModulatorWave[] = {"SIN", "SAW", "TRI", "SQU", "OSC"};
static const char *const kN_Osc1VPMOSCModulatorLevelModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
static const char *const kN_Osc2VPMOSCModulatorLevelModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Osc1VPMOSCModulatorLevelModSource kModSources
#define kN_Osc2VPMOSCModulatorLevelModSource kModSources
static const char *const kN_Osc2ModOSCModulationType[] = {"RING", "CROSS", "SYNC"};
static const char *const kN_Osc2ModOSCInputSelect[] = {"OSC1", "F.B.", "Noise"};
static const char *const kN_Osc2ModOSCRingCarrierSelect[] = {"SIN", "SAW", "SQU"};
static const char *const kN_Osc2ModOSCCrossCarrierSelect[] = {"SIN", "SAW", "SQU"};
static const char *const kN_Osc2ModOSCCrossModDepthModEG[] = {"EG1", "EG2", "EG3", "EG4", "P.EG", "A.EG"};
#define kN_Osc2ModOSCCrossModDepthModSource kModSources
static const char *const kN_Osc2ModOSCSyncSlaveWaveSelect[] = {"SAW", "TRI"};
static const char *const kN_Osc1BrassOSCSmoothBendingDirection[] = {"UP", "DOWN", "BOTH"};
static const char *const kN_Osc1BrassOSCPressureEG[] = {"Off", "EG1", "EG2", "EG3", "EG4", "P.EG"};
#define kN_Osc1BrassOSCPressureEGIntModSource kModSources
#define kN_Osc1BrassOSCPressureModSource kModSources
#define kN_Osc1BrassOSCLipCharactorModSource kModSources
static const char *const kN_Osc1BrassOSCBellType[] = {"OPEN", "MUTE"};
static const char *const kN_Osc1ReedOSCSmoothBendingDirection[] = {"UP", "DOWN", "BOTH"};
static const char *const kN_Osc1ReedOSCPressureEG[] = {"Off", "EG1", "EG2", "EG3", "EG4", "P.EG"};
#define kN_Osc1ReedOSCPressureEGIntModSource kModSources
#define kN_Osc1ReedOSCPressureModSource kModSources
#define kN_Osc1ReedOSCReedModSource kModSources
static const char *const kN_Osc1PluckOSCAttackNoiseFilterType[] = {"LPF", "HPF", "BPF"};
#define kN_Osc1PluckOSCStringPositionModSource kModSources
#define kN_Osc1PluckOSCStringLossModSource kModSources
static const char *const kN_RibbonXValiableCenterPoint[] = {"OFF", "ON"};
static const char *const kN_PE1Knob1Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE1Knob2Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE1Knob3Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE1Knob4Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE1Knob5Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE2Knob1Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE2Knob2Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE2Knob3Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE2Knob4Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE2Knob5Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE3Knob1Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE3Knob2Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE3Knob3Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE3Knob4Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE3Knob5Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE4Knob1Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE4Knob2Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE4Knob3Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE4Knob4Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE4Knob5Curve[] = {"LINER", "EXP", "LOG"};
static const char *const kN_PE1SW[] = {"OFF", "ON"};
static const char *const kN_PE2SW[] = {"OFF", "ON"};
static const char *const kN_PE3SW[] = {"OFF", "ON"};
static const char *const kN_PE4SW[] = {"OFF", "ON"};
static const char *const kN_PortamentoSW[] = {"OFF", "ON"};

// where each sits in a program (prophPatch notes §9): byte, bit field, its lowest value, and the oscillator model it
// belongs to in which slot (0: every program)
const tProphField gProphFields[] = {
    {kProphPProgramCategory, 16, 0, 4, 0, 0, kProphModelAny},
    {kProphPUserCategory, 16, 4, 4, 0, 0, kProphModelAny},
    {kProphPOscillatorMode, 17, 0, 8, 0, 0, kProphModelAny},
    {kProphPHold, 17, 3, 1, 0, 0, kProphModelAny},
    {kProphPKeyPriority, 17, 4, 2, 0, 0, kProphModelAny},
    {kProphPTriggerModeRetriggerVelocityControl, 17, 6, 2, 0, 0, kProphModelAny},
    {kProphPThresholdVelocity, 18, 0, 7, 1, 0, kProphModelAny},
    {kProphPAboveBelow, 18, 7, 1, 0, 0, kProphModelAny},
    {kProphPScaleKey, 19, 0, 4, 0, 0, kProphModelAny},
    {kProphPScaleType, 19, 4, 4, 0, 0, kProphModelAny},
    {kProphPRandomPitchIntensity, 20, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG1StartLevel, 22, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1AttackTime, 23, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG1AttackLevel, 24, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1DecayTime, 25, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG1BreakPoint, 26, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1SlopeTime, 27, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG1SustainLevel, 28, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1ReleaseTime, 29, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG1ReleaseLevel, 30, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1TimeKBDTRKAttackTime, 31, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1TimeKBDTRKDecayTime, 32, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1TimeKBDTRKSlopeTime, 33, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1TimeKBDTRKReleaseTime, 34, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1VelocityControlLevel, 35, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1VelocityControlAttackTime, 36, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1VelocityControlDecayTime, 37, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1VelocityControlSlopeTime, 38, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG1VelocityControlReleaseTime, 39, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2StartLevel, 40, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2AttackTime, 41, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG2AttackLevel, 42, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2DecayTime, 43, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG2BreakPoint, 44, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2SlopeTime, 45, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG2SustainLevel, 46, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2ReleaseTime, 47, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG2ReleaseLevel, 48, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2TimeKBDTRKAttackTime, 49, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2TimeKBDTRKDecayTime, 50, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2TimeKBDTRKSlopeTime, 51, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2TimeKBDTRKReleaseTime, 52, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2VelocityControlLevel, 53, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2VelocityControlAttackTime, 54, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2VelocityControlDecayTime, 55, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2VelocityControlSlopeTime, 56, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG2VelocityControlReleaseTime, 57, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3StartLevel, 58, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3AttackTime, 59, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG3AttackLevel, 60, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3DecayTime, 61, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG3BreakPoint, 62, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3SlopeTime, 63, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG3SustainLevel, 64, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3ReleaseTime, 65, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG3ReleaseLevel, 66, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3TimeKBDTRKAttackTime, 67, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3TimeKBDTRKDecayTime, 68, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3TimeKBDTRKSlopeTime, 69, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3TimeKBDTRKReleaseTime, 70, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3VelocityControlLevel, 71, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3VelocityControlAttackTime, 72, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3VelocityControlDecayTime, 73, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3VelocityControlSlopeTime, 74, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG3VelocityControlReleaseTime, 75, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4StartLevel, 76, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4AttackTime, 77, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG4AttackLevel, 78, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4DecayTime, 79, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG4BreakPoint, 80, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4SlopeTime, 81, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG4SustainLevel, 82, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4ReleaseTime, 83, 0, 8, 0, 0, kProphModelAny},
    {kProphPEG4ReleaseLevel, 84, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4TimeKBDTRKAttackTime, 85, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4TimeKBDTRKDecayTime, 86, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4TimeKBDTRKSlopeTime, 87, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4TimeKBDTRKReleaseTime, 88, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4VelocityControlLevel, 89, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4VelocityControlAttackTime, 90, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4VelocityControlDecayTime, 91, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4VelocityControlSlopeTime, 92, 0, 8, -99, 0, kProphModelAny},
    {kProphPEG4VelocityControlReleaseTime, 93, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1WaveForm, 94, 0, 5, 0, 0, kProphModelAny},
    {kProphPLFO1KeySyncSW, 94, 7, 1, 0, 0, kProphModelAny},
    {kProphPLFO1Mode, 94, 5, 2, 0, 0, kProphModelAny},
    {kProphPLFO1Frequency, 95, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO1FrequencyKBDTRK, 96, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1FrequencyCCn1Control, 97, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1FrequencyModSource, 98, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO1FrequencyModIntensity, 99, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1Offset, 100, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1AmplitudeModSource, 101, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO1AmplitudeModIntensity, 102, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO1Delay, 103, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO1FadeIn, 104, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2WaveForm, 105, 0, 5, 0, 0, kProphModelAny},
    {kProphPLFO2KeySyncSW, 105, 7, 1, 0, 0, kProphModelAny},
    {kProphPLFO2Mode, 105, 5, 2, 0, 0, kProphModelAny},
    {kProphPLFO2Frequency, 106, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO2FrequencyKBDTRK, 107, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2FrequencyCCn1Control, 108, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2FrequencyModSource, 109, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO2FrequencyModIntensity, 110, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2Offset, 111, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2AmplitudeModSource, 112, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO2AmplitudeModIntensity, 113, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO2Delay, 114, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO2FadeIn, 115, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3WaveForm, 116, 0, 5, 0, 0, kProphModelAny},
    {kProphPLFO3KeySyncSW, 116, 7, 1, 0, 0, kProphModelAny},
    {kProphPLFO3Mode, 116, 5, 2, 0, 0, kProphModelAny},
    {kProphPLFO3Frequency, 117, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO3FrequencyKBDTRK, 118, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3FrequencyCCn1Control, 119, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3FrequencyModSource, 120, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO3FrequencyModIntensity, 121, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3Offset, 122, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3AmplitudeModSource, 123, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO3AmplitudeModIntensity, 124, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO3Delay, 125, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO3FadeIn, 126, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4WaveForm, 127, 0, 5, 0, 0, kProphModelAny},
    {kProphPLFO4KeySyncSW, 127, 7, 1, 0, 0, kProphModelAny},
    {kProphPLFO4Mode, 127, 5, 2, 0, 0, kProphModelAny},
    {kProphPLFO4Frequency, 128, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO4FrequencyKBDTRK, 129, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4FrequencyCCn1Control, 130, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4FrequencyModSource, 131, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO4FrequencyModIntensity, 132, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4Offset, 133, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4AmplitudeModSource, 134, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO4AmplitudeModIntensity, 135, 0, 8, -99, 0, kProphModelAny},
    {kProphPLFO4Delay, 136, 0, 8, 0, 0, kProphModelAny},
    {kProphPLFO4FadeIn, 137, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSCSet, 138, 0, 8, 0, 0, kProphModelAny},
    {kProphPPitchEGStartLevel, 139, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGAttackTime, 140, 0, 8, 0, 0, kProphModelAny},
    {kProphPPitchEGAttackLevel, 141, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGDecayTime, 142, 0, 8, 0, 0, kProphModelAny},
    {kProphPPitchEGBreakPoint, 143, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGSlopeTime, 144, 0, 8, 0, 0, kProphModelAny},
    {kProphPPitchEGReleaseTime, 146, 0, 8, 0, 0, kProphModelAny},
    {kProphPPitchEGReleaseLevel, 147, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGKBDTRKLevel, 148, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGKBDTRKTime, 149, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGVelocityControlLevel, 150, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchEGVelocityControlTime, 151, 0, 8, -99, 0, kProphModelAny},
    {kProphPPitchBenderIntensityPlusX, 152, 0, 8, -60, 0, kProphModelAny},
    {kProphPPitchBenderIntensityMinusX, 153, 0, 8, -60, 0, kProphModelAny},
    {kProphPPitchBenderStepPlusX, 154, 0, 4, 0, 0, kProphModelAny},
    {kProphPPitchBenderStepMinusX, 154, 4, 4, 0, 0, kProphModelAny},
    {kProphPAfterTouchBending, 155, 0, 8, -12, 0, kProphModelAny},
    {kProphPPortamentoFingeredMode, 156, 7, 1, 0, 0, kProphModelAny},
    {kProphPPortamentoTime, 156, 0, 7, 0, 0, kProphModelAny},
    {kProphPPortamentoTimeVelocityControl, 157, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1FrequencyOffset, 161, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchSlopeLowKey, 162, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1PitchSlopeHighKey, 163, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1PitchSlopeLowerSlope, 164, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchSlopeHigherSlope, 165, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchModLFO, 166, 0, 8, 7, 0, kProphModelAny},
    {kProphPOSC1PitchModLFOIntensity, 167, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchModLFOIntATControl, 168, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchModLFOIntCCn1Control, 169, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1PitchModSrource, 170, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1PitchModIntensity, 171, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2FrequencyOffset, 209, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchSlopeLowKey, 210, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2PitchSlopeHighKey, 211, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2PitchSlopeLowerSlope, 212, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchSlopeHigherSlope, 213, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchModLFO, 214, 0, 8, 7, 0, kProphModelAny},
    {kProphPOSC2PitchModLFOIntensity, 215, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchModLFOIntATControl, 216, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchModLFOIntCCn1Control, 217, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2PitchModSrource, 218, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2PitchModIntensity, 219, 0, 8, -99, 0, kProphModelAny},
    {kProphPSubOSCPitchSource, 254, 7, 1, 0, 0, kProphModelAny},
    {kProphPSubOSCRelativeSemiTone, 254, 0, 7, -24, 0, kProphModelAny},
    {kProphPSubOSCRelativeFineTune, 255, 0, 8, -50, 0, kProphModelAny},
    {kProphPSubOSCWaveForm, 256, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseLPFFrequency, 257, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseLPFFrequencyKBDTRK, 258, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1WaveShapeInputGain, 259, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeInputGainModSource, 260, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeInputGainModIntensity, 261, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1WaveShapeInputOffset, 262, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1WaveShapeFeedbackLevel, 265, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeCrossLoopLevel, 266, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeTableSelect, 267, 7, 1, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShape, 267, 0, 7, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeModSource, 268, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeModIntensity, 269, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1WaveShapeOutputGain, 270, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1WaveShapeThruGain, 271, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeInputGain, 272, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeInputGainModSource, 273, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeInputGainModIntensity, 274, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2WaveShapeInputOffset, 275, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2WaveShapeFeedbackLevel, 278, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeCrossLoopLevel, 279, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeTableSelect, 280, 7, 1, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShape, 280, 0, 7, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeModSource, 281, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeModIntensity, 282, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2WaveShapeOutputGain, 283, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2WaveShapeThruGain, 284, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1MixerOutput1LevelModSource, 286, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1MixerOutput1LevelModIntensity, 287, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC1MixerOutput2Level, 288, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1MixerOutput2LevelModSource, 289, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC1MixerOutput2LevelModIntensity, 290, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2MixerOutput1Level, 291, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2MixerOutput1LevelModSource, 292, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2MixerOutput1LevelModIntensity, 293, 0, 8, -99, 0, kProphModelAny},
    {kProphPOSC2MixerOutput2Level, 294, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2MixerOutput2LevelModSource, 295, 0, 8, 0, 0, kProphModelAny},
    {kProphPOSC2MixerOutput2LevelModIntensity, 296, 0, 8, -99, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput1Level, 297, 0, 8, 0, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput1LevelModSource, 298, 0, 8, 0, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput1LevelModIntensity, 299, 0, 8, -99, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput2Level, 300, 0, 8, 0, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput2LevelModSource, 301, 0, 8, 0, 0, kProphModelAny},
    {kProphPSubOSCMixerOutput2LevelModIntensity, 302, 0, 8, -99, 0, kProphModelAny},
    {kProphPNoiseMixerOutput1Level, 303, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseMixerOutput1LevelModSource, 304, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseMixerOutput1LevelModIntensity, 305, 0, 8, -99, 0, kProphModelAny},
    {kProphPNoiseMixerOutput2Level, 306, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseMixerOutput2LevelModSource, 307, 0, 8, 0, 0, kProphModelAny},
    {kProphPNoiseMixerOutput2LevelModIntensity, 308, 0, 8, -99, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput1Level, 309, 0, 8, 0, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput1LevelModSource, 310, 0, 8, 0, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput1LevelModIntensity, 311, 0, 8, -99, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput2Level, 312, 0, 8, 0, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput2LevelModSource, 313, 0, 8, 0, 0, kProphModelAny},
    {kProphPFeedbackMixerOutput2LevelModIntensity, 314, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilterRouting, 315, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyKBDTRKLowKey, 319, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyKBDTRKHighKey, 320, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyKBDTRKLowerIntensity, 321, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyKBDTRKHigherIntensity, 322, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModEG, 323, 0, 8, 1, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModEGInt, 324, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModLFO, 325, 0, 8, 7, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModLFOInt, 326, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModSource, 327, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter1CutoffFrequencyModIntensity, 328, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter1ResonanceModSource, 330, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter1ResonanceModIntensity, 331, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2FilterType, 332, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2InputTrim, 333, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequency, 334, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyKBDTRKLowKey, 335, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyKBDTRKHighKey, 336, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyKBDTRKLowerIntensity, 337, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyKBDTRKHigherIntensity, 338, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModEG, 339, 0, 8, 1, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModEGInt, 340, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModLFO, 341, 0, 8, 7, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModLFOInt, 342, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModSource, 343, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2CutoffFrequencyModIntensity, 344, 0, 8, -99, 0, kProphModelAny},
    {kProphPFilter2Resonance, 345, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2ResonanceModSource, 346, 0, 8, 0, 0, kProphModelAny},
    {kProphPFilter2ResonanceModIntensity, 347, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp1Amplitude, 348, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp1AmplitudeKBDTRKLowKey, 349, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp1AmplitudeKBDTRKHighKey, 350, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp1AmplitudeKBDTRKLowerIntensity, 351, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp1AmplitudeKBDTRKHigherIntensity, 352, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp1AmplitudeModEG, 353, 0, 8, 1, 0, kProphModelAny},
    {kProphPAmp1AmplitudeModEGIntensity, 354, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp1AmplitudeModSource, 355, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp1AmplitudeModIntensity, 356, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp2Amplitude, 357, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp2AmplitudeKBDTRKLowKey, 358, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp2AmplitudeKBDTRKHighKey, 359, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp2AmplitudeKBDTRKLowerIntensity, 360, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp2AmplitudeKBDTRKHigherIntensity, 361, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp2AmplitudeModEG, 362, 0, 8, 1, 0, kProphModelAny},
    {kProphPAmp2AmplitudeModEGIntensity, 363, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmp2AmplitudeModSource, 364, 0, 8, 0, 0, kProphModelAny},
    {kProphPAmp2AmplitudeModIntensity, 365, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGKBDTRKAttackTime, 375, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGKBDTRKDecayTime, 376, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGKBDTRKSlopeTime, 377, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGKBDTRKReleaseTime, 378, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGVelocityControlLevel, 379, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGVelocityControlAttackTime, 380, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGVelocityControlDecayTime, 381, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGVelocityControlSlopeTime, 382, 0, 8, -99, 0, kProphModelAny},
    {kProphPAmpEGVelocityControlReleaseTime, 383, 0, 8, -99, 0, kProphModelAny},
    {kProphPDistortionGain, 384, 0, 8, 0, 0, kProphModelAny},
    {kProphPDistortionTone, 387, 0, 8, 0, 0, kProphModelAny},
    {kProphPDistortionLevel, 388, 0, 8, 0, 0, kProphModelAny},
    {kProphPDistortionEffectBalance, 389, 0, 8, 0, 0, kProphModelAny},
    {kProphPDistortionEffectBalanceModSource, 390, 0, 8, 0, 0, kProphModelAny},
    {kProphPDistortionEffectBalanceModIntensity, 391, 0, 8, -99, 0, kProphModelAny},
    {kProphPWahResonance, 392, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahLowFrequency, 393, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahHighFrequency, 394, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahSweepSource, 395, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahSweepDirection, 396, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahLevel, 397, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahEffectBalance, 398, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahEffectBalanceModSource, 399, 0, 8, 0, 0, kProphModelAny},
    {kProphPWahEffectBalanceModIntensity, 400, 0, 8, -99, 0, kProphModelAny},
    {kProphPDelayReverbSelect, 401, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerDelayTime, 402, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerFeedback, 403, 0, 8, -99, 0, kProphModelAny},
    {kProphPChorusFlangerLFOSelect, 404, 0, 8, 7, 0, kProphModelAny},
    {kProphPChorusFlangerDepth, 405, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerDepthModSource, 406, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerDepthModIntensity, 407, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerEffectBalance, 408, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerEffectBalanceModSource, 409, 0, 8, 0, 0, kProphModelAny},
    {kProphPChorusFlangerEffectBalanceModIntensity, 410, 0, 8, -99, 0, kProphModelAny},
    {kProphPDelayTime, 411, 0, 8, 0, 0, kProphModelAny},
    {kProphPDelayFeedback, 412, 0, 8, 0, 0, kProphModelAny},
    {kProphPDelayHighDump, 413, 0, 8, 0, 0, kProphModelAny},
    {kProphPDelayEffectBalance, 414, 0, 8, 0, 0, kProphModelAny},
    {kProphPDelayEffectBalanceModSource, 415, 0, 8, 0, 0, kProphModelAny},
    {kProphPDelayEffectBalanceModIntensity, 416, 0, 8, -99, 0, kProphModelAny},
    {kProphPReverbPreDelay, 417, 0, 8, 0, 0, kProphModelAny},
    {kProphPReverbTime, 418, 0, 8, 0, 0, kProphModelAny},
    {kProphPReverbHighDump, 419, 0, 8, 0, 0, kProphModelAny},
    {kProphPReverbEffectBalance, 420, 0, 8, 0, 0, kProphModelAny},
    {kProphPReverbEffectBalanceModSource, 421, 0, 8, 0, 0, kProphModelAny},
    {kProphPReverbEffectBalanceModIntensity, 422, 0, 8, -99, 0, kProphModelAny},
    {kProphP2BandPEQHighFreq, 423, 0, 8, 0, 0, kProphModelAny},
    {kProphP2BandPEQHighQ, 424, 0, 8, 0, 0, kProphModelAny},
    {kProphP2BandPEQHighGain, 425, 0, 8, -18, 0, kProphModelAny},
    {kProphP2BandPEQLowFreq, 426, 0, 8, 0, 0, kProphModelAny},
    {kProphP2BandPEQLowQ, 427, 0, 8, 0, 0, kProphModelAny},
    {kProphP2BandPEQLowGain, 428, 0, 8, -18, 0, kProphModelAny},
    {kProphPOutputPanpot, 429, 0, 8, 0, 0, kProphModelAny},
    {kProphPOutputPanpotModSource, 430, 0, 8, 0, 0, kProphModelAny},
    {kProphPOutputPanpotModIntensity, 431, 0, 8, -99, 0, kProphModelAny},
    {kProphPOsc2StdOSCWaveSelect, 220, 0, 8, 0, 2, kProphModelStd},
    {kProphPOsc2StdOSCWaveEdge, 221, 0, 8, 0, 2, kProphModelStd},
    {kProphPOsc2StdOSCWaveLevel, 222, 0, 8, 0, 2, kProphModelStd},
    {kProphPOsc2StdOSCRampWaveLevel, 223, 0, 8, 0, 2, kProphModelStd},
    {kProphPOsc2StdOSCWaveForm, 224, 0, 8, -99, 2, kProphModelStd},
    {kProphPOsc1StdOSCWaveFormModLFO, 177, 0, 8, 7, 1, kProphModelStd},
    {kProphPOsc2StdOSCWaveFormModLFO, 225, 0, 8, 7, 2, kProphModelStd},
    {kProphPOsc1StdOSCWaveFormModLFOIntensity, 178, 0, 8, -99, 1, kProphModelStd},
    {kProphPOsc2StdOSCWaveFormModLFOIntensity, 226, 0, 8, -99, 2, kProphModelStd},
    {kProphPOsc1StdOSCWaveFormModSource, 179, 0, 8, 0, 1, kProphModelStd},
    {kProphPOsc2StdOSCWaveFormModSource, 227, 0, 8, 0, 2, kProphModelStd},
    {kProphPOsc1StdOSCWaveFormModIntensity, 180, 0, 8, -99, 1, kProphModelStd},
    {kProphPOsc2StdOSCWaveFormModIntensity, 228, 0, 8, -99, 2, kProphModelStd},
    {kProphPOsc1CombFilterOSCNoiseLevel, 172, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCNoiseLevel, 220, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCInputWaveForm, 173, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCInputWaveForm, 221, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCInputWaveLevel, 174, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCInputWaveLevel, 222, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCInputGain, 175, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCInputGain, 223, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCCombFilterFeedback, 176, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCCombFilterFeedback, 224, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCFeedbackModEG, 177, 0, 8, 1, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCFeedbackModEG, 225, 0, 8, 1, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCFeedbackModEGIntensity, 178, 0, 8, -99, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCFeedbackModEGIntensity, 226, 0, 8, -99, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCFeedbackModSource, 179, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCFeedbackModSource, 227, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCFeedbackModIntensity, 180, 0, 8, -99, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCFeedbackModIntensity, 228, 0, 8, -99, 2, kProphModelComb},
    {kProphPOsc1CombFilterOSCLoopLPFFrequency, 181, 0, 8, 0, 1, kProphModelComb},
    {kProphPOsc2CombFilterOSCLoopLPFFrequency, 229, 0, 8, 0, 2, kProphModelComb},
    {kProphPOsc1VPMOSCCarrierWave, 172, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierWave, 220, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierLevel, 173, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierLevel, 221, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierLevelModEG, 174, 0, 8, 1, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierLevelModEG, 222, 0, 8, 1, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierLevelModEGIntensity, 175, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierLevelModEGIntensity, 223, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierLevelModSource, 176, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierLevelModSource, 224, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierLevelModIntensity, 177, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierLevelModIntensity, 225, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierTableShape, 178, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierTableShape, 226, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierTableShapeModLFO, 179, 0, 8, 7, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierTableShapeModLFO, 227, 0, 8, 7, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierTableShapeModLFOIntensity, 180, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierTableShapeModLFOIntensity, 228, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierTableShapeModSource, 181, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierTableShapeModSource, 229, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierTableShapeModIntensity, 182, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierTableShapeModIntensity, 230, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCCarrierFeedbackGain, 183, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCCarrierFeedbackGain, 231, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorFrequencySemiTone, 184, 0, 8, -12, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorFrequencySemiTone, 232, 0, 8, -12, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorFrequencyFineTune, 185, 0, 8, -50, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorFrequencyFineTune, 233, 0, 8, -50, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorPitchKeyboardTrack, 186, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorPitchKeyboardTrack, 234, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorPitchModSource, 187, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorPitchModSource, 235, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorPitchModIntensity, 188, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorPitchModIntensity, 236, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorWave, 189, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorWave, 237, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevel, 190, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevel, 238, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevelModEG, 191, 0, 8, 1, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevelModEG, 239, 0, 8, 1, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevelModEGInt, 192, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevelModEGInt, 240, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevelModEGIntKTrk, 193, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevelModEGIntKTrk, 241, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevelModSource, 194, 0, 8, 0, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevelModSource, 242, 0, 8, 0, 2, kProphModelVpm},
    {kProphPOsc1VPMOSCModulatorLevelModIntensity, 195, 0, 8, -99, 1, kProphModelVpm},
    {kProphPOsc2VPMOSCModulatorLevelModIntensity, 243, 0, 8, -99, 2, kProphModelVpm},
    {kProphPOsc2ModOSCModulationType, 220, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCInputSelect, 221, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCRingCarrierSelect, 222, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossCarrierSelect, 223, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossModulationDepth, 224, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossModDepthModEG, 225, 0, 8, 1, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossModDepthModEGIntensity, 226, 0, 8, -99, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossModDepthModSource, 227, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCCrossModDepthModIntensity, 228, 0, 8, -99, 2, kProphModelMod},
    {kProphPOsc2ModOSCSyncSlaveWaveSelect, 229, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc2ModOSCSyncModulatorShape, 230, 0, 8, 0, 2, kProphModelMod},
    {kProphPOsc1BrassOSCInstrumentType, 172, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCSmoothBendingController, 173, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCSmoothBendingIntensity, 174, 0, 6, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCSmoothBendingDirection, 174, 6, 2, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureEG, 175, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureEGIntensity, 176, 0, 8, -99, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureEGIntModSource, 177, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureEGIntModIntensity, 178, 0, 8, -99, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureLFO, 179, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureLFOIntensity, 180, 0, 8, -99, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureModSource, 181, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCPressureModIntensity, 182, 0, 8, -99, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCLipCharactor, 185, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCLipCharactorModSource, 186, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCLipCharactorModIntensity, 187, 0, 8, -99, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCBellType, 190, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCBellTone, 191, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCBellResonance, 192, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1BrassOSCNoiseLevel, 193, 0, 8, 0, 1, kProphModelBrass},
    {kProphPOsc1ReedOSCInstrumentType, 172, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCSmoothBendingController, 173, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCSmoothBendingIntensity, 174, 0, 6, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCSmoothBendingDirection, 174, 6, 2, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureEG, 175, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureEGIntensity, 176, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureEGIntModSource, 177, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureEGIntModIntensity, 178, 0, 8, -99, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureLFO, 179, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureLFOIntensity, 180, 0, 8, -99, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureModSource, 181, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCPressureModIntensity, 182, 0, 8, -99, 1, kProphModelReed},
    {kProphPOsc1ReedOSCReedModSource, 185, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1ReedOSCReedModIntensity, 186, 0, 8, -99, 1, kProphModelReed},
    {kProphPOsc1ReedOSCNoiseLevel, 190, 0, 8, 0, 1, kProphModelReed},
    {kProphPOsc1PluckOSCAttackLevel, 172, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackLevelVelocityControl, 173, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseLevel, 174, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseLevelVelControl, 175, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseFilterType, 176, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseFilterFc, 177, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseFilterFcVelCtl, 178, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackNoiseFilterResonance, 179, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackCurveUp, 180, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackCurveUpVelocityCtl, 181, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackCurveDown, 182, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackCurveDownVelocityCtl, 183, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCAttackEdge, 184, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringPosition, 185, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringPositionVelocityCtl, 186, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringPositionModSource, 187, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringPositionModIntensity, 188, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringLoss, 189, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringLossKeyboardTrack, 190, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringLossModSource, 191, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCStringLossModIntensity, 192, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCInharmonicityAmount, 193, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCInharmonicityKeyboardTrack, 194, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCDecay, 195, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCDecayKeyboardTrack, 196, 0, 8, -99, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCRelease, 197, 0, 8, 0, 1, kProphModelPluck},
    {kProphPOsc1PluckOSCReleaseKeyboardTrack, 198, 0, 8, -99, 1, kProphModelPluck},
    {kProphPWheel1, 435, 0, 8, 0, 0, kProphModelAny},
    {kProphPWheel2, 436, 0, 8, 0, 0, kProphModelAny},
    {kProphPWheel3Plus, 437, 0, 8, 0, 0, kProphModelAny},
    {kProphPWheel3Minus, 438, 0, 8, 0, 0, kProphModelAny},
    {kProphPRibbonX, 439, 0, 8, 0, 0, kProphModelAny},
    {kProphPRibbonZ, 440, 0, 8, 0, 0, kProphModelAny},
    {kProphPFootPedal, 441, 0, 8, 0, 0, kProphModelAny},
    {kProphPFootSW, 442, 0, 8, 0, 0, kProphModelAny},
    {kProphPRibbonXValiableCenterPoint, 443, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob1Parameter, 444, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob1LeftValue, 445, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob1RightValue, 446, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob1Curve, 447, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob2Parameter, 448, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob2LeftValue, 449, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob2RightValue, 450, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob2Curve, 451, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob3Parameter, 452, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob3LeftValue, 453, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob3RightValue, 454, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob3Curve, 455, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob4Parameter, 456, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob4LeftValue, 457, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob4RightValue, 458, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob4Curve, 459, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob5Parameter, 460, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob5LeftValue, 461, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob5RightValue, 462, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1Knob5Curve, 463, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob1Parameter, 464, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob1LeftValue, 465, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob1RightValue, 466, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob1Curve, 467, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob2Parameter, 468, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob2LeftValue, 469, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob2RightValue, 470, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob2Curve, 471, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob3Parameter, 472, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob3LeftValue, 473, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob3RightValue, 474, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob3Curve, 475, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob4Parameter, 476, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob4LeftValue, 477, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob4RightValue, 478, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob4Curve, 479, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob5Parameter, 480, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob5LeftValue, 481, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob5RightValue, 482, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE2Knob5Curve, 483, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob1Parameter, 484, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob1LeftValue, 485, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob1RightValue, 486, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob1Curve, 487, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob2Parameter, 488, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob2LeftValue, 489, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob2RightValue, 490, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob2Curve, 491, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob3Parameter, 492, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob3LeftValue, 493, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob3RightValue, 494, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob3Curve, 495, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob4Parameter, 496, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob4LeftValue, 497, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob4RightValue, 498, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob4Curve, 499, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob5Parameter, 500, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob5LeftValue, 501, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob5RightValue, 502, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE3Knob5Curve, 503, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob1Parameter, 504, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob1LeftValue, 505, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob1RightValue, 506, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob1Curve, 507, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob2Parameter, 508, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob2LeftValue, 509, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob2RightValue, 510, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob2Curve, 511, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob3Parameter, 512, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob3LeftValue, 513, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob3RightValue, 514, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob3Curve, 515, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob4Parameter, 516, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob4LeftValue, 517, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob4RightValue, 518, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob4Curve, 519, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob5Parameter, 520, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob5LeftValue, 521, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob5RightValue, 522, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE4Knob5Curve, 523, 0, 8, 0, 0, kProphModelAny},
    {kProphPPE1SW, 524, 0, 1, 0, 0, kProphModelAny},
    {kProphPPE2SW, 524, 1, 1, 0, 0, kProphModelAny},
    {kProphPPE3SW, 524, 2, 1, 0, 0, kProphModelAny},
    {kProphPPE4SW, 524, 3, 1, 0, 0, kProphModelAny},
    {kProphPPENob1Value, 525, 0, 8, 0, 0, kProphModelAny},
    {kProphPPENob2Value, 526, 0, 8, 0, 0, kProphModelAny},
    {kProphPPENob3Value, 527, 0, 8, 0, 0, kProphModelAny},
    {kProphPPENob4Value, 528, 0, 8, 0, 0, kProphModelAny},
    {kProphPPENob5Value, 529, 0, 8, 0, 0, kProphModelAny},
    {kProphPPortamentoSW, 530, 0, 8, 0, 0, kProphModelAny},
};
const uint32_t gProphFieldCount = sizeof(gProphFields) / sizeof(gProphFields[0]);

static const tProphControl kC_PITCH_0[] = {
    {kProphPOSCSet, "Set", eSynthLibControlChoice, 11, 0.0, 1.0, NULL, kN_OSCSet, {0, 0, 0}},
};
static const tProphControl kC_PITCH_1[] = {
    {kProphParamOsc1Octave, "Octave", eSynthLibControlDial, 4, -2.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc1Semitone, "Semi", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc1Fine, "Fine", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1FrequencyOffset, "Freq Ofs", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchSlopeLowKey, "Low Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1PitchSlopeHighKey, "High Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1PitchSlopeLowerSlope, "Lo Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchSlopeHigherSlope, "Hi Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_OSC1PitchModLFO, {0, 0, 0}},
    {kProphPOSC1PitchModLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchModLFOIntATControl, "LFO AT", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchModLFOIntCCn1Control, "LFO CC1", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1PitchModSrource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1PitchModSrource, {0, 0, 0}},
    {kProphPOSC1PitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_PITCH_2[] = {
    {kProphParamOsc2Octave, "Octave", eSynthLibControlDial, 4, -2.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Semitone, "Semi", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamOsc2Fine, "Fine", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2FrequencyOffset, "Freq Ofs", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchSlopeLowKey, "Low Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2PitchSlopeHighKey, "High Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2PitchSlopeLowerSlope, "Lo Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchSlopeHigherSlope, "Hi Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_OSC2PitchModLFO, {0, 0, 0}},
    {kProphPOSC2PitchModLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchModLFOIntATControl, "LFO AT", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchModLFOIntCCn1Control, "LFO CC1", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2PitchModSrource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2PitchModSrource, {0, 0, 0}},
    {kProphPOSC2PitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_PEG_0[] = {
    {kProphPPitchEGStartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGAttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPitchEGAttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGDecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPitchEGBreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGSlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPitchEGReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPitchEGReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGKBDTRKLevel, "Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGKBDTRKTime, "Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGVelocityControlLevel, "Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchEGVelocityControlTime, "Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_PEG_1[] = {
    {kProphPPitchBenderIntensityPlusX, "Int (+X)", eSynthLibControlDial, 72, -60.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchBenderIntensityMinusX, "Int (-X)", eSynthLibControlDial, 72, -60.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPPitchBenderStepPlusX, "Step (+X)", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_PitchBenderStep, {0, 0, 0}},
    {kProphPPitchBenderStepMinusX, "Step (-X)", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_PitchBenderStep, {0, 0, 0}},
    {kProphPAfterTouchBending, "AT Bend", eSynthLibControlDial, 24, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_PEG_2[] = {
    {kProphPPortamentoFingeredMode, "Fingered", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PortamentoFingeredMode, {0, 0, 0}},
    {kProphPPortamentoTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPortamentoTimeVelocityControl, "Vel Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_PEG_3[] = {
    {kProphPSubOSCPitchSource, "Pitch Src", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_SubOSCPitchSource, {0, 0, 0}},
    {kProphPSubOSCRelativeSemiTone, "Semi", eSynthLibControlDial, 48, -24.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPSubOSCRelativeFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPSubOSCWaveForm, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_SubOSCWaveForm, {0, 0, 0}},
    {kProphPNoiseLPFFrequency, "Nse LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPNoiseLPFFrequencyKBDTRK, "LPF Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_0[] = {
    {kProphParamStdWave, "Wave", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOsc1Shapes, {0, 0, 0}},
    {kProphParamStdEdge, "Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamStdWaveLevel, "Wave Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamStdRampLevel, "Ramp Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamStdWaveForm, "Form", eSynthLibControlDial, 198, -99.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1StdOSCWaveFormModLFO, "Form LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1StdOSCWaveFormModLFO, {0, 0, 0}},
    {kProphPOsc1StdOSCWaveFormModLFOIntensity, "Form LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1StdOSCWaveFormModSource, "Form Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1StdOSCWaveFormModSource, {0, 0, 0}},
    {kProphPOsc1StdOSCWaveFormModIntensity, "Form Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_1[] = {
    {kProphPOsc1CombFilterOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCInputWaveForm, "InWvForm", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCInputWaveForm, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCInputWaveLevel, "In Wv Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCCombFilterFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCFeedbackModEG, "FB EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCFeedbackModEG, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCFeedbackModEGIntensity, "FB EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCFeedbackModSource, "FB Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCFeedbackModSource, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCFeedbackModIntensity, "FB Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1CombFilterOSCLoopLPFFrequency, "Loop LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_2[] = {
    {kProphPOsc1VPMOSCCarrierWave, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierWave, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierLevelModEG, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierLevelModEGIntensity, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierLevelModSource, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierTableShape, "Tbl Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierTableShapeModLFO, "Shp LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierTableShapeModLFO, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierTableShapeModLFOIntensity, "Shp LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierTableShapeModSource, "Shp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierTableShapeModSource, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierTableShapeModIntensity, "Shp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCCarrierFeedbackGain, "Fdbk Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_3[] = {
    {kProphPOsc1VPMOSCModulatorFrequencySemiTone, "Semi", eSynthLibControlDial, 108, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorFrequencyFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorPitchKeyboardTrack, "Pitch Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorPitchModSource, "Pitch Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorPitchModSource, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorPitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorWave, "Wave", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorWave, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorLevelModEG, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevelModEGInt, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevelModEGIntKTrk, "EG Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorLevelModSource, {0, 0, 0}},
    {kProphPOsc1VPMOSCModulatorLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_4[] = {
    {kProphPOsc1BrassOSCInstrumentType, "Instr Typ", eSynthLibControlDial, 3, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCSmoothBendingController, "Bend Ctl", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCSmoothBendingIntensity, "Bend Int", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCSmoothBendingDirection, "Bend Dir", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1BrassOSCSmoothBendingDirection, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureEG, "Press EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureEG, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureEGIntensity, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureEGIntModSource, "EG M.Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureEGIntModSource, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureEGIntModIntensity, "EG M.Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureLFO, "Press LFO", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_5[] = {
    {kProphPOsc1BrassOSCPressureModSource, "Press Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureModSource, {0, 0, 0}},
    {kProphPOsc1BrassOSCPressureModIntensity, "Press Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCLipCharactor, "Lip", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCLipCharactorModSource, "Lip Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCLipCharactorModSource, {0, 0, 0}},
    {kProphPOsc1BrassOSCLipCharactorModIntensity, "Lip Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCBellType, "Bell Type", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc1BrassOSCBellType, {0, 0, 0}},
    {kProphPOsc1BrassOSCBellTone, "Bell Tone", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCBellResonance, "Bell Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1BrassOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_6[] = {
    {kProphPOsc1ReedOSCInstrumentType, "Instr Typ", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCSmoothBendingController, "Bend Ctl", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCSmoothBendingIntensity, "Bend Int", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCSmoothBendingDirection, "Bend Dir", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1ReedOSCSmoothBendingDirection, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureEG, "Press EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureEG, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureEGIntensity, "EG Int", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureEGIntModSource, "EG M.Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureEGIntModSource, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureEGIntModIntensity, "EG M.Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_7[] = {
    {kProphPOsc1ReedOSCPressureLFO, "Press LFO", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureModSource, "Press Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureModSource, {0, 0, 0}},
    {kProphPOsc1ReedOSCPressureModIntensity, "Press Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCReedModSource, "Reed Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCReedModSource, {0, 0, 0}},
    {kProphPOsc1ReedOSCReedModIntensity, "Reed Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1ReedOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_8[] = {
    {kProphPOsc1PluckOSCAttackLevel, "Att Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackLevelVelocityControl, "Att Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseLevel, "Nse Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseLevelVelControl, "Nse Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseFilterType, "Nse Flt", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1PluckOSCAttackNoiseFilterType, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseFilterFc, "Nse Fc", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseFilterFcVelCtl, "Fc Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackNoiseFilterResonance, "Nse Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackCurveUp, "Curve Up", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_9[] = {
    {kProphPOsc1PluckOSCAttackCurveUpVelocityCtl, "Up Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackCurveDown, "Curve Dn", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackCurveDownVelocityCtl, "Dn Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCAttackEdge, "Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringPosition, "Position", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringPositionVelocityCtl, "Pos Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringPositionModSource, "Pos Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1PluckOSCStringPositionModSource, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringPositionModIntensity, "Pos Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringLoss, "Loss", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC1_10[] = {
    {kProphPOsc1PluckOSCStringLossKeyboardTrack, "Loss Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringLossModSource, "Loss Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1PluckOSCStringLossModSource, {0, 0, 0}},
    {kProphPOsc1PluckOSCStringLossModIntensity, "Loss Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCInharmonicityAmount, "Inharm", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCInharmonicityKeyboardTrack, "Inh Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCDecay, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCDecayKeyboardTrack, "Decay Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCRelease, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc1PluckOSCReleaseKeyboardTrack, "Rel Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC2_0[] = {
    {kProphPOsc2StdOSCWaveSelect, "Wave Sel", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveSelect, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveEdge, "Wave Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveLevel, "Wave Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2StdOSCRampWaveLevel, "Ramp Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveForm, "Wave", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveFormModLFO, "Form LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveFormModLFO, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveFormModLFOIntensity, "Form LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveFormModSource, "Form Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveFormModSource, {0, 0, 0}},
    {kProphPOsc2StdOSCWaveFormModIntensity, "Form Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC2_1[] = {
    {kProphPOsc2CombFilterOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCInputWaveForm, "InWvForm", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCInputWaveForm, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCInputWaveLevel, "In Wv Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCCombFilterFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCFeedbackModEG, "FB EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCFeedbackModEG, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCFeedbackModEGIntensity, "FB EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCFeedbackModSource, "FB Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCFeedbackModSource, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCFeedbackModIntensity, "FB Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2CombFilterOSCLoopLPFFrequency, "Loop LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC2_2[] = {
    {kProphPOsc2VPMOSCCarrierWave, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierWave, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierLevelModEG, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierLevelModEGIntensity, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierLevelModSource, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierTableShape, "Tbl Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierTableShapeModLFO, "Shp LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierTableShapeModLFO, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierTableShapeModLFOIntensity, "Shp LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierTableShapeModSource, "Shp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierTableShapeModSource, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierTableShapeModIntensity, "Shp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCCarrierFeedbackGain, "Fdbk Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC2_3[] = {
    {kProphPOsc2VPMOSCModulatorFrequencySemiTone, "Semi", eSynthLibControlDial, 108, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorFrequencyFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorPitchKeyboardTrack, "Pitch Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorPitchModSource, "Pitch Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorPitchModSource, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorPitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorWave, "Wave", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorWave, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorLevelModEG, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevelModEGInt, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevelModEGIntKTrk, "EG Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorLevelModSource, {0, 0, 0}},
    {kProphPOsc2VPMOSCModulatorLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_OSC2_4[] = {
    {kProphPOsc2ModOSCModulationType, "Mod Type", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCModulationType, {0, 0, 0}},
    {kProphPOsc2ModOSCInputSelect, "Input Sel", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCInputSelect, {0, 0, 0}},
    {kProphPOsc2ModOSCRingCarrierSelect, "Ring Car", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCRingCarrierSelect, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossCarrierSelect, "X Carrier", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossCarrierSelect, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossModulationDepth, "X Depth", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossModDepthModEG, "X EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossModDepthModEG, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossModDepthModEGIntensity, "X EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossModDepthModSource, "X Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossModDepthModSource, {0, 0, 0}},
    {kProphPOsc2ModOSCCrossModDepthModIntensity, "X Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOsc2ModOSCSyncSlaveWaveSelect, "Slave Wv", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc2ModOSCSyncSlaveWaveSelect, {0, 0, 0}},
    {kProphPOsc2ModOSCSyncModulatorShape, "Sync Shp", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_SHAPE_0[] = {
    {kProphPOSC1WaveShapeInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeInputGainModSource, "Gain Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1WaveShapeInputGainModSource, {0, 0, 0}},
    {kProphPOSC1WaveShapeInputGainModIntensity, "Gain Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeInputOffset, "In Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeFeedbackLevel, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeCrossLoopLevel, "X Loop", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_SHAPE_1[] = {
    {kProphPOSC1WaveShapeTableSelect, "Table", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_OSC1WaveShapeTableSelect, {0, 0, 0}},
    {kProphPOSC1WaveShape, "Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeModSource, "Shape Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1WaveShapeModSource, {0, 0, 0}},
    {kProphPOSC1WaveShapeModIntensity, "Shape Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeOutputGain, "Out Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1WaveShapeThruGain, "Thru", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_SHAPE_2[] = {
    {kProphPOSC2WaveShapeInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeInputGainModSource, "Gain Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2WaveShapeInputGainModSource, {0, 0, 0}},
    {kProphPOSC2WaveShapeInputGainModIntensity, "Gain Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeInputOffset, "In Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeFeedbackLevel, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeCrossLoopLevel, "X Loop", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_SHAPE_3[] = {
    {kProphPOSC2WaveShapeTableSelect, "Table", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_OSC2WaveShapeTableSelect, {0, 0, 0}},
    {kProphPOSC2WaveShape, "Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeModSource, "Shape Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2WaveShapeModSource, {0, 0, 0}},
    {kProphPOSC2WaveShapeModIntensity, "Shape Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeOutputGain, "Out Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2WaveShapeThruGain, "Thru", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_0[] = {
    {kProphParamOsc1Mix, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1MixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1MixerOutput1LevelModSource, {0, 0, 0}},
    {kProphPOSC1MixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_1[] = {
    {kProphPOSC1MixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC1MixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1MixerOutput2LevelModSource, {0, 0, 0}},
    {kProphPOSC1MixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_2[] = {
    {kProphPOSC2MixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2MixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2MixerOutput1LevelModSource, {0, 0, 0}},
    {kProphPOSC2MixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_3[] = {
    {kProphPOSC2MixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOSC2MixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2MixerOutput2LevelModSource, {0, 0, 0}},
    {kProphPOSC2MixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_4[] = {
    {kProphPSubOSCMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPSubOSCMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_SubOSCMixerOutput1LevelModSource, {0, 0, 0}},
    {kProphPSubOSCMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_5[] = {
    {kProphPSubOSCMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPSubOSCMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_SubOSCMixerOutput2LevelModSource, {0, 0, 0}},
    {kProphPSubOSCMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_6[] = {
    {kProphPNoiseMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPNoiseMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_NoiseMixerOutput1LevelModSource, {0, 0, 0}},
    {kProphPNoiseMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_7[] = {
    {kProphPNoiseMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPNoiseMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_NoiseMixerOutput2LevelModSource, {0, 0, 0}},
    {kProphPNoiseMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_8[] = {
    {kProphPFeedbackMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFeedbackMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_FeedbackMixerOutput1LevelModSource, {0, 0, 0}},
    {kProphPFeedbackMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_MIXER_9[] = {
    {kProphPFeedbackMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFeedbackMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_FeedbackMixerOutput2LevelModSource, {0, 0, 0}},
    {kProphPFeedbackMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_FILTER_0[] = {
    {kProphPFilterRouting, "Routing", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_FilterRouting, {0, 0, 0}},
};
static const tProphControl kC_FILTER_1[] = {
    {kProphParamFilterType, "Type", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kProphParamFilterTrim, "Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamCutoff, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyModEG, "EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModEG, {0, 0, 0}},
};
static const tProphControl kC_FILTER_2[] = {
    {kProphPFilter1CutoffFrequencyModEGInt, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModLFO, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyModLFOInt, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyModSource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModSource, {0, 0, 0}},
    {kProphPFilter1CutoffFrequencyModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphParamResonance, "Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter1ResonanceModSource, "Reso Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter1ResonanceModSource, {0, 0, 0}},
    {kProphPFilter1ResonanceModIntensity, "Reso Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_FILTER_3[] = {
    {kProphPFilter2FilterType, "Flt Type", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Filter2FilterType, {0, 0, 0}},
    {kProphPFilter2InputTrim, "In Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequency, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyModEG, "EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModEG, {0, 0, 0}},
};
static const tProphControl kC_FILTER_4[] = {
    {kProphPFilter2CutoffFrequencyModEGInt, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModLFO, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyModLFOInt, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyModSource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModSource, {0, 0, 0}},
    {kProphPFilter2CutoffFrequencyModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPFilter2Resonance, "Resonance", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFilter2ResonanceModSource, "Reso Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter2ResonanceModSource, {0, 0, 0}},
    {kProphPFilter2ResonanceModIntensity, "Reso Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_AMP_0[] = {
    {kProphPAmp1Amplitude, "Amplitude", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeModEG, "Amp EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Amp1AmplitudeModEG, {0, 0, 0}},
    {kProphPAmp1AmplitudeModEGIntensity, "AmpEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp1AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Amp1AmplitudeModSource, {0, 0, 0}},
    {kProphPAmp1AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_AMP_1[] = {
    {kProphPAmp2Amplitude, "Amplitude", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeModEG, "Amp EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Amp2AmplitudeModEG, {0, 0, 0}},
    {kProphPAmp2AmplitudeModEGIntensity, "AmpEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmp2AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Amp2AmplitudeModSource, {0, 0, 0}},
    {kProphPAmp2AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_AMP_2[] = {
    {kProphParamAmpStart, "Start", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpAttack, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpAttackLevel, "A.Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpDecay, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpBreak, "Break", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpSlope, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpSustain, "Sustain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphParamAmpRelease, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAmpEGKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_AMP_3[] = {
    {kProphPAmpEGKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGVelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGVelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGVelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGVelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPAmpEGVelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG12_0[] = {
    {kProphPEG1StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG1AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG1BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG1SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG1ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG12_1[] = {
    {kProphPEG1TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG1VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG12_2[] = {
    {kProphPEG2StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG2AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG2BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG2SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG2ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG12_3[] = {
    {kProphPEG2TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG2VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG34_0[] = {
    {kProphPEG3StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG3AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG3BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG3SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG3ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG34_1[] = {
    {kProphPEG3TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG3VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG34_2[] = {
    {kProphPEG4StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG4AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG4BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG4SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPEG4ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EG34_3[] = {
    {kProphPEG4TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPEG4VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_LFO_0[] = {
    {kProphPLFO1WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO1WaveForm, {0, 0, 0}},
    {kProphPLFO1KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO1KeySyncSW, {0, 0, 0}},
    {kProphPLFO1Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO1Mode, {0, 0, 0}},
    {kProphPLFO1Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO1FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO1FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO1FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO1FrequencyModSource, {0, 0, 0}},
    {kProphPLFO1FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO1Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO1AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO1AmplitudeModSource, {0, 0, 0}},
    {kProphPLFO1AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO1Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO1FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_LFO_1[] = {
    {kProphPLFO2WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO2WaveForm, {0, 0, 0}},
    {kProphPLFO2KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO2KeySyncSW, {0, 0, 0}},
    {kProphPLFO2Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO2Mode, {0, 0, 0}},
    {kProphPLFO2Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO2FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO2FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO2FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO2FrequencyModSource, {0, 0, 0}},
    {kProphPLFO2FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO2Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO2AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO2AmplitudeModSource, {0, 0, 0}},
    {kProphPLFO2AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO2Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO2FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_LFO_2[] = {
    {kProphPLFO3WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO3WaveForm, {0, 0, 0}},
    {kProphPLFO3KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO3KeySyncSW, {0, 0, 0}},
    {kProphPLFO3Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO3Mode, {0, 0, 0}},
    {kProphPLFO3Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO3FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO3FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO3FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO3FrequencyModSource, {0, 0, 0}},
    {kProphPLFO3FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO3Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO3AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO3AmplitudeModSource, {0, 0, 0}},
    {kProphPLFO3AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO3Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO3FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_LFO_3[] = {
    {kProphPLFO4WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO4WaveForm, {0, 0, 0}},
    {kProphPLFO4KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO4KeySyncSW, {0, 0, 0}},
    {kProphPLFO4Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO4Mode, {0, 0, 0}},
    {kProphPLFO4Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO4FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO4FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO4FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO4FrequencyModSource, {0, 0, 0}},
    {kProphPLFO4FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO4Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO4AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO4AmplitudeModSource, {0, 0, 0}},
    {kProphPLFO4AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPLFO4Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPLFO4FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_0[] = {
    {kProphPDistortionGain, "Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDistortionTone, "Tone", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDistortionLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDistortionEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDistortionEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_DistortionEffectBalanceModSource, {0, 0, 0}},
    {kProphPDistortionEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_1[] = {
    {kProphPWahResonance, "Resonance", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWahLowFrequency, "Low Freq", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWahHighFrequency, "High Freq", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWahSweepSource, "Sweep Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_WahSweepSource, {0, 0, 0}},
    {kProphPWahSweepDirection, "Sweep Dir", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_WahSweepDirection, {0, 0, 0}},
    {kProphPWahLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWahEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWahEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_WahEffectBalanceModSource, {0, 0, 0}},
    {kProphPWahEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_2[] = {
    {kProphPChorusFlangerDelayTime, "Delay Tm", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPChorusFlangerFeedback, "Feedback", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphPChorusFlangerLFOSelect, "LFO Sel", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_ChorusFlangerLFOSelect, {0, 0, 0}},
    {kProphPChorusFlangerDepth, "Depth", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPChorusFlangerDepthModSource, "Depth Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ChorusFlangerDepthModSource, {0, 0, 0}},
    {kProphPChorusFlangerDepthModIntensity, "Depth Int", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPChorusFlangerEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPChorusFlangerEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ChorusFlangerEffectBalanceModSource, {0, 0, 0}},
    {kProphPChorusFlangerEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_3[] = {
    {kProphPDelayReverbSelect, "Select", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_DelayReverbSelect, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_4[] = {
    {kProphPDelayTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDelayFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDelayHighDump, "High Dump", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDelayEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPDelayEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_DelayEffectBalanceModSource, {0, 0, 0}},
    {kProphPDelayEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_5[] = {
    {kProphPReverbPreDelay, "Pre Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPReverbTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPReverbHighDump, "High Dump", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPReverbEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPReverbEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ReverbEffectBalanceModSource, {0, 0, 0}},
    {kProphPReverbEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_6[] = {
    {kProphP2BandPEQHighFreq, "High Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphP2BandPEQHighQ, "High Q", eSynthLibControlDial, 29, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphP2BandPEQHighGain, "High Gain", eSynthLibControlDial, 36, -18.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphP2BandPEQLowFreq, "Low Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphP2BandPEQLowQ, "Low Q", eSynthLibControlDial, 29, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphP2BandPEQLowGain, "Low Gain", eSynthLibControlDial, 36, -18.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tProphControl kC_EFFECTS_7[] = {
    {kProphPOutputPanpot, "Pan", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPOutputPanpotModSource, "Pan Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OutputPanpotModSource, {0, 0, 0}},
    {kProphPOutputPanpotModIntensity, "Pan Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kProphParamVolume, "Level", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_COMMON_0[] = {
    {kProphPProgramCategory, "Category", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_ProgramCategory, {0, 0, 0}},
    {kProphPUserCategory, "User Cat", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_UserCategory, {0, 0, 0}},
    {kProphPOscillatorMode, "Osc Mode", eSynthLibControlChoice, 0, 0.0, 1.0, NULL, kN_OscillatorMode, {0, 0, 0}},
    {kProphPHold, "Hold", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Hold, {0, 0, 0}},
    {kProphPKeyPriority, "Priority", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_KeyPriority, {0, 0, 0}},
    {kProphPTriggerModeRetriggerVelocityControl, "Trigger", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_TriggerModeRetriggerVelocityControl, {0, 0, 0}},
    {kProphPThresholdVelocity, "Thr Vel", eSynthLibControlDial, 126, 1.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPAboveBelow, "Abv/Blw", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_AboveBelow, {0, 0, 0}},
    {kProphPScaleKey, "Key", eSynthLibControlChoice, 11, 0.0, 1.0, NULL, kN_ScaleKey, {0, 0, 0}},
    {kProphPScaleType, "Scale", eSynthLibControlChoice, 10, 0.0, 1.0, NULL, kN_ScaleType, {0, 0, 0}},
    {kProphPRandomPitchIntensity, "Random", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_COMMON_1[] = {
    {kProphPWheel1, "Wheel1", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWheel2, "Wheel2", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWheel3Plus, "Wheel3 +", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPWheel3Minus, "Wheel3 -", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPRibbonX, "Ribbon X", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPRibbonZ, "Ribbon Z", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFootPedal, "Pedal", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPFootSW, "Foot SW", eSynthLibControlDial, 11, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPRibbonXValiableCenterPoint, "X Center", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_RibbonXValiableCenterPoint, {0, 0, 0}},
};
static const tProphControl kC_PE12_0[] = {
    {kProphPPE1Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob1Curve, {0, 0, 0}},
    {kProphPPE1Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob2Curve, {0, 0, 0}},
    {kProphPPE1Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_PE12_1[] = {
    {kProphPPE1Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob3Curve, {0, 0, 0}},
    {kProphPPE1Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob4Curve, {0, 0, 0}},
    {kProphPPE1Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE1Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob5Curve, {0, 0, 0}},
};
static const tProphControl kC_PE12_2[] = {
    {kProphPPE2Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob1Curve, {0, 0, 0}},
    {kProphPPE2Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob2Curve, {0, 0, 0}},
    {kProphPPE2Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_PE12_3[] = {
    {kProphPPE2Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob3Curve, {0, 0, 0}},
    {kProphPPE2Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob4Curve, {0, 0, 0}},
    {kProphPPE2Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE2Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob5Curve, {0, 0, 0}},
};
static const tProphControl kC_PE34_0[] = {
    {kProphPPE3Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob1Curve, {0, 0, 0}},
    {kProphPPE3Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob2Curve, {0, 0, 0}},
    {kProphPPE3Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_PE34_1[] = {
    {kProphPPE3Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob3Curve, {0, 0, 0}},
    {kProphPPE3Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob4Curve, {0, 0, 0}},
    {kProphPPE3Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE3Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob5Curve, {0, 0, 0}},
};
static const tProphControl kC_PE34_2[] = {
    {kProphPPE4Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob1Curve, {0, 0, 0}},
    {kProphPPE4Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob2Curve, {0, 0, 0}},
    {kProphPPE4Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tProphControl kC_PE34_3[] = {
    {kProphPPE4Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob3Curve, {0, 0, 0}},
    {kProphPPE4Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob4Curve, {0, 0, 0}},
    {kProphPPE4Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPE4Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob5Curve, {0, 0, 0}},
};
static const tProphControl kC_PE34_4[] = {
    {kProphPPE1SW, "PE1 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE1SW, {0, 0, 0}},
    {kProphPPE2SW, "PE2 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE2SW, {0, 0, 0}},
    {kProphPPE3SW, "PE3 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE3SW, {0, 0, 0}},
    {kProphPPE4SW, "PE4 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE4SW, {0, 0, 0}},
    {kProphPPENob1Value, "Knob 1", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPENob2Value, "Knob 2", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPENob3Value, "Knob 3", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPENob4Value, "Knob 4", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPENob5Value, "Knob 5", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kProphPPortamentoSW, "Porta SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PortamentoSW, {0, 0, 0}},
};
static const tProphSection kS_PITCH[] = {
    {"OSC SET", {0.45, 0.60, 0.90}, kC_PITCH_0, COUNT(kC_PITCH_0), .newRow = false, .envelope = NULL},
    {"OSC 1", {0.30, 0.55, 0.85}, kC_PITCH_1, COUNT(kC_PITCH_1), .newRow = true, .envelope = NULL},
    {"OSC 2", {0.30, 0.70, 0.60}, kC_PITCH_2, COUNT(kC_PITCH_2), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_PEG[] = {
    {"PITCH EG", {0.45, 0.60, 0.90}, kC_PEG_0, COUNT(kC_PEG_0), .newRow = false, .envelope = NULL},
    {"BENDER", RGB_SECTION_CONTROL, kC_PEG_1, COUNT(kC_PEG_1), .newRow = true, .envelope = NULL},
    {"PORTAMENTO", RGB_SECTION_CONTROL, kC_PEG_2, COUNT(kC_PEG_2), .newRow = false, .envelope = NULL},
    {"SUB OSC / NOISE", {0.30, 0.62, 0.72}, kC_PEG_3, COUNT(kC_PEG_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_OSC1[] = {
    {"STD", {0.30, 0.55, 0.85}, kC_OSC1_0, COUNT(kC_OSC1_0), .newRow = true, .envelope = NULL},
    {"COMB", {0.30, 0.55, 0.85}, kC_OSC1_1, COUNT(kC_OSC1_1), .newRow = true, .envelope = NULL},
    {"VPM CARRIER", {0.30, 0.55, 0.85}, kC_OSC1_2, COUNT(kC_OSC1_2), .newRow = true, .envelope = NULL},
    {"VPM MODULATOR", {0.30, 0.55, 0.85}, kC_OSC1_3, COUNT(kC_OSC1_3), .newRow = true, .envelope = NULL},
    {"BRASS", {0.30, 0.55, 0.85}, kC_OSC1_4, COUNT(kC_OSC1_4), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_OSC1_5, COUNT(kC_OSC1_5), .newRow = true, .envelope = NULL},
    {"REED", {0.30, 0.55, 0.85}, kC_OSC1_6, COUNT(kC_OSC1_6), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_OSC1_7, COUNT(kC_OSC1_7), .newRow = true, .envelope = NULL},
    {"PLUCK", {0.30, 0.55, 0.85}, kC_OSC1_8, COUNT(kC_OSC1_8), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_OSC1_9, COUNT(kC_OSC1_9), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_OSC1_10, COUNT(kC_OSC1_10), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_OSC2[] = {
    {"STD", {0.30, 0.70, 0.60}, kC_OSC2_0, COUNT(kC_OSC2_0), .newRow = true, .envelope = NULL},
    {"COMB", {0.30, 0.70, 0.60}, kC_OSC2_1, COUNT(kC_OSC2_1), .newRow = true, .envelope = NULL},
    {"VPM CARRIER", {0.30, 0.70, 0.60}, kC_OSC2_2, COUNT(kC_OSC2_2), .newRow = true, .envelope = NULL},
    {"VPM MODULATOR", {0.30, 0.70, 0.60}, kC_OSC2_3, COUNT(kC_OSC2_3), .newRow = true, .envelope = NULL},
    {"MOD", {0.30, 0.70, 0.60}, kC_OSC2_4, COUNT(kC_OSC2_4), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_SHAPE[] = {
    {"OSC 1 WAVE SHAPE", {0.30, 0.55, 0.85}, kC_SHAPE_0, COUNT(kC_SHAPE_0), .newRow = false, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_SHAPE_1, COUNT(kC_SHAPE_1), .newRow = true, .envelope = NULL},
    {"OSC 2 WAVE SHAPE", {0.30, 0.70, 0.60}, kC_SHAPE_2, COUNT(kC_SHAPE_2), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.70, 0.60}, kC_SHAPE_3, COUNT(kC_SHAPE_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_MIXER[] = {
    {"OSC1 > 1", {0.30, 0.62, 0.72}, kC_MIXER_0, COUNT(kC_MIXER_0), .newRow = false, .envelope = NULL},
    {"OSC1 > 2", {0.30, 0.62, 0.72}, kC_MIXER_1, COUNT(kC_MIXER_1), .newRow = false, .envelope = NULL},
    {"OSC2 > 1", {0.30, 0.62, 0.72}, kC_MIXER_2, COUNT(kC_MIXER_2), .newRow = false, .envelope = NULL},
    {"OSC2 > 2", {0.30, 0.62, 0.72}, kC_MIXER_3, COUNT(kC_MIXER_3), .newRow = false, .envelope = NULL},
    {"SUB OSC > 1", {0.30, 0.62, 0.72}, kC_MIXER_4, COUNT(kC_MIXER_4), .newRow = true, .envelope = NULL},
    {"SUB OSC > 2", {0.30, 0.62, 0.72}, kC_MIXER_5, COUNT(kC_MIXER_5), .newRow = false, .envelope = NULL},
    {"NOISE > 1", {0.30, 0.62, 0.72}, kC_MIXER_6, COUNT(kC_MIXER_6), .newRow = false, .envelope = NULL},
    {"NOISE > 2", {0.30, 0.62, 0.72}, kC_MIXER_7, COUNT(kC_MIXER_7), .newRow = false, .envelope = NULL},
    {"FEEDBACK > 1", {0.30, 0.62, 0.72}, kC_MIXER_8, COUNT(kC_MIXER_8), .newRow = true, .envelope = NULL},
    {"FEEDBACK > 2", {0.30, 0.62, 0.72}, kC_MIXER_9, COUNT(kC_MIXER_9), .newRow = false, .envelope = NULL},
};
static const tProphSection kS_FILTER[] = {
    {"ROUTING", {0.90, 0.55, 0.20}, kC_FILTER_0, COUNT(kC_FILTER_0), .newRow = false, .envelope = NULL},
    {"FILTER 1", {0.90, 0.55, 0.20}, kC_FILTER_1, COUNT(kC_FILTER_1), .newRow = false, .envelope = NULL},
    {"", {0.90, 0.55, 0.20}, kC_FILTER_2, COUNT(kC_FILTER_2), .newRow = true, .envelope = NULL},
    {"FILTER 2", {0.90, 0.55, 0.20}, kC_FILTER_3, COUNT(kC_FILTER_3), .newRow = true, .envelope = NULL},
    {"", {0.90, 0.55, 0.20}, kC_FILTER_4, COUNT(kC_FILTER_4), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_AMP[] = {
    {"AMP 1", {0.85, 0.75, 0.25}, kC_AMP_0, COUNT(kC_AMP_0), .newRow = false, .envelope = NULL},
    {"AMP 2", {0.85, 0.75, 0.25}, kC_AMP_1, COUNT(kC_AMP_1), .newRow = true, .envelope = NULL},
    {"AMP EG", {0.85, 0.75, 0.25}, kC_AMP_2, COUNT(kC_AMP_2), .newRow = true, .envelope = &kAmpEgShape},
    {"", {0.85, 0.75, 0.25}, kC_AMP_3, COUNT(kC_AMP_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_EG12[] = {
    {"EG1", {0.70, 0.45, 0.80}, kC_EG12_0, COUNT(kC_EG12_0), .newRow = false, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG12_1, COUNT(kC_EG12_1), .newRow = true, .envelope = NULL},
    {"EG2", {0.70, 0.45, 0.80}, kC_EG12_2, COUNT(kC_EG12_2), .newRow = true, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG12_3, COUNT(kC_EG12_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_EG34[] = {
    {"EG3", {0.70, 0.45, 0.80}, kC_EG34_0, COUNT(kC_EG34_0), .newRow = false, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG34_1, COUNT(kC_EG34_1), .newRow = true, .envelope = NULL},
    {"EG4", {0.70, 0.45, 0.80}, kC_EG34_2, COUNT(kC_EG34_2), .newRow = true, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG34_3, COUNT(kC_EG34_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_LFO[] = {
    {"LFO1", {0.80, 0.55, 0.85}, kC_LFO_0, COUNT(kC_LFO_0), .newRow = false, .envelope = NULL},
    {"LFO2", {0.80, 0.55, 0.85}, kC_LFO_1, COUNT(kC_LFO_1), .newRow = true, .envelope = NULL},
    {"LFO3", {0.80, 0.55, 0.85}, kC_LFO_2, COUNT(kC_LFO_2), .newRow = true, .envelope = NULL},
    {"LFO4", {0.80, 0.55, 0.85}, kC_LFO_3, COUNT(kC_LFO_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_EFFECTS[] = {
    {"DISTORTION", {0.65, 0.55, 0.85}, kC_EFFECTS_0, COUNT(kC_EFFECTS_0), .newRow = false, .envelope = NULL},
    {"WAH", {0.65, 0.55, 0.85}, kC_EFFECTS_1, COUNT(kC_EFFECTS_1), .newRow = false, .envelope = NULL},
    {"CHORUS / FLANGER", {0.65, 0.55, 0.85}, kC_EFFECTS_2, COUNT(kC_EFFECTS_2), .newRow = true, .envelope = NULL},
    {"SELECT", {0.65, 0.55, 0.85}, kC_EFFECTS_3, COUNT(kC_EFFECTS_3), .newRow = false, .envelope = NULL},
    {"DELAY", {0.65, 0.55, 0.85}, kC_EFFECTS_4, COUNT(kC_EFFECTS_4), .newRow = true, .envelope = NULL},
    {"REVERB", {0.65, 0.55, 0.85}, kC_EFFECTS_5, COUNT(kC_EFFECTS_5), .newRow = false, .envelope = NULL},
    {"EQ", {0.65, 0.55, 0.85}, kC_EFFECTS_6, COUNT(kC_EFFECTS_6), .newRow = true, .envelope = NULL},
    {"OUTPUT", {0.65, 0.55, 0.85}, kC_EFFECTS_7, COUNT(kC_EFFECTS_7), .newRow = false, .envelope = NULL},
};
static const tProphSection kS_COMMON[] = {
    {"COMMON", RGB_SECTION_PLAY, kC_COMMON_0, COUNT(kC_COMMON_0), .newRow = false, .envelope = NULL},
    {"CONTROLLERS", RGB_SECTION_CONTROL, kC_COMMON_1, COUNT(kC_COMMON_1), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_PE12[] = {
    {"PE1", {0.55, 0.80, 0.85}, kC_PE12_0, COUNT(kC_PE12_0), .newRow = false, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE12_1, COUNT(kC_PE12_1), .newRow = true, .envelope = NULL},
    {"PE2", {0.55, 0.80, 0.85}, kC_PE12_2, COUNT(kC_PE12_2), .newRow = true, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE12_3, COUNT(kC_PE12_3), .newRow = true, .envelope = NULL},
};
static const tProphSection kS_PE34[] = {
    {"PE3", {0.55, 0.80, 0.85}, kC_PE34_0, COUNT(kC_PE34_0), .newRow = false, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE34_1, COUNT(kC_PE34_1), .newRow = true, .envelope = NULL},
    {"PE4", {0.55, 0.80, 0.85}, kC_PE34_2, COUNT(kC_PE34_2), .newRow = true, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE34_3, COUNT(kC_PE34_3), .newRow = true, .envelope = NULL},
    {"PERFORMANCE", {0.55, 0.80, 0.85}, kC_PE34_4, COUNT(kC_PE34_4), .newRow = true, .envelope = NULL},
};

// notes §20: the sections an oscillator model owns, shown only while the OSC Set puts that model in that slot
const tProphModelSection gProphModelSections[] = {
    {&kS_OSC1[0], 1, kProphModelStd},
    {&kS_OSC1[1], 1, kProphModelComb},
    {&kS_OSC1[2], 1, kProphModelVpm},
    {&kS_OSC1[3], 1, kProphModelVpm},
    {&kS_OSC1[4], 1, kProphModelBrass},
    {&kS_OSC1[5], 1, kProphModelBrass},
    {&kS_OSC1[6], 1, kProphModelReed},
    {&kS_OSC1[7], 1, kProphModelReed},
    {&kS_OSC1[8], 1, kProphModelPluck},
    {&kS_OSC1[9], 1, kProphModelPluck},
    {&kS_OSC1[10], 1, kProphModelPluck},
    {&kS_OSC2[0], 2, kProphModelStd},
    {&kS_OSC2[1], 2, kProphModelComb},
    {&kS_OSC2[2], 2, kProphModelVpm},
    {&kS_OSC2[3], 2, kProphModelVpm},
    {&kS_OSC2[4], 2, kProphModelMod},
};
const uint32_t gProphModelSectionCount = sizeof(gProphModelSections) / sizeof(gProphModelSections[0]);

const tProphPage gProphPages[] = {
    {"PITCH", kS_PITCH, COUNT(kS_PITCH)},
    {"P.EG", kS_PEG, COUNT(kS_PEG)},
    {"OSC 1", kS_OSC1, COUNT(kS_OSC1)},
    {"OSC 2", kS_OSC2, COUNT(kS_OSC2)},
    {"SHAPE", kS_SHAPE, COUNT(kS_SHAPE)},
    {"MIXER", kS_MIXER, COUNT(kS_MIXER)},
    {"FILTER", kS_FILTER, COUNT(kS_FILTER)},
    {"AMP", kS_AMP, COUNT(kS_AMP)},
    {"EG 1/2", kS_EG12, COUNT(kS_EG12)},
    {"EG 3/4", kS_EG34, COUNT(kS_EG34)},
    {"LFO", kS_LFO, COUNT(kS_LFO)},
    {"EFFECTS", kS_EFFECTS, COUNT(kS_EFFECTS)},
    {"COMMON", kS_COMMON, COUNT(kS_COMMON)},
    {"PE 1/2", kS_PE12, COUNT(kS_PE12)},
    {"PE 3/4", kS_PE34, COUNT(kS_PE34)},
    {"CONTROL", kControllersPage, COUNT(kControllersPage)},
    {"ARP", kArpPage, COUNT(kArpPage)},
    {"PANEL", NULL, 0},   // PROPH_FRONT_PAGE
    {"GLOBAL", kGlobalPage, COUNT(kGlobalPage)},
};
const uint32_t gProphPageCount = COUNT(gProphPages);
