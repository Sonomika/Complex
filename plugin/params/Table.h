// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Name, range and default of every setting, plus the scales, pitch steps and tunings.
#pragma once

#include "Ids.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

enum ParamKind { kCont, kBool, kEnum };

struct ParamInfo {
    const char* name;
    const char* symbol;
    ParamKind kind;
    float min, max, def;
    bool output;
};

static constexpr int kScaleCount = 45; // new ones go at the end: presets store the number
static const ParamInfo kParams[] = {
    {"Cycler Speed", "cyc_speed", kCont, 0, 1, 0.633f, false},
    {"Cycler Shape", "cyc_shape", kCont, 0, 1, 0.557f, false},
    {"(unused) Old Width", "cyc_width", kCont, 0, 1, 1.0f, false},
    {"Cycler Height", "cyc_height", kCont, 0, 1, 0.5f, false},
    {"(unused) Uncert", "cyc_uncert", kBool, 0, 1, 0, false},
    {"Restart Cycler On Note", "cyc_keytrig", kBool, 0, 1, 0, false},
    {"(unused) Depth", "cyc_depth", kCont, 0, 1, 0.5f, false},
    {"(unused) Suspend", "cyc_suspend", kBool, 0, 1, 0, false},

    {"XLFO Rate", "xlfo_rate", kCont, 0, 1, 0.4f, false},
    {"(unused) XLFO Amt", "xlfo_amt", kCont, 0, 1, 0.3f, false},
    {"(unused) XLFO Dest", "xlfo_dest", kEnum, 0, 7, 0, false},

    {"Mod Waveshape", "mod_wave", kEnum, 0, 2, 2, false},
    {"Mod AM", "mod_am", kBool, 0, 1, 0, false},
    {"Mod FM", "mod_fm", kBool, 0, 1, 1, false},
    {"Mod Frequency", "mod_freq", kCont, 0, 1, 0.5f, false},
    {"Mod Range", "mod_range", kEnum, 0, 2, 2, false},
    {"Mod Freq Cycle", "mod_freq_cyc", kBool, 0, 1, 0, false},
    {"Mod Depth", "mod_depth", kCont, 0, 1, 0.0f, false},
    {"Mod Depth CC2", "mod_dep_cc2", kBool, 0, 1, 0, false},
    {"Mod Depth Press", "mod_dep_prs", kBool, 0, 1, 0, false},
    {"Mod Depth Cycle", "mod_dep_cyc", kBool, 0, 1, 0, false},

    {"Complex Waveshape", "c_shape", kCont, 0, 1, 0, false},
    {"Complex Shape Tgt", "c_shape_tgt", kEnum, 0, 2, 1, false},
    {"Complex Pitch", "c_pitch", kCont, 0, 1, 0.5f, false},
    {"Pitch Key", "c_pitch_key", kBool, 0, 1, 1, false},
    {"Pitch Cycle", "c_pitch_cyc", kBool, 0, 1, 0, false},
    {"Timbre", "c_timbre", kCont, 0, 1, 0.0f, false},
    {"Timbre CC1", "c_timb_cc1", kBool, 0, 1, 1, false},
    {"Timbre Press", "c_timb_prs", kBool, 0, 1, 0, false},
    {"Timbre Cycle", "c_timb_cyc", kBool, 0, 1, 0, false},

    {"Audio Blend", "blend", kCont, 0, 1, 1.0f, false},
    {"Blend Source", "blend_src", kEnum, 0, 2, 0, false},
    {"LPG Mode", "lpg_mode", kEnum, 0, 2, 1, false},

    {"Gate Shape", "gate_shape", kCont, 0, 1, 0.7f, false},
    {"Gate Key", "gate_key", kBool, 0, 1, 1, false},
    {"Gate Cycle", "gate_cyc", kBool, 0, 1, 0, false},
    {"Envelope Width", "env_width", kCont, 0, 1, 0.45f, false},
    {"Level Offset", "level_off", kCont, 0, 1, 0, false},
    {"Control Level", "ctrl_level", kCont, 0, 1, 0.85f, false},
    {"Velocity Sens", "vel_sens", kCont, 0, 1, 1, false},

    {"FX Select", "fx_type", kEnum, 0, kFxCount - 1, 30, false},
    {"FX Dry/Wet", "fx_mix", kCont, 0, 1, 0.0f, false},
    {"FX Size", "fx_size", kCont, 0, 1, 0.5f, false},
    {"Output", "volume", kCont, 0, 1, 0.7f, false},
    {"Glide", "glide", kCont, 0, 1, 0, false},

    {"Cycler Out", "out_cyc", kCont, -1, 1, 0, true},
    {"Envelope Out", "out_env", kCont, 0, 1, 0, true},
    {"XLFO Out", "out_xlfo", kCont, -1, 1, 0, true},
    {"LPG Out", "out_lpg", kCont, 0, 1, 0, true},

    {"Cycler Shape 2", "cyc_shape2", kCont, 0, 1, 0.427f, false},
    {"Cycler Shape Mix", "cyc_mix", kCont, 0, 1, 0, false},
    {"Chaos Type", "chaos_type", kEnum, 0, 2, 0, false},
    {"Chaos Rate", "chaos_rate", kCont, 0, 1, 0.4f, false},
    {"Cross FM", "mod_xfm", kCont, 0, 1, 0, false},
    {"Mod Osc Ch2", "mod_ch2", kBool, 0, 1, 0, false},
    {"(unused) Press Gate", "gate_press", kBool, 0, 1, 0,
     false}, // merged into the gate slider's press / matrix pressure > gate
    {"Scale", "scale", kEnum, 0, kScaleCount - 1, 0, false},
    {"Scale Root", "scale_root", kEnum, 0, 11, 0, false},
    {"Quantize", "quantize", kBool, 0, 1, 0, false},
    {"Tuning", "tuning", kEnum, 0, 3, 0, false},
    {"LPG Resonance", "lpg_res", kCont, 0, 1, 0.4f, false},
    {"Vactrol Decay", "vactrol", kCont, 0, 1, 0.5f, false},
    {"Bend Range", "bend_range", kCont, 0, 24, 2, false},
    {"Uncertainty Speed", "unc_speed", kCont, 0, 1, 0, false},
    {"Uncertainty Cycle", "unc_cycle", kCont, 0, 1, 0, false},
    {"Uncertainty Width", "unc_width", kCont, 0, 1, 0, false},
    {"Uncertainty Height", "unc_height", kCont, 0, 1, 0, false},
};
static constexpr uint32_t kBaseCount = sizeof(kParams) / sizeof(kParams[0]);
static_assert(kBaseCount == pMatBase, "param table out of sync");

static const char* const kMatSrcNames[kMatRows] = {"cycler", "xlfo", "env", "chaos", "random", "velocity", "pressure",
                                                   "cc1",    "cc2",  "key", "steps", "env 2",  "env 3",    "levels"};
static const char* const kMatDstNames[kMatEvery] = {
    "mod freq",     "mod depth",    "pitch",      "timbre",       "shape",        "blend",        "gate",
    "cyc speed",    "env width",    "fx 1 size",  "cyc shape",    "cyc width",    "cyc height",   "gate shape",
    "xlfo speed",   "fx 1 mix",     "fx 2 mix",   "fx 2 size",    "voice drive",  "sub level",    "morph",
    "glide",        "analog",       "spread",     "detune",       "resonance",    "vactrol",      "cross fm",
    "sub tone",     "volume",       "fx 1 decay", "fx 1 tone",    "fx 1 mod",     "fx 2 decay",   "fx 2 tone",
    "fx 2 mod",     "cyc shape 2",  "cyc mix",    "chaos rate",   "step smooth",  "fx 1 pre",     "fx 1 low end",
    "fx 1 param 1", "fx 1 param 2", "fx 2 pre",   "fx 2 low end", "fx 2 param 1", "fx 2 param 2", "mod shape",
    "step speed",   "xlfo shape",   "osc 1 pan",  "osc 2 pan",    "noise",        "fold balance", "corrupt",
    "drive tone",   "drive mix",    "key track",  "env amount"};
static const char* const kMatDstShort[kMatEvery] = {
    "m.frq",  "m.dep",  "pitch",  "timbre", "shape",  "blend",  "gate",   "c.spd",  "env w",  "fx sz",
    "c.shp",  "c.wid",  "c.hgt",  "g.shp",  "xlfo",   "fx1 mx", "fx2 mx", "fx2 sz", "drive",  "sub",
    "morph",  "glide",  "analog", "spread", "detune", "reso",   "vactrl", "x.fm",   "sub t",  "volume",
    "f1 dec", "f1 ton", "f1 mod", "f2 dec", "f2 ton", "f2 mod", "c.sh2",  "c.mix",  "chaos",  "st.smo",
    "f1 pre", "f1 low", "f1 p1",  "f1 p2",  "f2 pre", "f2 low", "f2 p1",  "f2 p2",  "m.shp",  "st.spd",
    "xl.shp", "pan 1",  "pan 2",  "noise",  "balnce", "corrpt", "d.tone", "d.mix",  "keytrk", "env.am"};
static const char* const kChaosNames[3] = {"lorenz", "rossler", "logistic"};
static const char* const kSubOctNames[3] = {"same", "-1 oct", "-2 oct"};
static const char* const kVDriveNames[] = {"soft clip", "hard clip", "foldback", "corrode", "tape", "circuit bent"};
static constexpr int kVDriveCount = 6;
static const char* const kFilterNames[] = {
    "west coast", "ladder", "acid", "scream",     "smooth", "band pass",
    "high pass",  "vowel",  "comb", "both coast", "notch"}; // in the order of CharacterFilter::Kind
constexpr float kSoftAttack = 0.3228f;                      // where the gate opens as a vactrol does
static constexpr int kFilterKinds = 11;
// mod osc low range: through the printed marks (.4, 1, 2.2, 5, 12, 33 Hz at even steps), log-interpolated;
// values past either end (modulation) continue along the end segment
inline float modLowHz(float v)
{
    static const float m[6] = {0.4f, 1.0f, 2.2f, 5.0f, 12.0f, 33.0f};
    const float x = v * 5.0f;
    int i = (int)std::floor(x);
    i = i < 0 ? 0 : (i > 4 ? 4 : i);
    const float f = x - (float)i;
    return m[i] * std::pow(m[i + 1] / m[i], f);
}
static const char* const kScaleNames[kScaleCount] = {
    "chromatic",     "major",        "minor",          "dorian",         "phrygian",   "lydian",
    "mixolydian",    "harm minor",   "pent major",     "pent minor",     "whole tone", "blues",
    "fifths",        "maj triad",    "min triad",      "octaves",        "locrian",    "melodic min",
    "harm major",    "lydian dom",   "super locrian",  "half-whole dim", "augmented",  "prometheus",
    "hirajoshi",     "in sen",       "iwato",          "kumoi",          "yo",         "ryukyu",
    "pelog selisir", "phrygian dom", "bhairav",        "hungarian min",  "persian",    "whole-half dim",
    "dorian #4",     "lydian aug",   "8-tone spanish", "pelog tembung",  "messiaen 3", "messiaen 4",
    "messiaen 5",    "messiaen 6",   "messiaen 7"};
static const uint16_t kScaleMasks[kScaleCount] = {
    0xFFF, 0xAB5, 0x5AD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x9AD, 0x295, 0x4A9, 0x555, 0x4E9, 0x081, 0x091, 0x089,
    0x001, // fifths = root + 5th, triads, octaves only
    0x56B, 0xAAD, 0x9B5, 0x6D5, 0x55B, 0x6DB, 0x999, 0x655, 0x18D, 0x4A3, 0x463, 0x28D, 0x2A5, 0x8B1, 0x18B,
    0x5B3, 0x9B3, 0x9CD, 0x973, 0xB6D, 0x6CD, 0xB55, 0x57B, 0x1A3, 0xDDD, 0x9E7, 0x8E3, 0xD75, 0xBEF};
// how far the pitch slider goes per step, counted from the note you play (so it works in every key). 0 = off. The scale
// lock (pQuantize) comes after it 1 = octaves and fifths; from 2 on: 1 .. 12 semitones
static constexpr int kEvenStepsMax = 16; // modulation and timbre: 2 .. 16 steps from bottom to top
static constexpr int kStepCount = 14;
static const char* const kStepNames[kStepCount] = {
    "off",        "oct + 5th", "1  semitone", "2  tone", "3  min 3rd",  "4  maj 3rd",  "5  4th",
    "6  tritone", "7  5th",    "8  min 6th",  "9  6th",  "10  min 7th", "11  maj 7th", "12  octave"};
inline float stepSnap(int step, float semis)
{
    if (step == 1) { // octaves and fifths, as the feet settings of old organs: 16 8 5 1/3 4 2 2/3 2
        static const float f[6] = {-12, 0, 7, 12, 19, 24};
        float b = f[0];
        for (float x : f)
            if (std::fabs(x - semis) < std::fabs(b - semis)) b = x;
        return b;
    }
    const float w = (float)(step - 1);
    return step > 1 ? std::round(semis / w) * w : semis;
}
inline float stepSnapFar(int step, float semis) // the same for a dial that goes further: +-3 octaves
{
    if (step != 1) return stepSnap(step, semis);
    const float oct = 12 * std::floor(semis / 12), in = semis - oct;
    return oct + (in < 3.5f ? 0.f : in < 9.5f ? 7.f : 12.f);
}
// the order they are listed in: western, pentatonic / symmetric / chords, japanese and other world scales (12 to a
// column)
static const int kScaleOrder[kScaleCount] = {0,  1,  2,  3,  4,  5,  6,  16, 7,  17, 18, 36, 31, 38, 19,
                                             20, 8,  9,  11, 10, 21, 35, 22, 23, 12, 13, 14, 15, 32, 33,
                                             34, 24, 25, 26, 27, 28, 29, 30, 39, 37, 40, 41, 42, 43, 44};
static const char* const kNoteNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char* const kTuningNames[4] = {"12-tet", "just", "pythag", "24-tet"};
static const char* const kVoiceModeNames[4] = {"mono", "legato", "poly", "unison"};
enum VoiceMode { kVmMono, kVmLegato, kVmPoly, kVmUnison };
static constexpr int kMaxVoices = 8, kUnisonVoices = 4; // unison default; v_unison picks 2..8

// parameter info for every index, matrix entries generated
inline const ParamInfo& P(uint32_t i)
{
    struct MatTable {
        ParamInfo info[kMatRows * kMatEvery];
        char names[kMatRows * kMatEvery][40];
        char syms[kMatRows * kMatEvery][24]; // the first page, then the second
        MatTable()
        {
            for (uint32_t s = 0; s < kMatRows; ++s)
                for (uint32_t d = 0; d < kMatEvery; ++d) {
                    const uint32_t k = d == kDstAmount     ? 826 + s
                                       : s == kSrcLevels   ? 767 + d
                                       : d >= kDstMore     ? 689 + s * kMatMore + d - kDstMore
                                       : d >= kDstPan      ? 663 + s * 2 + d - kDstPan
                                       : s >= kSrcEnv2     ? 561 + (s - kSrcEnv2) * kMatEnvRow + d
                                       : d == kDstXlShape  ? 550 + s
                                       : s == kSrcSteps    ? 500 + d
                                       : d == kDstStepRate ? 490 + s
                                       : d == kDstShape    ? 480 + s
                                       : d >= kMatOld      ? 400 + s * 8 + d - kMatOld
                                       : s >= kMatPaged    ? kMatPaged * kMatOld + d
                                       : d < kMatDst       ? s * kMatDst + d
                                       : d < 20            ? kMatPaged * kMatDst + s * kMatDst + d - kMatDst
                                                           : 180 + s * 20 + d - 20;
                    std::snprintf(names[k], 40, "Mod %s > %s", kMatSrcNames[s], kMatDstNames[d]);
                    std::snprintf(syms[k], 24, "mat_%u_%u", s, d);
                    // 1 is half the travel of a control (two octaves of pitch): twice that, so one source can sweep all
                    // of it
                    const float most = d == 2 ? 1.0f : 2.0f;
                    info[k] = {names[k], syms[k], kCont, -most, most, 0, false};
                }
        }
    };
    static const MatTable table;
    static const ParamInfo extra[] = {
        {"Mod Freq Quantize", "mod_quantize", kBool, 0, 1, 0, false},
        {"Voice Mode", "voice_mode", kEnum, 0, 3, 0, false},
        {"Unison Detune", "v_detune", kCont, 0, 1, 0.53f, false},
        {"Unison Voices", "v_unison", kEnum, 2, 8, 4, false},
        {"Variations", "v_variations", kEnum, 1, 8, 4, false},
        {"Stereo Spread", "v_spread", kCont, 0, 1, 0.15f, false},
        {"Drift", "v_drift", kCont, 0, 1, 0, false},
        {"Timbre Variation", "v_timbre_var", kCont, 0, 1, 0, false},
        {"Envelope Variation", "v_env_var", kCont, 0, 1, 0, false},
        {"Filter Variation", "v_filter_var", kCont, 0, 1, 0, false},
        {"Strum", "v_strum", kCont, 0, 1, 0, false},
        {"Variation Dials", "v_dials", kEnum, 0, 8, 0, false},
        // (dial target/amount entries follow, then FX 2)
        {"Dial 1 Target", "v_dial1_tgt", kEnum, 0, 12, 0, false},
        {"Dial 2 Target", "v_dial2_tgt", kEnum, 0, 12, 0, false},
        {"Dial 3 Target", "v_dial3_tgt", kEnum, 0, 12, 0, false},
        {"Dial 4 Target", "v_dial4_tgt", kEnum, 0, 12, 0, false},
        {"Dial 5 Target", "v_dial5_tgt", kEnum, 0, 12, 0, false},
        {"Dial 6 Target", "v_dial6_tgt", kEnum, 0, 12, 0, false},
        {"Dial 7 Target", "v_dial7_tgt", kEnum, 0, 12, 0, false},
        {"Dial 8 Target", "v_dial8_tgt", kEnum, 0, 12, 0, false},
        {"Dial 1 Amount", "v_dial1_amt", kCont, 0, 1, 0, false},
        {"Dial 2 Amount", "v_dial2_amt", kCont, 0, 1, 0, false},
        {"Dial 3 Amount", "v_dial3_amt", kCont, 0, 1, 0, false},
        {"Dial 4 Amount", "v_dial4_amt", kCont, 0, 1, 0, false},
        {"Dial 5 Amount", "v_dial5_amt", kCont, 0, 1, 0, false},
        {"Dial 6 Amount", "v_dial6_amt", kCont, 0, 1, 0, false},
        {"Dial 7 Amount", "v_dial7_amt", kCont, 0, 1, 0, false},
        {"Dial 8 Amount", "v_dial8_amt", kCont, 0, 1, 0, false},
        {"FX 2 Select", "fx2_type", kEnum, 0, kFxCount - 1, 1, false},
        {"FX 2 Dry/Wet", "fx2_mix", kCont, 0, 1, 0.0f, false},
        {"FX 2 Size", "fx2_size", kCont, 0, 1, 0.5f, false},
        {"Cycler Width", "cyc_point", kCont, 0, 1, 0.5f, false},
        {"Voice Drive", "v_drive", kCont, 0, 1, 0.15f, false},
        {"Voice Drive Type", "v_drive_type", kEnum, 0, kVDriveCount - 1, 0, false},
        {"Cycler Tempo Sync", "cyc_sync", kBool, 0, 1, 0, false},
        {"XLFO Tempo Sync", "xlfo_sync", kBool, 0, 1, 0, false},
        {"Delay Tempo Sync", "fx_sync", kBool, 0, 1, 0, false},
        {"MPE", "mpe", kBool, 0, 1, 0, false},
        {"Random Slew", "rand_slew", kCont, 0, 1, 0.0f, false},
        {"Analog", "v_analog", kCont, 0, 1, 0.15f, false},
        {"Morph", "morph", kCont, 0, 1, 0.0f, false},
        {"FX 1 Decay", "fx_decay", kCont, 0, 1, 0.5f, false},
        {"FX 1 Pre-Delay", "fx_pre", kCont, 0, 1, 0.0f, false},
        {"FX 1 Tone", "fx_tone", kCont, 0, 1, 0.5f, false},
        {"FX 1 Mod", "fx_mod", kCont, 0, 1, 0.3f, false},
        {"FX 1 Low End", "fx_low", kCont, 0, 1, 0.5f, false},
        {"FX 1 Param 1", "fx_p1", kCont, 0, 1, 0.5f, false},
        {"FX 1 Param 2", "fx_p2", kCont, 0, 1, 0.5f, false},
        {"FX 1 Freeze", "fx_freeze", kBool, 0, 1, 0, false},
        {"FX 2 Decay", "fx2_decay", kCont, 0, 1, 0.5f, false},
        {"FX 2 Pre-Delay", "fx2_pre", kCont, 0, 1, 0.0f, false},
        {"FX 2 Tone", "fx2_tone", kCont, 0, 1, 0.5f, false},
        {"FX 2 Mod", "fx2_mod", kCont, 0, 1, 0.3f, false},
        {"FX 2 Low End", "fx2_low", kCont, 0, 1, 0.5f, false},
        {"FX 2 Param 1", "fx2_p1", kCont, 0, 1, 0.5f, false},
        {"FX 2 Param 2", "fx2_p2", kCont, 0, 1, 0.5f, false},
        {"FX 2 Freeze", "fx2_freeze", kBool, 0, 1, 0, false},
        {"Sub Level", "sub_level", kCont, 0, 1, 0.0f, false},
        {"Sub Octave", "sub_oct", kEnum, 0, 2, 1, false},
        {"Sub Tone", "sub_tone", kCont, 0, 1, 0.0f, false},
        {"Cycler One Way", "cyc_uni", kBool, 0, 1, 0, false},
        {"Glide Every Note", "glide_all", kBool, 0, 1, 0, false},
        {"XLFO Shape", "xlfo_shape", kEnum, 0, 1, 0, false},
        {"Step 1", "step_1", kCont, -1, 1, 0.0f, false},
        {"Step 2", "step_2", kCont, -1, 1, 0.583333f, false},
        {"Step 3", "step_3", kCont, -1, 1, 0.25f, false},
        {"Step 4", "step_4", kCont, -1, 1, 1.0f, false},
        {"Step 5", "step_5", kCont, -1, 1, -0.416667f, false},
        {"Step 6", "step_6", kCont, -1, 1, 0.833333f, false},
        {"Step 7", "step_7", kCont, -1, 1, 0.25f, false},
        {"Step 8", "step_8", kCont, -1, 1, -1.0f, false},
        {"Step 1 Level", "step_1_lev", kCont, 0, 1, 1.0f, false},
        {"Step 2 Level", "step_2_lev", kCont, 0, 1, 0.7f, false},
        {"Step 3 Level", "step_3_lev", kCont, 0, 1, 0.85f, false},
        {"Step 4 Level", "step_4_lev", kCont, 0, 1, 0.6f, false},
        {"Step 5 Level", "step_5_lev", kCont, 0, 1, 1.0f, false},
        {"Step 6 Level", "step_6_lev", kCont, 0, 1, 0.7f, false},
        {"Step 7 Level", "step_7_lev", kCont, 0, 1, 0.85f, false},
        {"Step 8 Level", "step_8_lev", kCont, 0, 1, 0.75f, false},
        {"Step Count", "step_len", kEnum, 1, 8, 8, false},
        {"Step Smooth", "step_smooth", kCont, 0, 1, 0, false},
        {"Step Advance", "step_adv", kEnum, 0, 1, 0, false},
        {"Step Trigger", "step_trig", kBool, 0, 1, 0, false},
        {"Voice Drive Tone", "v_drive_tone", kCont, 0, 1, 0.5f, false},
        {"Voice Drive Mix", "v_drive_mix", kCont, 0, 1, 1, false},
        {"FX On", "fx_on", kBool, 0, 1, 1, false},
        {"Pitch Steps", "pitch_step", kEnum, 0, kStepCount - 1, 0, false},
        {"Whole Cycle Shapes", "cyc_whole", kBool, 0, 1, 0, false},
        {"Modulation Steps", "mod_steps", kEnum, 0, kEvenStepsMax, 0, false},
        {"Timbre Steps", "timbre_steps", kEnum, 0, kEvenStepsMax, 0, false},
        {"FX Order", "fx_order", kBool, 0, 1, 0, false},
        {"Morph Keeps FX", "morph_keep_fx", kBool, 0, 1, 1, false},
        {"Poly Voices", "poly_voices", kEnum, 2, kMaxVoices, kMaxVoices, false},
        {"Poly Detune", "poly_detune", kCont, 0, 1, 0, false},
        {"Note Priority", "note_prio", kEnum, 0, 2, 0, false},
        {"XLFO Pause", "xlfo_pause", kBool, 0, 1, 0, false},
        {"XLFO Note Restart", "xlfo_key", kBool, 0, 1, 0, false},
        {"Noise Level", "noise_level", kCont, 0, 1, 0.0f, false},
        {"Filter Character", "filter_kind", kEnum, 0, kFilterKinds - 1, 0, false},
        {"Mod Osc Shape", "mod_shape", kCont, 0, 1, 0, false},
        {"Steps On", "steps_on", kBool, 0, 1, 0, false},
        {"Step Rate", "step_rate", kCont, 0, 1, 0.4f, false},
        {"Step Sync", "step_sync", kBool, 0, 1, 0, false},
        {"Step Pause", "step_pause", kBool, 0, 1, 0, false},
        {"Step Note Restart", "step_key", kBool, 0, 1, 0, false},
        {"XLFO Shape", "xlfo_shape_mix", kCont, 0, 1, 0, false},
        {"Mod Osc Sync", "mod_sync", kBool, 0, 1, 0, false},
        {"Drive Before Filter", "drive_before", kBool, 0, 1, 0, false},
        {"Drive After Filter", "drive_after", kBool, 0, 1, 1, false},
        {"Drive After Effects", "drive_last", kBool, 0, 1, 0, false},
        {"Master Tune", "tune", kCont, 0, 1, 0.5f, false},
        {"Cycler Once", "cyc_once", kBool, 0, 1, 0, false},
        {"XLFO Once", "xlfo_once", kBool, 0, 1, 0, false},
        {"Filter Separate", "filter_free", kBool, 0, 1, 0, false},
        {"Env 2 Attack", "env2_a", kCont, 0, 1, 0, false},
        {"Env 2 Decay", "env2_d", kCont, 0, 1, 0.62f, false},
        {"Env 2 Sustain", "env2_s", kCont, 0, 1, 0, false},
        {"Env 2 Release", "env2_r", kCont, 0, 1, 0.62f, false},
        {"Env 3 Attack", "env3_a", kCont, 0, 1, 0, false},
        {"Env 3 Decay", "env3_d", kCont, 0, 1, 0.62f, false},
        {"Env 3 Sustain", "env3_s", kCont, 0, 1, 0, false},
        {"Env 3 Release", "env3_r", kCont, 0, 1, 0.62f, false},
        {"Random Closeness", "rand_close", kCont, 0, 1, 0, false},
        {"Filter Key Track", "filter_key", kCont, 0, 1, 0, false},
        {"Amp Envelope", "vol_env", kEnum, 0, 3, 0, false},
        {"Gate Attack", "gate_attack", kCont, 0, 1, kSoftAttack, false},
        {"Filter Base", "filter_base", kCont, 0, 1, 0, false},
        {"Envelope Down", "env_down", kCont, 0, 1, 0, false},
        {"Osc 2 Pitch Steps", "mod_pstep", kEnum, 0, kStepCount - 1, 0, false},
        {"Osc 1 Pan", "pan_1", kCont, 0, 1, 0.5f, false},
        {"Osc 2 Pan", "pan_2", kCont, 0, 1, 0.5f, false},
        {"Step Corrupt", "step_corrupt", kCont, 0, 1, 0, false},
        {"Filter Parallel", "filter_par", kBool, 0, 1, 0, false},
        {"Fold Filter Balance", "fold_mix", kCont, 0, 1, 0.5f, false},
        {"Level Steps", "level_len", kEnum, 0, 8, 0, false},
        {"Level Speed", "level_rate", kEnum, 0, kLvRates - 1, 4, false},
    };
    if (i < pMatBase) return kParams[i];
    if (i >= pMatAmount && i <= pMatAmountLast) return table.info[826 + i - pMatAmount];
    if (i >= pMatLevels && i <= pMatLevelsLast) return table.info[767 + i - pMatLevels];
    if (i >= pMatMore && i <= pMatMoreLast) return table.info[689 + i - pMatMore];
    if (i >= pMatPan && i <= pMatPanLast) return table.info[663 + i - pMatPan];
    if (i >= pMatEnvs && i <= pMatEnvsLast) return table.info[561 + i - pMatEnvs];
    if (i >= pMatXlShape && i <= pMatXlShapeLast) return table.info[550 + i - pMatXlShape];
    if (i >= pMatStRate && i <= pMatStRateLast) return table.info[490 + i - pMatStRate];
    if (i >= pMatSteps && i <= pMatStepsLast) return table.info[500 + i - pMatSteps];
    if (i >= pMatShape && i <= pMatShapeLast) return table.info[480 + i - pMatShape];
    if (i >= pMatFx && i <= pMatFxLast) return table.info[400 + i - pMatFx];
    if (i >= pMatKey && i <= pMatKeyLast) return table.info[kMatPaged * kMatOld + i - pMatKey];
    if (i < pMatBase + kMatPaged * kMatDst) return table.info[i - pMatBase];
    if (i >= pMat3Base && i <= pMat3Last) return table.info[180 + i - pMat3Base];
    if (i >= pMat2Base && i <= pMat2Last) return table.info[kMatPaged * kMatDst + i - pMat2Base];
    return extra[i - (pMatBase + kMatPaged * kMatDst) - (i > pMat2Last ? kMatPaged * kMatDst : 0) -
                 (i > pMat3Last ? 180 : 0) - (i > pMatKeyLast ? kMatOld : 0) - (i > pMatFxLast ? 80 : 0) -
                 (i > pMatShapeLast ? 10 : 0) - (i > pMatStRateLast ? 60 : 0) - (i > pMatXlShapeLast ? 11 : 0) -
                 (i > pMatEnvsLast ? 102 : 0) - (i > pMatPanLast ? 26 : 0) - (i > pMatMoreLast ? 78 : 0) -
                 (i > pMatLevelsLast ? 59 : 0) -
                 (i > pMatAmountLast ? 14 : 0)]; // the second page sits in the middle of these
}
