// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The number of every setting. Presets, songs and automation store these numbers, so new ones go at
// the end and none is ever removed or reordered.
#pragma once

#include <cstdint>

enum ParamId : uint32_t {
    // cycler
    pCycSpeed,
    pCycShape,
    pCycWidth,
    pCycHeight,
    pCycUncert,
    pCycKeyTrig,
    pCycDepth,
    pCycSuspend,
    // xlfo
    pXlfoRate,
    pXlfoAmt,
    pXlfoDest,
    // modulation oscillator
    pModWave,
    pModAM,
    pModFM,
    pModFreq,
    pModRange,
    pModFreqCyc,
    pModDepth,
    pModDepthCC2,
    pModDepthPress,
    pModDepthCyc,
    // complex oscillator
    pCShape,
    pCShapeTgt,
    pCPitch,
    pCPitchKey,
    pCPitchCyc,
    pCTimbre,
    pCTimbreCC1,
    pCTimbrePress,
    pCTimbreCyc,
    // audio blend / lpg
    pBlend,
    pBlendSrc,
    pLpgMode,
    // gate
    pGateShape,
    pGateKey,
    pGateCyc,
    pEnvWidth,
    pLevelOffset,
    pCtrlLevel,
    pVelSens,
    // fx + out
    pFxType,
    pFxMix,
    pFxSize,
    pVolume,
    pGlide,
    // outputs (DSP -> UI meters)
    pOutCyc,
    pOutEnv,
    pOutXlfo,
    pOutLpg,
    // v1.1 additions (appended so older sessions keep their values)
    pCycShape2,
    pCycMix,
    pChaosType,
    pChaosRate,
    pModXFm,
    pModCh2,
    pGatePress,
    pScale,
    pScaleRoot,
    pQuantize,
    pTuning,
    pLpgRes,
    pVactrol,
    pBendRange,
    // v1.2: per-target uncertainty
    pUncSpeed,
    pUncCycle,
    pUncWidth,
    pUncHeight,
    pMatBase,
    pModQuantize = pMatBase + 90, // v1.4 (after the matrix so older sessions keep their ids)
    pVoiceMode,                   // v1.5: mono / legato / poly / unison
    // v1.6: voice variation (all default to the earlier sound)
    pVDetune,
    pVUnison,
    pVVariations,
    pVSpread,
    pVDrift,
    pVTimbreVar,
    pVEnvVar,
    pVFilterVar,
    pVStrum,
    // v1.7: variation dials - up to 8, each sends a per-voice offset to a chosen sound parameter
    pVDialCount,
    pVDialTgt0,
    pVDialAmt0 = pVDialTgt0 + 8,
    // v1.8: a second effect, in series after the first (replaces the combined effect types)
    pFx2Type = pVDialAmt0 + 8,
    pFx2Mix,
    pFx2Size,
    pCycPoint, // v1.9: cycler width as the shape point (replaces the old squeeze width)
    pVDrive,
    pVDriveType, // v1.9: drive inside each voice, before they are mixed
    pCycSync,
    pXlfoSync,
    pFxSync, // v1.10: tempo sync (cycler speed, XLFO rate, delay times follow the host tempo)
    pMpe,
    pRandSlew, // v1.10: MPE input; slew on the random source
    pVAnalog,
    pMorph /* v1.13: preset morph, A (the panel) to B */, // v1.11: one "analog" knob for how different the voices are
                                                          // (replaces drift/timbre/env/filter variation)
    // v1.14: advanced effect settings, the same eight for each FX column (see FxAdv in Sky.h)
    pFxDecay,
    pFxPre,
    pFxTone,
    pFxMod,
    pFxLow,
    pFxP1,
    pFxP2,
    pFxFreeze,
    pFx2Decay,
    pFx2Pre,
    pFx2Tone,
    pFx2Mod,
    pFx2Low,
    pFx2P1,
    pFx2P2,
    pFx2Freeze,
    pSub,
    pSubOct,
    pSubTone, // v1.15: sub oscillator under the complex osc (off at level 0)
    pCycUni,  // v1.16: the cycler only pushes one way from where a control is set (as the screen shows it)
    pMat2Base,
    pMat2Last = pMat2Base + 89, // v1.17: ten more destinations for the matrix (see matParam)
    pGlideAll,                  // v1.17: glide on every note (off = only when notes overlap; poly always glides)
    // v1.18: the xlfo as an 8-step sequence (in place of its triangle), with a level per step for the hits
    pXShape,
    pStep1,
    pStep8 = pStep1 + 7,
    pStLev1,
    pStLev8 = pStLev1 + 7,
    pStLen,
    pStSmooth,
    pStAdv,
    pStTrig,
    pMat3Base,
    pMat3Last = pMat3Base + 179, // v1.19: matrix destinations 20 .. 39
    pVDriveTone,
    pVDriveMix, // v1.20: voice drive: tone (middle = untouched) and dry / wet
    pFxOn,
    pPitchStep, // v1.21: both effects off without losing their settings
    pCycShapeQ,
    pDepthSteps,
    pTimbreSteps, // v1.22: whole cycler shapes only; modulation and timbre in even steps (0 = smooth)
    pFxOrder,     // v1.23: 0 = FX 1 into FX 2, 1 = FX 2 into FX 1
    pMatKey,
    pMatKeyLast = pMatKey + 39, // v1.24: the key as a source for all forty matrix destinations
    pKeepFx,                    // v1.25: the effects stay as they are while you morph
    pMatFx,
    pMatFxLast = pMatFx + 79, // v1.26: the other four settings of each effect as destinations, for every source
    pPolyVoices,
    pPolyDetune,
    pNotePrio, // v1.27: how many notes at once and how far apart in poly; which held key plays (last, low, high)
    pXlfoPause,
    pXlfoKey,    // v1.28: the xlfo stands still; it starts over with every note
    pNoise,      // v1.29: noise beside the oscillators, whatever the blend is doing
    pFilterKind, // v1.30: another filter in the gate; 0 = its own
    pModShape,   // v1.31: bends the wave of the mod osc; 0 = as it was
    pMatShape,
    pMatShapeLast = pMatShape + 9, // and that as a destination, for every source
    pStOn, // v1.32: the steps beside the xlfo, with a clock of their own (off: they are its other shape, as before)
    pStRate,
    pStSync,
    pStPause,
    pStKey,
    pMatSteps,
    pMatStepsLast = pMatSteps + 49, // the steps as a source, for all fifty destinations
    pMatStRate,
    pMatStRateLast = pMatStRate + 9, // and their speed as a destination, for the other sources
    pXlfoShape,                      // v1.33: the wave of the xlfo: triangle, saw, square
    pMatXlShape,
    pMatXlShapeLast = pMatXlShape + 10, // and that as a destination, for all eleven sources
    pModSync,                           // v1.34: the mod osc starts over with every cycle of the complex osc
    pDriveBefore,                       // v1.35: where the voice drive sits, in any combination: before the filter,
    pDriveAfter,                        // after it (as it always was),
    pDriveLast,                         // after the effects
    pTune,                              // v1.36: everything up or down, an octave at most; saved with the preset
    pCycOnce,    // v1.37: the cycler and the xlfo as envelopes of their own: once for every key and every step,
    pXlfoOnce,   // from nothing and back to nothing
    pFilterFree, // and the filter goes its own way: the envelope only makes the volume
    pEnv2A,      // v1.38: two more envelopes for every note, with the usual four stages, for whatever they are sent to
    pEnv2D,
    pEnv2S,
    pEnv2R,
    pEnv3A,
    pEnv3D,
    pEnv3S,
    pEnv3R,
    pMatEnvs,
    pMatEnvsLast = pMatEnvs + 101, // both as sources, for all 51 destinations
    pRandClose,  // v1.39: how near a random sound stays to the one it starts from; belongs to you, not to a preset
    pKeyTrack,   // v1.40: the filter follows the keys; at the top it opens an octave for every octave
    pVolEnv,     // v1.41: which envelope makes the volume; the first, unless another is chosen in the matrix; 3 = none
    pGateAttack, // v1.42: how fast the low pass gate opens
    pFilterBase, // v1.43: while the first envelope opens the filter: where it stands without it. (pCtrlLevel is how far
    pEnvDown,    // it is opened then, and this how far it is closed instead)
    pModPitchStep, // v1.44: the pitch of the second oscillator in steps, as pPitchStep
    pPanOne,       // v1.45: where each oscillator stands, 0 left .. 1 right
    pPanTwo,
    pMatPan,
    pMatPanLast = pMatPan + 25, // and those two as destinations, for all thirteen sources
    pStCorrupt,                 // v1.46: how readily the steps rewrite themselves as they come by
    pParallel, // the fold beside the filter instead of before it: both hear the mix of the oscillators,
    pFoldMix,  // and this goes from the one to the other
    pMatMore,
    pMatMoreLast =
        pMatMore + 77, // v1.47: six more destinations: noise, balance, corrupt, drive tone and mix, key track
    pMatLevels,
    pMatLevelsLast = pMatLevels + 58, // v1.48: how hard each step hits as a source, for all 59 destinations
    pLvLen,  // v1.49: the levels of the steps on their own: how many (0: as many as the steps),
    pLvRate, // and how fast, against the steps
    pMatAmount,
    pMatAmountLast = pMatAmount + 13, // v1.50: how far the envelope moves the filter as a destination, for all sources
    kParamCountEnd,
    kParamCountDummy
};
static constexpr uint32_t kParamCount = kParamCountEnd;
static constexpr int kDialMax = 8;
// what a variation dial can move: per-voice sound parameters (shared ones like the cycler or FX are one per synth)
static constexpr int kDialTargets = 13;
static const char* const kDialTgtNames[kDialTargets] = {"none",      "mod freq", "modulation", "waveshape",  "pitch",
                                                        "timbre",    "blend",    "env width",  "gate shape", "control",
                                                        "resonance", "vactrol",  "cross fm"};

static constexpr int kLvRates = 9;  // how many speeds the levels have against the steps
static constexpr int kFxCount = 76; // effects: new ones go at the end, sounds store the number
static constexpr uint32_t kMatSrc = 10, kMatDst = 10, kMatAll = 49;
static constexpr uint32_t kMatOld =
    40; // the first forty destinations; the next eight (effects) have a block of their own
// (ten sources and 49 destinations are the first ones; one more of each came later)
static constexpr uint32_t kSrcSteps = 10, kSrcEnv2 = 11, kSrcEnv3 = 12, kSrcLevels = 13, kMatRows = 14,
                          kDstStepRate = 49, kDstXlShape = 50, kDstPan = 51, kDstNoise = 53, kDstBalance = 54,
                          kDstCorrupt = 55, kDstTone = 56, kDstDriveMix = 57, kDstKeyTrack = 58, kDstAmount = 59,
                          kMatEvery = 60, kDstMore = kDstNoise, kMatMore = 6,
                          kMatEnvRow = 51; // (the envelopes had their rows when there were 51)
static constexpr uint32_t kDstShape = 48;  // and so does the shape of the mod osc
static constexpr uint32_t kMatPaged =
    9; // the sources whose parameters are spread over three blocks; the key has its own
static constexpr uint32_t kDstMorph =
    20; // destinations: 0-9 the first page, 10-19 the second (appended later, so its parameters live elsewhere)
inline uint32_t matParam(uint32_t src, uint32_t dst)
{
    if (dst == kDstAmount) return pMatAmount + src;
    if (src == kSrcLevels) return pMatLevels + dst;
    if (dst >= kDstMore) return pMatMore + src * kMatMore + dst - kDstMore;
    if (dst >= kDstPan) return pMatPan + src * 2 + dst - kDstPan;
    if (src >= kSrcEnv2) return pMatEnvs + (src - kSrcEnv2) * kMatEnvRow + dst;
    if (dst == kDstXlShape) return pMatXlShape + src;
    if (src == kSrcSteps) return pMatSteps + dst;
    if (dst == kDstStepRate) return pMatStRate + src;
    if (dst == kDstShape) return pMatShape + src;
    if (dst >= kMatOld) return pMatFx + src * 8 + dst - kMatOld;
    if (src >= kMatPaged) return pMatKey + dst;
    return dst < kMatDst ? pMatBase + src * kMatDst + dst
           : dst < 20    ? pMat2Base + src * kMatDst + dst - kMatDst
                         : pMat3Base + src * 20 + dst - 20;
}
inline int matDstOf(uint32_t p);
inline bool isMatParam(uint32_t p)
{
    return (p >= pMatBase && p < pMatBase + kMatPaged * kMatDst) || (p >= pMat2Base && p <= pMat2Last) ||
           (p >= pMat3Base && p <= pMat3Last) || (p >= pMatKey && p <= pMatKeyLast) ||
           (p >= pMatFx && p <= pMatFxLast) || (p >= pMatShape && p <= pMatShapeLast) ||
           (p >= pMatSteps && p <= pMatStRateLast) || (p >= pMatXlShape && p <= pMatXlShapeLast) ||
           (p >= pMatEnvs && p <= pMatEnvsLast) || (p >= pMatPan && p <= pMatPanLast) ||
           (p >= pMatMore && p <= pMatMoreLast) || (p >= pMatLevels && p <= pMatLevelsLast) ||
           (p >= pMatAmount && p <= pMatAmountLast);
}
// everything that belongs to the two effects, the matrix routes that move them included
inline bool isFxParam(uint32_t p)
{
    if (isMatParam(p)) {
        const int d = matDstOf(p);
        return d == 9 || (d >= 15 && d <= 17) || (d >= 30 && d <= 35) || (d >= (int)kMatOld && d < (int)kDstShape);
    }
    return p == pFxType || p == pFxMix || p == pFxSize || p == pFx2Type || p == pFx2Mix || p == pFx2Size ||
           p == pFxSync || (p >= pFxDecay && p <= pFx2Freeze) || p == pFxOn || p == pFxOrder;
}
inline int matSrcOf(uint32_t p)
{
    if (p >= pMatAmount) return (int)(p - pMatAmount);
    if (p >= pMatLevels) return (int)kSrcLevels;
    if (p >= pMatMore) return (int)((p - pMatMore) / kMatMore);
    if (p >= pMatPan) return (int)((p - pMatPan) / 2);
    if (p >= pMatEnvs) return (int)(kSrcEnv2 + (p - pMatEnvs) / kMatEnvRow);
    if (p >= pMatXlShape) return (int)(p - pMatXlShape);
    if (p >= pMatStRate) return (int)(p - pMatStRate);
    if (p >= pMatSteps) return (int)kSrcSteps;
    if (p >= pMatShape) return (int)(p - pMatShape);
    if (p >= pMatFx) return (int)((p - pMatFx) / 8);
    if (p >= pMatKey) return (int)kMatPaged;
    return p >= pMat3Base ? (int)((p - pMat3Base) / 20)
                          : (int)((p >= pMat2Base ? p - pMat2Base : p - pMatBase) / kMatDst);
}
inline int matDstOf(uint32_t p)
{
    if (p >= pMatAmount) return (int)kDstAmount;
    if (p >= pMatLevels) return (int)(p - pMatLevels);
    if (p >= pMatMore) return (int)(kDstMore + (p - pMatMore) % kMatMore);
    if (p >= pMatPan) return (int)(kDstPan + (p - pMatPan) % 2);
    if (p >= pMatEnvs) return (int)((p - pMatEnvs) % kMatEnvRow);
    if (p >= pMatXlShape) return (int)kDstXlShape;
    if (p >= pMatStRate) return (int)kDstStepRate;
    if (p >= pMatSteps) return (int)(p - pMatSteps);
    if (p >= pMatShape) return (int)kDstShape;
    if (p >= pMatFx) return (int)((p - pMatFx) % 8 + kMatOld);
    if (p >= pMatKey) return (int)(p - pMatKey);
    return p >= pMat3Base   ? (int)((p - pMat3Base) % 20 + 20)
           : p >= pMat2Base ? (int)((p - pMat2Base) % kMatDst + kMatDst)
                            : (int)((p - pMatBase) % kMatDst);
}
