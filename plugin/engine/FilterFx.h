// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The filters of the voices as an effect: the same ones, on the whole sound, left and right.
#pragma once

#include "LowPassGate.h"

namespace cx {

struct FilterFx {
    LowPassGate::Lane lanes[2][2]; // of each side, the first and what comes after it when the slope is double
    float rest[2] = {};            // what stands still in it, taken off: the acid one is a little lopsided
    float cut = -1, ring = 0, hot = 0, wide = 0, steep = 0;

    void clear()
    {
        for (auto& side : lanes)
            for (auto& l : side) {
                l.ic1 = l.ic2 = 0;
                l.other.clear();
                l.other.last = 0;
            }
        cut = -1;
        rest[0] = rest[1] = 0;
    }
    // how far open, 0 .. 1; drive: how hard it is pushed; spread: the cutoffs of the sides, up to an octave each way
    void process(int kind, float& l, float& r, float open, float res, float drive, float spread, bool twice, float sr)
    {
        // the high pass of the voices lets the bass in as it opens. Here the dial is its edge
        if (kind == CharacterFilter::kThin) open = 1.0f - open;
        const float k = onePoleK(0.004f, sr);
        if (cut < 0) cut = open, ring = res, hot = drive, wide = spread, steep = twice;
        cut += (open - cut) * k;
        ring += (res - ring) * k;
        hot += (drive - hot) * k;
        wide += (spread - wide) * k;
        steep += ((twice ? 1.0f : 0.0f) - steep) * k;
        // they all give way when they are loud, so a full chord goes in quieter and comes out as it was
        const float in = 0.4f * fexp2(4.5f * hot), out = 2.5f * fexp2(-3.1f * hot);
        // each as loud as the others, for each time it is gone through
        static const float even[CharacterFilter::kKinds] = {1.0f,  0.95f, 0.9f, 0.5f,  1.05f, 0.45f,
                                                            0.67f, 0.38f, 1.0f, 0.75f, 0.85f};
        const float gain = even[kind], still = onePoleK(0.02f, sr);
        for (int c = 0; c < 2; ++c) {
            float& x = c ? r : l;
            const float apart = c ? wide : -wide;
            const auto pass = [&](int n, float v, float q) {
                LowPassGate::Lane& lane = lanes[c][n];
                lane.is = {0, kind};
                return gain * LowPassGate::filter(lane, v, cut, sr, q, apart, 0);
            };
            float y = pass(0, x * in, ring);
            if (steep > 0.001f) y = lerpf(y, pass(1, y, 0.3f * ring), std::min(1.0f, steep));
            rest[c] += (y - rest[c]) * (kind == CharacterFilter::kAcid ? still : 0.0f);
            x = (y - rest[c]) * out;
        }
    }
};

} // namespace cx
