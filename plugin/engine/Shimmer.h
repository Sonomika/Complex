// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The shimmer reverb: a long row of allpasses and a delay on each side, in one loop that crosses over, with a pitch
// shifter in it. All of the tail goes through the shifter each time round, so it climbs, and it fades in slowly.
#pragma once

#include "Filters.h"
#include "Math.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cx {

// Four overlapping grains, each from a slightly different place: no beating at the rate of the grains
struct GrainShift {
    static constexpr int kGrains = 4;
    DelayLine d;
    float at[kGrains] = {}, from[kGrains] = {}, sr = 48000;
    uint32_t seed = 1;
    void init(float rate, uint32_t s)
    {
        sr = rate;
        seed = s;
        d.init((int)(sr * 0.5f));
        clear();
    }
    void clear()
    {
        d.clear();
        for (int i = 0; i < kGrains; ++i) at[i] = (float)i / kGrains, from[i] = 0;
    }
    void push(float x) { d.push(x); }
    float read(float ratio)
    {
        const float len = 0.11f * sr, slip = (1.0f - ratio) * len; // how far the delay moves over a grain
        float sum = 0;
        for (int i = 0; i < kGrains; ++i) {
            at[i] += 1.0f / len;
            if (at[i] >= 1) {
                at[i] -= 1;
                seed = seed * 1664525u + 1013904223u;
                from[i] = (float)(seed >> 8) / 16777216.0f * 0.045f * sr;
            }
            const float w = fsin(kPi * at[i]);
            sum += w * w * d.tap(4 + from[i] + (slip < 0 ? -slip * (1 - at[i]) : slip * at[i]));
        }
        return sum * 0.82f; // four of them that have nothing to do with each other: as loud as what went in
    }
};

struct ShimmerVerb {
    static constexpr int kRow = 10;
    float sr = 48000, sizeNow = -1, ph[2][kRow] = {}, hi[2][2] = {}, low[2][2] = {}, back[2] = {};
    DelayLine row[2][kRow], loop[2];
    GrainShift up[2][2];

    void init(float rate)
    {
        sr = rate;
        for (auto& c : row)
            for (auto& l : c) l.init((int)(sr * 0.2f));
        for (auto& l : loop) l.init((int)(sr * 0.45f));
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 2; ++k) up[c][k].init(sr, 7919u * (uint32_t)(1 + c * 2 + k));
        clear();
    }
    void clear()
    {
        for (auto& c : row)
            for (auto& l : c) l.clear();
        for (auto& l : loop) l.clear();
        for (auto& c : up)
            for (auto& g : c) g.clear();
        for (int c = 0; c < 2; ++c) {
            for (int i = 0; i < kRow; ++i) ph[c][i] = frac(0.137f * i + 0.43f * c);
            hi[c][0] = hi[c][1] = low[c][0] = low[c][1] = back[c] = 0;
        }
        sizeNow = -1;
    }
    // rt: seconds to fall 60 dB. amount: how much of the tail is shifted. a, b: the two intervals, in semitones
    void process(float inL, float inR, float size, float rt, float hf, float mod, float amount, float a, float b,
                 bool freeze, float& oL, float& oR)
    {
        static const float ms[2][kRow] = {{13.1f, 23.9f, 37.3f, 53.7f, 71.3f, 91.7f, 61.9f, 43.1f, 29.3f, 17.9f},
                                          {14.9f, 21.7f, 39.7f, 50.3f, 73.9f, 88.3f, 64.7f, 41.3f, 31.1f, 16.3f}};
        const float want = 0.4f + 1.4f * size;
        if (sizeNow < 0) sizeNow = want;
        sizeNow += (want - sizeNow) * 0.00006f;
        // once round is all of the row, the delay, and what the shifter takes
        const float round = 0.4413f * sizeNow + 0.127f * sizeNow + 0.08f * amount;
        const float g = freeze ? 1.0f : std::min(0.97f, std::pow(10.0f, -3.0f * round / rt));
        const float in = freeze ? 0.0f : std::pow(1.0f - g * g, 0.3f), shifted = freeze ? 0.0f : amount,
                    plain = std::sqrt(1.0f - shifted * shifted);
        const float khi = 1.0f - fexp2(-k2Pi * 1.442695f * std::min(hf, sr * 0.4f) / sr),
                    klo = 1.0f - fexp2(-k2Pi * 1.442695f * (a < 0 && b < 0 ? 55.0f : 130.0f) / sr),
                    depth = (0.05f + mod * mod) * 0.0016f * sr;
        const float ra = fexp2(a / 12.0f), rb = fexp2(b / 12.0f);
        float out[2];
        for (int c = 0; c < 2; ++c) {
            float x = (c ? inR : inL) * in + back[c], early = 0;
            for (int i = 0; i < kRow; ++i) {
                float& p = ph[c][i];
                p += (0.11f + 0.083f * (float)((i * 3 + c * 5) % kRow)) / sr;
                if (p >= 1) p -= 1;
                const float len = ms[c][i] * 0.001f * sr * sizeNow + depth * (1 + fsin(k2Pi * p)), k = 0.68f,
                            was = row[c][i].tap(std::max(3.0f, len)), y = was - k * x;
                row[c][i].push(x + k * y);
                x = y;
                if (i == 5) early = y;
            }
            loop[c].push(x);
            out[c] = 0.85f * x + 0.45f * early;
        }
        for (int c = 0; c < 2; ++c) {
            // the sides cross over, each time round
            float x = loop[1 - c].tap((c ? 0.119f : 0.131f) * sr * sizeNow);
            if (!freeze) {
                hi[c][0] += (x - hi[c][0]) * khi;
                hi[c][1] += (hi[c][0] - hi[c][1]) * khi;
                x = hi[c][1];
            }
            up[c][0].push(x);
            float s = 0;
            if (shifted > 0) {
                if (a == b)
                    s = up[c][0].read(ra);
                else {
                    up[c][1].push(x);
                    s = 0.7071f * (up[c][0].read(ra) + up[c][1].read(rb));
                }
                x = plain * x + shifted * s;
            }
            if (!freeze) { // so the bottom doesn't pile up
                low[c][0] += (x - low[c][0]) * klo;
                x -= low[c][0];
            }
            x *= g;
            back[c] = std::fabs(x) > 1.2f ? 1.2f * ftanh(x / 1.2f) : x;
        }
        oL = out[0];
        oR = out[1];
    }
};

} // namespace cx
