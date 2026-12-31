// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Locked controls, which keep their value when the preset changes.
#include "Panel.h"

START_NAMESPACE_DISTRHO

std::vector<uint32_t> ComplexUI::lockParams(const Ctl& c) const
{
    switch (c.t) {
    case FaderV:
    case FaderH:
    case Knob:
    case Led:
    case Radio:
    case CycleBtn:
    case Lamp:
    case Pick:
    case Drop:
    case Num:
    case MatCell:
    case UncLed:
    case StepBar:
        if (c.p == pEnvDown) // the amount: whichever envelope it is of
            return {pEnvDown, pCtrlLevel, matParam(kSrcEnv2, 6), matParam(kSrcEnv3, 6)};
        return {c.p};
    case ComboBtn:
        switch (c.val) {
        case kCbModAmFm: return {pModFM, pModAM};
        case kCbFreq: return {pModRange, pModFreqCyc};
        case kCbDepth: return {pModDepthCC2, pModDepthPress, pModDepthCyc};
        case kCbPitch: return {pCPitchKey, pCPitchCyc};
        case kCbTimbre: return {pCTimbreCC1, pCTimbrePress, pCTimbreCyc};
        case kCbTrigger: return {pGateKey, pGateCyc, pVelSens};
        }
        return {};
    default: return {};
    }
}

void ComplexUI::sendLocks()
{
    std::string t;
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (locked[i]) {
            if (!t.empty()) t += ",";
            t += P(i).symbol;
        }
    setState("locks", t.c_str());
    repaint();
}

int ComplexUI::lockCount() const
{
    int n = 0;
    for (bool l : locked) n += l;
    return n;
}

bool ComplexUI::toggleLock(float x, float y)
{
    if (naming) return false;
    if (menuOpen) { // in the browser: a small menu
        if (ctxOpen) {
            ctxOpen = false;
            repaint();
            return true;
        }
        ctxPreset = ~0u;
        if (y >= 44)
            for (const MenuItem& it : menuLayout())
                if (x >= it.x - 6 && x < it.x - 6 + it.w && y >= it.y && y < it.y + it.h) {
                    ctxPreset = it.preset;
                    break;
                }
        ctxBrowser = ctxOpen = true;
        ctxHover = -1;
        ctxX = std::min(x, 980.f - ctxW());
        ctxY = std::min(y + 2, 600.f - ctxCount() * kCtxRow);
        repaint();
        return true;
    }
    dropOpen = nullptr;
    if (ctxOpen) {
        ctxOpen = false;
        repaint();
        return true;
    }
    if (inLcd(x, y)) {
        hideTip();
        ctxBrowser = false;
        ctxOpen = true;
        ctxHover = -1;
        ctxX = std::min(x, kLcdX + kLcdW - 60);
        ctxY = y + 4;
        repaint();
        return true;
    }
    const Ctl* c = hit(x, y);
    if (!c) return false;
    const std::vector<uint32_t> ps = lockParams(*c);
    if (ps.empty()) return false;
    const bool on = !locked[ps[0]];
    for (uint32_t q : ps) locked[q] = on;
    sendLocks();
    showText(on ? "Locked" : "Unlocked",
             fxAdvIndex(ps[0]) >= 0 || ps.size() == 1 ? P(ps[0]).name : "this button's settings");
    return true;
}

void ComplexUI::keepLocked(const std::vector<float>& before)
{
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (locked[i]) vals[i] = before[i];
}

void ComplexUI::drawLock(const Ctl& c)
{
    const std::vector<uint32_t> ps = lockParams(c);
    if (ps.empty() || !locked[ps[0]] || c.t == Led || c.t == Radio) {
        if (!(ps.size() == 1 && locked[ps[0]] && c.t == Led)) return;
    }
    float x = c.x, y = c.y;
    switch (c.t) {
    case FaderV:
        x += 15;
        y -= 14;
        break;
    case FaderH:
        x += c.a + 6;
        y -= 17;
        break;
    case StepBar:
        x += kStepW - 9;
        y += 5;
        break;
    case MatCell:
        x += kCellW - 9;
        y += kCellH * 0.5f;
        break;
    case Pick:
        if ((int)std::lround(vals[c.p]) != c.val) return;
        x += c.a - 5;
        break;
    case Drop:
    case Num:
        if (c.t == Drop && c.val == 0) return;
        x += c.a;
        y -= 7;
        break;
    case Led: x -= 11; break;
    case Lamp: y -= 11; break;
    default:
        x += c.a * 0.85f;
        y -= c.a * 0.85f;
        break;
    }
    const Color col = ink();
    beginPath();
    arc(x, y - 1.2f, 2.3f, PI, 2 * PI, CW);
    strokeColor(col);
    strokeWidth(1.4f);
    stroke();
    beginPath();
    roundedRect(x - 3.6f, y - 1.2f, 7.2f, 5.4f, 1.2f);
    fillColor(col);
    fill();
}

END_NAMESPACE_DISTRHO
