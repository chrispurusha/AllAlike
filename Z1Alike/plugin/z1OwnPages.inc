// Generated - the Z1's settings beyond the first parameters (z1Params notes §33). Do not edit by hand.
static const char *const kOwnOffOn[] = {"OFF", "ON"};
static const tZ1Control kC_OWN_0[] = {
    {kZ1PZCommonPitchModSource, "Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZCommonPitchModIntensity, "Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_1[] = {
    {kZ1PZPortamentoTimeModSource, "Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZPortamentoTimeModIntensity, "Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_2[] = {
    {kZ1PZOSC1PitchMod1Controller, "Ctrl", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZOSC1PitchMod1ControllerIntensity, "Ctrl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZOSC1PitchMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZOSC1PitchMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_3[] = {
    {kZ1PZOSC2PitchMod1Controller, "Ctrl", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZOSC2PitchMod1ControllerIntensity, "Ctrl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZOSC2PitchMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZOSC2PitchMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const char *const kN_UnisonType[] = {"OFF", "2", "3", "6"};
static const char *const kN_UnisonMode[] = {"FIXED", "DYNAMIC"};
static const tZ1Control kC_OWN_4[] = {
    {kZ1PZUnisonType, "Voices", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_UnisonType, {0, 0, 0}},
    {kZ1PZUnisonSwitch, "Unison", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZUnisonMode, "Mode", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kN_UnisonMode, {0, 0, 0}},
    {kZ1PZUnisonDetune, "Detune", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
};
static const char *const kN_NoiseFilterType[] = {"THRU", "LPF", "HPF", "BPF"};
static const tZ1Control kC_OWN_5[] = {
    {kZ1PZNoiseFilterType, "Type", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_NoiseFilterType, {0, 0, 0}},
    {kZ1PZNoiseFilterInputTrim, "Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZNoiseFilterResonance, "Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZNoiseFilterCutoffMod1Source, "Mod1 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZNoiseFilterCutoffMod1Intensity, "Mod1 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZNoiseFilterCutoffMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZNoiseFilterCutoffMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_6[] = {
    {kZ1PZMixerSwitchOSC1, "OSC 1", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZMixerSwitchOSC2, "OSC 2", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZMixerSwitchSub, "Sub", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZMixerSwitchNoise, "Noise", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
};
static const tZ1Control kC_OWN_7[] = {
    {kZ1PZEQLowFreq, "Low Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZEQLowGain, "Low Gain", eSynthLibControlDial, 72, -18.0, 0.5, "%+.1f", NULL, {0, 0, 0}},
    {kZ1PZEQHighFreq, "High Freq", eSynthLibControlDial, 49, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZEQHighGain, "High Gain", eSynthLibControlDial, 72, -18.0, 0.5, "%+.1f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_8[] = {
    {kZ1PZFilter1CutoffMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZFilter1CutoffMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_9[] = {
    {kZ1PZFilter1BInputTrim, "Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter1BCutoff, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter1BResonance, "Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter1BResonanceModIntensity, "Reso Mod", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_10[] = {
    {kZ1PZFilter1BKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter1BKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter1BKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter1BKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter1BCutoffModEGIntensity, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter1BCutoffMod1Intensity, "Mod1 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter1BCutoffMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_11[] = {
    {kZ1PZFilter2CutoffMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZFilter2CutoffMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_12[] = {
    {kZ1PZFilter2BInputTrim, "Trim", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter2BCutoff, "Cutoff", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter2BResonance, "Reso", eSynthLibControlDial, 99, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter2BResonanceModIntensity, "Reso Mod", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_13[] = {
    {kZ1PZFilter2BKBDTRKLowKey, "Lo Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter2BKBDTRKHighKey, "Hi Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZFilter2BKBDTRKLowerIntensity, "Lo Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter2BKBDTRKHigherIntensity, "Hi Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter2BCutoffModEGIntensity, "EG Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter2BCutoffMod1Intensity, "Mod1 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZFilter2BCutoffMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_14[] = {
    {kZ1PZEG1LevelModSource, "Lvl Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG1LevelModIntensity, "Lvl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG1TimeModSource, "Time Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG1TimeModIntensity, "Time Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG1NodeTimeModSource, "Node Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG1AttackTimeModIntensity, "Attack", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG1DecayTimeModIntensity, "Decay", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG1SlopeTimeModIntensity, "Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG1ReleaseTimeModIntensity, "Release", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_15[] = {
    {kZ1PZEG2LevelModSource, "Lvl Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG2LevelModIntensity, "Lvl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG2TimeModSource, "Time Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG2TimeModIntensity, "Time Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG2NodeTimeModSource, "Node Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG2AttackTimeModIntensity, "Attack", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG2DecayTimeModIntensity, "Decay", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG2SlopeTimeModIntensity, "Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG2ReleaseTimeModIntensity, "Release", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_16[] = {
    {kZ1PZEG3LevelModSource, "Lvl Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG3LevelModIntensity, "Lvl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG3TimeModSource, "Time Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG3TimeModIntensity, "Time Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG3NodeTimeModSource, "Node Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG3AttackTimeModIntensity, "Attack", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG3DecayTimeModIntensity, "Decay", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG3SlopeTimeModIntensity, "Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG3ReleaseTimeModIntensity, "Release", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_17[] = {
    {kZ1PZEG4LevelModSource, "Lvl Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG4LevelModIntensity, "Lvl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG4TimeModSource, "Time Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG4TimeModIntensity, "Time Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG4NodeTimeModSource, "Node Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZEG4AttackTimeModIntensity, "Attack", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG4DecayTimeModIntensity, "Decay", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG4SlopeTimeModIntensity, "Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZEG4ReleaseTimeModIntensity, "Release", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_18[] = {
    {kZ1PZAmpEGLevelModSource, "Lvl Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZAmpEGLevelModIntensity, "Lvl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZAmpEGTimeModSource, "Time Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZAmpEGTimeModIntensity, "Time Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZAmpEGNodeTimeModSource, "Node Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZAmpEGAttackTimeModIntensity, "Attack", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZAmpEGDecayTimeModIntensity, "Decay", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZAmpEGSlopeTimeModIntensity, "Slope", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZAmpEGReleaseTimeModIntensity, "Release", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const char *const kN_LFO1MIDISyncBase[] = {"16", "8T", "8", "4T", "4", "2T", "2", "1"};
static const char *const kN_LFO1MIDISyncTime[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tZ1Control kC_OWN_19[] = {
    {kZ1PZLFO1FrequencyMod2Source, "Freq2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZLFO1FrequencyMod2Intensity, "Freq2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZLFO1MIDISync, "Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZLFO1MIDISyncBase, "Base", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kN_LFO1MIDISyncBase, {0, 0, 0}},
    {kZ1PZLFO1MIDISyncTime, "Times", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_LFO1MIDISyncTime, {0, 0, 0}},
};
static const char *const kN_LFO2MIDISyncBase[] = {"16", "8T", "8", "4T", "4", "2T", "2", "1"};
static const char *const kN_LFO2MIDISyncTime[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tZ1Control kC_OWN_20[] = {
    {kZ1PZLFO2FrequencyMod2Source, "Freq2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZLFO2FrequencyMod2Intensity, "Freq2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZLFO2MIDISync, "Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZLFO2MIDISyncBase, "Base", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kN_LFO2MIDISyncBase, {0, 0, 0}},
    {kZ1PZLFO2MIDISyncTime, "Times", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_LFO2MIDISyncTime, {0, 0, 0}},
};
static const char *const kN_LFO3MIDISyncBase[] = {"16", "8T", "8", "4T", "4", "2T", "2", "1"};
static const char *const kN_LFO3MIDISyncTime[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tZ1Control kC_OWN_21[] = {
    {kZ1PZLFO3FrequencyMod2Source, "Freq2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZLFO3FrequencyMod2Intensity, "Freq2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZLFO3MIDISync, "Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZLFO3MIDISyncBase, "Base", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kN_LFO3MIDISyncBase, {0, 0, 0}},
    {kZ1PZLFO3MIDISyncTime, "Times", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_LFO3MIDISyncTime, {0, 0, 0}},
};
static const char *const kN_LFO4MIDISyncBase[] = {"16", "8T", "8", "4T", "4", "2T", "2", "1"};
static const char *const kN_LFO4MIDISyncTime[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"};
static const tZ1Control kC_OWN_22[] = {
    {kZ1PZLFO4FrequencyMod2Source, "Freq2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZLFO4FrequencyMod2Intensity, "Freq2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZLFO4MIDISync, "Sync", eSynthLibControlChoice, 1, 0.0, 1.0, NULL, kOwnOffOn, {0, 0, 0}},
    {kZ1PZLFO4MIDISyncBase, "Base", eSynthLibControlChoice, 7, 0.0, 1.0, NULL, kN_LFO4MIDISyncBase, {0, 0, 0}},
    {kZ1PZLFO4MIDISyncTime, "Times", eSynthLibControlChoice, 15, 0.0, 1.0, NULL, kN_LFO4MIDISyncTime, {0, 0, 0}},
};
static const char *const kN_SubOctave[] = {"32'", "16'", "8'", "4'"};
static const tZ1Control kC_OWN_23[] = {
    {kZ1PZSubOctave, "Octave", eSynthLibControlChoice, 3, 0.0, 1.0, NULL, kN_SubOctave, {0, 0, 0}},
    {kZ1PZSubSemitone, "Semi", eSynthLibControlDial, 24, -12.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubFineTune, "Fine", eSynthLibControlDial, 100, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubFrequencyOffset, "Offset", eSynthLibControlDial, 200, -100.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubCenterKey, "Key", eSynthLibControlDial, 127, 0.0, 1.0, NULL, NULL, {0, 0, 0}},
    {kZ1PZSubLowerSlope, "Lo Slope", eSynthLibControlDial, 150, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubHigherSlope, "Hi Slope", eSynthLibControlDial, 150, -50.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Control kC_OWN_24[] = {
    {kZ1PZSubPitchMod1Source, "Mod1 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZSubPitchMod1Intensity, "Mod1 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubPitchMod1Controller, "Ctrl", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZSubPitchMod1ControllerIntensity, "Ctrl Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
    {kZ1PZSubPitchMod2Source, "Mod2 Src", eSynthLibControlChoice, 134, 0.0, 1.0, NULL, kModSources, {0, 0, 0}},
    {kZ1PZSubPitchMod2Intensity, "Mod2 Int", eSynthLibControlDial, 198, -99.0, 1.0, "%+.0f", NULL, {0, 0, 0}},
};
static const tZ1Section kS_OSC_MOD[] = {
    {"ALL OSCS", {0.30, 0.55, 0.85}, kC_OWN_0, COUNT(kC_OWN_0), .newRow = false, .envelope = NULL},
    {"PORTAMENTO", {0.30, 0.55, 0.85}, kC_OWN_1, COUNT(kC_OWN_1), .newRow = false, .envelope = NULL},
    {"OSC 1 PITCH", {0.30, 0.55, 0.85}, kC_OWN_2, COUNT(kC_OWN_2), .newRow = true, .envelope = NULL},
    {"OSC 2 PITCH", {0.30, 0.55, 0.85}, kC_OWN_3, COUNT(kC_OWN_3), .newRow = true, .envelope = NULL},
    {"UNISON", {0.30, 0.55, 0.85}, kC_OWN_4, COUNT(kC_OWN_4), .newRow = true, .envelope = NULL},
    {"SUB PITCH", {0.30, 0.55, 0.85}, kC_OWN_23, COUNT(kC_OWN_23), .newRow = true, .envelope = NULL},
    {"SUB PITCH MODULATION", {0.30, 0.55, 0.85}, kC_OWN_24, COUNT(kC_OWN_24), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_NOISE[] = {
    {"NOISE FILTER", {0.30, 0.62, 0.72}, kC_OWN_5, COUNT(kC_OWN_5), .newRow = false, .envelope = NULL},
    {"MIXER SWITCHES", {0.30, 0.62, 0.72}, kC_OWN_6, COUNT(kC_OWN_6), .newRow = false, .envelope = NULL},
    {"2 BAND EQ", {0.30, 0.62, 0.72}, kC_OWN_7, COUNT(kC_OWN_7), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_FILTER_B[] = {
    {"FILTER 1", {0.90, 0.55, 0.20}, kC_OWN_8, COUNT(kC_OWN_8), .newRow = false, .envelope = NULL},
    {"FILTER 1 SECOND BAND", {0.90, 0.55, 0.20}, kC_OWN_9, COUNT(kC_OWN_9), .newRow = false, .envelope = NULL},
    {"FILTER 1 SECOND BAND MODULATION", {0.90, 0.55, 0.20}, kC_OWN_10, COUNT(kC_OWN_10), .newRow = true, .envelope = NULL},
    {"FILTER 2", {0.90, 0.55, 0.20}, kC_OWN_11, COUNT(kC_OWN_11), .newRow = true, .envelope = NULL},
    {"FILTER 2 SECOND BAND", {0.90, 0.55, 0.20}, kC_OWN_12, COUNT(kC_OWN_12), .newRow = false, .envelope = NULL},
    {"FILTER 2 SECOND BAND MODULATION", {0.90, 0.55, 0.20}, kC_OWN_13, COUNT(kC_OWN_13), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_EG_MOD[] = {
    {"EG1", {0.70, 0.45, 0.80}, kC_OWN_14, COUNT(kC_OWN_14), .newRow = false, .envelope = NULL},
    {"EG2", {0.70, 0.45, 0.80}, kC_OWN_15, COUNT(kC_OWN_15), .newRow = true, .envelope = NULL},
    {"EG3", {0.70, 0.45, 0.80}, kC_OWN_16, COUNT(kC_OWN_16), .newRow = true, .envelope = NULL},
    {"EG4", {0.70, 0.45, 0.80}, kC_OWN_17, COUNT(kC_OWN_17), .newRow = true, .envelope = NULL},
    {"AMP EG", {0.70, 0.45, 0.80}, kC_OWN_18, COUNT(kC_OWN_18), .newRow = true, .envelope = NULL},
};
static const tZ1Section kS_LFO_MOD[] = {
    {"LFO1", {0.80, 0.55, 0.85}, kC_OWN_19, COUNT(kC_OWN_19), .newRow = false, .envelope = NULL},
    {"LFO2", {0.80, 0.55, 0.85}, kC_OWN_20, COUNT(kC_OWN_20), .newRow = true, .envelope = NULL},
    {"LFO3", {0.80, 0.55, 0.85}, kC_OWN_21, COUNT(kC_OWN_21), .newRow = true, .envelope = NULL},
    {"LFO4", {0.80, 0.55, 0.85}, kC_OWN_22, COUNT(kC_OWN_22), .newRow = true, .envelope = NULL},
};
