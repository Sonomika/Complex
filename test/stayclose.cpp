// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The dice with a leash: the closer, the less changes, nothing at all at the end, and pitches never land in between.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <random>
#include <vector>
int main()
{
    int bad = 0;
    std::mt19937 g(5);
    std::uniform_real_distribution<float> u(0.f, 1.f);
    double before = 1e9;
    for (float close : {0.f, 0.25f, 0.5f, 0.8f, 0.95f, 1.f}) {
        double sum = 0;
        int pitches = 0, wrong = 0;
        for (int n = 0; n < 400; ++n) {
            std::vector<float> from(kParamCount), dice, v;
            applyPreset(1 + n % (kPresetCount - 1), [&](uint32_t i, float x) { from[i] = x; });
            dice = from;
            randomizePatch([&] { return u(g); }, [&](uint32_t i, float x) { dice[i] = x; });
            v = dice;
            stayNear(from.data(), v.data(), close, [&] { return u(g); });
            for (uint32_t i = 0; i < kParamCount; ++i) {
                if (P(i).output) continue;
                sum += std::fabs(v[i] - from[i]) / (P(i).max - P(i).min);
                wrong +=
                    v[i] != from[i] && v[i] != dice[i] && (P(i).kind != kCont || v[i] < P(i).min || v[i] > P(i).max);
            }
            pitches += (v[pCPitch] != from[pCPitch] && v[pCPitch] != dice[pCPitch]);
        }
        sum /= 400;
        const bool ok = sum < before && !pitches && !wrong && (close < 1 || sum == 0);
        printf("%s close %.2f: changed %.3f, pitches in between %d, out of range %d\n", ok ? "ok  " : "FAIL", close,
               sum, pitches, wrong);
        bad += !ok;
        before = sum;
    }
    return bad != 0;
}
