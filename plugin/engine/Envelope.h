// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The gate envelope. It blends through the nine shapes of the gate slider rather than having ADSR stages.
#pragma once

#include "../Params.h"
#include "Math.h"

namespace cx {

struct Envelope {
    enum Stage { Idle, Attack, Hold, Decay, Release } stage = Idle;
    float v = 0, a = 0.001f, h = 0, d = 0.2f, r = 0.2f, sus = 0, holdLeft = 0;
    bool gate = false;

    void setShape(float shape01, float width01)
    {
        const float W = 0.004f * fpow(2000.0f, clampf(width01, 0, 1)); // 4 ms .. 8 s
        float aF, hF, dF, sL, rF;
        envelopeShape(shape01, aF, hF, dF, sL, &rF);
        a = std::max(0.0008f, aF * W);
        h = hF * W;
        d = std::max(0.003f, dF * W);
        r = std::max(0.003f, rF * W);
        sus = sL;
    }
    void trigger()
    {
        gate = true;
        stage = Attack;
    }
    void release()
    {
        gate = false;
        if (stage != Idle && stage != Hold) stage = Release;
    }
    float tick(float sr)
    {
        switch (stage) {
        case Idle: v = 0; break;
        case Attack:
            v += (1.25f - v) * onePoleK(a * 0.72f, sr);
            if (v >= 1.0f) {
                v = 1.0f;
                stage = Hold;
                holdLeft = h;
            }
            break;
        case Hold:
            holdLeft -= 1.0f / sr;
            if (holdLeft <= 0) stage = (gate || sus <= 0.0f) ? Decay : Release;
            break;
        case Decay: {
            const float target = gate ? sus : 0.0f;
            v += (target - v) * onePoleK((gate ? d : r) * 0.4f, sr);
            if (target <= 0.0f && v < 1e-4f) {
                v = 0;
                stage = Idle;
            }
            break;
        }
        case Release:
            v += (0.0f - v) * onePoleK(r * 0.4f, sr);
            if (v < 1e-4f) {
                v = 0;
                stage = Idle;
            }
            break;
        }
        return v;
    }
};

// The other two: attack, decay, sustain, release, curved like the ones of analog synths. A new note goes on from where
// the last one is, so nothing jumps.
inline float stageSeconds(float v)
{
    return 0.001f * std::pow(10000.0f, v);
} // 1 ms .. 10 s

struct Adsr {
    enum Stage { Idle, Attack, Decay, Release } stage = Idle;
    float v = 0;
    struct Rates {
        float a = 1, d = 1, s = 0, r = 1; // the times as they say: the attack is up, the others all but over by then
        void set(const float* at, float sr)
        {
            a = onePoleK(stageSeconds(at[0]) / 1.609f, sr);
            d = onePoleK(stageSeconds(at[1]) / 4.0f, sr);
            s = at[2];
            r = onePoleK(stageSeconds(at[3]) / 4.0f, sr);
        }
    };
    void trigger() { stage = Attack; }
    void release()
    {
        if (stage != Idle) stage = Release;
    }
    void tick(const Rates& k)
    {
        switch (stage) {
        case Idle: return;
        case Attack:
            v += (1.25f - v) * k.a;
            if (v >= 1.0f) v = 1.0f, stage = Decay;
            break;
        case Decay: v += (k.s - v) * k.d; break;
        case Release:
            v -= v * k.r;
            if (v < 1e-5f) v = 0, stage = Idle;
            break;
        }
    }
};

} // namespace cx
