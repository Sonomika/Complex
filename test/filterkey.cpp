// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// key track of the filter: an octave up the keyboard moves the ring of every filter an octave up
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
// where a filter rings, in Hz: its answer to a click too quiet to distort
static double ring(int kind, float octaves)
{
    std::unique_ptr<cx::LowPassGate> g(new cx::LowPassGate);
    const cx::LowPassGate::Setup s{0, kind};
    std::vector<float> h(24000);
    const auto tick = [&](float x) { return g->tick(x, 0.55f, s, s, 0, 48000, 0.8f, 0.5f, 0, 0, 0, octaves); };
    for (int i = 0; i < 96000; ++i) tick(0);
    for (size_t i = 0; i < h.size(); ++i) h[i] = tick(i ? 0.0f : 1e-3f);
    // (acid keeps its bass, which is louder than its ring: that is looked for above it)
    double best = 0, at = 0;
    for (double f = kind == cx::CharacterFilter::kAcid ? 600 : 220; f < 9000; f *= 1.01) {
        double a = 0, b = 0;
        for (size_t i = 0; i < h.size(); ++i)
            a += h[i] * std::cos(6.283185307 * f * (double)i / 48000),
                b += h[i] * std::sin(6.283185307 * f * (double)i / 48000);
        if (a * a + b * b > best) best = a * a + b * b, at = f;
    }
    return at;
}
int main()
{
    int bad = 0;
    for (int kind = 0; kind < kFilterKinds; ++kind) {
        if (kind == cx::CharacterFilter::kVowel || kind == cx::CharacterFilter::kSnappy ||
            kind == cx::CharacterFilter::kNotch)
            continue; // no ring to find
        const double low = ring(kind, 0), high = ring(kind, 1), moved = std::log2(high / low);
        // a comb has many peaks, all moving alike: any whole number of its own steps away is right
        const bool ok = std::fabs(moved - 1) < 0.06;
        std::printf("%s  %-10s %.0f Hz, an octave up %.0f Hz\n", ok ? "PASS" : "FAIL", kFilterNames[kind], low, high);
        bad += !ok;
    }
    std::puts(bad ? "FAIL" : "PASS all");
    return bad;
}
