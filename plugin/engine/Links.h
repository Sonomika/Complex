// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Hardware knobs that turn the controls: which controller moves what, shared by the sound and the panel.
#pragma once
#include <atomic>
#include <cmath>

#include <cstdint>
#include "../Params.h"

namespace cx {
// these always mean the same thing: the sustain pedal, and "all notes off" with its relatives
inline bool linkable(int cc)
{
    return cc >= 0 && cc < 120 && cc != 64;
}

// where a controller at 0..127 puts a control: up is always to the right, or on, as the panel draws it
inline float linkValue(uint32_t p, int val)
{
    const ParamInfo& i = P(p);
    float t = (float)val / 127.0f;
    if (p == pBlend || p == pCycOnce || p == pXlfoOnce || p == pGlideAll) t = 1 - t;
    const float top = p == pGateShape ? kGateEnvTop : i.max, v = i.min + (top - i.min) * t;
    return i.kind == kCont ? v : std::round(v);
}

struct Links {
    std::atomic<int> to[128];           // the control, or -1
    std::atomic<int> waiting[128];      // a move the panel has not shown yet, or -1
    std::atomic<int> last{-1};          // the controller that moved last, for learning
    std::atomic<bool> panelOnly{false}; // the panel is on the b side: it knows where the move belongs
    Links()
    {
        for (int i = 0; i < 128; ++i) to[i] = -1, waiting[i] = -1;
    }
    int of(uint32_t p) const // the controller of a control, or -1
    {
        for (int i = 0; i < 128; ++i)
            if (to[i] == (int)p) return i;
        return -1;
    }
    void link(int cc, uint32_t p) // one controller to a control, one control to a controller
    {
        forget(p);
        waiting[cc] = -1;
        to[cc] = (int)p;
    }
    void forget(uint32_t p)
    {
        for (auto& t : to)
            if (t == (int)p) t = -1;
    }
    // a controller moved; true = it turns something, and this is the value
    bool moved(int cc, int val, uint32_t& p, float& v)
    {
        if (!linkable(cc)) return false;
        last = cc;
        const int d = to[cc];
        if (d < 0) return false;
        waiting[cc] = val;
        p = (uint32_t)d;
        v = linkValue(p, val);
        return !panelOnly;
    }
};
} // namespace cx
