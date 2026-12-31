// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Distortion inside one voice, after its low pass gate, so the notes of a chord do not distort each other.
// Six types: soft clip, hard clip, foldback, corrode, tape (TapeWear.h) and circuit bent (BentCircuit.h).
#pragma once

#include "BentCircuit.h"
#include "Filters.h"
#include "Math.h"
#include "TapeWear.h"

namespace cx {

struct VoiceDrive {
    float dcX = 0, dcY = 0, tone = 0, tiltLp = 0, hold = 0, holdPos = 1;
    TapeWear tape;
    BentCircuit bent;
    Oversampler4 os, osDry; // the clean side of the mix goes through the same filters, so the two line up
    void reset()
    {
        dcX = dcY = tone = tiltLp = hold = 0;
        holdPos = 1;
        tape.reset();
        bent.reset();
    }
    static float shape(float in, float amt, int type)
    {
        float y;
        if (type == 0) { // soft clip: asymmetric, tube style
            const float g = 1.0f + 30.0f * amt * amt;
            const float x = in * g + 0.1f;
            y = (x > 0 ? ftanh(x) : ftanh(x * 0.7f) / 0.7f * 0.85f) - ftanh(0.1f);
            y *= 0.8f / (0.55f + 0.45f * std::sqrt(amt));
        } else if (type == 2) { // foldback: what passes the ceiling comes back down
            const float x = in * (1.0f + 9.0f * amt * amt) * 0.25f + 0.25f, w = x - ffloor(x);
            y = 0.65f * (w < 0.5f ? 4 * w - 1 : 3 - 4 * w);
        } else if (type == 3) { // corrode: the crushing happens before this, here only a rounded ceiling
            y = 0.7f * ftanh(in * (1.0f + 2.0f * amt));
        } else if (type == 4) { // tape: rounds off gently, a touch more on one side
            const float x = in * (1.2f + 9.0f * amt * amt), b = 0.12f * amt;
            y = 0.75f * (ftanh(x + b) - ftanh(b));
        } else if (type == 5) { // circuit bent: a small speaker's worth of clipping after the faults
            y = 0.7f * ftanh(in * (1.0f + 3.0f * amt));
        } else { // hard clip, with a little rectified octave
            const float g = 2.0f + 70.0f * amt * amt;
            const float x = in * g;
            y = clampf(x, -1, 1) * (1.0f - 0.4f * amt) +
                (std::fabs(clampf(x * 0.5f, -1, 1)) * 2.0f - 1.0f) * 0.4f * amt;
            y *= 0.5f;
        }
        return y;
    }
    float process(float in, float amt, int type, float toneSet = 0.5f, float mix = 1.0f, float sr = 48000)
    {
        const float dry = mix < 0.999f ? osDry.run(in, [](float x) { return x; }) : in;
        float y = wet(type == 3 ? crush(in, amt, sr) : type == 5 ? bent.run(in, amt, sr) : in, amt, type);
        if (type == 4) y = tape.pass(y, amt, sr);
        if (std::fabs(toneSet - 0.5f) > 0.002f) { // tilt around 900 Hz
            tiltLp += (y - tiltLp) * std::min(1.0f, 5655.0f / sr);
            const float t = 2 * toneSet - 1, hi = y - tiltLp;
            y = t < 0 ? tiltLp + hi * (1 + 0.92f * t) : tiltLp * (1 - 0.6f * t) + hi * (1 + 1.2f * t);
        } else
            tiltLp = y;
        return mix < 0.999f ? lerpf(dry, y, mix) : y;
    }
    // sample rate down to about 1.5 kHz and levels down to about 3 bits
    float crush(float in, float amt, float sr)
    {
        holdPos += std::min(1.0f, 32000.0f * fpow(1500.0f / 32000.0f, amt) / sr);
        if (holdPos >= 1) {
            holdPos -= ffloor(holdPos);
            const float q = fpow(2.0f, 9.0f - 6.5f * amt);
            hold = std::round(in * q) / q;
        }
        return hold;
    }
    float wet(float in, float amt, int type)
    {
        const float y =
            os.run(in, [&](float x) { return shape(x, amt, type); }); // 4x oversampled: no aliasing on high notes
        dcY = y - dcX + 0.99895f * dcY;
        dcX = y;                                     // 8 Hz, below any note: remove the offset the asymmetry adds
        tone += (dcY - tone) * (0.75f - 0.4f * amt); // a little darker as it drives harder
        return lerpf(in, tone, std::min(1.0f, amt * 4.0f)) /
               makeup(amt, type); // fades in from clean, level kept about even
    }
    // auto output, as on Decapitator: heard loudness (K-weighted, averaged over basses, chords, soft notes, plucks and
    // leads) falls gently as the amount goes up, about 2 dB by full (test/drivelevel.cpp)
    static float makeup(float amt, int type)
    {
        static const int N = 10;
        static const float x[N] = {0.050f, 0.100f, 0.150f, 0.200f, 0.300f, 0.400f, 0.500f, 0.700f, 0.850f, 1.000f};
        static const float d[N] = {1.040f, 1.154f, 1.414f, 1.864f, 3.102f, 4.112f, 4.896f, 5.808f, 6.062f, 6.111f};
        static const float f[N] = {1.010f, 1.113f, 1.398f, 1.847f, 2.472f, 2.624f, 2.660f, 2.577f, 2.454f, 2.267f};
        static const float more[4][N] = {
            {0.944f, 0.902f, 0.891f, 0.944f, 1.245f, 1.718f, 2.344f, 3.020f, 2.754f, 2.786f},
            {0.955f, 0.944f, 0.955f, 0.989f, 1.135f, 1.288f, 1.462f, 1.758f, 2.042f, 2.138f},
            {0.977f, 0.977f, 1.023f, 1.096f, 1.413f, 1.820f, 2.317f, 3.126f, 3.508f, 3.890f},
            {0.955f, 0.955f, 1.000f, 1.072f, 1.318f, 1.531f, 1.718f, 2.113f, 2.427f, 2.723f}};
        const float* t = type == 0 ? d : type == 1 ? f : more[std::min(type, 5) - 2];
        if (amt <= x[0]) return lerpf(1.0f, t[0], amt / x[0]);
        for (int i = 1; i < N; ++i)
            if (amt <= x[i]) return lerpf(t[i - 1], t[i], (amt - x[i - 1]) / (x[i] - x[i - 1]));
        return t[N - 1];
    }
};

} // namespace cx
