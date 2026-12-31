// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Dropdown lists and the number picker.
#include "Panel.h"

START_NAMESPACE_DISTRHO

int ComplexUI::dropCount(const Ctl& c) const
{
    if (c.val == 2) return (int)P(c.p).max + 1;
    if (c.val == 0) return kFxFams;
    const int f = fxFamily((int)vals[c.p]);
    return fxFamStart(f + 1) - fxFamStart(f);
}

int ComplexUI::dropValue(const Ctl& c, int i) const
{
    return c.val == 1        ? fxPickType(fxFamStart(fxFamily((int)vals[c.p])) + i)
           : c.p == pScale   ? kScaleOrder[i]
           : c.p == pLpgMode ? (3 - i) % 3 // filter, volume, both
                             : i;
}

int ComplexUI::dropCurrent(const Ctl& c) const
{
    const int cur = c.val == 0 ? fxFamily((int)vals[c.p]) : (int)std::lround(vals[c.p]);
    for (int i = 0; i < dropCount(c); ++i)
        if (dropValue(c, i) == cur) return i;
    return -1;
}

const char* ComplexUI::dropText(const Ctl& c, int v) const
{
    if (c.val == 0) return kFxFamNames[v];
    if (c.val == 1) return kFxNames[v];
    return c.p == pFilterKind   ? kFilterNames[v]
           : c.p == pVDriveType ? kVDriveNames[v]
           : c.p == pLpgMode    ? (v == 0   ? "filter"
                                   : v == 1 ? "both"
                                            : "volume")
           : c.p == pScale      ? kScaleNames[v]
           : c.p == pScaleRoot  ? kNoteNames[v]
                                : kTuningNames[v];
}

void ComplexUI::dropPick(const Ctl& c, int i)
{
    if (i < 0 || i >= dropCount(c)) return;
    edit(c.p, true);
    if (c.val == 0)
        setFxFamily(c.p, i);
    else {
        setParam(c.p, (float)dropValue(c, i));
        showValue(c.p);
    }
    edit(c.p, false);
    if (c.p == pScale || c.p == pScaleRoot)
        if (vals[pQuantize] < 0.5f) {
            edit(pQuantize, true);
            setParam(pQuantize, 1.f);
            edit(pQuantize, false);
        } // choosing a scale means you want it on
}

void ComplexUI::switchCount(uint32_t p, bool on)
{
    if (!on && vals[p] > 0.5f) lastCount(p) = (int)vals[p];
    edit(p, true);
    setParam(p, on ? (float)lastCount(p) : 0.f);
    edit(p, false);
}

void ComplexUI::setCount(uint32_t p, int v)
{
    setParam(p, (float)std::max(minCount(p), std::min((int)P(p).max, v)));
    showValue(p);
}

std::string ComplexUI::countText(uint32_t p, int v) const
{
    return isPitch(p) ? std::string(kStepNames[v]) : v < 2 ? "off" : std::to_string(v) + " steps";
}

float ComplexUI::shown(uint32_t p) const
{
    const float v = norm(p);
    if (p == pCycShape && vals[pCycShapeQ] > 0.5f) return std::round(v * 7) / 7;
    if (p == pModDepth) return evenStep(v, vals[pDepthSteps]);
    if (p == pCTimbre) return evenStep(v, vals[pTimbreSteps]);
    if (p == pCycSpeed && vals[pCycSync] > 0.5f && v >= kKeyTrigZone)
        return kKeyTrigZone + (1 - kKeyTrigZone) * cycSyncIndex(v) / (kSyncDivs - 1);
    return v;
}

// under its box; above it where the window ends too soon
void ComplexUI::dropPlace(const Ctl& c, float& x, float& y) const
{
    const float w = dropColW(c) * dropCols(c), h = std::min(dropCount(c), kDropRows) * kDropRow + 4;
    x = std::max(2.f, std::min(c.x - c.a, W - 4 - w));
    y = c.y + 11;
    if (y + h > H - 4) y = std::max(4.f - kTopPad, c.y - 11 - h);
}

int ComplexUI::dropAt(float x, float y) const
{
    const Ctl& c = *dropOpen;
    float x0, y0;
    dropPlace(c, x0, y0);
    y0 += 2;
    if (x < x0 || y < y0) return -1;
    const int col = (int)((x - x0) / dropColW(c)), row = (int)((y - y0) / kDropRow);
    if (col >= dropCols(c) || row >= kDropRows) return -1;
    const int i = col * kDropRows + row;
    return i < dropCount(c) ? i : -1;
}

void ComplexUI::drawDropList()
{
    const Ctl& c = *dropOpen;
    const int n = dropCount(c), cur = dropCurrent(c);
    float x, y;
    dropPlace(c, x, y);
    const float cw = dropColW(c), w = cw * dropCols(c), h = std::min(n, kDropRows) * kDropRow + 4;
    beginPath();
    roundedRect(x + 2, y + 3, w, h, 4);
    fillColor(tint(Color(0, 0, 0, 0.25f)));
    fill();
    beginPath();
    roundedRect(x, y, w, h, 4);
    fillColor(tint(Color(16, 16, 22)));
    fill();
    strokeColor(tint(Color(52, 124, 214)));
    strokeWidth(1);
    stroke();
    for (int i = 0; i < n; ++i) {
        const float rx = x + (i / kDropRows) * cw, ry = y + 2 + (i % kDropRows) * kDropRow;
        if (i == cur || i == dropHover) {
            beginPath();
            roundedRect(rx + 2, ry, cw - 4, kDropRow, 2);
            fillColor(i == cur ? tint(Color(52, 124, 214)) : tint(Color(44, 54, 84)));
            fill();
        }
        label(rx + 7, ry + kDropRow * 0.5f, dropText(c, c.val == 0 ? i : dropValue(c, i)), 12,
              ALIGN_LEFT | ALIGN_MIDDLE, i == cur ? onAccent() : tint(Color(225, 232, 245)));
    }
}

void ComplexUI::setFxFamily(uint32_t p, int f)
{
    const int cur = (int)vals[p];
    int* last = lastFx[p == pFx2Type];
    if (fxFamily(cur) != f) {
        const int u = p == pFx2Type, was = fxFamily(cur);
        const uint32_t b0 = u ? pFx2Decay : pFxDecay;
        last[was] = cur;
        std::copy(vals + b0, vals + b0 + 7, fxKnobs[u][was]);
        fxKnown[u][was] = true;
        setParam(p, (float)last[f]);
        const auto put = [&](uint32_t q, float v) {
            if (std::fabs(vals[q] - v) < 1e-5f) return;
            edit(q, true);
            setParam(q, v);
            edit(q, false);
        };
        const bool echo = fxEcho(last[f]) >= 0;
        for (uint32_t n = 0; n < 7; ++n) put(b0 + n, fxKnown[u][f] ? fxKnobs[u][f][n] : fxStartValue(last[f], n));
        if ((echo || fxMotion(last[f]) >= 0) && !fxKnown[u][f] && !fxIsDelay((int)vals[u ? pFxType : pFx2Type]))
            put(pFxSync, 1);
        { // a filter is for all of the sound; the others get their mix back
            const uint32_t mix = u ? pFx2Mix : pFxMix;
            if (f == kFxFams - 1)
                mixWas[u] = vals[mix], put(mix, 1);
            else if (was == kFxFams - 1 && mixWas[u] >= 0)
                put(mix, mixWas[u]);
        }
        if (menu != kMenuFx) setMenu(kMenuFx); // the types are up there
    }
    showValue(p);
}

END_NAMESPACE_DISTRHO
