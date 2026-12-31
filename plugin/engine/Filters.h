// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Small building blocks: a two-pole filter, the oversampling filters and a delay line.
#pragma once

#include "Math.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cx {

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowpass(float fc, float sr, float q)
    {
        const float w = k2Pi * clampf(fc, 10.0f, sr * 0.49f) / sr;
        const float c = std::cos(w), a = std::sin(w) / (2.0f * q), n = 1.0f / (1.0f + a);
        b0 = (1 - c) * 0.5f * n;
        b1 = (1 - c) * n;
        b2 = b0;
        a1 = -2 * c * n;
        a2 = (1 - a) * n;
    }
    void highpass(float fc, float sr, float q)
    {
        const float w = k2Pi * clampf(fc, 5.0f, sr * 0.49f) / sr;
        const float c = std::cos(w), a = std::sin(w) / (2.0f * q), n = 1.0f / (1.0f + a);
        b0 = (1 + c) * 0.5f * n;
        b1 = -(1 + c) * n;
        b2 = b0;
        a1 = -2 * c * n;
        a2 = (1 - a) * n;
    }
    float process(float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

// Twice the sample rate back down to the sample rate: a 63-tap half-band filter. Flat to 20 kHz, and everything that
// would fold back below 20 kHz is at least 80 dB down. Half of its taps are zero and the rest are symmetric, so it is
// cheap.
struct HalfBandDown {
    static constexpr int kPairs = 16, kLen = 2 * kPairs;
    float firPath[2 * kLen] = {},
                      delayPath[kPairs] =
                          {}; // firPath is written twice, so the newest kLen samples are always in one piece
    int firPos = 0, delayPos = 0;
    static const float* taps()
    {
        static const struct Table {
            float h[kPairs];
            Table()
            {
                const auto bessel = [](double x) {
                    double sum = 1, term = 1;
                    for (int k = 1; k < 30; ++k) {
                        term *= x / (2 * k);
                        sum += term * term;
                    }
                    return sum;
                };
                const double beta = 7.9, half = kLen;
                double total = 0;
                for (int i = 0; i < kPairs; ++i) {
                    const double n = 2 * i + 1,
                                 window = bessel(beta * std::sqrt(1 - n * n / (half * half))) / bessel(beta);
                    const double tap = std::sin(n * 1.5707963267948966) / (n * 3.141592653589793) * window;
                    h[i] = (float)tap;
                    total += 2 * tap;
                }
                for (float& tap : h) tap *= (float)(0.5 / total); // exactly unity gain at 0 Hz
            }
        } table;
        return table.h;
    }
    void reset()
    {
        std::fill(firPath, firPath + 2 * kLen, 0.0f);
        std::fill(delayPath, delayPath + kPairs, 0.0f);
    }
    // two samples in (the earlier one first), one out
    float process(float first, float second)
    {
        firPath[firPos] = firPath[firPos + kLen] = second;
        firPos = (firPos + 1) & (kLen - 1);
        delayPath[delayPos] = first;
        delayPos = (delayPos + 1) & (kPairs - 1);
        const float middle = delayPath[delayPos]; // the centre tap: halfway between the two middle samples of firPath
        const float *oldest = firPath + firPos, *h = taps();
        float sum = 0.5f * middle;
        for (int i = 0; i < kPairs; ++i) sum += h[i] * (oldest[kPairs - 1 - i] + oldest[kPairs + i]);
        return sum;
    }
};

// simple fractional delay line
struct DelayLine {
    std::vector<float> buf;
    int w = 0, mask = 0;
    void init(int minLen)
    {
        int n = 1;
        while (n < minLen + 4) n <<= 1;
        buf.assign(n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill(buf.begin(), buf.end(), 0.0f); }
    void push(float x)
    {
        buf[w] = x;
        w = (w + 1) & mask;
    }
    float tap(float d) const // d samples back (>=1)
    {
        const float rp = (float)w - d;
        const int i = (int)ffloor(rp);
        const float f = rp - (float)i;
        const float a = buf[(i - 1) & mask], b = buf[i & mask], c = buf[(i + 1) & mask], e = buf[(i + 2) & mask];
        // cubic hermite
        const float c0 = b, c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e,
                    c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }
    float tapInt(int d) const { return buf[(w - d) & mask]; }
};

// 4x oversampling for the distortions: Butterworth low passes up and down (folding/clipping would alias otherwise)
struct Oversampler4 {
    Biquad u1, u2, d1, d2;
    void init(float sr)
    {
        u1.lowpass(sr * 0.45f, sr * 4, 0.5412f);
        u2.lowpass(sr * 0.45f, sr * 4, 1.3066f);
        d1.lowpass(sr * 0.45f, sr * 4, 0.5412f);
        d2.lowpass(sr * 0.45f, sr * 4, 1.3066f);
    }
    void clear()
    {
        u1.reset();
        u2.reset();
        d1.reset();
        d2.reset();
    }
    template <class F> float run(float x, F&& f)
    {
        float out = 0;
        for (int k = 0; k < 4; ++k) {
            const float u = u2.process(u1.process(k == 0 ? x * 4.0f : 0.0f));
            out = d2.process(d1.process(f(u)));
        }
        return out;
    }
};

} // namespace cx
