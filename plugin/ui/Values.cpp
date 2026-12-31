// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Turning settings into the text shown on the screen.
#include "Panel.h"

START_NAMESPACE_DISTRHO

std::string ComplexUI::fmtTime(float sec)
{
    char b[32];
    if (sec < 1.0f)
        std::snprintf(b, sizeof(b), "%.0f ms", sec * 1000.0f);
    else
        std::snprintf(b, sizeof(b), "%.2f s", sec);
    return b;
}

std::string ComplexUI::fmtHz(float hz)
{
    char b[32];
    std::snprintf(b, sizeof(b), hz < 10 ? "%.2f Hz" : (hz < 100 ? "%.1f Hz" : "%.0f Hz"), hz);
    return b;
}

int ComplexUI::fxAdvIndex(uint32_t p)
{
    return p >= pFxDecay && p <= pFxFreeze     ? (int)(p - pFxDecay)
           : p >= pFx2Decay && p <= pFx2Freeze ? (int)(p - pFx2Decay)
                                               : -1;
}

std::string ComplexUI::fxAdvValue(uint32_t p) const
{
    const int n = fxAdvIndex(p);
    const bool two = p >= pFx2Decay;
    const float v = vals[p];
    const int t = (int)vals[two ? pFx2Type : pFxType], m = fxSky(t);
    char b[48];
    static const char* const shapes[6] = {"swoosh", "reverse", "ramp down", "gate", "gauss", "bounce"};
    static const char* const iv[7] = {"octave down",   "4th + octave",   "5th + octave", "octave",
                                      "octave + 12th", "octave + 2 oct", "up + down"};
    static const char* const vw[5] = {"oo", "oh", "ah", "eh", "ee"};
    if (fxEcho(t) >= 0) switch (n) {
        case 1: return v < 0.01f ? "clean" : std::to_string((int)std::lround(v * 100)) + "%";
        case 2: return v > 0.99f ? "off" : fmtHz(cx::echoHighHz(v));
        case 4: return v < 0.01f ? "off" : fmtHz(cx::echoLowHz(v));
        case 5: {
            static const char* const st[3] = {"normal", "wide", "ping pong"};
            return st[cx::echoStereo(v)];
        }
        case 6: return v <= 0.04f ? "off" : std::to_string((int)std::lround(v * 100)) + "%";
        }
    if (const int k = fxMotion(t); k >= 0) switch (n) {
        case 1: {
            static const char* const sh[8] = {"sine",   "triangle", "falling", "rising",
                                              "square", "short",    "pluck",   "random"};
            return sh[cx::pickOf(v, 8)];
        }
        case 2:
            if (k == 2) return "from " + fmtHz(cx::motionCutoff(v));
            break;
        case 4:
            if (k == 2) return std::to_string((int)std::lround(v * 100)) + "%";
            break;
        case 5:
            return k == 6 ? "each piece x" + std::to_string(1 + cx::pickOf(v, 8))
                          : std::to_string(1 + cx::pickOf(v, 8)) + " of 8";
        case 6: {
            static const char* const ft[4] = {"low pass", "band pass", "high pass", "notch"};
            static const char* const sp[4] = {"1/4 speed", "half speed", "2/3 speed", "3/4 speed"};
            if (k == 2) return ft[cx::pickOf(v, 4)];
            if (k == 4) return kVDriveNames[cx::pickOf(v, 6)];
            if (k == 8) return sp[cx::pickOf(v, 4)];
            if (k == 5 || k == 6) {
                std::snprintf(b, sizeof(b), "%+d semitones",
                              k == 5 ? cx::kMotionSemis[cx::pickOf(v, 8)] : (int)std::round((v - 0.5f) * 24.0f));
                return b;
            }
        }
        }
    if (fxFilter(t) >= 0) {
        if (n == 2) return v > 0.5f ? "double" : "single";
        return std::to_string((int)std::lround(v * 100)) + "%";
    }
    if (fxDirt(t) >= 0) switch (n) {
        case 0:
        case 5: std::snprintf(b, sizeof(b), "%+.1f dB", cx::stageDb(v)); return b;
        case 1: return std::to_string(cx::stageCount(v));
        }
    if (fxGrain(t) >= 0) switch (n) {
        case 2:
            if (v < 0.48f) return "below " + fmtHz(cx::grainLowPassHz(v));
            return v > 0.52f ? "above " + fmtHz(cx::grainHighPassHz(v)) : std::string("open");
        case 5: {
            static const char* const sh[8] = {"square",    "swell",      "pluck",      "soft",
                                              "soft back", "pluck back", "swell back", "square back"};
            return sh[cx::grainShape(v)];
        }
        case 6: return grainKindName(fxGrain(t), cx::grainKind(v));
        }
    switch (n) {
    case 0:
        if (m >= 0 && m < 9) return fmtTime(cx::Sky::seconds(m, vals[two ? pFx2Size : pFxSize], v));
        break;
    case 1:
        if (m >= 0 && m < 9 || m == 11) return v < 0.01f ? std::string("off") : fmtTime(1.5f * v * v);
        break;
    case 2:
    case 4: {
        const int d = (int)std::lround((v - 0.5f) * 200);
        if (d == 0) return "flat";
        std::snprintf(b, sizeof(b), "%+d", d);
        return b;
    }
    case 5:
        if (m == 4) return fmtTime(0.08f * std::pow(50.0f, v));
        if (m == 7) return vw[(int)std::lround(v * 4)];
        if (m == 9) {
            std::snprintf(b, sizeof(b), "%d", 1 + std::min(5, (int)(v * 5.999f)));
            return b;
        }
        if (m == 10) return shapes[std::min(5, (int)(v * 5.999f))];
        break;
    case 6:
        if (m == 3) {
            std::snprintf(b, sizeof(b), "%d", 1 + std::min(2, (int)(v * 2.999f)));
            return b;
        }
        if (m == 8) return iv[std::min(6, (int)(v * 6.999f))];
        break;
    case 7: return v > 0.5f ? "on" : "off";
    }
    std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(v * 100));
    return b;
}

std::string ComplexUI::formatValue(uint32_t p) const
{
    if (fxAdvIndex(p) >= 0) return fxAdvValue(p);
    if (p == pFxSize || p == pFx2Size) { // reverbs: the size knob reads as the decay it gives
        const int m = fxSky((int)vals[p == pFxSize ? pFxType : pFx2Type]);
        if (m >= 0 && m < 9) return fmtTime(cx::Sky::seconds(m, vals[p], vals[p == pFxSize ? pFxDecay : pFx2Decay]));
    }
    const float v = vals[p];
    const ParamInfo& info = P(p);
    char b[48];
    static const char* const cycNames[8] = {"square burst", "square",    "pulse", "triangle",
                                            "rise ramp",    "fall ramp", "gate",  "trigger"};
    static const char* const envNames[9] = {"thin pulse",       "narrow gate",  "triangle",
                                            "short hold-decay", "hold-decay",   "long hold-decay",
                                            "low sustain",      "full sustain", "sustain swell"};
    if (p == pFxSize || p == pFx2Size)
        if (const int k = fxFilter((int)vals[p == pFxSize ? pFxType : pFx2Type]); k >= 0) {
            using C = cx::CharacterFilter;
            static const char* const mouth[5] = {"oo", "oh", "ah", "eh", "ee"};
            if (k == C::kVowel) return mouth[(int)std::lround(v * 4)];
            return fmtHz(k == C::kComb   ? 45.0f * std::exp2(v * C::kCombOctaves)
                         : k == C::kThin ? 25.0f * std::exp2(v * 8.6f)
                                         : std::min(19000.0f, 25.0f * std::exp2(v * 9.6f)));
        }
    if (p == pFxSize || p == pFx2Size)
        if (fxMotion((int)vals[p == pFxSize ? pFxType : pFx2Type]) >= 0)
            return vals[pFxSync] > 0.5f ? std::string(kSyncNames[cx::motionSync(v)]) + " (sync)"
                                        : fmtHz(cx::motionHz(v));
    if ((p == pFxSize || p == pFx2Size) && vals[pFxSync] > 0.5f) { // synced delay types show the division
        const int ty = (int)vals[p == pFxSize ? pFxType : pFx2Type];
        if (fxIsDelay(ty) || (ty >= 13 && ty <= 15) || ty == 19)
            return std::string(kSyncNames[delaySyncIndex(v)]) + " (sync)";
    }
    switch (p) {
    case pCycSpeed:
        if (v < kKeyTrigZone) return "key trig";
        if (vals[pCycSync] > 0.5f) return std::string(kSyncNames[cycSyncIndex(v)]) + " (sync)";
        return fmtTime(cyclerPeriod(v)) + " / cycle";
    case pCycShape:
    case pCycShape2: return cycNames[std::min(7, (int)std::lround((1.0f - v) * 7.0f))];
    case pModFreq: {
        const int range = (int)vals[pModRange];
        if (vals[pModCh2] > 0.5f) {
            std::snprintf(b, sizeof(b), "ch2 note x%.2f", std::exp2((v - 0.5f) * 2.0f));
            return b;
        }
        if (range == 0) return fmtHz(modLowHz(v));
        if (range == 1) return fmtHz(33.0f * std::pow(2093.0f / 33.0f, v));
        if (vals[pModQuantize] > 0.5f) {
            static const float rs[] = {1.f / 8, 1.f / 6, 1.f / 5, 1.f / 4, 1.f / 3, 1.f / 2, 2.f / 3,
                                       3.f / 4, 1.f,     4.f / 3, 3.f / 2, 2.f,     5.f / 2, 3.f,
                                       4.f,     5.f,     6.f,     7.f,     8.f};
            static const char* nm[] = {"1/8", "1/6", "1/5", "1/4", "1/3", "1/2", "2/3", "3/4", "1", "4/3",
                                       "3/2", "2",   "5/2", "3",   "4",   "5",   "6",   "7",   "8"};
            const float r = std::exp2((v - 0.5f) * 6.0f);
            int bi = 0;
            float bd = 1e9f;
            for (int k = 0; k < 19; ++k) {
                const float d = std::fabs(std::log2(r / rs[k]));
                if (d < bd) {
                    bd = d;
                    bi = k;
                }
            }
            std::snprintf(b, sizeof(b), "x%s of c.osc (locked)", nm[bi]);
            return b;
        }
        if (vals[pModPitchStep] > 0.5f) {
            std::snprintf(b, sizeof(b), "%+d semitones",
                          (int)std::lround(stepSnapFar((int)vals[pModPitchStep], (v - 0.5f) * 72.0f)));
            return b;
        }
        std::snprintf(b, sizeof(b), "x%.2f of c.osc", std::exp2((v - 0.5f) * 6.0f));
        return b;
    }
    case pCPitch:
        if (vals[pCPitchKey] > 0.5f) {
            if (pitchSnaps()) { // quantized: show the interval it lands on, as it steps through the scale
                const int st = vals[pPitchStep] > 0.5f
                                   ? (int)std::lround(stepSnap((int)vals[pPitchStep], (v - 0.5f) * 48.0f))
                                   : quantSemis((v - 0.5f) * 48.0f);
                static const char* const iv[12] = {"root",    "min 2nd", "2nd",     "min 3rd", "3rd",     "4th",
                                                   "tritone", "5th",     "min 6th", "6th",     "min 7th", "7th"};
                const int pc = ((st % 12) + 12) % 12, oc = (st - pc) / 12;
                if (oc)
                    std::snprintf(b, sizeof(b), "%+d  %s %+d oct", st, iv[pc], oc);
                else
                    std::snprintf(b, sizeof(b), "%+d  %s", st, iv[pc]);
                return b;
            }
            std::snprintf(b, sizeof(b), "%+.1f semitones", (v - 0.5f) * 48.0f);
            return b;
        }
        return fmtHz(33.0f * std::pow(2093.0f / 33.0f, v));
    case pGateShape:
        if (gateZone(v) == 1) return "press (pressure sets level)";
        if (gateZone(v) == 2) return "cycle (cycler sets level)";
        return envNames[std::min(8, (int)std::lround(gateEnvPos(v) * 8.0f))];
    case pEnv2A:
    case pEnv2D:
    case pEnv2R:
    case pEnv3A:
    case pEnv3D:
    case pEnv3R: return fmtTime(cx::stageSeconds(v));
    case pGateAttack:
        if (gateOpens(v) >= 0.01f) return fmtTime(gateOpens(v));
        std::snprintf(b, sizeof(b), "%.1f ms", 1000 * gateOpens(v));
        return b;
    case pPanOne:
    case pPanTwo: {
        const int at = (int)std::lround(200 * v - 100);
        return at == 0 ? "centre" : std::to_string(std::abs(at)) + (at < 0 ? "% left" : "% right");
    }
    case pEnvWidth: return fmtTime(0.004f * std::pow(2000.0f, v));
    case pGlide:
        return v < 0.01f ? std::string("off")
                         : fmtTime(3.f * (0.002f + 1.5f * v * v)); // the time to get there (three time constants)
    case pMorph:
        if (!hasMorph) return "choose b first";
        std::snprintf(b, sizeof(b), "%d%% to %.18s", (int)std::lround(v * 100), morphName.c_str());
        return b;
    case pXlfoShape:
        if (v < 0.005f || std::fabs(v - 0.5f) < 0.005f || v > 0.995f)
            return v < 0.25f ? "triangle" : v < 0.75f ? "saw" : "square";
        break;
    case pStRate: return vals[pStSync] > 0.5f ? kSyncNames[syncIndex(v)] : fmtTime(0.025f * std::pow(50.0f, 1.0f - v));
    case pXlfoRate:
        if (vals[pXlfoSync] > 0.5f) return std::string(kSyncNames[syncIndex(v)]) + (xlSteps() ? " a step" : " (sync)");
        if (xlSteps()) return fmtTime(0.025f * std::pow(50.0f, 1.0f - v)) + " / step";
        return fmtTime((vals[pXlfoOnce] > 0.5f ? 0.02f : 0.2f) * std::pow(50.0f, 1.0f - v)) + " / cycle";
    case pChaosRate: {
        std::snprintf(b, sizeof(b), "%.2f", 0.05f * std::pow(400.0f, v));
        return b;
    }
    case pQuantize:
    case pModQuantize: {
        if (v < 0.5f) return "off";
        if (p == pModQuantize && (int)vals[pModRange] == 2) return "on  clean ratios";
        std::snprintf(b, sizeof(b), "%s  %s %s", v > 0.5f ? "on" : "off", kNoteNames[(int)vals[pScaleRoot]],
                      kScaleNames[(int)vals[pScale]]);
        return b;
    }
    case pTune: std::snprintf(b, sizeof(b), "%+.2f semitones", 24 * v - 12 + 1e-4f); return b;
    case pBendRange: std::snprintf(b, sizeof(b), "+/-%d semitones", (int)std::lround(v)); return b;
    case pFxType:
    case pFx2Type: return kFxNames[std::max(0, std::min(kFxCount - 1, (int)v))];
    case pXShape: return kXShapeNames[(int)v];
    case pStAdv: return v > 0.5f ? "one step per note" : "in time";
    case pLvLen:
        if (v < 0.5f) return "same as the steps";
        std::snprintf(b, sizeof(b), "%d step%s", (int)std::lround(v), v > 1.5f ? "s" : "");
        return b;
    case pLvRate: return kLvRateNames[std::max(0, std::min(kLvRates - 1, (int)std::lround(v)))];
    case pStLen: std::snprintf(b, sizeof(b), "%d step%s", (int)std::lround(v), v > 1.5f ? "s" : ""); return b;
    case pXlfoDest: return kXlfoDestNames[(int)v];
    case pModWave: return kModWaveNames[(int)v];
    case pModRange: return kModRangeNames[(int)v];
    case pCShapeTgt: return kShapeTgtNames[(int)v];
    case pBlendSrc: return kBlendSrcNames[(int)v];
    case pLpgMode: return kLpgNames[(int)v];
    case pChaosType: return kChaosNames[(int)v];
    case pSubOct: return kSubOctNames[(int)v];
    case pVDriveType: return kVDriveNames[(int)v];
    case pFilterKind: return kFilterNames[(int)v];
    case pModPitchStep:
    case pPitchStep: return kStepNames[(int)v];
    case pDepthSteps:
    case pTimbreSteps: return countText(p, (int)v);
    case pKeepFx: return v > 0.5f ? "on" : "off";
    case pFxOrder: return v > 0.5f ? "fx 2 first" : "fx 1 first";
    case pCycShapeQ: return v > 0.5f ? "on" : "off";
    case pModDepth:
    case pCTimbre: std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(shown(p) * 100)); return b;
    case pScale: return kScaleNames[(int)v];
    case pScaleRoot: return kNoteNames[(int)v];
    case pTuning: return kTuningNames[(int)v];
    case pVoiceMode: {
        static const char* d[4] = {"mono (one voice)", "legato (no retrigger)", "poly (8 voices)", "unison"};
        if ((int)v == 3) {
            std::snprintf(b, sizeof(b), "unison (%d stacked)", (int)std::lround(vals[pVUnison]));
            return b;
        }
        if ((int)v == kVmPoly) {
            std::snprintf(b, sizeof(b), "poly (%d voices)", (int)std::lround(vals[pPolyVoices]));
            return b;
        }
        return d[(int)v];
    }
    case pVDialCount: {
        const int n = (int)std::lround(v);
        if (n == 0) return "off";
        std::snprintf(b, sizeof(b), "%d dial%s", n, n > 1 ? "s" : "");
        return b;
    }
    case pPolyVoices: std::snprintf(b, sizeof(b), "%d notes at once", (int)std::lround(v)); return b;
    case pVolEnv: {
        static const char* const d[4] = {"env 1", "env 2", "env 3", "none"};
        return d[(int)std::lround(v)];
    }
    case pNotePrio: {
        static const char* const d[3] = {"last key", "lowest key", "highest key"};
        return d[(int)std::lround(v)];
    }
    case pPolyDetune:
    case pVDetune: std::snprintf(b, sizeof(b), "+/-%.0f cents", 50.0f * v * v); return b;
    case pVUnison: std::snprintf(b, sizeof(b), "%d voices stacked", (int)std::lround(v)); return b;
    case pVVariations: {
        const int n = (int)std::lround(v);
        if (n <= 1) return "1 (every note the same)";
        std::snprintf(b, sizeof(b), "%d, round robin", n);
        return b;
    }
    case pVStrum:
        if (v < 0.01f) return "off";
        std::snprintf(b, sizeof(b), "%.0f ms between notes", v * v * 250.0f);
        return b;
    case pVDrift:
    case pVSpread:
    case pVTimbreVar:
    case pVEnvVar:
    case pVFilterVar: std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(v * 100)); return b;
    }
    if (p >= pVDialTgt0 && p < pVDialTgt0 + kDialMax)
        return kDialTgtNames[std::max(0, std::min(kDialTargets - 1, (int)v))];
    if (p >= pVDialAmt0 && p < pVDialAmt0 + kDialMax) {
        std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(v * 100));
        return b;
    }
    if (p >= pStep1 && p <= pStep8) {
        const float s = stepSemis();
        if (std::fabs(s) >= 1.f)
            std::snprintf(b, sizeof(b), "%+d semitones", (int)std::lround(v * s));
        else
            std::snprintf(b, sizeof(b), "%+d%%", (int)std::lround(v * 100));
        return b;
    }
    if (p >= pStLev1 && p <= pStLev8) {
        if (v < 0.01f) return "rest";
        std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(v * 100));
        return b;
    }
    if (isMatrix(p)) {
        std::snprintf(b, sizeof(b), "%+d%%", (int)std::lround(v * 100));
        return b;
    }
    if (info.kind == kBool) return v > 0.5f ? "on" : "off";
    if (p >= pUncSpeed && p <= pUncHeight) {
        std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(v * 100));
        return b;
    }
    std::snprintf(b, sizeof(b), "%.1f", v * 10.0f); // 0..10 scale
    return b;
}

void ComplexUI::showValue(uint32_t p)
{
    if (p >= kParamCount) return;
    pointMatrixAt(p);
    readName = p == pQuantize ? "Scale Lock" : P(p).name;
    if (isMatrix(p)) readName = std::string(kMatSrcNames[matSrcOf(p)]) + " > " + dstName(matDstOf(p));
    if (fxAdvIndex(p) >= 0) {
        const bool two = p >= pFx2Decay;
        const int t = (int)vals[two ? pFx2Type : pFxType];
        const char* nm = fxAdvName(t, fxAdvIndex(p));
        readName = std::string(two ? "FX 2 " : "FX 1 ") + kFxNames[t] + (nm ? std::string(" ") + nm : std::string());
    }
    readValue = formatValue(p);
    readParam = p;
    if (isMatrix(p))
        readKind = kReadAssign;
    else if (p == pCycShape || p == pCycShape2 || p == pCycMix || p == pCycPoint || p == pCycHeight)
        readKind = kReadShape;
    else if (p == pGateShape || p == pEnvWidth)
        readKind = kReadEnv;
    else
        readKind = P(p).kind == kCont ? kReadBar : kReadText;
    readUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    repaint();
}

END_NAMESPACE_DISTRHO
