// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// How far every source moves a control, and its colour.
#include "Panel.h"

START_NAMESPACE_DISTRHO

Color ComplexUI::srcColor(int s)
{
    switch (s) {
    case 0: return Color(70, 150, 255);
    case 1: return Color(240, 165, 20);
    case 2: return Color(255, 105, 70);
    case 3: return Color(60, 205, 125);
    case 4: return Color(175, 120, 255);
    case 5: return Color(235, 90, 170);
    case 6: return Color(40, 195, 215);
    default: return Color(150, 160, 175);
    }
}

bool ComplexUI::modReach(int d, float& lo, float& hi, int& strongest) const
{
    lo = hi = 0;
    strongest = -1;
    float best = 0.004f;
    for (int a = 0; a < (int)kMatRows; ++a) {
        const float amt = vals[matParam((uint32_t)a, (uint32_t)d)];
        if (std::fabs(amt) < 0.004f) continue;
        if ((a == 1 && xlSteps()) || a == (int)kSrcSteps) { // the steps reach exactly as far as their bars
            float mn = 0, mx = 0;
            for (int k = 0; k < (int)std::lround(vals[pStLen]); ++k) {
                const float q = 0.5f * amt * vals[pStep1 + k];
                mn = std::min(mn, q);
                mx = std::max(mx, q);
            }
            lo += mn;
            hi += mx;
            if (std::fabs(amt) > best) {
                best = std::fabs(amt);
                strongest = a;
            }
            continue;
        }
        const float k =
            0.5f * std::fabs(amt) * (a == 0 ? 2.f * vals[pCycHeight] : 1.f); // the cycler's height scales it
        const bool both = (a == 0 && vals[pCycUni] < 0.5f && vals[pCycOnce] < 0.5f) ||
                          (a == 1 && vals[pXlfoOnce] < 0.5f) || a == 3 ||
                          a == 4; // these swing both ways, the rest only add in the direction set
        if (both) {
            lo -= k;
            hi += k;
        } else if (amt > 0)
            hi += k;
        else
            lo -= k;
        if (std::fabs(amt) > best) {
            best = std::fabs(amt);
            strongest = a;
        }
    }
    return strongest >= 0;
}

float ComplexUI::modLive(int d) const
{
    const cx::Engine* e = complexEngine(getPluginInstancePointer());
    return e ? e->mMd[d] * 0.5f : 0.f;
}

void ComplexUI::tap(float x, float y)
{
    tapX = x;
    tapY = y;
    tapOn = tapHeld = true;
    tapUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(130);
    repaint();
}

bool ComplexUI::xlfoUsed() const
{
    for (uint32_t d = 0; d < kMatAll; ++d)
        if (std::fabs(vals[matParam(1, d)]) > 0.001f) return true;
    return false;
}

END_NAMESPACE_DISTRHO
