// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The genome: breeds new patches from two or three existing ones.
// A patch is split into genes (cycler, modulation osc, tone, gate, each effect...) that are inherited whole, so a child
// keeps parts that work together instead of a random mix of knobs. On top: some blending between parents, and mutation.
#pragma once
#include "../Dsp.h"
#include "Loudness.h"
#include <memory>
#include <random>
#include <string>

namespace genes {
typedef std::vector<float> Patch;

enum Gene {
    gCycler,
    gModOsc,
    gTone,
    gPitch,
    gGate,
    gSlow,
    gFx1,
    gFx2,
    gVoice,
    gDrive,
    gMat0,
    gCount = gMat0 + (int)kMatRows,
    gNone = -1
};

inline int geneOf(uint32_t i)
{
    if (i >= pStep1 && i <= pStLev8) return gSlow; // the step pattern travels with the xlfo
    if (isMatParam(i)) {
        const int d = matDstOf(i);
        return d == 6 || d == 13 ? gGate : gMat0 + matSrcOf(i);
    } // what opens the gate travels with the gate: no surprise drones
    switch (i) {
    case pCycSpeed:
    case pCycShape:
    case pCycShapeQ:
    case pCycHeight:
    case pCycKeyTrig:
    case pCycShape2:
    case pCycMix:
    case pCycPoint:
    case pCycSync:
    case pCycUni:
    case pUncSpeed:
    case pUncCycle:
    case pUncWidth:
    case pUncHeight: return gCycler;
    case pModWave:
    case pModAM:
    case pModFM:
    case pModFreq:
    case pModRange:
    case pModFreqCyc:
    case pModDepth:
    case pDepthSteps:
    case pModDepthCC2:
    case pModDepthPress:
    case pModDepthCyc:
    case pModXFm:
    case pModShape:
    case pModSync:
    case pModPitchStep:
    case pPanTwo:
    case pModQuantize: return gModOsc;
    case pPanOne:
    case pCShape:
    case pCShapeTgt:
    case pCTimbre:
    case pTimbreSteps:
    case pCTimbreCC1:
    case pCTimbrePress:
    case pCTimbreCyc:
    case pBlend:
    case pBlendSrc: return gTone;
    case pCPitch:
    case pCPitchKey:
    case pCPitchCyc:
    case pScale:
    case pScaleRoot:
    case pQuantize:
    case pTuning:
    case pPitchStep: return gPitch;
    case pGateShape:
    case pGateKey:
    case pGateCyc:
    case pEnvWidth:
    case pLevelOffset:
    case pCtrlLevel:
    case pFilterBase:
    case pEnvDown:
    case pVelSens:
    case pLpgMode:
    case pLpgRes:
    case pFilterFree:
    case pKeyTrack:
    case pParallel:
    case pFoldMix:
    case pVolEnv:
    case pGateAttack:
    case pVactrol: return gGate;
    case pXShape:
    case pStOn:
    case pXlfoShape:
    case pXlfoOnce:
    case pCycOnce:
    case pStRate:
    case pStSync:
    case pStPause:
    case pStKey:
    case pStCorrupt:
    case pLvLen:
    case pLvRate:
    case pStLen:
    case pStSmooth:
    case pStAdv:
    case pStTrig: return gSlow;
    case pXlfoRate:
    case pXlfoSync:
    case pChaosType:
    case pChaosRate:
    case pRandSlew: return gSlow;
    case pFxType:
    case pFxMix:
    case pFxSize:
    case pFxSync:
    case pFxOrder:
    case pFxOn: return gFx1;
    case pFx2Type:
    case pFx2Mix:
    case pFx2Size: return gFx2;
    case pVoiceMode:
    case pVDetune:
    case pVUnison:
    case pVSpread:
    case pVAnalog:
    case pGlide:
    case pGlideAll: return gVoice;
    case pVDrive:
    case pVDriveType:
    case pVDriveTone:
    case pDriveBefore:
    case pDriveAfter:
    case pDriveLast:
    case pVDriveMix: return gDrive;
    }
    if (i >= pFxDecay && i <= pFxFreeze) return gFx1;
    if (i >= pFx2Decay && i <= pFx2Freeze) return gFx2;
    return gNone; // volume is set by ear below; bend range, mpe, channel 2 and morph are playing setup and stay with
                  // the first parent
}

// mix 0..1: how much comes from parents 2 and 3. mutate 0..1: how far the result wanders from all of them.
inline Patch breed(const std::vector<Patch>& parents, float mix, float mutate, std::mt19937& g)
{
    std::uniform_real_distribution<float> u(0.f, 1.f);
    std::normal_distribution<float> n(0.f, 1.f);
    const int np = (int)parents.size();
    Patch c = parents[0];
    int donor[gCount], other[gCount];
    float blend[gCount];
    auto pick = [&] { return np > 1 && u(g) < mix ? 1 + (int)(u(g) * (np - 1)) % (np - 1) : 0; };
    bool any = false;
    for (int k = 0; k < gCount; ++k) {
        donor[k] = pick();
        other[k] = pick();
        blend[k] = u(g) < 0.35f ? u(g) * 0.6f : 0.f;
        if (donor[k]) any = true;
    }
    if (!any && np > 1 && mix > 0.02f)
        donor[(int)(u(g) * gMat0) % gMat0] = 1 + (int)(u(g) * (np - 1)) % (np - 1); // never a plain copy
    for (uint32_t i = 0; i < kParamCount; ++i) {
        const int k = geneOf(i);
        if (k < 0 || P(i).output) continue;
        const ParamInfo& pi = P(i);
        const float a = parents[donor[k]][i], b = parents[other[k]][i];
        // the gate shape's top end is a mode, not a shape, so it never blends
        const bool glide = pi.kind == kCont && !(i == pGateShape && (a > kGateEnvTop || b > kGateEnvTop)) &&
                           !(i == pCycSpeed && (a < kKeyTrigZone || b < kKeyTrigZone));
        c[i] = glide ? a + (b - a) * blend[k] : a;
    }
    if (mutate > 0.005f) {
        for (uint32_t i = 0; i < kParamCount; ++i) {
            const int k = geneOf(i);
            if (k < 0 || P(i).output) continue;
            const ParamInfo& pi = P(i);
            if (i == pCycShapeQ || i == pDepthSteps || i == pTimbreSteps || i == pFxOn || i == pFxOrder ||
                i == pKeepFx || i == pPitchStep || i == pModPitchStep || i == pLevelOffset || i == pGateKey ||
                i == pFxFreeze || i == pFx2Freeze || i == pTuning || i == pScaleRoot || i == pVoiceMode ||
                i == pCPitchKey || i == pFxSync || i == pCycSync || i == pXlfoSync || i == pXShape || i == pStLen ||
                i == pStAdv || i == pStTrig || i == pStOn || i == pStSync || i == pStPause || i == pStKey ||
                i == pStCorrupt || i == pLvLen || i == pLvRate)
                continue;
            const bool mat = isMatParam(i);
            if (pi.kind == kCont) {
                if (mat && c[i] == 0.f) continue; // new routes are added below, a few at a time
                if (i == pGateShape && c[i] > kGateEnvTop) continue;
                if (i == pCycSpeed && c[i] < kKeyTrigZone) continue;
                if (u(g) > 0.25f + 0.55f * mutate) continue;
                float lo = pi.min, hi = pi.max;
                if (i == pFxDecay || i == pFx2Decay) hi = std::max(c[i], 0.55f); /* echoes that end */
                if (i == pGateShape) hi = kGateEnvTop;
                if (i == pCycSpeed) lo = kKeyTrigZone;
                c[i] = std::max(
                    lo, std::min(hi, c[i] + n(g) * (i == pCPitch ? 0.03f : 0.22f) * mutate * (mat ? 2.f : hi - lo)));
                if (i == pCPitch) c[i] = 0.5f + std::round((c[i] - 0.5f) * 48.f) / 48.f; // whole semitones
            } else if (u(g) < 0.12f * mutate) {
                if (pi.kind == kBool)
                    c[i] = c[i] > 0.5f ? 0.f : 1.f;
                else if (i == pFxType || i == pFx2Type)
                    c[i] = (float)fxPickType((int)(u(g) * kFxPick));
                else
                    c[i] = pi.min + (float)(int)(u(g) * (pi.max - pi.min + 0.999f));
            }
        }
        const int routes = (int)(u(g) * (1.f + 2.6f * mutate));
        for (int r = 0; r < routes; ++r) {
            static const uint32_t dst[9] = {0, 1, 2, 3, 4, 5, 7, 8, 9}; // not the gate
            const uint32_t s = (uint32_t)(u(g) * 5) % 5, d = dst[(int)(u(g) * 9) % 9];
            if (s == 0 && d == 7) continue;
            c[matParam(s, d)] = (u(g) < 0.5f ? -1.f : 1.f) * (0.1f + 0.4f * u(g)) * (d == 2 ? 0.2f : 1.f);
        }
    }
    c[pMorph] = 0;
    for (uint32_t s = 0; s < kMatRows; ++s) c[matParam(s, kDstMorph)] = 0; // a child has no b of its own
    return c;
}

// as loud as the factory sounds; false = next to nothing to hear
inline bool settle(Patch& c)
{
    return loudness::level(c.data(), true);
}

// one usable child: audible, and not the same sound as the first parent
inline bool child(const std::vector<Patch>& parents, float mix, float mutate, std::mt19937& g, Patch& out)
{
    for (int k = 0; k < 8; ++k) {
        out = breed(parents, mix, mutate, g);
        float d = 0;
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (geneOf(i) >= 0) d += std::fabs(out[i] - parents[0][i]) / (P(i).max - P(i).min);
        if (d < 0.05f && (mutate > 0.02f || (parents.size() > 1 && mix > 0.02f))) continue;
        if (settle(out)) return true;
    }
    return false;
}

// a name from its parents: the first word of one, the last of the other
inline std::string childName(const std::vector<std::string>& names, std::mt19937& g)
{
    auto words = [](const std::string& s) {
        std::vector<std::string> w;
        std::string t;
        for (char ch : s + " ")
            if (ch == ' ') {
                if (!t.empty()) w.push_back(t);
                t.clear();
            } else
                t += ch;
        return w;
    };
    const size_t a = g() % names.size(), b = names.size() > 1 ? (a + 1 + g() % (names.size() - 1)) % names.size() : a;
    const std::vector<std::string> wa = words(names[a]), wb = words(names[b]);
    if (wa.empty() || wb.empty()) return "Child";
    std::string f = wa.front(), l = wb.back();
    if (f == l) l = wb.size() > 1 ? wb.front() : (wa.size() > 1 ? wa.back() : "Kin");
    if (f == l) l = "Kin";
    return (f + " " + l).substr(0, 24);
}
} // namespace genes
