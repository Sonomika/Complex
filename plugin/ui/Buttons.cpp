// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The black buttons that step through choices, and holding them down.
#include "Panel.h"

START_NAMESPACE_DISTRHO

void ComplexUI::setMany(std::initializer_list<std::pair<uint32_t, float>> list)
{
    for (const auto& kv : list) {
        edit(kv.first, true);
        setParam(kv.first, kv.second);
        edit(kv.first, false);
    }
}

void ComplexUI::comboPress(int id, bool hold)
{
    switch (id) {
    case kCbModAmFm: { // f.m. -> a.m. -> both -> off
        const int st = bit(vals[pModFM]) | bit(vals[pModAM]) << 1;
        const int nx = st == 1 ? 2 : st == 2 ? 3 : st == 3 ? 0 : 1;
        setMany({{pModFM, (float)(nx & 1)}, {pModAM, (float)(nx >> 1)}});
        {
            static const char* n[4] = {"off", "f.m.", "a.m.", "a.m. + f.m."};
            showText("Modulation", n[nx]);
        }
        break;
    }
    case kCbFreq: { //: low -> high -> track (both lit), then the same three with cycle; hold = fm
        if (hold) {
            setMany({{pModFM, 1.f - (float)bit(vals[pModFM])}});
            showText("Frequency modulation", bit(vals[pModFM]) ? "on" : "off");
            break;
        }
        const int st = (int)vals[pModRange] + 3 * bit(vals[pModFreqCyc]), nx = (st + 1) % 6;
        setMany({{pModRange, (float)(nx % 3)}, {pModFreqCyc, (float)(nx / 3)}});
        {
            static const char* n[6] = {"low", "high", "track", "low + cycle", "high + cycle", "track + cycle"};
            showText("Frequency", n[nx]);
        }
        break;
    }
    case kCbDepth: { // off -> cc2 -> press -> cycle
        const int st = bit(vals[pModDepthCyc]) ? 3 : bit(vals[pModDepthPress]) ? 2 : bit(vals[pModDepthCC2]) ? 1 : 0;
        const int nx = (st + 1) % 4;
        setMany({{pModDepthCC2, nx == 1 ? 1.f : 0.f},
                 {pModDepthPress, nx == 2 ? 1.f : 0.f},
                 {pModDepthCyc, nx == 3 ? 1.f : 0.f}});
        {
            static const char* n[4] = {"off", "cc2", "pressure", "cycler"};
            showText("Modulation amount from", n[nx]);
        }
        break;
    }
    case kCbPitch: { // key -> key + cycle -> cycle -> off
        const int st = bit(vals[pCPitchKey]) | bit(vals[pCPitchCyc]) << 1;
        const int nx = st == 1 ? 3 : st == 3 ? 2 : st == 2 ? 0 : 1;
        setMany({{pCPitchKey, (float)(nx & 1)}, {pCPitchCyc, (float)(nx >> 1)}});
        {
            static const char* n[4] = {"off", "key", "cycler", "key + cycler"};
            showText("Pitch follows", n[nx]);
        }
        break;
    }
    case kCbTimbre: { // off -> cc1 -> press -> cycle
        const int st = bit(vals[pCTimbreCyc]) ? 3 : bit(vals[pCTimbrePress]) ? 2 : bit(vals[pCTimbreCC1]) ? 1 : 0;
        const int nx = (st + 1) % 4;
        setMany({{pCTimbreCC1, nx == 1 ? 1.f : 0.f},
                 {pCTimbrePress, nx == 2 ? 1.f : 0.f},
                 {pCTimbreCyc, nx == 3 ? 1.f : 0.f}});
        {
            static const char* n[4] = {"off", "cc1", "pressure", "cycler"};
            showText("Timbre amount from", n[nx]);
        }
        break;
    }
    case kCbTrigger: // key -> cycle -> key + cycle
    {
        const int st = bit(vals[pGateKey]) | bit(vals[pGateCyc]) << 1;
        const int nx = st == 1 ? 2 : st == 2 ? 3 : 1;
        setMany({{pGateKey, (float)(nx & 1)}, {pGateCyc, (float)(nx >> 1)}});
        {
            static const char* n[4] = {"off", "key", "cycler", "key + cycler"};
            showText("Trigger", n[nx]);
        }
    } break;
    }
}

void ComplexUI::pressHoldable(const Ctl* c, bool shift)
{
    const std::vector<float> before(vals, vals + kParamCount);
    if (c->t == CycleBtn) {
        edit(c->p, true);
        setParam(c->p, (float)(((int)vals[c->p] + 1) % c->val));
        edit(c->p, false);
        showValue(c->p);
    } else
        comboPress(c->val, shift);
    heldUndo.clear();
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output && before[i] != vals[i]) heldUndo.push_back({i, before[i]});
    heldBtn = shift ? nullptr : c;
    heldFired = false;
    heldSince = std::chrono::steady_clock::now();
    repaint();
}

int ComplexUI::comboDest(int id)
{
    return id == kCbDepth ? 1 : id == kCbPitch ? 2 : id == kCbTimbre ? 3 : id == kCbTrigger ? 6 : -1;
}

END_NAMESPACE_DISTRHO
