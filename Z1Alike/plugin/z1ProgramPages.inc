// The Prophecy's program parameters - notes §19. Written from the instrument's parameter list; keep in step with it.

static const char *const kModSources[] = {"Off", "EG1", "EG2", "EG3", "EG4", "Pitch EG", "Amp EG", "LFO1", "LFO2", "LFO3", "LFO4", "Portamento", "Note No.", "Velocity", "Pitch Bender", "After Touch", "CC#0", "CC#1", "CC#2", "CC#3", "CC#4", "CC#5", "CC#6", "CC#7", "CC#8", "CC#9", "CC#10", "CC#11", "CC#12", "CC#13", "CC#14", "CC#15", "CC#16", "CC#17", "CC#18", "CC#19", "CC#20", "CC#21", "CC#22", "CC#23", "CC#24", "CC#25", "CC#26", "CC#27", "CC#28", "CC#29", "CC#30", "CC#31", "CC#32", "CC#33", "CC#34", "CC#35", "CC#36", "CC#37", "CC#38", "CC#39", "CC#40", "CC#41", "CC#42", "CC#43", "CC#44", "CC#45", "CC#46", "CC#47", "CC#48", "CC#49", "CC#50", "CC#51", "CC#52", "CC#53", "CC#54", "CC#55", "CC#56", "CC#57", "CC#58", "CC#59", "CC#60", "CC#61", "CC#62", "CC#63", "CC#64", "CC#65", "CC#66", "CC#67", "CC#68", "CC#69", "CC#70", "CC#71", "CC#72", "CC#73", "CC#74", "CC#75", "CC#76", "CC#77", "CC#78", "CC#79", "CC#80", "CC#81", "CC#82", "CC#83", "CC#84", "CC#85", "CC#86", "CC#87", "CC#88", "CC#89", "CC#90", "CC#91", "CC#92", "CC#93", "CC#94", "CC#95"};
static const char *const kLfoWaves[] = {"SIN 0", "SIN 180", "COS 0", "COS 180", "TRI 0", "TRI 90", "TRI 180", "TRI 270", "SAW UP 0", "SAW UP 180", "SAW DN 0", "SAW DN 180", "SQR 0", "SQR 180", "RANDOM 1", "RANDOM 2", "RANDOM 3", "RANDOM 4", "RANDOM 5", "RANDOM 6", "Growl", "Gtr Vibrato", "Step TRI", "Step SAW", "Step TRI4", "Step SAW6", "Exp SAW UP", "Exp SAW DN", "Exp TRI", "Str Vibrato"};
static const char *const kN_ProgramCategory[] = {"HardLeed", "SoftLeed", "SynthBss", "RealBass", "GtrPluck", "Brass", "Reed", "Wind", "Bell", "Keyboard", "Perc", "Motion", "SFX/etc.", "Arpeggio", "UserGrp1", "UserGrp2"};
static const char *const kN_UserCategory[] = {"HardLeed", "SoftLeed", "SynthBss", "RealBass", "GtrPluck", "Brass", "Reed", "Wind", "Bell", "Keyboard", "Perc", "Motion", "SFX/etc.", "Arpeggio", "UserGrp1", "UserGrp2"};
static const char *const kN_OscillatorMode[] = {"SOLO"};
static const char *const kN_Hold[] = {"OFF", "ON"};   // z1Voices notes §42
static const char *const kN_KeyPriority[] = {"LAST", "HIGH", "LOW"};   // z1Voices notes §42
static const char *const kN_PitchBenderStep[] = {"OFF", "1/8", "1/4", "1/2", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"};   // z1Voices notes §36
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

// where each sits in a program (z1Patch notes §9): byte, bit field, its lowest value, and the oscillator model it
// belongs to in which slot (0: every program)
const tZ1Field gZ1Fields[] = {
    {kZ1PProgramCategory, 16, 0, 4, 0, 0, kZ1ModelAny},
    {kZ1PUserCategory, 16, 4, 4, 0, 0, kZ1ModelAny},
    {kZ1POscillatorMode, 17, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PHold, 17, 3, 1, 0, 0, kZ1ModelAny},
    {kZ1PKeyPriority, 17, 4, 2, 0, 0, kZ1ModelAny},
    {kZ1PTriggerModeRetriggerVelocityControl, 17, 6, 2, 0, 0, kZ1ModelAny},
    {kZ1PThresholdVelocity, 18, 0, 7, 1, 0, kZ1ModelAny},
    {kZ1PAboveBelow, 18, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PScaleKey, 19, 0, 4, 0, 0, kZ1ModelAny},
    {kZ1PScaleType, 19, 4, 4, 0, 0, kZ1ModelAny},
    {kZ1PRandomPitchIntensity, 20, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG1StartLevel, 22, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1AttackTime, 23, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG1AttackLevel, 24, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1DecayTime, 25, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG1BreakPoint, 26, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1SlopeTime, 27, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG1SustainLevel, 28, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1ReleaseTime, 29, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG1ReleaseLevel, 30, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1TimeKBDTRKAttackTime, 31, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1TimeKBDTRKDecayTime, 32, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1TimeKBDTRKSlopeTime, 33, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1TimeKBDTRKReleaseTime, 34, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1VelocityControlLevel, 35, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1VelocityControlAttackTime, 36, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1VelocityControlDecayTime, 37, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1VelocityControlSlopeTime, 38, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG1VelocityControlReleaseTime, 39, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2StartLevel, 40, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2AttackTime, 41, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG2AttackLevel, 42, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2DecayTime, 43, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG2BreakPoint, 44, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2SlopeTime, 45, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG2SustainLevel, 46, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2ReleaseTime, 47, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG2ReleaseLevel, 48, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2TimeKBDTRKAttackTime, 49, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2TimeKBDTRKDecayTime, 50, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2TimeKBDTRKSlopeTime, 51, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2TimeKBDTRKReleaseTime, 52, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2VelocityControlLevel, 53, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2VelocityControlAttackTime, 54, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2VelocityControlDecayTime, 55, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2VelocityControlSlopeTime, 56, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG2VelocityControlReleaseTime, 57, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3StartLevel, 58, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3AttackTime, 59, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG3AttackLevel, 60, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3DecayTime, 61, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG3BreakPoint, 62, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3SlopeTime, 63, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG3SustainLevel, 64, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3ReleaseTime, 65, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG3ReleaseLevel, 66, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3TimeKBDTRKAttackTime, 67, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3TimeKBDTRKDecayTime, 68, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3TimeKBDTRKSlopeTime, 69, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3TimeKBDTRKReleaseTime, 70, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3VelocityControlLevel, 71, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3VelocityControlAttackTime, 72, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3VelocityControlDecayTime, 73, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3VelocityControlSlopeTime, 74, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG3VelocityControlReleaseTime, 75, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4StartLevel, 76, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4AttackTime, 77, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG4AttackLevel, 78, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4DecayTime, 79, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG4BreakPoint, 80, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4SlopeTime, 81, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG4SustainLevel, 82, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4ReleaseTime, 83, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PEG4ReleaseLevel, 84, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4TimeKBDTRKAttackTime, 85, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4TimeKBDTRKDecayTime, 86, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4TimeKBDTRKSlopeTime, 87, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4TimeKBDTRKReleaseTime, 88, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4VelocityControlLevel, 89, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4VelocityControlAttackTime, 90, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4VelocityControlDecayTime, 91, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4VelocityControlSlopeTime, 92, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PEG4VelocityControlReleaseTime, 93, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1WaveForm, 94, 0, 5, 0, 0, kZ1ModelAny},
    {kZ1PLFO1KeySyncSW, 94, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PLFO1Mode, 94, 5, 2, 0, 0, kZ1ModelAny},
    {kZ1PLFO1Frequency, 95, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO1FrequencyKBDTRK, 96, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1FrequencyCCn1Control, 97, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1FrequencyModSource, 98, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO1FrequencyModIntensity, 99, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1Offset, 100, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1AmplitudeModSource, 101, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO1AmplitudeModIntensity, 102, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO1Delay, 103, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO1FadeIn, 104, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2WaveForm, 105, 0, 5, 0, 0, kZ1ModelAny},
    {kZ1PLFO2KeySyncSW, 105, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PLFO2Mode, 105, 5, 2, 0, 0, kZ1ModelAny},
    {kZ1PLFO2Frequency, 106, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO2FrequencyKBDTRK, 107, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2FrequencyCCn1Control, 108, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2FrequencyModSource, 109, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO2FrequencyModIntensity, 110, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2Offset, 111, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2AmplitudeModSource, 112, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO2AmplitudeModIntensity, 113, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO2Delay, 114, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO2FadeIn, 115, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3WaveForm, 116, 0, 5, 0, 0, kZ1ModelAny},
    {kZ1PLFO3KeySyncSW, 116, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PLFO3Mode, 116, 5, 2, 0, 0, kZ1ModelAny},
    {kZ1PLFO3Frequency, 117, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO3FrequencyKBDTRK, 118, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3FrequencyCCn1Control, 119, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3FrequencyModSource, 120, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO3FrequencyModIntensity, 121, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3Offset, 122, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3AmplitudeModSource, 123, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO3AmplitudeModIntensity, 124, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO3Delay, 125, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO3FadeIn, 126, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4WaveForm, 127, 0, 5, 0, 0, kZ1ModelAny},
    {kZ1PLFO4KeySyncSW, 127, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PLFO4Mode, 127, 5, 2, 0, 0, kZ1ModelAny},
    {kZ1PLFO4Frequency, 128, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO4FrequencyKBDTRK, 129, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4FrequencyCCn1Control, 130, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4FrequencyModSource, 131, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO4FrequencyModIntensity, 132, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4Offset, 133, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4AmplitudeModSource, 134, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO4AmplitudeModIntensity, 135, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PLFO4Delay, 136, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PLFO4FadeIn, 137, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSCSet, 138, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPitchEGStartLevel, 139, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGAttackTime, 140, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPitchEGAttackLevel, 141, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGDecayTime, 142, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPitchEGBreakPoint, 143, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGSlopeTime, 144, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPitchEGReleaseTime, 146, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPitchEGReleaseLevel, 147, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGKBDTRKLevel, 148, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGKBDTRKTime, 149, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGVelocityControlLevel, 150, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchEGVelocityControlTime, 151, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PPitchBenderIntensityPlusX, 152, 0, 8, -60, 0, kZ1ModelAny},
    {kZ1PPitchBenderIntensityMinusX, 153, 0, 8, -60, 0, kZ1ModelAny},
    {kZ1PPitchBenderStepPlusX, 154, 0, 4, 0, 0, kZ1ModelAny},
    {kZ1PPitchBenderStepMinusX, 154, 4, 4, 0, 0, kZ1ModelAny},
    {kZ1PAfterTouchBending, 155, 0, 8, -12, 0, kZ1ModelAny},
    {kZ1PPortamentoFingeredMode, 156, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PPortamentoTime, 156, 0, 7, 0, 0, kZ1ModelAny},
    {kZ1PPortamentoTimeVelocityControl, 157, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1FrequencyOffset, 161, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchSlopeLowKey, 162, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1PitchSlopeHighKey, 163, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1PitchSlopeLowerSlope, 164, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchSlopeHigherSlope, 165, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchModLFO, 166, 0, 8, 7, 0, kZ1ModelAny},
    {kZ1POSC1PitchModLFOIntensity, 167, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchModLFOIntATControl, 168, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchModLFOIntCCn1Control, 169, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1PitchModSrource, 170, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1PitchModIntensity, 171, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2FrequencyOffset, 209, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchSlopeLowKey, 210, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2PitchSlopeHighKey, 211, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2PitchSlopeLowerSlope, 212, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchSlopeHigherSlope, 213, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchModLFO, 214, 0, 8, 7, 0, kZ1ModelAny},
    {kZ1POSC2PitchModLFOIntensity, 215, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchModLFOIntATControl, 216, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchModLFOIntCCn1Control, 217, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2PitchModSrource, 218, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2PitchModIntensity, 219, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PSubOSCPitchSource, 254, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1PSubOSCRelativeSemiTone, 254, 0, 7, -24, 0, kZ1ModelAny},
    {kZ1PSubOSCRelativeFineTune, 255, 0, 8, -50, 0, kZ1ModelAny},
    {kZ1PSubOSCWaveForm, 256, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseLPFFrequency, 257, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseLPFFrequencyKBDTRK, 258, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeInputGain, 259, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeInputGainModSource, 260, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeInputGainModIntensity, 261, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeInputOffset, 262, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeFeedbackLevel, 265, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeCrossLoopLevel, 266, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeTableSelect, 267, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShape, 267, 0, 7, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeModSource, 268, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeModIntensity, 269, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeOutputGain, 270, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1WaveShapeThruGain, 271, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeInputGain, 272, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeInputGainModSource, 273, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeInputGainModIntensity, 274, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeInputOffset, 275, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeFeedbackLevel, 278, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeCrossLoopLevel, 279, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeTableSelect, 280, 7, 1, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShape, 280, 0, 7, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeModSource, 281, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeModIntensity, 282, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeOutputGain, 283, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2WaveShapeThruGain, 284, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1MixerOutput1LevelModSource, 286, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1MixerOutput1LevelModIntensity, 287, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC1MixerOutput2Level, 288, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1MixerOutput2LevelModSource, 289, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC1MixerOutput2LevelModIntensity, 290, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput1Level, 291, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput1LevelModSource, 292, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput1LevelModIntensity, 293, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput2Level, 294, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput2LevelModSource, 295, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POSC2MixerOutput2LevelModIntensity, 296, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput1Level, 297, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput1LevelModSource, 298, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput1LevelModIntensity, 299, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput2Level, 300, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput2LevelModSource, 301, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PSubOSCMixerOutput2LevelModIntensity, 302, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput1Level, 303, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput1LevelModSource, 304, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput1LevelModIntensity, 305, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput2Level, 306, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput2LevelModSource, 307, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PNoiseMixerOutput2LevelModIntensity, 308, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput1Level, 309, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput1LevelModSource, 310, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput1LevelModIntensity, 311, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput2Level, 312, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput2LevelModSource, 313, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFeedbackMixerOutput2LevelModIntensity, 314, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilterRouting, 315, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyKBDTRKLowKey, 319, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyKBDTRKHighKey, 320, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity, 321, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity, 322, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModEG, 323, 0, 8, 1, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModEGInt, 324, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModLFO, 325, 0, 8, 7, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModLFOInt, 326, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModSource, 327, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter1CutoffFrequencyModIntensity, 328, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter1ResonanceModSource, 330, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter1ResonanceModIntensity, 331, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2FilterType, 332, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2InputTrim, 333, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequency, 334, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyKBDTRKLowKey, 335, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyKBDTRKHighKey, 336, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity, 337, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity, 338, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModEG, 339, 0, 8, 1, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModEGInt, 340, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModLFO, 341, 0, 8, 7, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModLFOInt, 342, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModSource, 343, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2CutoffFrequencyModIntensity, 344, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PFilter2Resonance, 345, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2ResonanceModSource, 346, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFilter2ResonanceModIntensity, 347, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp1Amplitude, 348, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeKBDTRKLowKey, 349, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeKBDTRKHighKey, 350, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeKBDTRKLowerIntensity, 351, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeKBDTRKHigherIntensity, 352, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeModEG, 353, 0, 8, 1, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeModEGIntensity, 354, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeModSource, 355, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp1AmplitudeModIntensity, 356, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp2Amplitude, 357, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeKBDTRKLowKey, 358, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeKBDTRKHighKey, 359, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeKBDTRKLowerIntensity, 360, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeKBDTRKHigherIntensity, 361, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeModEG, 362, 0, 8, 1, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeModEGIntensity, 363, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeModSource, 364, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PAmp2AmplitudeModIntensity, 365, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGKBDTRKAttackTime, 375, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGKBDTRKDecayTime, 376, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGKBDTRKSlopeTime, 377, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGKBDTRKReleaseTime, 378, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGVelocityControlLevel, 379, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGVelocityControlAttackTime, 380, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGVelocityControlDecayTime, 381, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGVelocityControlSlopeTime, 382, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PAmpEGVelocityControlReleaseTime, 383, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PDistortionGain, 384, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDistortionTone, 387, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDistortionLevel, 388, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDistortionEffectBalance, 389, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDistortionEffectBalanceModSource, 390, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDistortionEffectBalanceModIntensity, 391, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PWahResonance, 392, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahLowFrequency, 393, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahHighFrequency, 394, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahSweepSource, 395, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahSweepDirection, 396, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahLevel, 397, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahEffectBalance, 398, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahEffectBalanceModSource, 399, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWahEffectBalanceModIntensity, 400, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PDelayReverbSelect, 401, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerDelayTime, 402, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerFeedback, 403, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PChorusFlangerLFOSelect, 404, 0, 8, 7, 0, kZ1ModelAny},
    {kZ1PChorusFlangerDepth, 405, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerDepthModSource, 406, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerDepthModIntensity, 407, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerEffectBalance, 408, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerEffectBalanceModSource, 409, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PChorusFlangerEffectBalanceModIntensity, 410, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PDelayTime, 411, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDelayFeedback, 412, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDelayHighDump, 413, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDelayEffectBalance, 414, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDelayEffectBalanceModSource, 415, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PDelayEffectBalanceModIntensity, 416, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1PReverbPreDelay, 417, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PReverbTime, 418, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PReverbHighDump, 419, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PReverbEffectBalance, 420, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PReverbEffectBalanceModSource, 421, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PReverbEffectBalanceModIntensity, 422, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1P2BandPEQHighFreq, 423, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1P2BandPEQHighQ, 424, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1P2BandPEQHighGain, 425, 0, 8, -18, 0, kZ1ModelAny},
    {kZ1P2BandPEQLowFreq, 426, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1P2BandPEQLowQ, 427, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1P2BandPEQLowGain, 428, 0, 8, -18, 0, kZ1ModelAny},
    {kZ1POutputPanpot, 429, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POutputPanpotModSource, 430, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1POutputPanpotModIntensity, 431, 0, 8, -99, 0, kZ1ModelAny},
    {kZ1POsc2StdOSCWaveSelect, 220, 0, 8, 0, 2, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveEdge, 221, 0, 8, 0, 2, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveLevel, 222, 0, 8, 0, 2, kZ1ModelStd},
    {kZ1POsc2StdOSCRampWaveLevel, 223, 0, 8, 0, 2, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveForm, 224, 0, 8, -99, 2, kZ1ModelStd},
    {kZ1POsc1StdOSCWaveFormModLFO, 177, 0, 8, 7, 1, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveFormModLFO, 225, 0, 8, 7, 2, kZ1ModelStd},
    {kZ1POsc1StdOSCWaveFormModLFOIntensity, 178, 0, 8, -99, 1, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveFormModLFOIntensity, 226, 0, 8, -99, 2, kZ1ModelStd},
    {kZ1POsc1StdOSCWaveFormModSource, 179, 0, 8, 0, 1, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveFormModSource, 227, 0, 8, 0, 2, kZ1ModelStd},
    {kZ1POsc1StdOSCWaveFormModIntensity, 180, 0, 8, -99, 1, kZ1ModelStd},
    {kZ1POsc2StdOSCWaveFormModIntensity, 228, 0, 8, -99, 2, kZ1ModelStd},
    {kZ1POsc1CombFilterOSCNoiseLevel, 172, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCNoiseLevel, 220, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCInputWaveForm, 173, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCInputWaveForm, 221, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCInputWaveLevel, 174, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCInputWaveLevel, 222, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCInputGain, 175, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCInputGain, 223, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCCombFilterFeedback, 176, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCCombFilterFeedback, 224, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCFeedbackModEG, 177, 0, 8, 1, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCFeedbackModEG, 225, 0, 8, 1, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCFeedbackModEGIntensity, 178, 0, 8, -99, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCFeedbackModEGIntensity, 226, 0, 8, -99, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCFeedbackModSource, 179, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCFeedbackModSource, 227, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCFeedbackModIntensity, 180, 0, 8, -99, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCFeedbackModIntensity, 228, 0, 8, -99, 2, kZ1ModelComb},
    {kZ1POsc1CombFilterOSCLoopLPFFrequency, 181, 0, 8, 0, 1, kZ1ModelComb},
    {kZ1POsc2CombFilterOSCLoopLPFFrequency, 229, 0, 8, 0, 2, kZ1ModelComb},
    {kZ1POsc1VPMOSCCarrierWave, 172, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierWave, 220, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierLevel, 173, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierLevel, 221, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierLevelModEG, 174, 0, 8, 1, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierLevelModEG, 222, 0, 8, 1, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierLevelModEGIntensity, 175, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierLevelModEGIntensity, 223, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierLevelModSource, 176, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierLevelModSource, 224, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierLevelModIntensity, 177, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierLevelModIntensity, 225, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierTableShape, 178, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierTableShape, 226, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierTableShapeModLFO, 179, 0, 8, 7, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierTableShapeModLFO, 227, 0, 8, 7, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierTableShapeModLFOIntensity, 180, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierTableShapeModLFOIntensity, 228, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierTableShapeModSource, 181, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierTableShapeModSource, 229, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierTableShapeModIntensity, 182, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierTableShapeModIntensity, 230, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCCarrierFeedbackGain, 183, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCCarrierFeedbackGain, 231, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorFrequencySemiTone, 184, 0, 8, -12, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorFrequencySemiTone, 232, 0, 8, -12, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorFrequencyFineTune, 185, 0, 8, -50, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorFrequencyFineTune, 233, 0, 8, -50, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorPitchKeyboardTrack, 186, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorPitchKeyboardTrack, 234, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorPitchModSource, 187, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorPitchModSource, 235, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorPitchModIntensity, 188, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorPitchModIntensity, 236, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorWave, 189, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorWave, 237, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevel, 190, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevel, 238, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevelModEG, 191, 0, 8, 1, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevelModEG, 239, 0, 8, 1, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevelModEGInt, 192, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevelModEGInt, 240, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevelModEGIntKTrk, 193, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevelModEGIntKTrk, 241, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevelModSource, 194, 0, 8, 0, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevelModSource, 242, 0, 8, 0, 2, kZ1ModelVpm},
    {kZ1POsc1VPMOSCModulatorLevelModIntensity, 195, 0, 8, -99, 1, kZ1ModelVpm},
    {kZ1POsc2VPMOSCModulatorLevelModIntensity, 243, 0, 8, -99, 2, kZ1ModelVpm},
    {kZ1POsc2ModOSCModulationType, 220, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCInputSelect, 221, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCRingCarrierSelect, 222, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossCarrierSelect, 223, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossModulationDepth, 224, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossModDepthModEG, 225, 0, 8, 1, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossModDepthModEGIntensity, 226, 0, 8, -99, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossModDepthModSource, 227, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCCrossModDepthModIntensity, 228, 0, 8, -99, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCSyncSlaveWaveSelect, 229, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc2ModOSCSyncModulatorShape, 230, 0, 8, 0, 2, kZ1ModelMod},
    {kZ1POsc1BrassOSCInstrumentType, 172, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCSmoothBendingController, 173, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCSmoothBendingIntensity, 174, 0, 6, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCSmoothBendingDirection, 174, 6, 2, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureEG, 175, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureEGIntensity, 176, 0, 8, -99, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureEGIntModSource, 177, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureEGIntModIntensity, 178, 0, 8, -99, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureLFO, 179, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureLFOIntensity, 180, 0, 8, -99, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureModSource, 181, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCPressureModIntensity, 182, 0, 8, -99, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCLipCharactor, 185, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCLipCharactorModSource, 186, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCLipCharactorModIntensity, 187, 0, 8, -99, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCBellType, 190, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCBellTone, 191, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCBellResonance, 192, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1BrassOSCNoiseLevel, 193, 0, 8, 0, 1, kZ1ModelBrass},
    {kZ1POsc1ReedOSCInstrumentType, 172, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCSmoothBendingController, 173, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCSmoothBendingIntensity, 174, 0, 6, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCSmoothBendingDirection, 174, 6, 2, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureEG, 175, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureEGIntensity, 176, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureEGIntModSource, 177, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureEGIntModIntensity, 178, 0, 8, -99, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureLFO, 179, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureLFOIntensity, 180, 0, 8, -99, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureModSource, 181, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCPressureModIntensity, 182, 0, 8, -99, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCReedModSource, 185, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCReedModIntensity, 186, 0, 8, -99, 1, kZ1ModelReed},
    {kZ1POsc1ReedOSCNoiseLevel, 190, 0, 8, 0, 1, kZ1ModelReed},
    {kZ1POsc1PluckOSCAttackLevel, 172, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackLevelVelocityControl, 173, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseLevel, 174, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseLevelVelControl, 175, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseFilterType, 176, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseFilterFc, 177, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseFilterFcVelCtl, 178, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackNoiseFilterResonance, 179, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackCurveUp, 180, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackCurveUpVelocityCtl, 181, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackCurveDown, 182, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackCurveDownVelocityCtl, 183, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCAttackEdge, 184, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringPosition, 185, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringPositionVelocityCtl, 186, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringPositionModSource, 187, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringPositionModIntensity, 188, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringLoss, 189, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringLossKeyboardTrack, 190, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringLossModSource, 191, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCStringLossModIntensity, 192, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCInharmonicityAmount, 193, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCInharmonicityKeyboardTrack, 194, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCDecay, 195, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCDecayKeyboardTrack, 196, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCRelease, 197, 0, 8, 0, 1, kZ1ModelPluck},
    {kZ1POsc1PluckOSCReleaseKeyboardTrack, 198, 0, 8, -99, 1, kZ1ModelPluck},
    {kZ1PWheel1, 435, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWheel2, 436, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWheel3Plus, 437, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PWheel3Minus, 438, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PRibbonX, 439, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PRibbonZ, 440, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFootPedal, 441, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PFootSW, 442, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PRibbonXValiableCenterPoint, 443, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob1Parameter, 444, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob1LeftValue, 445, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob1RightValue, 446, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob1Curve, 447, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob2Parameter, 448, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob2LeftValue, 449, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob2RightValue, 450, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob2Curve, 451, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob3Parameter, 452, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob3LeftValue, 453, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob3RightValue, 454, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob3Curve, 455, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob4Parameter, 456, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob4LeftValue, 457, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob4RightValue, 458, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob4Curve, 459, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob5Parameter, 460, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob5LeftValue, 461, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob5RightValue, 462, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1Knob5Curve, 463, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob1Parameter, 464, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob1LeftValue, 465, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob1RightValue, 466, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob1Curve, 467, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob2Parameter, 468, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob2LeftValue, 469, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob2RightValue, 470, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob2Curve, 471, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob3Parameter, 472, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob3LeftValue, 473, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob3RightValue, 474, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob3Curve, 475, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob4Parameter, 476, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob4LeftValue, 477, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob4RightValue, 478, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob4Curve, 479, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob5Parameter, 480, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob5LeftValue, 481, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob5RightValue, 482, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE2Knob5Curve, 483, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob1Parameter, 484, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob1LeftValue, 485, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob1RightValue, 486, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob1Curve, 487, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob2Parameter, 488, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob2LeftValue, 489, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob2RightValue, 490, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob2Curve, 491, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob3Parameter, 492, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob3LeftValue, 493, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob3RightValue, 494, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob3Curve, 495, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob4Parameter, 496, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob4LeftValue, 497, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob4RightValue, 498, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob4Curve, 499, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob5Parameter, 500, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob5LeftValue, 501, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob5RightValue, 502, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE3Knob5Curve, 503, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob1Parameter, 504, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob1LeftValue, 505, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob1RightValue, 506, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob1Curve, 507, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob2Parameter, 508, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob2LeftValue, 509, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob2RightValue, 510, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob2Curve, 511, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob3Parameter, 512, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob3LeftValue, 513, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob3RightValue, 514, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob3Curve, 515, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob4Parameter, 516, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob4LeftValue, 517, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob4RightValue, 518, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob4Curve, 519, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob5Parameter, 520, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob5LeftValue, 521, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob5RightValue, 522, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE4Knob5Curve, 523, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPE1SW, 524, 0, 1, 0, 0, kZ1ModelAny},
    {kZ1PPE2SW, 524, 1, 1, 0, 0, kZ1ModelAny},
    {kZ1PPE3SW, 524, 2, 1, 0, 0, kZ1ModelAny},
    {kZ1PPE4SW, 524, 3, 1, 0, 0, kZ1ModelAny},
    {kZ1PPENob1Value, 525, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPENob2Value, 526, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPENob3Value, 527, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPENob4Value, 528, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPENob5Value, 529, 0, 8, 0, 0, kZ1ModelAny},
    {kZ1PPortamentoSW, 530, 0, 8, 0, 0, kZ1ModelAny},
};
const uint32_t gZ1FieldCount = sizeof(gZ1Fields) / sizeof(gZ1Fields[0]);

static const tZ1Control kC_PITCH_0[] = {
    {kZ1POSCSet, "Set", eSynthLibControlChoice, 11, 0.0, 1.0, NULL, kN_OSCSet, {0, 0, 0}},
};
static const tZ1Control kC_PITCH_1[] = {
    {kZ1ParamOsc1Octave, "Octave", eSynthLibControlDial, 4, -2.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc1Semitone, "Semi", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc1Fine, "Fine", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1FrequencyOffset, "Freq Ofs", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchSlopeLowKey, "Low Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1PitchSlopeHighKey, "High Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1PitchSlopeLowerSlope, "Lo Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchSlopeHigherSlope, "Hi Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_OSC1PitchModLFO, {0, 0, 0}},
    {kZ1POSC1PitchModLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchModLFOIntATControl, "LFO AT", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchModLFOIntCCn1Control, "LFO CC1", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1PitchModSrource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1PitchModSrource, {0, 0, 0}},
    {kZ1POSC1PitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_PITCH_2[] = {
    {kZ1ParamOsc2Octave, "Octave", eSynthLibControlDial, 4, -2.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Semitone, "Semi", eSynthLibControlDial, 24, -12.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamOsc2Fine, "Fine", eSynthLibControlDial, 127, -64.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2FrequencyOffset, "Freq Ofs", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchSlopeLowKey, "Low Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2PitchSlopeHighKey, "High Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2PitchSlopeLowerSlope, "Lo Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchSlopeHigherSlope, "Hi Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_OSC2PitchModLFO, {0, 0, 0}},
    {kZ1POSC2PitchModLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchModLFOIntATControl, "LFO AT", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchModLFOIntCCn1Control, "LFO CC1", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2PitchModSrource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2PitchModSrource, {0, 0, 0}},
    {kZ1POSC2PitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_PEG_0[] = {
    {kZ1PPitchEGStartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGAttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPitchEGAttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGDecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPitchEGBreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGSlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPitchEGReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPitchEGReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGKBDTRKLevel, "Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGKBDTRKTime, "Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGVelocityControlLevel, "Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchEGVelocityControlTime, "Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_PEG_1[] = {
    {kZ1PPitchBenderIntensityPlusX, "Int (+X)", eSynthLibControlDial, 72, -60.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchBenderIntensityMinusX, "Int (-X)", eSynthLibControlDial, 72, -60.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PPitchBenderStepPlusX, "Step (+X)", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_PitchBenderStep, {0, 0, 0}},
    {kZ1PPitchBenderStepMinusX, "Step (-X)", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_PitchBenderStep, {0, 0, 0}},
    {kZ1PAfterTouchBending, "AT Bend", eSynthLibControlDial, 24, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_PEG_2[] = {
    {kZ1PPortamentoFingeredMode, "Fingered", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PortamentoFingeredMode, {0, 0, 0}},
    {kZ1PPortamentoTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPortamentoTimeVelocityControl, "Vel Time", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_PEG_3[] = {
    {kZ1PSubOSCPitchSource, "Pitch Src", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_SubOSCPitchSource, {0, 0, 0}},
    {kZ1PSubOSCRelativeSemiTone, "Semi", eSynthLibControlDial, 48, -24.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PSubOSCRelativeFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PSubOSCWaveForm, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_SubOSCWaveForm, {0, 0, 0}},
    {kZ1PNoiseLPFFrequency, "Nse LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PNoiseLPFFrequencyKBDTRK, "LPF Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_0[] = {
    {kZ1ParamStdWave, "Wave", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOsc1Shapes, {0, 0, 0}},
    {kZ1ParamStdEdge, "Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamStdWaveLevel, "Wave Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamStdRampLevel, "Tri Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamStdSineLevel, "Sine Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamStdWaveForm, "Form", eSynthLibControlDial, 198, -99.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1StdOSCWaveFormModLFO, "Form LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1StdOSCWaveFormModLFO, {0, 0, 0}},
    {kZ1POsc1StdOSCWaveFormModLFOIntensity, "Form LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1StdOSCWaveFormModSource, "Form Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1StdOSCWaveFormModSource, {0, 0, 0}},
    {kZ1POsc1StdOSCWaveFormModIntensity, "Form Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_1[] = {
    {kZ1POsc1CombFilterOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCInputWaveForm, "InWvForm", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCInputWaveForm, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCInputWaveLevel, "In Wv Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCCombFilterFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCFeedbackModEG, "FB EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCFeedbackModEG, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCFeedbackModEGIntensity, "FB EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCFeedbackModSource, "FB Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1CombFilterOSCFeedbackModSource, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCFeedbackModIntensity, "FB Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1CombFilterOSCLoopLPFFrequency, "Loop LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_2[] = {
    {kZ1POsc1VPMOSCCarrierWave, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierWave, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierLevelModEG, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierLevelModEGIntensity, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierLevelModSource, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierTableShape, "Tbl Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierTableShapeModLFO, "Shp LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierTableShapeModLFO, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierTableShapeModLFOIntensity, "Shp LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierTableShapeModSource, "Shp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCCarrierTableShapeModSource, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierTableShapeModIntensity, "Shp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCCarrierFeedbackGain, "Fdbk Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_3[] = {
    {kZ1POsc1VPMOSCModulatorFrequencySemiTone, "Semi", eSynthLibControlDial, 108, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorFrequencyFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorPitchKeyboardTrack, "Pitch Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorPitchModSource, "Pitch Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorPitchModSource, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorPitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorWave, "Wave", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorWave, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorLevelModEG, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevelModEGInt, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevelModEGIntKTrk, "EG Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1VPMOSCModulatorLevelModSource, {0, 0, 0}},
    {kZ1POsc1VPMOSCModulatorLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_4[] = {
    {kZ1POsc1BrassOSCInstrumentType, "Instr Typ", eSynthLibControlDial, 3, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCSmoothBendingController, "Bend Ctl", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCSmoothBendingIntensity, "Bend Int", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCSmoothBendingDirection, "Bend Dir", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1BrassOSCSmoothBendingDirection, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureEG, "Press EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureEG, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureEGIntensity, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureEGIntModSource, "EG M.Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureEGIntModSource, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureEGIntModIntensity, "EG M.Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureLFO, "Press LFO", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_5[] = {
    {kZ1POsc1BrassOSCPressureModSource, "Press Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCPressureModSource, {0, 0, 0}},
    {kZ1POsc1BrassOSCPressureModIntensity, "Press Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCLipCharactor, "Lip", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCLipCharactorModSource, "Lip Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1BrassOSCLipCharactorModSource, {0, 0, 0}},
    {kZ1POsc1BrassOSCLipCharactorModIntensity, "Lip Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCBellType, "Bell Type", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc1BrassOSCBellType, {0, 0, 0}},
    {kZ1POsc1BrassOSCBellTone, "Bell Tone", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCBellResonance, "Bell Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1BrassOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_6[] = {
    {kZ1POsc1ReedOSCInstrumentType, "Instr Typ", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCSmoothBendingController, "Bend Ctl", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCSmoothBendingIntensity, "Bend Int", eSynthLibControlDial, 12, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCSmoothBendingDirection, "Bend Dir", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1ReedOSCSmoothBendingDirection, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureEG, "Press EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureEG, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureEGIntensity, "EG Int", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureEGIntModSource, "EG M.Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureEGIntModSource, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureEGIntModIntensity, "EG M.Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_7[] = {
    {kZ1POsc1ReedOSCPressureLFO, "Press LFO", eSynthLibControlDial, 111, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureLFOIntensity, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureModSource, "Press Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCPressureModSource, {0, 0, 0}},
    {kZ1POsc1ReedOSCPressureModIntensity, "Press Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCReedModSource, "Reed Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1ReedOSCReedModSource, {0, 0, 0}},
    {kZ1POsc1ReedOSCReedModIntensity, "Reed Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1ReedOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_8[] = {
    {kZ1POsc1PluckOSCAttackLevel, "Att Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackLevelVelocityControl, "Att Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseLevel, "Nse Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseLevelVelControl, "Nse Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseFilterType, "Nse Flt", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc1PluckOSCAttackNoiseFilterType, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseFilterFc, "Nse Fc", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseFilterFcVelCtl, "Fc Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackNoiseFilterResonance, "Nse Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackCurveUp, "Curve Up", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_9[] = {
    {kZ1POsc1PluckOSCAttackCurveUpVelocityCtl, "Up Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackCurveDown, "Curve Dn", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackCurveDownVelocityCtl, "Dn Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCAttackEdge, "Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringPosition, "Position", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringPositionVelocityCtl, "Pos Vel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringPositionModSource, "Pos Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1PluckOSCStringPositionModSource, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringPositionModIntensity, "Pos Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringLoss, "Loss", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC1_10[] = {
    {kZ1POsc1PluckOSCStringLossKeyboardTrack, "Loss Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringLossModSource, "Loss Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc1PluckOSCStringLossModSource, {0, 0, 0}},
    {kZ1POsc1PluckOSCStringLossModIntensity, "Loss Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCInharmonicityAmount, "Inharm", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCInharmonicityKeyboardTrack, "Inh Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCDecay, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCDecayKeyboardTrack, "Decay Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCRelease, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc1PluckOSCReleaseKeyboardTrack, "Rel Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC2_0[] = {
    {kZ1POsc2StdOSCWaveSelect, "Wave Sel", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveSelect, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveEdge, "Wave Edge", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveLevel, "Wave Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2StdOSCRampWaveLevel, "Tri Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamStd2SineLevel, "Sine Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveForm, "Wave", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveFormModLFO, "Form LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveFormModLFO, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveFormModLFOIntensity, "Form LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveFormModSource, "Form Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2StdOSCWaveFormModSource, {0, 0, 0}},
    {kZ1POsc2StdOSCWaveFormModIntensity, "Form Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC2_1[] = {
    {kZ1POsc2CombFilterOSCNoiseLevel, "Noise Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCInputWaveForm, "InWvForm", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCInputWaveForm, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCInputWaveLevel, "In Wv Lvl", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCCombFilterFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCFeedbackModEG, "FB EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCFeedbackModEG, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCFeedbackModEGIntensity, "FB EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCFeedbackModSource, "FB Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2CombFilterOSCFeedbackModSource, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCFeedbackModIntensity, "FB Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2CombFilterOSCLoopLPFFrequency, "Loop LPF", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC2_2[] = {
    {kZ1POsc2VPMOSCCarrierWave, "Wave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierWave, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierLevelModEG, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierLevelModEGIntensity, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierLevelModSource, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierTableShape, "Tbl Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierTableShapeModLFO, "Shp LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierTableShapeModLFO, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierTableShapeModLFOIntensity, "Shp LFOI", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierTableShapeModSource, "Shp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCCarrierTableShapeModSource, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierTableShapeModIntensity, "Shp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCCarrierFeedbackGain, "Fdbk Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC2_3[] = {
    {kZ1POsc2VPMOSCModulatorFrequencySemiTone, "Semi", eSynthLibControlDial, 108, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorFrequencyFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorPitchKeyboardTrack, "Pitch Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorPitchModSource, "Pitch Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorPitchModSource, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorPitchModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorWave, "Wave", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorWave, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevelModEG, "Level EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorLevelModEG, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevelModEGInt, "LvlEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevelModEGIntKTrk, "EG Kbd", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2VPMOSCModulatorLevelModSource, {0, 0, 0}},
    {kZ1POsc2VPMOSCModulatorLevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OSC2_4[] = {
    {kZ1POsc2ModOSCModulationType, "Mod Type", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCModulationType, {0, 0, 0}},
    {kZ1POsc2ModOSCInputSelect, "Input Sel", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCInputSelect, {0, 0, 0}},
    {kZ1POsc2ModOSCRingCarrierSelect, "Ring Car", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCRingCarrierSelect, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossCarrierSelect, "X Carrier", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossCarrierSelect, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossModulationDepth, "X Depth", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossModDepthModEG, "X EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossModDepthModEG, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossModDepthModEGIntensity, "X EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossModDepthModSource, "X Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Osc2ModOSCCrossModDepthModSource, {0, 0, 0}},
    {kZ1POsc2ModOSCCrossModDepthModIntensity, "X Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POsc2ModOSCSyncSlaveWaveSelect, "Slave Wv", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Osc2ModOSCSyncSlaveWaveSelect, {0, 0, 0}},
    {kZ1POsc2ModOSCSyncModulatorShape, "Sync Shp", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_SHAPE_0[] = {
    {kZ1POSC1WaveShapeInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeInputGainModSource, "Gain Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1WaveShapeInputGainModSource, {0, 0, 0}},
    {kZ1POSC1WaveShapeInputGainModIntensity, "Gain Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeInputOffset, "In Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeFeedbackLevel, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeCrossLoopLevel, "X Loop", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_SHAPE_1[] = {
    {kZ1POSC1WaveShapeTableSelect, "Table", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_OSC1WaveShapeTableSelect, {0, 0, 0}},
    {kZ1POSC1WaveShape, "Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeModSource, "Shape Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1WaveShapeModSource, {0, 0, 0}},
    {kZ1POSC1WaveShapeModIntensity, "Shape Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeOutputGain, "Out Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1WaveShapeThruGain, "Thru", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_SHAPE_2[] = {
    {kZ1POSC2WaveShapeInputGain, "In Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeInputGainModSource, "Gain Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2WaveShapeInputGainModSource, {0, 0, 0}},
    {kZ1POSC2WaveShapeInputGainModIntensity, "Gain Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeInputOffset, "In Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeFeedbackLevel, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeCrossLoopLevel, "X Loop", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_SHAPE_3[] = {
    {kZ1POSC2WaveShapeTableSelect, "Table", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_OSC2WaveShapeTableSelect, {0, 0, 0}},
    {kZ1POSC2WaveShape, "Shape", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeModSource, "Shape Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2WaveShapeModSource, {0, 0, 0}},
    {kZ1POSC2WaveShapeModIntensity, "Shape Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeOutputGain, "Out Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2WaveShapeThruGain, "Thru", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_0[] = {
    {kZ1ParamOsc1Mix, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1MixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1MixerOutput1LevelModSource, {0, 0, 0}},
    {kZ1POSC1MixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_1[] = {
    {kZ1POSC1MixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC1MixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC1MixerOutput2LevelModSource, {0, 0, 0}},
    {kZ1POSC1MixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_2[] = {
    {kZ1POSC2MixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2MixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2MixerOutput1LevelModSource, {0, 0, 0}},
    {kZ1POSC2MixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_3[] = {
    {kZ1POSC2MixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POSC2MixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OSC2MixerOutput2LevelModSource, {0, 0, 0}},
    {kZ1POSC2MixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_4[] = {
    {kZ1PSubOSCMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PSubOSCMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_SubOSCMixerOutput1LevelModSource, {0, 0, 0}},
    {kZ1PSubOSCMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_5[] = {
    {kZ1PSubOSCMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PSubOSCMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_SubOSCMixerOutput2LevelModSource, {0, 0, 0}},
    {kZ1PSubOSCMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_6[] = {
    {kZ1PNoiseMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PNoiseMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_NoiseMixerOutput1LevelModSource, {0, 0, 0}},
    {kZ1PNoiseMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_7[] = {
    {kZ1PNoiseMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PNoiseMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_NoiseMixerOutput2LevelModSource, {0, 0, 0}},
    {kZ1PNoiseMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_8[] = {
    {kZ1PFeedbackMixerOutput1Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFeedbackMixerOutput1LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_FeedbackMixerOutput1LevelModSource, {0, 0, 0}},
    {kZ1PFeedbackMixerOutput1LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_MIXER_9[] = {
    {kZ1PFeedbackMixerOutput2Level, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFeedbackMixerOutput2LevelModSource, "Level Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_FeedbackMixerOutput2LevelModSource, {0, 0, 0}},
    {kZ1PFeedbackMixerOutput2LevelModIntensity, "Level Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_FILTER_0[] = {
    {kZ1PFilterRouting, "Routing", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_FilterRouting, {0, 0, 0}},
};
static const tZ1Control kC_FILTER_1[] = {
    {kZ1ParamFilterType, "Type", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kFilters, {0, 0, 0}},
    {kZ1ParamFilterTrim, "Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamCutoff, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyModEG, "EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModEG, {0, 0, 0}},
};
static const tZ1Control kC_FILTER_2[] = {
    {kZ1PFilter1CutoffFrequencyModEGInt, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModLFO, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyModLFOInt, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyModSource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter1CutoffFrequencyModSource, {0, 0, 0}},
    {kZ1PFilter1CutoffFrequencyModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1ParamResonance, "Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter1ResonanceModSource, "Reso Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter1ResonanceModSource, {0, 0, 0}},
    {kZ1PFilter1ResonanceModIntensity, "Reso Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_FILTER_3[] = {
    {kZ1PFilter2FilterType, "Flt Type", eSynthLibControlChoice, 4, 0.0, 1.0, NULL, kN_Filter2FilterType, {0, 0, 0}},
    {kZ1PFilter2InputTrim, "In Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequency, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyModEG, "EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModEG, {0, 0, 0}},
};
static const tZ1Control kC_FILTER_4[] = {
    {kZ1PFilter2CutoffFrequencyModEGInt, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyModLFO, "LFO", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModLFO, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyModLFOInt, "LFO Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyModSource, "Mod Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter2CutoffFrequencyModSource, {0, 0, 0}},
    {kZ1PFilter2CutoffFrequencyModIntensity, "Mod Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PFilter2Resonance, "Resonance", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFilter2ResonanceModSource, "Reso Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Filter2ResonanceModSource, {0, 0, 0}},
    {kZ1PFilter2ResonanceModIntensity, "Reso Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_AMP_0[] = {
    {kZ1PAmp1Amplitude, "Amplitude", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeModEG, "Amp EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Amp1AmplitudeModEG, {0, 0, 0}},
    {kZ1PAmp1AmplitudeModEGIntensity, "AmpEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp1AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Amp1AmplitudeModSource, {0, 0, 0}},
    {kZ1PAmp1AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_AMP_1[] = {
    {kZ1PAmp2Amplitude, "Amplitude", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeModEG, "Amp EG", eSynthLibControlChoice, 5, 0.0, 1.0, NULL, kN_Amp2AmplitudeModEG, {0, 0, 0}},
    {kZ1PAmp2AmplitudeModEGIntensity, "AmpEGInt", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmp2AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_Amp2AmplitudeModSource, {0, 0, 0}},
    {kZ1PAmp2AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_AMP_2[] = {
    {kZ1ParamAmpStart, "Start", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpAttack, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpAttackLevel, "A.Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpDecay, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpBreak, "Break", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpSlope, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpSustain, "Sustain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1ParamAmpRelease, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAmpEGKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_AMP_3[] = {
    {kZ1PAmpEGKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGVelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGVelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGVelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGVelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PAmpEGVelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG12_0[] = {
    {kZ1PEG1StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG1AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG1BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG1SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG1ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG12_1[] = {
    {kZ1PEG1TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG1VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG12_2[] = {
    {kZ1PEG2StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG2AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG2BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG2SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG2ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG12_3[] = {
    {kZ1PEG2TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG2VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG34_0[] = {
    {kZ1PEG3StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG3AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG3BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG3SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG3ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG34_1[] = {
    {kZ1PEG3TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG3VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG34_2[] = {
    {kZ1PEG4StartLevel, "Start", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4AttackTime, "Attack", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG4AttackLevel, "Att Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4DecayTime, "Decay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG4BreakPoint, "Break", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4SlopeTime, "Slope", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG4SustainLevel, "Sustain", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4ReleaseTime, "Release", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PEG4ReleaseLevel, "R.Level", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EG34_3[] = {
    {kZ1PEG4TimeKBDTRKAttackTime, "Kbd Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4TimeKBDTRKDecayTime, "Kbd Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4TimeKBDTRKSlopeTime, "Kbd Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4TimeKBDTRKReleaseTime, "Kbd Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4VelocityControlLevel, "Vel Lvl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4VelocityControlAttackTime, "Vel Att", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4VelocityControlDecayTime, "Vel Dec", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4VelocityControlSlopeTime, "Vel Slp", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PEG4VelocityControlReleaseTime, "Vel Rel", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_LFO_0[] = {
    {kZ1PLFO1WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO1WaveForm, {0, 0, 0}},
    {kZ1PLFO1KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO1KeySyncSW, {0, 0, 0}},
    {kZ1PLFO1Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO1Mode, {0, 0, 0}},
    {kZ1PLFO1Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO1FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO1FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO1FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO1FrequencyModSource, {0, 0, 0}},
    {kZ1PLFO1FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO1Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO1AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO1AmplitudeModSource, {0, 0, 0}},
    {kZ1PLFO1AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO1Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO1FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_LFO_1[] = {
    {kZ1PLFO2WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO2WaveForm, {0, 0, 0}},
    {kZ1PLFO2KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO2KeySyncSW, {0, 0, 0}},
    {kZ1PLFO2Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO2Mode, {0, 0, 0}},
    {kZ1PLFO2Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO2FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO2FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO2FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO2FrequencyModSource, {0, 0, 0}},
    {kZ1PLFO2FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO2Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO2AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO2AmplitudeModSource, {0, 0, 0}},
    {kZ1PLFO2AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO2Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO2FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_LFO_2[] = {
    {kZ1PLFO3WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO3WaveForm, {0, 0, 0}},
    {kZ1PLFO3KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO3KeySyncSW, {0, 0, 0}},
    {kZ1PLFO3Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO3Mode, {0, 0, 0}},
    {kZ1PLFO3Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO3FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO3FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO3FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO3FrequencyModSource, {0, 0, 0}},
    {kZ1PLFO3FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO3Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO3AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO3AmplitudeModSource, {0, 0, 0}},
    {kZ1PLFO3AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO3Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO3FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_LFO_3[] = {
    {kZ1PLFO4WaveForm, "Wave", eSynthLibControlChoice, 29, 0.0, 1.0, NULL, kN_LFO4WaveForm, {0, 0, 0}},
    {kZ1PLFO4KeySyncSW, "Key Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_LFO4KeySyncSW, {0, 0, 0}},
    {kZ1PLFO4Mode, "Mode", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_LFO4Mode, {0, 0, 0}},
    {kZ1PLFO4Frequency, "Freq", eSynthLibControlDial, 199, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO4FrequencyKBDTRK, "Kbd Trk", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO4FrequencyCCn1Control, "CC1 Ctl", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO4FrequencyModSource, "Freq Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO4FrequencyModSource, {0, 0, 0}},
    {kZ1PLFO4FrequencyModIntensity, "Freq Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO4Offset, "Offset", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO4AmplitudeModSource, "Amp Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_LFO4AmplitudeModSource, {0, 0, 0}},
    {kZ1PLFO4AmplitudeModIntensity, "Amp Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PLFO4Delay, "Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PLFO4FadeIn, "Fade In", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_0[] = {
    {kZ1PDistortionGain, "Gain", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDistortionTone, "Tone", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDistortionLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDistortionEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDistortionEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_DistortionEffectBalanceModSource, {0, 0, 0}},
    {kZ1PDistortionEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_1[] = {
    {kZ1PWahResonance, "Resonance", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWahLowFrequency, "Low Freq", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWahHighFrequency, "High Freq", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWahSweepSource, "Sweep Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_WahSweepSource, {0, 0, 0}},
    {kZ1PWahSweepDirection, "Sweep Dir", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_WahSweepDirection, {0, 0, 0}},
    {kZ1PWahLevel, "Level", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWahEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWahEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_WahEffectBalanceModSource, {0, 0, 0}},
    {kZ1PWahEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_2[] = {
    {kZ1PChorusFlangerDelayTime, "Delay Tm", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PChorusFlangerFeedback, "Feedback", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PChorusFlangerLFOSelect, "LFO Sel", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_ChorusFlangerLFOSelect, {0, 0, 0}},
    {kZ1PChorusFlangerDepth, "Depth", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PChorusFlangerDepthModSource, "Depth Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ChorusFlangerDepthModSource, {0, 0, 0}},
    {kZ1PChorusFlangerDepthModIntensity, "Depth Int", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PChorusFlangerEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PChorusFlangerEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ChorusFlangerEffectBalanceModSource, {0, 0, 0}},
    {kZ1PChorusFlangerEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_3[] = {
    {kZ1PDelayReverbSelect, "Select", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_DelayReverbSelect, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_4[] = {
    {kZ1PDelayTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDelayFeedback, "Feedback", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDelayHighDump, "High Dump", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDelayEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PDelayEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_DelayEffectBalanceModSource, {0, 0, 0}},
    {kZ1PDelayEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_5[] = {
    {kZ1PReverbPreDelay, "Pre Delay", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PReverbTime, "Time", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PReverbHighDump, "High Dump", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PReverbEffectBalance, "Balance", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PReverbEffectBalanceModSource, "Bal Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_ReverbEffectBalanceModSource, {0, 0, 0}},
    {kZ1PReverbEffectBalanceModIntensity, "Bal Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_6[] = {
    {kZ1P2BandPEQHighFreq, "High Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1P2BandPEQHighQ, "High Q", eSynthLibControlDial, 29, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1P2BandPEQHighGain, "High Gain", eSynthLibControlDial, 36, -18.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1P2BandPEQLowFreq, "Low Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1P2BandPEQLowQ, "Low Q", eSynthLibControlDial, 29, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1P2BandPEQLowGain, "Low Gain", eSynthLibControlDial, 36, -18.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_EFFECTS_7[] = {
    {kZ1POutputPanpot, "Pan", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1POutputPanpotModSource, "Pan Src", eSynthLibControlChoice, 111, 0.0, 1.0, NULL, kN_OutputPanpotModSource, {0, 0, 0}},
    {kZ1POutputPanpotModIntensity, "Pan Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1ParamVolume, "Level", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_COMMON_0[] = {
    {kZ1PProgramCategory, "Category", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_ProgramCategory, {0, 0, 0}},
    {kZ1PUserCategory, "User Cat", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_UserCategory, {0, 0, 0}},
    {kZ1POscillatorMode, "Osc Mode", eSynthLibControlChoice, 0, 0.0, 1.0, NULL, kN_OscillatorMode, {0, 0, 0}},
    {kZ1PHold, "Hold", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_Hold, {0, 0, 0}},
    {kZ1PKeyPriority, "Priority", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_KeyPriority, {0, 0, 0}},
    {kZ1PTriggerModeRetriggerVelocityControl, "Trigger", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_TriggerModeRetriggerVelocityControl, {0, 0, 0}},
    {kZ1PThresholdVelocity, "Thr Vel", eSynthLibControlDial, 126, 1.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PAboveBelow, "Abv/Blw", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_AboveBelow, {0, 0, 0}},
    {kZ1PScaleKey, "Key", eSynthLibControlChoice, 11, 0.0, 1.0, NULL, kN_ScaleKey, {0, 0, 0}},
    {kZ1PScaleType, "Scale", eSynthLibControlDial, 15, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PRandomPitchIntensity, "Random", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_COMMON_1[] = {
    {kZ1PWheel1, "Wheel1", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWheel2, "Wheel2", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWheel3Plus, "Wheel3 +", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PWheel3Minus, "Wheel3 -", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PRibbonX, "Ribbon X", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PRibbonZ, "Ribbon Z", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFootPedal, "Pedal", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PFootSW, "Foot SW", eSynthLibControlDial, 11, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PRibbonXValiableCenterPoint, "X Center", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_RibbonXValiableCenterPoint, {0, 0, 0}},
};
static const tZ1Control kC_PE12_0[] = {
    {kZ1PPE1Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob1Curve, {0, 0, 0}},
    {kZ1PPE1Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob2Curve, {0, 0, 0}},
    {kZ1PPE1Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_PE12_1[] = {
    {kZ1PPE1Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob3Curve, {0, 0, 0}},
    {kZ1PPE1Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob4Curve, {0, 0, 0}},
    {kZ1PPE1Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE1Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE1Knob5Curve, {0, 0, 0}},
};
static const tZ1Control kC_PE12_2[] = {
    {kZ1PPE2Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob1Curve, {0, 0, 0}},
    {kZ1PPE2Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob2Curve, {0, 0, 0}},
    {kZ1PPE2Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_PE12_3[] = {
    {kZ1PPE2Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob3Curve, {0, 0, 0}},
    {kZ1PPE2Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob4Curve, {0, 0, 0}},
    {kZ1PPE2Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE2Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE2Knob5Curve, {0, 0, 0}},
};
static const tZ1Control kC_PE34_0[] = {
    {kZ1PPE3Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob1Curve, {0, 0, 0}},
    {kZ1PPE3Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob2Curve, {0, 0, 0}},
    {kZ1PPE3Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_PE34_1[] = {
    {kZ1PPE3Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob3Curve, {0, 0, 0}},
    {kZ1PPE3Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob4Curve, {0, 0, 0}},
    {kZ1PPE3Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE3Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE3Knob5Curve, {0, 0, 0}},
};
static const tZ1Control kC_PE34_2[] = {
    {kZ1PPE4Knob1Parameter, "K1 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob1LeftValue, "K1 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob1RightValue, "K1 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob1Curve, "K1 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob1Curve, {0, 0, 0}},
    {kZ1PPE4Knob2Parameter, "K2 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob2LeftValue, "K2 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob2RightValue, "K2 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob2Curve, "K2 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob2Curve, {0, 0, 0}},
    {kZ1PPE4Knob3Parameter, "K3 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob3LeftValue, "K3 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const tZ1Control kC_PE34_3[] = {
    {kZ1PPE4Knob3RightValue, "K3 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob3Curve, "K3 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob3Curve, {0, 0, 0}},
    {kZ1PPE4Knob4Parameter, "K4 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob4LeftValue, "K4 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob4RightValue, "K4 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob4Curve, "K4 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob4Curve, {0, 0, 0}},
    {kZ1PPE4Knob5Parameter, "K5 Param", eSynthLibControlDial, 255, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob5LeftValue, "K5 Left", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob5RightValue, "K5 Right", eSynthLibControlDial, 100, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPE4Knob5Curve, "K5 Curve", eSynthLibControlChoice, 2, 0.0, 1.0, NULL, kN_PE4Knob5Curve, {0, 0, 0}},
};
static const tZ1Control kC_PE34_4[] = {
    {kZ1PPE1SW, "PE1 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE1SW, {0, 0, 0}},
    {kZ1PPE2SW, "PE2 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE2SW, {0, 0, 0}},
    {kZ1PPE3SW, "PE3 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE3SW, {0, 0, 0}},
    {kZ1PPE4SW, "PE4 SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PE4SW, {0, 0, 0}},
    {kZ1PPENob1Value, "Knob 1", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPENob2Value, "Knob 2", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPENob3Value, "Knob 3", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPENob4Value, "Knob 4", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPENob5Value, "Knob 5", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PPortamentoSW, "Porta SW", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_PortamentoSW, {0, 0, 0}},
};
static const tZ1Section kS_PITCH[] = {
    {"OSC SET", {0.45, 0.60, 0.90}, kC_PITCH_0, COUNT(kC_PITCH_0), .newRow = false, .envelope = NULL},
    {"OSC 1", {0.30, 0.55, 0.85}, kC_PITCH_1, COUNT(kC_PITCH_1), .newRow = true, .envelope = NULL},
    {"OSC 2", {0.30, 0.70, 0.60}, kC_PITCH_2, COUNT(kC_PITCH_2), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_PEG[] = {
    {"PITCH EG", {0.45, 0.60, 0.90}, kC_PEG_0, COUNT(kC_PEG_0), .newRow = false, .envelope = NULL},
    {"BENDER", RGB_SECTION_CONTROL, kC_PEG_1, COUNT(kC_PEG_1), .newRow = true, .envelope = NULL},
    {"PORTAMENTO", RGB_SECTION_CONTROL, kC_PEG_2, COUNT(kC_PEG_2), .newRow = false, .envelope = NULL},
    {"SUB OSC / NOISE", {0.30, 0.62, 0.72}, kC_PEG_3, COUNT(kC_PEG_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_OSC1[] = {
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
static const tZ1Section kS_OSC2[] = {
    {"STD", {0.30, 0.70, 0.60}, kC_OSC2_0, COUNT(kC_OSC2_0), .newRow = true, .envelope = NULL},
    {"COMB", {0.30, 0.70, 0.60}, kC_OSC2_1, COUNT(kC_OSC2_1), .newRow = true, .envelope = NULL},
    {"VPM CARRIER", {0.30, 0.70, 0.60}, kC_OSC2_2, COUNT(kC_OSC2_2), .newRow = true, .envelope = NULL},
    {"VPM MODULATOR", {0.30, 0.70, 0.60}, kC_OSC2_3, COUNT(kC_OSC2_3), .newRow = true, .envelope = NULL},
    {"MOD", {0.30, 0.70, 0.60}, kC_OSC2_4, COUNT(kC_OSC2_4), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_SHAPE[] = {
    {"OSC 1 WAVE SHAPE", {0.30, 0.55, 0.85}, kC_SHAPE_0, COUNT(kC_SHAPE_0), .newRow = false, .envelope = NULL},
    {"", {0.30, 0.55, 0.85}, kC_SHAPE_1, COUNT(kC_SHAPE_1), .newRow = true, .envelope = NULL},
    {"OSC 2 WAVE SHAPE", {0.30, 0.70, 0.60}, kC_SHAPE_2, COUNT(kC_SHAPE_2), .newRow = true, .envelope = NULL},
    {"", {0.30, 0.70, 0.60}, kC_SHAPE_3, COUNT(kC_SHAPE_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_MIXER[] = {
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
static const tZ1Section kS_FILTER[] = {
    {"ROUTING", {0.90, 0.55, 0.20}, kC_FILTER_0, COUNT(kC_FILTER_0), .newRow = false, .envelope = NULL},
    {"FILTER 1", {0.90, 0.55, 0.20}, kC_FILTER_1, COUNT(kC_FILTER_1), .newRow = false, .envelope = NULL},
    {"", {0.90, 0.55, 0.20}, kC_FILTER_2, COUNT(kC_FILTER_2), .newRow = true, .envelope = NULL},
    {"FILTER 2", {0.90, 0.55, 0.20}, kC_FILTER_3, COUNT(kC_FILTER_3), .newRow = true, .envelope = NULL},
    {"", {0.90, 0.55, 0.20}, kC_FILTER_4, COUNT(kC_FILTER_4), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_AMP[] = {
    {"AMP 1", {0.85, 0.75, 0.25}, kC_AMP_0, COUNT(kC_AMP_0), .newRow = false, .envelope = NULL},
    {"AMP 2", {0.85, 0.75, 0.25}, kC_AMP_1, COUNT(kC_AMP_1), .newRow = true, .envelope = NULL},
    {"AMP EG", {0.85, 0.75, 0.25}, kC_AMP_2, COUNT(kC_AMP_2), .newRow = true, .envelope = &kAmpEgShape},
    {"", {0.85, 0.75, 0.25}, kC_AMP_3, COUNT(kC_AMP_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_EG12[] = {
    {"EG1", {0.70, 0.45, 0.80}, kC_EG12_0, COUNT(kC_EG12_0), .newRow = false, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG12_1, COUNT(kC_EG12_1), .newRow = true, .envelope = NULL},
    {"EG2", {0.70, 0.45, 0.80}, kC_EG12_2, COUNT(kC_EG12_2), .newRow = true, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG12_3, COUNT(kC_EG12_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_EG34[] = {
    {"EG3", {0.70, 0.45, 0.80}, kC_EG34_0, COUNT(kC_EG34_0), .newRow = false, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG34_1, COUNT(kC_EG34_1), .newRow = true, .envelope = NULL},
    {"EG4", {0.70, 0.45, 0.80}, kC_EG34_2, COUNT(kC_EG34_2), .newRow = true, .envelope = NULL},
    {"", {0.70, 0.45, 0.80}, kC_EG34_3, COUNT(kC_EG34_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_LFO[] = {
    {"LFO1", {0.80, 0.55, 0.85}, kC_LFO_0, COUNT(kC_LFO_0), .newRow = false, .envelope = NULL},
    {"LFO2", {0.80, 0.55, 0.85}, kC_LFO_1, COUNT(kC_LFO_1), .newRow = true, .envelope = NULL},
    {"LFO3", {0.80, 0.55, 0.85}, kC_LFO_2, COUNT(kC_LFO_2), .newRow = true, .envelope = NULL},
    {"LFO4", {0.80, 0.55, 0.85}, kC_LFO_3, COUNT(kC_LFO_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_EFFECTS[] = {
    {"DISTORTION", {0.65, 0.55, 0.85}, kC_EFFECTS_0, COUNT(kC_EFFECTS_0), .newRow = false, .envelope = NULL},
    {"WAH", {0.65, 0.55, 0.85}, kC_EFFECTS_1, COUNT(kC_EFFECTS_1), .newRow = false, .envelope = NULL},
    {"CHORUS / FLANGER", {0.65, 0.55, 0.85}, kC_EFFECTS_2, COUNT(kC_EFFECTS_2), .newRow = true, .envelope = NULL},
    {"SELECT", {0.65, 0.55, 0.85}, kC_EFFECTS_3, COUNT(kC_EFFECTS_3), .newRow = false, .envelope = NULL},
    {"DELAY", {0.65, 0.55, 0.85}, kC_EFFECTS_4, COUNT(kC_EFFECTS_4), .newRow = true, .envelope = NULL},
    {"REVERB", {0.65, 0.55, 0.85}, kC_EFFECTS_5, COUNT(kC_EFFECTS_5), .newRow = false, .envelope = NULL},
    {"EQ", {0.65, 0.55, 0.85}, kC_EFFECTS_6, COUNT(kC_EFFECTS_6), .newRow = true, .envelope = NULL},
    {"OUTPUT", {0.65, 0.55, 0.85}, kC_EFFECTS_7, COUNT(kC_EFFECTS_7), .newRow = false, .envelope = NULL},
};
static const tZ1Section kS_COMMON[] = {
    {"COMMON", RGB_SECTION_PLAY, kC_COMMON_0, COUNT(kC_COMMON_0), .newRow = false, .envelope = NULL},
    {"CONTROLLERS", RGB_SECTION_CONTROL, kC_COMMON_1, COUNT(kC_COMMON_1), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_PE12[] = {
    {"PE1", {0.55, 0.80, 0.85}, kC_PE12_0, COUNT(kC_PE12_0), .newRow = false, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE12_1, COUNT(kC_PE12_1), .newRow = true, .envelope = NULL},
    {"PE2", {0.55, 0.80, 0.85}, kC_PE12_2, COUNT(kC_PE12_2), .newRow = true, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE12_3, COUNT(kC_PE12_3), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_PE34[] = {
    {"PE3", {0.55, 0.80, 0.85}, kC_PE34_0, COUNT(kC_PE34_0), .newRow = false, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE34_1, COUNT(kC_PE34_1), .newRow = true, .envelope = NULL},
    {"PE4", {0.55, 0.80, 0.85}, kC_PE34_2, COUNT(kC_PE34_2), .newRow = true, .envelope = NULL},
    {"", {0.55, 0.80, 0.85}, kC_PE34_3, COUNT(kC_PE34_3), .newRow = true, .envelope = NULL},
    {"PERFORMANCE", {0.55, 0.80, 0.85}, kC_PE34_4, COUNT(kC_PE34_4), .newRow = true, .envelope = NULL},
};

// notes §20: the sections an oscillator model owns, shown only while the OSC Set puts that model in that slot
const tZ1ModelSection gZ1ModelSections[] = {
    {&kS_OSC1[0], 1, kZ1ModelStd},
    {&kS_OSC1[1], 1, kZ1ModelComb},
    {&kS_OSC1[2], 1, kZ1ModelVpm},
    {&kS_OSC1[3], 1, kZ1ModelVpm},
    {&kS_OSC1[4], 1, kZ1ModelBrass},
    {&kS_OSC1[5], 1, kZ1ModelBrass},
    {&kS_OSC1[6], 1, kZ1ModelReed},
    {&kS_OSC1[7], 1, kZ1ModelReed},
    {&kS_OSC1[8], 1, kZ1ModelPluck},
    {&kS_OSC1[9], 1, kZ1ModelPluck},
    {&kS_OSC1[10], 1, kZ1ModelPluck},
    {&kS_OSC2[0], 2, kZ1ModelStd},
    {&kS_OSC2[1], 2, kZ1ModelComb},
    {&kS_OSC2[2], 2, kZ1ModelVpm},
    {&kS_OSC2[3], 2, kZ1ModelVpm},
    {&kS_OSC2[4], 2, kZ1ModelMod},
};
const uint32_t gZ1ModelSectionCount = sizeof(gZ1ModelSections) / sizeof(gZ1ModelSections[0]);

const tZ1Page gZ1Pages[] = {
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
    {"GLOBAL", kGlobalPage, COUNT(kGlobalPage)},
};
const uint32_t gZ1PageCount = COUNT(gZ1Pages);
