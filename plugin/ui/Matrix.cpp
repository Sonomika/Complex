// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The modulation matrix: the list in the top strip and the full-size view.
#include "Panel.h"

START_NAMESPACE_DISTRHO

int ComplexUI::quantSemis(float semis) const
{
    const uint16_t mask = kScaleMasks[(int)vals[pScale] % kScaleCount];
    int best = 0;
    float bd = 1e9f;
    for (int n = -36; n <= 36; ++n) {
        const int pc = ((n % 12) + 12) % 12;
        if ((mask & (1 << pc)) && std::fabs(n - semis) < bd) {
            bd = std::fabs(n - semis);
            best = n;
        }
    }
    return best;
}

int ComplexUI::matRowOf(int d)
{
    for (int k = 0; k < (int)kMatAll; ++k)
        if (kMatOrder[k] == d) return k;
    return 0;
}

void ComplexUI::placeCells()
{
    for (Ctl& c : ctls)
        if (c.t == MatCell) c.y = kGridY + (c.a - (float)matTop) * kCellH;
}

void ComplexUI::matScrollTo(int top)
{
    top = std::max(0, std::min((int)kMatAll - kMatVis, top));
    if (top == matTop) return;
    matTop = top;
    placeCells();
    repaint();
}

bool ComplexUI::overMatrix(float x, float y) const
{
    return menu == kMenuMatrix && !menuOpen && x > 382 && x < 980 && y > 24 && y < 104;
}

int ComplexUI::groupStart(int g)
{
    static const int n[kBigGroups + 1] = {0, 10, 16, 25, 29, 31, 40, 49};
    return n[g];
}

float ComplexUI::bigRowY(int k) const
{
    int g = 0, g0 = 0;
    while (k >= groupStart(g + 1)) ++g;
    while (bigFirst() >= groupStart(g0 + 1)) ++g0;
    return kBigY + (float)(k - bigFirst()) * bigH() + (float)(g - g0) * kBigGap;
}

int ComplexUI::dstKnob(int d) const
{
    static const int late[4] = {1, 4, 5, 6};
    if (d >= 30 && d <= 35) return d % 3 == 0 ? 0 : d % 3 + 1;
    return d >= (int)kMatOld && d < (int)kDstShape ? late[(d - (int)kMatOld) % 4] : -1;
}

bool ComplexUI::dstIdle(int d) const
{
    const bool two = d >= 33 && d <= 35 || d >= 44;
    return dstKnob(d) >= 0 && !fxAdvName((int)vals[two ? pFx2Type : pFxType], dstKnob(d));
}

std::string ComplexUI::dstName(int d) const
{
    const bool two = d >= 33 && d <= 35 || d >= 44 || d == 17;
    const int type = (int)vals[two ? pFx2Type : pFxType];
    const char* n = d == 9 || d == 17 ? fxIsDelay(type)       ? "time"
                                        : fxDirt(type) >= 0   ? "drive"
                                        : fxFilter(type) >= 0 ? "cutoff"
                                        : fxMotion(type) >= 0 ? "rate"
                                                              : "size"
                    : dstKnob(d) >= 0 ? fxAdvName(type, dstKnob(d))
                                      : nullptr;
    return n ? std::string(two ? "fx 2 " : "fx 1 ") + n : std::string(kMatDstNames[d]);
}

int ComplexUI::bigAt(float x, float y) const
{
    const int a = (int)std::floor((x - kBigX) / kBigW);
    if (a < 0 || a >= (int)kMatSrc) return -1;
    for (int k = bigFirst(); k < bigEnd(); ++k) {
        const float y0 = bigRowY(k);
        if (y >= y0 && y < y0 + bigH()) return k * 16 + a;
    }
    return -1;
}

void ComplexUI::bigEdit(uint32_t p, float v)
{
    edit(p, true);
    setParam(p, v);
    edit(p, false);
    showValue(p);
}

void ComplexUI::showText(const char* name, const char* value)
{
    readName = name;
    readValue = value;
    readKind = kReadText;
    readUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    repaint();
}

int ComplexUI::modSource(uint32_t p)
{
    switch (p) {
    case pCycSpeed:
    case pCycShape:
    case pCycHeight:
    case pCycShape2:
    case pCycMix:
    case pCycPoint:
    case pUncSpeed:
    case pUncCycle:
    case pUncWidth:
    case pUncHeight: return 0;
    case pXlfoRate:
    case pXShape:
    case pStLen:
    case pStSmooth: return 1;
    case pGateShape:
    case pEnvWidth: return 2;
    case pChaosRate:
    case pChaosType: return 3;
    case pRandSlew: return 4;
    case pVelSens: return 5;
    }
    return -1;
}

void ComplexUI::pointMatrixAt(uint32_t p)
{
    const bool cell = isMatrix(p);
    const int d = cell ? matDstOf(p) : assignDest(p), a = cell ? matSrcOf(p) : modSource(p);
    if (d < 0 && a < 0) {
        hlDst = hlSrc = -1;
        return;
    }
    hlDst = d;
    hlSrc = a;
    hlAt = std::chrono::steady_clock::now();
    if (d >= 0) {
        const int k = matRowOf(d);
        if (k < matTop || k >= matTop + kMatVis) matScrollTo(k - 2);
    } // bring its row into view
}

std::vector<int> ComplexUI::assignRows(int src, int dst) const
{
    std::vector<int> r;
    for (int d = 0; d < (int)kMatAll; ++d)
        if (d == dst || panelCyc(src, d) || std::fabs(vals[matParam((uint32_t)src, (uint32_t)d)]) > 0.001f)
            r.push_back(d);
    return r;
}

bool ComplexUI::panelCyc(int src, int d) const
{
    if (src != 0) return false;
    switch (d) {
    case 0: return vals[pModFreqCyc] > 0.5f;
    case 1: return vals[pModDepthCyc] > 0.5f;
    case 2: return vals[pCPitchCyc] > 0.5f;
    case 3: return vals[pCTimbreCyc] > 0.5f;
    case 6: return vals[pGateCyc] > 0.5f;
    default: return false;
    }
}

END_NAMESPACE_DISTRHO
