// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the order of the two effects: it changes the sound, and changing it while playing does not click
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
std::vector<float> run(int first, int then, int t1, int t2, float& jump)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    applyPreset(0, [&](uint32_t i, float x) { e->base[i] = e->p[i] = e->sm[i] = x; });
    auto set = [&](uint32_t i, float x) { e->base[i] = e->p[i] = x; };
    set(pFxType, t1), set(pFxMix, .5f), set(pFx2Type, t2), set(pFx2Mix, .5f), set(pGateShape, .78f), set(pFxOrder, first);
    std::vector<float> o;
    float L[64], R[64];
    jump = 0;
    for (int i = 0; i < 1500; ++i) {
        if (i == 50) e->noteOn(48, 100);
        if (i == 800) set(pFxOrder, then);
        e->render(nullptr, nullptr, L, R, 64);
        o.insert(o.end(), L, L + 64);
    }
    for (size_t i = 795 * 64; i + 1 < 812 * 64; ++i) jump = std::max(jump, std::fabs(o[i + 1] - o[i]));
    return o;
}
int main()
{
    bool ok = true;
    for (int t : {6, 17, 1, 40}) {
        float j0, j1, j2; // the steepest step just around the swap
        const auto a = run(0, 0, t, 3, j0), b = run(1, 1, t, 3, j1), c = run(0, 1, t, 3, j2);
        double d = 0, s = 0;
        for (size_t i = 0; i < a.size(); ++i) d += std::fabs(a[i] - b[i]), s += std::fabs(a[i]);
        printf("%-8s difference %.2f of the sound; steepest step %.4f / %.4f, while swapping %.4f\n", kFxNames[t], d / s, j0, j1, j2);
        ok &= (t != 17 || d / s > 0.05) && j2 < 1.3f * std::max(j0, j1) + 0.005f;
    }
    puts(ok ? "ok" : "FAILED");
    return !ok;
}
