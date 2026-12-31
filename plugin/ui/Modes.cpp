// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Modes you switch on and then move a control in: uncertainty, assign and suspend.
#include "Panel.h"

START_NAMESPACE_DISTRHO

bool ComplexUI::blinkOn() const
{
    return (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
                .count() /
            300) %
           2;
}

void ComplexUI::arm(int mode)
{
    if (armMode == mode) {
        disarm(true);
        return;
    }
    disarm(true);
    armMode = mode;
    armUsed = std::chrono::steady_clock::now();
    if (mode == kArmSuspend) {
        std::copy(vals, vals + kParamCount, snapshot);
        std::fill(dirty, dirty + kParamCount, false);
        flash(say("suspend: move controls"), 2500);
    } else if (mode == kArmUncert) {
        message.clear();
        readName.clear();
    } // its page on the screen says it all
    else if (mode == kArmAssign)
        flash(say("move controls to assign xlfo"), 2500);
    repaint();
}

void ComplexUI::disarm(bool commit)
{
    if (armMode == kArmSuspend) {
        armMode = kArmNone;
        int n = 0;
        for (uint32_t i = 0; i < kParamCount; ++i) {
            if (!dirty[i]) continue;
            if (commit) {
                editParameter(i, true);
                setParameterValue(i, vals[i]);
                editParameter(i, false);
                ++n;
            } else
                vals[i] = snapshot[i];
            dirty[i] = false;
        }
        if (commit && n) {
            char m[40];
            std::snprintf(m, sizeof(m), "%d changes applied", n);
            flash(m);
        } else if (!commit)
            flash("changes discarded");
    }
    armMode = kArmNone;
    repaint();
}

int ComplexUI::assignDest(uint32_t p)
{
    switch (p) {
    case pModFreq: return 0;
    case pModDepth: return 1;
    case pCPitch: return 2;
    case pCTimbre: return 3;
    case pCShape: return 4;
    case pBlend: return 5;
    case pLevelOffset:
    case pFilterBase:
    case pCtrlLevel: return 6;
    case pCycSpeed: return 7;
    case pEnvWidth: return 8;
    case pFxSize: return 9;
    case pCycShape: return 10;
    case pCycPoint: return 11;
    case pCycHeight: return 12;
    case pGateShape: return 13;
    case pXlfoRate: return 14;
    case pFxMix: return 15;
    case pFx2Mix: return 16;
    case pFx2Size: return 17;
    case pVDrive: return 18;
    case pSub: return 19;
    case pMorph: return 20;
    case pGlide: return 21;
    case pVAnalog: return 22;
    case pVSpread: return 23;
    case pPolyDetune:
    case pVDetune: return 24;
    case pLpgRes: return 25;
    case pVactrol: return 26;
    case pModXFm: return 27;
    case pModShape: return (int)kDstShape;
    case pStRate: return (int)kDstStepRate;
    case pXlfoShape: return (int)kDstXlShape;
    case pPanOne: return (int)kDstPan;
    case pPanTwo: return (int)kDstPan + 1;
    case pNoise: return (int)kDstNoise;
    case pFoldMix: return (int)kDstBalance;
    case pStCorrupt: return (int)kDstCorrupt;
    case pVDriveTone: return (int)kDstTone;
    case pVDriveMix: return (int)kDstDriveMix;
    case pKeyTrack: return (int)kDstKeyTrack;
    case pEnvDown: return (int)kDstAmount; // the dial called amount
    case pSubTone: return 28;
    case pVolume: return 29;
    case pFxDecay: return 30;
    case pFxTone: return 31;
    case pFxMod: return 32;
    case pFx2Decay: return 33;
    case pFx2Tone: return 34;
    case pFx2Mod: return 35;
    case pCycShape2: return 36;
    case pCycMix: return 37;
    case pChaosRate: return 38;
    case pStSmooth: return 39;
    case pFxPre: return 40;
    case pFxLow: return 41;
    case pFxP1: return 42;
    case pFxP2: return 43;
    case pFx2Pre: return 44;
    case pFx2Low: return 45;
    case pFx2P1: return 46;
    case pFx2P2: return 47;
    }
    return -1;
}

uint32_t ComplexUI::armTarget(int mode, uint32_t p)
{
    if (mode == kArmUncert) {
        const uint32_t u = uncertTarget(p);
        if (u != kParamCount) return u;
    }
    const int d = assignDest(p);
    if (d < 0 || (mode == kArmUncert && (d == 7 || (d >= 10 && d <= 12) || d == 29 || d == 36 || d == 37)) ||
        (mode == kArmAssign && (d == 14 || d == 39)))
        return kParamCount; // a modulator can't move itself this way
    return matParam(mode == kArmUncert ? 0 : 1, (uint32_t)d);
}

uint32_t ComplexUI::uncertTarget(uint32_t p)
{
    switch (p) {
    case pCycSpeed: return pUncSpeed;
    case pCycShape: return pUncCycle;
    case pCycPoint: return pUncWidth;
    case pCycHeight: return pUncHeight;
    }
    return kParamCount;
}

END_NAMESPACE_DISTRHO
