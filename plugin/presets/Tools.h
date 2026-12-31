// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Loading, morphing and randomising presets, and bringing older ones up to date.
#pragma once

#include "../params/Choices.h"
#include "Factory.h"
#include "LevelTrim.h"
#include <algorithm>
#include <cmath>

// v1.11 simplified voices: the old variation knobs fold into "analog"; strum and the extra dials are gone
inline bool isRetiredVoiceParam(uint32_t i)
{
    return i == pVVariations || i == pVDrift || i == pVTimbreVar || i == pVEnvVar || i == pVFilterVar || i == pVStrum ||
           i == pVDialCount || (i >= pVDialTgt0 && i < pVDialTgt0 + 8) || (i >= pVDialAmt0 && i < pVDialAmt0 + 8);
}
inline float analogFromOld(const float* v)
{
    return std::max(std::max(v[pVDrift], v[pVTimbreVar]), std::max(v[pVEnvVar], v[pVFilterVar]));
}
// the delay you get without choosing one: vintage tape, ping pong, in time with the song. The seven settings in the
// order of the FX menu: feedback, saturate, high cut, wobble, low cut, stereo, glide
static constexpr int kDelayType = 31;
static constexpr float kDelayKnobs[7] = {0.56f, 0.28f, 0.43f, 0.88f, 0.71f, 1.0f, 0.5f};
// and a new reverb leaves out what is below about 120 Hz, so the bass stays clear (its low end knob)
static constexpr float kReverbLow = 0.29f;
// the settings (0 .. 6) an effect starts with when you choose its kind
inline float fxStartValue(int type, uint32_t n)
{
    if (fxMotion(type) >= 0) { // all the way, in every cycle
        static const float start[7] = {1, 0, 0.5f, 0.2f, 0.5f, 1, 0.5f};
        return start[n];
    }
    if (fxFilter(type) >= 0) {
        static const float start[7] = {0.25f, 0, 0, 0, 0.5f, 0.5f, 0.5f};
        return start[n];
    }
    return fxEcho(type) >= 0 ? kDelayKnobs[n] : fxSky(type) >= 0 && n == 4 ? kReverbLow : P(pFxDecay + n).def;
}
// what a new sound starts from: the defaults, with that delay waiting in FX 1
inline float initValue(uint32_t i)
{
    if (i == pFxType) return (float)kDelayType;
    if (i == pFxSync) return 1.0f;
    if (i == pFx2Low) return kReverbLow;
    if (i == pVolume) return P(i).def * presetTrim(0); // as loud as the Init preset
    if (i == pGlideAll) return 1;                      // the dial slides every note, not only those that overlap
    if (i == pGateAttack) return 0;                    // sharp
    if (i == pFilterBase) return P(pCtrlLevel).def;    // the filter is open, and the envelope leaves it alone
    if (i == pCtrlLevel) return 0;
    if (i == pScale) return 2; // C minor, ready for when quantize is switched on
    return i >= pFxDecay && i < pFxDecay + 7 ? kDelayKnobs[i - pFxDecay] : P(i).def;
}
// a fresh Init has a little analog, spread and voice drive; the other factory presets say so when they want any. None
// of them has an effect turned up: the usual delay and reverb wait at zero mix
inline float factoryValue(uint32_t i)
{
    if (i == pGateAttack || i == pFilterBase || i == pCtrlLevel) return P(i).def;
    return i == pVAnalog || i == pVSpread || i == pVDrive || i == pGlideAll ? 0.0f : initValue(i);
}
// a saved preset from an older version, for a setting it doesn't mention: made without it, or with the digital delay
inline float unsaidValue(uint32_t i)
{
    if (i == pFxType) return 3.0f;
    return i == pVAnalog || i == pVSpread || i == pVDrive ? 0.0f : P(i).def;
}
template <class Fn> inline void applyPreset(uint32_t index, Fn set)
{
    if (index >= kPresetCount) return;
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output) set(i, index == 0 ? initValue(i) : factoryValue(i));
    {
        float old[kParamCount] = {};
        bool any = false;                   // old voice variation settings -> analog
        bool locked = false, named = false; // a preset that is quantized without naming a scale means every semitone
        for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s) {
            locked |= (s->id == pQuantize || s->id == pModQuantize) && s->v > 0.5f;
            named |= s->id == pScale;
        }
        if (locked && !named) set(pScale, 0);
        for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s)
            if (isRetiredVoiceParam(s->id)) {
                old[s->id] = s->v;
                any = true;
            }
        if (any) set(pVAnalog, analogFromOld(old));
    }
    bool asIs = false; // the ones that say how the gate opens came after all the changes that are made up for here
    for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s) asIs |= s->id == pGateAttack;
    for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s) {
        if (isRetiredVoiceParam(s->id)) continue;
        if (asIs) {
            set(s->id, s->v);
            continue;
        }
        set(s->id, s->id == pGateShape ? gateShapeV5toV6(gateShapeV4toV5(s->v))
                   : s->id == pVactrol ? releaseV9toV10(s->v)
                                       : s->v);
    }
    if (index && !asIs) {
        float shape = factoryValue(pGateShape), length = factoryValue(pEnvWidth);
        for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s) {
            if (s->id == pGateShape) shape = gateShapeV5toV6(gateShapeV4toV5(s->v));
            if (s->id == pEnvWidth) length = s->v;
        }
        burstV10toV11(shape, length);
        set(pGateShape, shape);
        set(pEnvWidth, length);
    }
    // without glide of its own the dial is free, and slides every note; the others keep the slides they were made with
    bool slides = index == 0;
    for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s) {
        slides |= s->id == pGlide || s->id == pGlideAll;
        for (uint32_t k = 0; k < kMatSrc; ++k) slides |= s->id == matParam(k, 21);
    }
    if (!slides) set(pGlideAll, 1);
    float vol = kParams[pVolume].def; // the loud ones are turned down so a hard four-note chord stays under 0 dB
    for (const PresetSet* s = kPresets[index].sets; s->id < kParamCount; ++s)
        if (s->id == pVolume) vol = s->v;
    set(pVolume, vol * presetTrim(index));
}

// ---------------------------------------------------------------- randomise (musical ranges, never reverb)
// preset morph: a = the panel, b = the target, m = 0..1. Continuous controls glide; switches and choices change over
// halfway. Playing setup (bend range, MPE, MIDI channel 2) stays with a. ms: where the switches stand, if not at m (a
// modulated morph moves the controls but leaves the switches alone)
inline void morphParams(const float* a, const float* b, float m, float* out, float ms = -1.0f)
{
    if (ms < 0) ms = m;
    for (uint32_t i = 0; i < kParamCount; ++i) {
        const ParamInfo& pi = P(i);
        if (pi.output || i == pMorph || i == pTune || i == pRandClose || i == pBendRange || i == pMpe || i == pModCh2 ||
            i == pKeepFx || (a[pKeepFx] > 0.5f && isFxParam(i))) {
            out[i] = a[i];
            continue;
        }
        bool step = pi.kind != kCont;
        if (i == pGateShape)
            step = a[i] > kGateEnvTop + 0.001f || b[i] > kGateEnvTop + 0.001f; // press / cycle are modes, not shapes
        if (i == pCycSpeed) step = (a[i] < kKeyTrigZone) != (b[i] < kKeyTrigZone); // so is key trig
        out[i] = step ? (ms < 0.5f ? a[i] : b[i]) : a[i] + (b[i] - a[i]) * m;
    }
}
// Sounds made when the steps were a shape of the xlfo, for a panel where they stand beside it: the same sound, with the
// steps as a source of their own. Returns whether there was anything to do.
inline bool splitSteps(float* v)
{
    if (v[pXShape] < 0.5f) return false;
    v[pXShape] = 0;
    v[pStOn] = 1;
    v[pStRate] = v[pXlfoRate];
    v[pStSync] = v[pXlfoSync];
    v[pStPause] = v[pXlfoPause];
    v[pStKey] = v[pXlfoKey];
    for (uint32_t s = 0; s < kMatSrc; ++s) { // what moved the speed
        v[matParam(s, kDstStepRate)] = v[matParam(s, 14)];
        v[matParam(s, 14)] = 0;
    }
    for (uint32_t d = 0; d < kMatEvery; ++d) { // what they moved
        v[matParam(kSrcSteps, d)] = v[matParam(1, d)];
        v[matParam(1, d)] = 0;
    }
    return true;
}
// Factory sounds that go on by themselves, or listen to the outside, for a panel without the settings for it: the same
// sound, from a key and until it is let go.
inline void playedByKeys(float* v)
{
    if (v[pBlendSrc] > 0.5f && v[pBlendSrc] < 1.5f) v[pBlendSrc] = 0;
    const float open = v[pLevelOffset];
    v[pLevelOffset] = 0;
    if (gateZone(v[pGateShape]) == 1) return; // pressure plays it
    const bool loops = v[pGateCyc] > 0.5f, follows = gateZone(v[pGateShape]) == 2;
    if (follows) { // the cycler on the level, under an envelope that holds
        const float h = std::max(0.05f, v[pCycHeight]);
        v[matParam(0, 6)] = std::max(-1.0f, std::min(1.0f, 0.8f * std::min(1.0f, 2 * h) / (2 * h)));
        v[pCtrlLevel] = 0.5f * v[pCtrlLevel] + open;
    } else if (v[pGateKey] < 0.5f && !loops && open > 0.001f)
        v[pCtrlLevel] = open;
    if (follows || (v[pGateKey] < 0.5f && !loops)) {
        v[pGateShape] = 0.77f;
        v[pEnvWidth] = 0.5f;
        v[pVelSens] = 0;
    }
    v[pGateKey] = 1;
}
// Where the steps have no switch they always run; with "play" off they do nothing until they are led somewhere.
inline bool runSteps(float* v)
{
    if (splitSteps(v)) return true;
    if (v[pStOn] > 0.5f) return false;
    v[pStOn] = 1;
    v[pStTrig] = 0;
    return true;
}
// Pulls a random sound toward the one it started from. close: 0 = as random as it came, 1 = the same sound again.
// Dials go part of the way. What has no halfway (switches, waves, and pitches, which would end up out of tune) is
// either the old or the new, and the effects are so as a whole.
template <class Rand> inline void stayNear(const float* from, float* v, float close, Rand rnd)
{
    const float far = 1.0f - close;
    if (close <= 0.0f) return;
    const bool effects = rnd() < far * far;
    for (uint32_t i = 0; i < kParamCount; ++i) {
        if (P(i).output) continue;
        const bool changes = rnd() < far * far; // (always asked, so a sound depends on nothing but the dice)
        const bool whole = P(i).kind != kCont || i == pCPitch || i == pModFreq ||
                           (i == pGateShape && gateZone(from[i]) != gateZone(v[i])) ||
                           (i == pCycSpeed && (from[i] < kKeyTrigZone) != (v[i] < kKeyTrigZone));
        if (isFxParam(i))
            v[i] = effects ? v[i] : from[i];
        else if (whole)
            v[i] = changes ? v[i] : from[i];
        else
            v[i] = from[i] + (v[i] - from[i]) * far;
    }
}

template <class Rand, class Fn> inline void randomizePatch(Rand rnd, Fn set)
{
    auto r = [&](float a, float b) { return a + (b - a) * rnd(); };
    auto pick = [&](int n) { return (float)std::min(n - 1, (int)(rnd() * n)); };
    auto coin = [&](float prob) { return rnd() < prob ? 1.0f : 0.0f; };
    for (uint32_t i = pMatBase; i < pModQuantize; ++i) set(i, 0.0f);
    for (uint32_t i = pMat2Base; i <= pMat2Last; ++i) set(i, 0.0f);
    for (uint32_t i = pMat3Base; i <= pMat3Last; ++i) set(i, 0.0f);
    for (uint32_t i = pMatKey; i <= pMatKeyLast; ++i) set(i, 0.0f);
    for (uint32_t i = pMatFx; i <= pMatFxLast; ++i) set(i, 0.0f);
    for (uint32_t i = pMatShape; i <= pMatShapeLast; ++i) set(i, 0.0f);
    set(pModShape, 0.0f);
    for (uint32_t i = pMatSteps; i <= pMatStRateLast; ++i) set(i, 0.0f);
    set(pStOn, 0.0f);
    for (uint32_t i = pMatXlShape; i <= pMatXlShapeLast; ++i) set(i, 0.0f);
    for (uint32_t i = pMatEnvs; i <= pMatEnvsLast; ++i) set(i, 0.0f);
    set(pXlfoShape, 0.0f);
    set(pModSync, 0.0f);
    set(pModPitchStep, 0.0f);
    set(pPanOne, 0.5f);
    set(pPanTwo, 0.5f);
    set(pStCorrupt, 0.0f);
    set(pLvLen, 0.0f);
    set(pLvRate, 4.0f);
    set(pParallel, 0.0f);
    set(pFoldMix, 0.5f);
    set(pDriveBefore, 0.0f);
    set(pDriveAfter, 1.0f);
    set(pDriveLast, 0.0f);
    set(pCycOnce, 0.0f);
    set(pXlfoOnce, 0.0f);
    set(pFilterFree, 0.0f);
    set(pFilterBase, 0.0f);
    set(pEnvDown, 0.0f);
    set(pVolEnv, 0.0f);
    set(pGateAttack, coin(0.5f) ? 0.0f : kSoftAttack);
    // voice mode is a playing choice, randomise leaves it alone

    set(pCycSpeed, coin(0.15f) ? 0.0f : r(0.3f, 0.9f));
    set(pCycShape, rnd());
    set(pCycShape2, rnd());
    set(pCycMix, coin(0.4f) * rnd());
    set(pCycPoint, coin(0.6f) ? 0.5f : r(0.15f, 0.85f));
    set(pCycHeight, r(0.15f, 0.7f));
    set(pCycKeyTrig, coin(0.3f));
    set(pVAnalog, coin(0.5f) ? r(0.1f, 0.5f) : 0.0f);
    const bool unc = rnd() < 0.4f;
    set(pUncSpeed, unc ? coin(0.7f) * r(0, 0.6f) : 0.0f);
    set(pUncCycle, unc ? coin(0.4f) * r(0, 0.5f) : 0.0f);
    set(pUncWidth, unc ? coin(0.3f) * r(0, 0.5f) : 0.0f);
    set(pUncHeight, unc ? coin(0.6f) * r(0, 0.6f) : 0.0f);
    set(pXlfoRate, rnd());
    set(pXlfoAmt, 0.3f);
    set(pXlfoDest, 0);
    if (coin(0.6f)) {
        const uint32_t d = (uint32_t)pick(10);
        set(matParam(1, d), r(0.1f, 0.45f) * (d == 2 ? 0.15f : 1.0f));
    }
    set(pModWave, pick(3));
    set(pModFM, coin(0.8f));
    set(pModAM, coin(0.3f));
    set(pModFreq, r(0.2f, 0.85f));
    set(pModRange, coin(0.7f) ? 2 : pick(2));
    set(pModDepth, r(0, 0.6f));
    set(pModXFm, coin(0.25f) * r(0, 0.5f));
    set(pModFreqCyc, coin(0.25f));
    set(pModDepthCyc, coin(0.3f));
    set(pModDepthCC2, 0);
    set(pModDepthPress, coin(0.3f));
    set(pModCh2, 0);
    set(pCShape, coin(0.5f) * rnd());
    set(pCShapeTgt, pick(3));
    set(pCPitch, r(0.3f, 0.6f));
    set(pCPitchKey, 1);
    set(pCPitchCyc, coin(0.15f));
    set(pCTimbre, r(0, 0.7f));
    set(pCTimbreCC1, 1);
    set(pCTimbrePress, coin(0.3f));
    set(pCTimbreCyc, coin(0.35f));
    set(pBlend, r(0.55f, 1.0f));
    set(pBlendSrc, coin(0.12f) * 2.0f);
    set(pLpgMode, pick(3));
    const bool cycGate = rnd() < 0.25f;
    set(pGateKey, 1);
    set(pGateCyc, cycGate ? 1 : 0);
    set(pGateShape, rnd() * kGateEnvTop);
    set(pEnvWidth, r(0.2f, 0.75f));
    set(pLevelOffset, 0.0f);
    set(pCtrlLevel, r(0.65f, 1.0f)); // no surprise drones
    set(pVelSens, coin(0.7f));
    {
        static const int fx[] = {31, 32, 34, 64, 35, 36, 6, 7, 8, 9, 10, 48, 49, 50, 51, 52, 54, 55, 56, 59, 60};
        set(pFxType, (float)fx[(int)pick(21)]);
        set(pVDrive, coin(0.2f) ? r(0.3f, 0.9f) : 0.0f);
        set(pVDriveType, (float)coin(0.4f));
        if (coin(0.5f)) set(pVDriveType, (float)std::min(kVDriveCount - 1, (int)r(0.0f, (float)kVDriveCount)));
        set(pFxOn, 1);
        set(pFx2Mix, 0.0f);
        if (coin(0.3f)) {
            set(pFx2Type, (float)fx[(int)pick(21)]);
            set(pFx2Mix, r(0.15f, 0.4f));
            set(pFx2Size, rnd());
        }
    }
    set(pFxMix, coin(0.6f) * r(0.1f, 0.4f));
    set(pFxSize, rnd());
    set(pChaosType, pick(3));
    set(pChaosRate, rnd());
    set(pLpgRes, r(0.2f, 0.75f));
    set(pVactrol, r(0.3f, 0.75f));
    const int routes = 1 + (int)(rnd() * 3.0f);
    for (int k = 0; k < routes; ++k) {
        static const uint32_t dsts[9] = {
            0, 1, 2, 3, 4, 5, 7, 8, 9}; // never into the gate: that would keep notes sounding after release
        const uint32_t src = (uint32_t)pick(5), dst = dsts[(int)pick(9)]; // modulators only (cycler..random)
        const float amt = r(0.15f, 0.55f) * (coin(0.5f) ? 1.0f : -1.0f) * (dst == 2 ? 0.25f : 1.0f);
        set(matParam(src, dst), amt);
    }
}
