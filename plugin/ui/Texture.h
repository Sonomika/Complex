// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The two textures, worked out once when the window opens: the coat of the panel and the noise of the screens.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace texture {
inline float noise(int n) // -1 .. 1, always the same for the same n
{
    unsigned u = (unsigned)n * 374761393u + 668265263u;
    u = (u ^ (u >> 13)) * 1274126177u;
    return (float)((u ^ (u >> 16)) & 0xffff) / 32767.5f - 1.f;
}
inline float step(float a, float b, float x)
{
    x = std::max(0.f, std::min(1.f, (x - a) / (b - a)));
    return x * x * (3 - 2 * x);
}
inline void put(unsigned char* p, float v, float warm, float a)
{
    const float c[3] = {v * (1 + 0.012f * warm), v, v * (1 - 0.03f * warm + 0.012f)};
    for (int k = 0; k < 3; ++k) p[k] = (unsigned char)(255 * std::max(0.f, std::min(1.f, c[k])));
    p[3] = (unsigned char)(255 * std::max(0.f, std::min(1.f, a)));
}

// The faint noise of a screen: white, and hardly there. Most points are close to nothing, a few a little brighter.
constexpr int kSnow = 256;
inline std::vector<unsigned char> snow()
{
    std::vector<unsigned char> px((size_t)(kSnow * kSnow * 4), 255);
    unsigned u = 2463534242u;
    for (int i = 0; i < kSnow * kSnow; ++i) {
        u ^= u << 13, u ^= u >> 17, u ^= u << 5;
        const float v = (float)(u >> 8) / 16777216.f;
        px[(size_t)(i * 4 + 3)] = (unsigned char)(20.f * v * v * v * v);
    }
    return px;
}

// Black powder coat: a field of small soft bumps lit from the top left. Its edges meet, so it can be repeated.
constexpr int kGrain = 512;
inline std::vector<unsigned char> grain(bool white)
{
    const auto lattice = [](float x, float y, int cells, int seed) { // smooth, and the same again after kGrain
        const float u = x * (float)cells / kGrain, w = y * (float)cells / kGrain;
        const int i = (int)std::floor(u), j = (int)std::floor(w);
        const float a = step(0, 1, u - (float)i), b = step(0, 1, w - (float)j);
        const auto at = [&](int p, int q) {
            return noise(((p % cells + cells) % cells) + ((q % cells + cells) % cells) * 1021 + seed * 2000003);
        };
        const float top = at(i, j) + (at(i + 1, j) - at(i, j)) * a;
        const float low = at(i, j + 1) + (at(i + 1, j + 1) - at(i, j + 1)) * a;
        return top + (low - top) * b;
    };
    std::vector<float> h((size_t)(kGrain * kGrain));
    for (int j = 0; j < kGrain; ++j)
        for (int i = 0; i < kGrain; ++i) {
            const float x = (float)i, y = (float)j;
            h[(size_t)(j * kGrain + i)] =
                0.20f * lattice(x, y, 151, 1) + 0.55f * lattice(x, y, 257, 2) + 0.50f * lattice(x, y, 383, 3);
        }
    const auto at = [&](int i, int j) { return h[(size_t)(((j + kGrain) % kGrain) * kGrain + (i + kGrain) % kGrain)]; };
    std::vector<unsigned char> px((size_t)(kGrain * kGrain * 4));
    for (int j = 0; j < kGrain; ++j)
        for (int i = 0; i < kGrain; ++i) {
            const float slope = at(i + 1, j + 1) - at(i - 1, j - 1);
            const float shine = std::max(0.f, slope - 0.75f); // the tops that face the light
            const float v = 0.080f + 0.038f * slope + 0.060f * shine;
            put(&px[(size_t)((j * kGrain + i) * 4)], white ? 0.945f + 0.020f * slope : std::max(0.028f, v),
                white ? 0.2f : 0.3f, 1);
        }
    return px;
}
} // namespace texture
