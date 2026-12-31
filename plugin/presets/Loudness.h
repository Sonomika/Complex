// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// How loud a sound is to the ear, and the volume that puts a new one level with the factory sounds.
#pragma once
#include "../Dsp.h"
#include <memory>

namespace loudness {
constexpr float kMark = -17.0f;   // where the factory sounds stand
constexpr float kCeiling = 0.89f; // no peak above this

// the loudest 0.4 s, weighted like the ear (ITU-R BS.1770)
class Meter {
    struct Section {
        double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        Section(double c0, double c1, double c2, double d1, double d2) : b0(c0), b1(c1), b2(c2), a1(d1), a2(d2) {}
        double tick(double x)
        {
            const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1, x1 = x, y2 = y1, y1 = y;
            return y;
        }
    };
    struct Channel {
        Section shelf{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585};
        Section low{1, -2, 1, -1.99004745483398, 0.99007225036621};
        double tick(float x) { return low.tick(shelf.tick(x)); }
    } left, right;
    static constexpr int kBlocks = 300; // of 64 samples at 48 kHz
    double ringBuf[kBlocks] = {}, sum = 0, most = 0;
    int at = 0;

public:
    void add(const float* L, const float* R) // 64 samples
    {
        double p = 0;
        for (int i = 0; i < 64; ++i) {
            const double l = left.tick(L[i]), r = right.tick(R[i]);
            p += l * l + r * r;
        }
        sum += p - ringBuf[at];
        ringBuf[at] = p;
        at = (at + 1) % kBlocks;
        most = std::max(most, sum);
    }
    float loudest() const { return (float)(-0.691 + 10 * std::log10(most / (64.0 * kBlocks) + 1e-12)); }
};

struct Heard {
    float loud = -120, peak = 0;
};
inline Heard play(const float* v, std::initializer_list<int> notes, int velocity, float seconds)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output) e->base[i] = e->p[i] = e->sm[i] = v[i];
    Meter m;
    float L[64], R[64];
    for (int n : notes) e->noteOn(n, velocity);
    e->outPeak = 0;
    for (int b = 0; b < (int)(seconds * 750); ++b) {
        e->render(nullptr, nullptr, L, R, 64);
        m.add(L, R);
    }
    return {m.loudest(), e->outPeak};
}
// Sets the volume of a new sound. False: there is next to nothing to hear, so it is not worth keeping.
inline bool level(float* v, bool quick = false) // quick: a short listen, for many at a time
{
    const auto isWrong = [](float x) { return !std::isfinite(x); };
    v[pVolume] = P(pVolume).def;
    for (int pass = 0; pass < 2; ++pass) { // the second time only what the ceiling hid is left
        const bool poly = v[pVoiceMode] > kVmLegato && v[pVoiceMode] < kVmUnison;
        const Heard low = play(v, {48}, 100, quick ? 1.2f : 2), high = quick ? low : play(v, {64}, 100, 1),
                    all = play(v, {48, 55, 60, 64}, 120, quick ? 0.5f : 1);
        if (isWrong(low.loud) || isWrong(high.loud) || isWrong(all.loud)) return false;
        const float loud = std::max(std::max(low.loud, high.loud), poly ? all.loud - 3 : -120.0f),
                    peak = std::max(all.peak, std::max(low.peak, high.peak));
        if (!(peak > 1e-3f)) return false;
        const float db = std::min(kMark - loud, 20 * std::log10(kCeiling / peak)), now = v[pVolume],
                    want = now * std::pow(10.0f, db / 40);
        v[pVolume] = std::max(0.05f, std::min(1.0f, want)); // (the gain is the square of it)
        const float reached = loud + 40 * std::log10(v[pVolume] / now);
        if (reached < kMark - 6) return false;
        if (std::fabs(db) < (quick ? 8 : 3)) break;
    }
    return true;
}
} // namespace loudness
