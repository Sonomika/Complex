// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Fast maths (accurate to well below hearing), random numbers, and the corner smoothing that keeps
// oscillators from aliasing.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cx {

static constexpr float kPi = 3.14159265358979f;
static constexpr float k2Pi = 6.28318530717959f;

inline float clampf(float x, float a, float b)
{
    return x < a ? a : (x > b ? b : x);
}
inline float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}
// fast maths, inlined: the Windows runtime's versions are slow, and these run for every sample of every voice.
// Errors are around 1e-6 or below, far under what can be heard (test/fastmath.cpp).
inline float ffloor(float x)
{
    const float t = (float)(int)x;
    return t > x ? t - 1.0f : t;
}
inline float fexp2(float x)
{
    x = x < -126.0f ? -126.0f : (x > 126.0f ? 126.0f : x);
    const float n = ffloor(x + 0.5f), f = x - n; // -0.5 .. 0.5
    const float m =
        1.0f + f * (0.693147181f +
                    f * (0.240226507f +
                         f * (0.0555041087f + f * (0.00961812911f + f * (0.00133335581f + f * 0.000154035304f)))));
    union {
        int32_t i;
        float v;
    } u;
    u.i = ((int)n + 127) << 23;
    return m * u.v;
}
inline float flog2(float x) // x > 0
{
    union {
        float v;
        int32_t i;
    } u;
    u.v = x;
    int e = ((u.i >> 23) & 255) - 127;
    u.i = (u.i & 0x7FFFFF) | 0x3F800000;
    float m = u.v;
    if (m > 1.41421356f) {
        m *= 0.5f;
        ++e;
    }
    const float t = (m - 1.0f) / (m + 1.0f), q = t * t; // atanh series
    return (float)e +
           t * (2.88539043f + q * (0.961796694f + q * (0.577078016f + q * (0.412198583f + q * 0.320598898f))));
}
inline float fexp(float x)
{
    return fexp2(x * 1.44269504f);
}
inline float fpow(float a, float b)
{
    return a <= 1e-30f ? 0.0f : fexp2(b * flog2(a));
}
inline float ftanh(float x)
{
    if (x > 9.0f) return 1.0f;
    if (x < -9.0f) return -1.0f;
    const float q = x * x;
    if (q < 0.09f)
        return x * (1.0f + q * (-0.333333333f + q * (0.133333333f + q * (-0.0539682540f + q * 0.0218694885f))));
    const float e = fexp2(x * 2.88539008f);
    return (e - 1.0f) / (e + 1.0f);
}
inline float fsin(float x)
{
    float t = x * 0.159154943f;
    t -= ffloor(t + 0.5f); // -0.5 .. 0.5 turns
    if (t > 0.25f)
        t = 0.5f - t;
    else if (t < -0.25f)
        t = -0.5f - t;
    const float r = t * 6.28318530717959f, q = r * r;
    return r * (1.0f + q * (-0.166666667f +
                            q * (0.00833333333f + q * (-0.000198412698f + q * (2.75573192e-6f - q * 2.50521084e-8f)))));
}
inline float fcos(float x)
{
    return fsin(x + 1.57079632679f);
}
inline float ftan(float x)
{
    return fsin(x) / fcos(x);
} // for filters: 0 .. just under pi / 2
inline float frac(float x)
{
    return x - ffloor(x);
}
inline float onePoleK(float seconds, float sr)
{
    const float x = 1.0f / std::max(1e-6f, seconds * sr);
    return x < 0.05f ? x * (1.0f - x * (0.5f - x * (0.166666667f - x * 0.0416666667f))) : 1.0f - fexp(-x);
}

struct Rng {
    uint32_t s = 0x9E3779B9u;
    float uni()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (s >> 8) * (1.0f / 16777216.0f);
    }
    float bi() { return uni() * 2.0f - 1.0f; }
};

inline float polyBlep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

// rounds a corner (a change of slope) over the two samples around it, so a triangle does not alias
inline float polyBlamp(float t, float dt)
{
    const float x = t < dt ? 1.0f - t / dt : t > 1.0f - dt ? 1.0f - (1.0f - t) / dt : 0.0f;
    return x * x * x * (1.0f / 6.0f);
}

} // namespace cx
