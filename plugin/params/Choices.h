// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The names and groups of everything you can choose (effects, wave shapes, modes), and the maths behind the
// gate shapes, tempo divisions and cycler speed.
#pragma once

#include "Table.h"
#include <algorithm>
#include <cmath>

static const char* const kXShapeNames[2] = {"triangle", "steps"};
static const char* const kStAdvNames[2] = {"time", "per note"};
static const char* const kXlfoDestNames[8] = {"off",    "mod freq", "mod depth", "pitch",
                                              "timbre", "blend",    "gate",      "fx size"};
static const char* const kModWaveNames[3] = {"saw", "square", "triangle"};
static const char* const kModRangeNames[3] = {"low", "high", "track"};
static const char* const kShapeTgtNames[3] = {"spike", "square", "saw"};
static const char* const kBlendSrcNames[3] = {"m.osc", "aux", "noise"};
static const char* const kLpgNames[3] = {"lpg", "combo", "vca"};
static const char* const kFxNames[76] = {
    "room",           "hall",        "shimmer",     "digital", "ping pong",    "dub echo",      "chorus",
    "flanger",        "jet flange",  "pitch shift", "detune",  "auto pan",     "filter sweep",  "delay + room",
    "chorus + delay", "pan delay",   "drive",       "fuzz",    "bitcrush",     "drive + delay", "crush + room",
    "plate",          "spring",      "swell",       "bloom",   "cloud",        "chorale",       "magneto",
    "nonlinear",      "reflections", "studio tape", "tape",    "dub",          "worn tape",     "analog",
    "ambient",        "radio",       "layers",      "shuffle", "glide",        "mist",          "drone",
    "chain",          "stutter",     "break",       "arp",     "taps",         "warp",          "soft clip",
    "hard clip",      "foldback",    "corrode",     "tape",    "circuit bent", "volume",        "pan",
    "filter",         "noise",       "drive",       "pitch",   "repeat",       "reverse",       "half time",
    "tape stop",      "digital",     "west coast",  "ladder",  "acid",         "scream",        "smooth",
    "band pass",      "high pass",   "vowel",       "comb",    "both coast",   "notch"};
// two effects in one: no longer offered, still there for sounds saved with them
inline bool fxIsCombo(int t)
{
    return t == 13 || t == 14 || t == 19 || t == 20;
}
static constexpr int kFxPick = 56; // every effect on offer, grouped by kind
inline int fxPickType(int i)
{
    static const int t[kFxPick] = {31, 32, 34, 64, 35, 36,                      // delay
                                   0,  1,  21, 22, 2,  24, 25,                  // reverb
                                   37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,  // granular
                                   48, 49, 50, 51, 52, 53,                      // distortion
                                   6,  7,  8,                                   // modulation: chorus and flangers
                                   9,  10,                                      // pitch
                                   54, 55, 56, 57, 58, 59, 60, 61, 62, 63,      // motion
                                   65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75}; // the filters
    return t[std::max(0, std::min(kFxPick - 1, i))];
}
inline int fxPickIndex(int type)
{
    for (int i = 0; i < kFxPick; ++i)
        if (fxPickType(i) == type) return i;
    return -1;
}

// the select dial: the kinds of effect by name; the type within each is picked in the FX menu. The families sit in a
// row in fxPickType.
static constexpr int kFxFams = 8;
static const char* const kFxFamNames[kFxFams] = {"delay",      "reverb", "granular", "distortion",
                                                 "modulation", "pitch",  "motion",   "filter"};
inline int fxFamStart(int f)
{
    static const int s[kFxFams + 1] = {0, 6, 13, 24, 30, 33, 35, 45, kFxPick};
    return s[f];
}
inline int fxFamily(int t)
{
    if (t == 13) return 0; // the ones that are no longer offered
    if (t == 14) return 4;
    if (t >= 16 && t <= 20) return 3;
    if (t == 11 || t == 12) return 6;
    if ((t >= 3 && t <= 5) || t == 15 || t == 30 || t == 33) return 0;
    if ((t >= 23 && t <= 29 && t != 24 && t != 25)) return 1;
    const int i = fxPickIndex(t);
    for (int f = kFxFams - 1; f > 0; --f)
        if (i >= fxFamStart(f)) return f;
    return 0;
}
// which reverb machine an effect type is (Sky::Machine order), or -1
inline int fxSky(int t)
{
    switch (t) {
    case 0: return 0;
    case 1: return 1;
    case 21: return 2;
    case 22: return 3;
    case 23: return 4;
    case 24: return 5;
    case 25: return 6;
    case 26: return 7;
    case 2: return 8;
    case 27: return 9;
    case 28: return 10;
    case 29: return 11;
    default: return -1;
    }
}
// the echo machines (Echo.h), or -1
inline int fxEcho(int t)
{
    return t == 64 ? 7 : t >= 30 && t <= 36 ? t - 30 : -1;
}
// the eleven granular players (Grains.h), or -1
inline int fxGrain(int t)
{
    return t >= 37 && t <= 47 ? t - 37 : -1;
}
// the six distortions, the same as the voice drive (Distortion.h), or -1
inline int fxDirt(int t)
{
    return t >= 48 && t <= 53 ? t - 48 : -1;
}
// the ten motion effects (Motion.h), or -1
inline int fxMotion(int t)
{
    return t >= 54 && t <= 63 ? t - 54 : -1;
}
// the filters of the voices, in the order of CharacterFilter::Kind, or -1
inline int fxFilter(int t)
{
    return t >= 65 && t <= 75 ? t - 65 : -1;
}
inline bool fxIsDelay(int t) // its size is a time, so it can follow the tempo
{
    return fxGrain(t) >= 0 || (t >= 3 && t <= 5) || t == 15 || fxEcho(t) >= 0;
}
// the four versions of each granular player
inline const char* grainKindName(int g, int k)
{
    static const char* const n[11][4] = {{"1 + half", "1 + double", "half to double", "far apart"},
                                         {"half speed", "octaves", "ratchets", "filtered"},
                                         {"rising", "falling", "up an octave", "both ways"},
                                         {"same pitch", "octaves", "fifths", "slow"},
                                         {"unison", "octave down", "fifths", "wide"},
                                         {"newest first", "oldest first", "fifths", "octaves"},
                                         {"even", "speeding up", "pitch steps", "scattered"},
                                         {"pitch bursts", "stuck", "cut up", "tape stop"},
                                         {"octaves", "fifths", "fourths", "low and high"},
                                         {"even", "dotted", "gallop", "bouncing"},
                                         {"darker", "resonant", "climbing", "sinking"}};
    return n[g][k];
}
// the advanced knobs: which ones an effect uses and what they are called. n: 0 decay, 1 pre, 2 tone, 3 mod, 4 low, 5
// p1, 6 p2, 7 freeze
inline const char* fxAdvName(int t, int n)
{
    static const char* const p1[12] = {"diffuse", "diffuse", "diffuse", "dwell", "rise",  "length",
                                       "diffuse", "vowel",   "amount",  "heads", "shape", "shape"};
    static const char* const p2[12] = {"early", "mid",       "width",    "springs", "dry swell", "feedback",
                                       "width", "resonance", "interval", "diffuse", "diffuse",   "position"};
    static const char* const echo[7] = {"feedback", "saturate", "high cut", "wobble", "low cut", "stereo", "glide"};
    if (fxEcho(t) >= 0) return n < 7 ? echo[n] : nullptr;
    static const char* const grain[8] = {"repeats",   "activity", "filter",  "wobble",
                                         "resonance", "shape",    "version", "hold"};
    if (fxGrain(t) >= 0) return grain[n];
    static const char* const dirt[8] = {"input", "stages", "tone", nullptr, "low end", "output", nullptr, nullptr};
    if (fxDirt(t) >= 0) return dirt[n];
    static const char* const pass[8] = {"resonance", "drive", "slope", "stereo", nullptr, nullptr, nullptr, nullptr};
    if (fxFilter(t) >= 0) return pass[n];
    if (const int k = fxMotion(t); k >= 0) {
        static const char* const own[10] = {nullptr,    nullptr, "type",  "colour", "kind",
                                            "interval", "step",  nullptr, "speed",  nullptr};
        const bool cuts = k >= 6;
        switch (n) {
        case 0: return "depth";
        case 1: return cuts ? nullptr : "shape";
        case 2: return k == 2 ? "cutoff" : "tone";
        case 3: return cuts ? nullptr : "smooth";
        case 4: return k == 2 ? "resonance" : "low end";
        case 5: return k == 6 ? "repeats" : "pattern";
        case 6: return own[k];
        default: return nullptr;
        }
    }
    const int m = fxSky(t);
    if (n == 2) return "tone";
    if (n == 4) return "low end";
    if (m >= 0) switch (n) {
        case 0: return m == 9 ? "feedback" : m == 10 ? nullptr : m == 11 ? "liveness" : "decay";
        case 1: return m == 9 ? nullptr : m == 10 ? "feedback" : "pre-delay";
        case 3: return m >= 10 ? nullptr : "mod";
        case 5: return p1[m];
        case 6: return p2[m];
        case 7: return m >= 10 ? nullptr : "freeze";
        }
    if (fxIsDelay(t)) {
        if (n == 0) return "feedback";
        if (n == 3) return "wow";
    }
    return nullptr;
}

// gate control slider, bottom to top:
//   thin pulse, narrow gate, triangle, three hold-then-decay shapes getting longer,
//   then sustained: gate, rounded, swell (from "sus" up), then "press" and "cycle" at the very top
//   where MIDI pressure or the cycler sets the gate level directly instead of an envelope.
static constexpr int kEnvShapes = 9;
static constexpr float kGateEnvTop = 0.8f;   // envelope shapes occupy 0 .. 0.8 (one per 0.1)
static constexpr float kGatePressPos = 0.9f; // "press"
static constexpr float kGateCyclePos = 1.0f; // "cycle"
static constexpr float kSustainFrom = 0.3f;  // first sustained shape (the steps hold a lower level)
inline int gateZone(float v)
{
    return v >= 0.95f ? 2 : (v >= 0.85f ? 1 : 0);
} // 0 envelope, 1 press, 2 cycle
inline float gateEnvPos(float v)
{
    const float x = v / kGateEnvTop;
    return x < 0 ? 0 : (x > 1 ? 1 : x);
}
// the nine gate shapes (bottom to top): thin pulse, narrow gate, triangle, three "step" shapes (a short peak,
// a drop to a lower level held while the key is down, then the release), the square gate, a trapezoid, a wide
// trapezoid. a = attack, h = peak hold, d = drop to the held level, r = release, sus = held level (fractions of the env
// width)
inline void envelopeShape(float pos01, float& aFrac, float& hFrac, float& dFrac, float& sus, float* rFracOut = nullptr)
{
    //                                  thin   narrow  tri   step-s  step-m  step-l  square  trap   wide
    static const float aF[kEnvShapes] = {0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.01f, 0.3f, 1.0f};
    static const float hF[kEnvShapes] = {0.0f, 0.25f, 0.0f, 0.03f, 0.05f, 0.08f, 0.0f, 0.0f, 0.0f};
    static const float dF[kEnvShapes] = {0.54f, 0.04f, 0.5f, 0.06f, 0.12f, 0.2f, 0.25f, 0.5f, 1.5f};
    static const float rF[kEnvShapes] = {0.54f, 0.04f, 0.5f, 0.25f, 0.5f, 0.9f, 0.25f, 0.5f, 1.5f};
    static const float sL[kEnvShapes] = {0.0f, 0.0f, 0.0f, 0.55f, 0.55f, 0.55f, 1.0f, 1.0f, 1.0f};
    const float x = (pos01 < 0 ? 0 : (pos01 > 1 ? 1 : pos01)) * (kEnvShapes - 1);
    const int i = x >= kEnvShapes - 1 ? kEnvShapes - 2 : (int)x;
    const float f = x - (float)i;
    aFrac = aF[i] + (aF[i + 1] - aF[i]) * f;
    hFrac = hF[i] + (hF[i + 1] - hF[i]) * f;
    dFrac = dF[i] + (dF[i + 1] - dF[i]) * f;
    sus = sL[i] + (sL[i + 1] - sL[i]) * f;
    if (rFracOut) *rFracOut = rF[i] + (rF[i + 1] - rF[i]) * f;
}
// below this the low pass gate has next to no lag. What was made before that keeps the shortest it had
constexpr float kTight = 0.03f;
inline float releaseV9toV10(float v)
{
    return v < 0.1f ? kTight + v * (0.1f - kTight) / 0.1f : v;
}
inline float softRelease(float v)
{
    return v < 0.1f ? (v - kTight) * 0.1f / (0.1f - kTight) : v;
} // and back
// how long the gate takes to open: 0.2 ms .. 0.5 s
inline float gateOpens(float v)
{
    return v == kSoftAttack ? 0.0025f : 0.0002f * std::pow(2500.0f, v);
}
// v1.12: the gate shapes became the set. Old low sustain / full sustain / swell positions move to the
// nearest new shape: low sustain -> step, full sustain -> square, swell stays the wide trapezoid
// The first shape was a burst of 3% of the length, and is a fall as long as all of it. A sound that was made with it,
// or between it and the second, gets the shape and the length that hold and fall for as long as they did
inline void burstV10toV11(float& shape, float& length)
{
    const float at = gateEnvPos(shape) * (kEnvShapes - 1);
    if (shape > kGateEnvTop || at >= 1) return;
    const float hold = 0.03f + 0.22f * at, fall = 0.02f + 0.02f * at, ratio = hold / fall,
                now = 0.54f * ratio / (0.25f + 0.5f * ratio);
    shape = now * kGateEnvTop / (kEnvShapes - 1);
    length = std::max(0.0f, length + std::log(fall / (0.54f - 0.5f * now)) / std::log(2000.0f));
}
inline float gateShapeV5toV6(float v)
{
    if (v < 0.6f - 1e-6f || v > kGateEnvTop + 1e-6f) return v;
    if (v <= 0.7f) return 0.4f + (v - 0.6f) * 2.0f;
    return 0.6f + (v - 0.7f) * 2.0f;
}
// presets made before the low-sustain shape: same attack and decay on the new layout (v4 -> v5)
inline float gateShapeV4toV5(float v)
{
    if (v < 0.6f - 1e-6f || v >= 0.85f) return v; // percussive shapes, press, cycle: unchanged
    float a;                                      // old attack fraction at this position
    if (v <= 0.7f)
        a = 0.01f + 0.39f * (v - 0.6f) / 0.1f; // old gate -> round
    else
        a = 0.4f + 0.6f * std::min(1.0f, (v - 0.7f) / 0.1f); // old round -> swell
    return 0.7f + 0.1f * (a - 0.01f) / 0.99f;                // new full sustain -> swell
}
inline float evenStep(float v01, float steps) // 0 or 1 = no steps
{
    return steps < 1.5f ? v01 : std::round(v01 * steps) / steps;
}
static constexpr float kKeyTrigZone = 0.08f; // speed slider at the bottom = key trig (one cycle per note)
// tempo sync divisions, slowest to fastest (slider bottom = slow, top = fast), in beats per cycle
static constexpr int kSyncDivs = 16;
// how fast the levels go against the steps
static const float kLvRate[kLvRates] = {0.25f, 1.0f / 3, 0.5f, 2.0f / 3, 1, 1.5f, 2, 3, 4};
static const char* const kLvRateNames[kLvRates] = {"1/4 of the steps", "1/3 of the steps",  "1/2 of the steps",
                                                   "2/3 of the steps", "same as the steps", "3/2 of the steps",
                                                   "twice the steps",  "3 times the steps", "4 times the steps"};
static const char* const kSyncNames[kSyncDivs] = {"4 bars", "2 bars", "1 bar", "1/2.", "1/2", "1/2T",
                                                  "1/4.",   "1/4",    "1/4T",  "1/8.", "1/8", "1/8T",
                                                  "1/16.",  "1/16",   "1/16T", "1/32"};
static const float kSyncBeats[kSyncDivs] = {16,       8,     4,    3,        2,      4.0f / 3, 1.5f,     1,
                                            2.0f / 3, 0.75f, 0.5f, 1.0f / 3, 0.375f, 0.25f,    1.0f / 6, 0.125f};
inline int syncIndex(float v01)
{
    const int i = (int)std::lround(v01 * (kSyncDivs - 1));
    return i < 0 ? 0 : (i >= kSyncDivs ? kSyncDivs - 1 : i);
}
// the cycler's speed slider above the key trig zone, as a division
inline int cycSyncIndex(float speed01)
{
    return syncIndex((speed01 - kKeyTrigZone) / (1.0f - kKeyTrigZone));
}
// delays: the size knob picks from 1/32 up to 1/2. (longer ones won't fit in the delay line)
inline int delaySyncIndex(float size01)
{
    const int lo = 3;
    return kSyncDivs - 1 - (int)std::lround((size01 < 0 ? 0 : size01 > 1 ? 1 : size01) * (kSyncDivs - 1 - lo));
}
// speed scale: .01 s at the top, then x5 per mark: .05, .25, 1.25, 6.25, key trig at the bottom
inline float cyclerPeriod(float v)
{
    const float k = (1.0f - (v < kKeyTrigZone ? kKeyTrigZone : (v > 1 ? 1 : v))) * 5.0f; // 0 = top mark
    return 0.01f * std::pow(5.0f, k);
}
