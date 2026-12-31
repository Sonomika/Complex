// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Rolling the dice: whatever comes out is about as loud as a preset, neither a shock nor silence.
#include "../plugin/presets/Loudness.h"
#include <cstdio>
#include <random>
#include <vector>
int main()
{
    std::mt19937 g(7);
    std::uniform_real_distribution<float> u(0.f, 1.f);
    float quiet = 0, loud = -99, before[2] = {0, -99}, peak = 0;
    int rolls = 0, bad = 0;
    const int kSounds = 60;
    for (int n = 0; n < kSounds; ++n) {
        std::vector<float> v(kParamCount);
        for (int roll = 0; roll < 8; ++roll) {
            for (uint32_t i = 0; i < kParamCount; ++i) v[i] = P(i).def;
            v[pVoiceMode] = (float)(n % 4);
            randomizePatch([&] { return u(g); }, [&](uint32_t i, float x) { v[i] = x; });
            runSteps(v.data());
            ++rolls;
            const float raw = loudness::play(v.data(), {48}, 100, 3).loud;
            before[0] = std::min(before[0], raw), before[1] = std::max(before[1], raw);
            if (loudness::level(v.data())) break;
        }
        const loudness::Heard a = loudness::play(v.data(), {48}, 100, 3), b = loudness::play(v.data(), {64}, 100, 1.5f),
                              c = loudness::play(v.data(), {48, 55, 60, 64}, 120, 1.5f);
        const float l = std::max(a.loud, std::max(b.loud, n % 4 == kVmPoly ? c.loud - 3 : -120.f));
        quiet = std::min(quiet, l), loud = std::max(loud, l), peak = std::max(peak, std::max(a.peak, c.peak));
        bad += l < loudness::kMark - 7 || l > loudness::kMark + 2.5f || c.peak > 1.1f;
    }
    printf("%d sounds, %d rolls: from %.1f .. %.1f to %.1f .. %.1f, highest peak %.2f, %d bad\n", kSounds, rolls,
           before[0], before[1], quiet, loud, peak, bad);
    return bad != 0;
}
