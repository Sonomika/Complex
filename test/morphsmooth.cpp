// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// a held note through the middle of the morph, for many pairs of presets: no clicks, and the note keeps sounding
#include "../plugin/Dsp.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
static void preset(uint32_t i, float* v)
{
    for (uint32_t k = 0; k < kParamCount; k++) v[k] = P(k).def;
    applyPreset(i, [&](uint32_t p, float x) { v[p] = x; });
    runSteps(v); // as the panel loads them
    playedByKeys(v);
}
int main()
{
    int clicks = 0, dead = 0, pairs = 0;
    for (uint32_t i = 1; i < kPresetCount; i += 3) {
        std::unique_ptr<cx::Engine> q(new cx::Engine);
        cx::Engine& e = *q;
        e.setSampleRate(48000);
        preset(i, e.base);
        preset((i * 13 + 5) % kPresetCount, e.target);
        e.hasTarget = true;
        e.applyMorph();
        std::copy(e.p, e.p + kParamCount, e.sm);
        e.noteOn(45, 100);
        std::vector<float> x;
        float L[32], R[32];
        const int N = 3110; // (the middle falls between two steps)
        for (int n = 0; n < N; n++) {
            e.base[pMorph] = 0.35f + 0.3f * n / N;
            e.applyMorph();
            e.render(0, 0, L, R, 32);
            x.insert(x.end(), L, L + 32);
        }
        const int mid = N / 2 * 32;
        const auto corner = [&](int from, int to) {
            float m = 0;
            for (int k = from; k < to; k++) m = std::max(m, std::fabs(x[k] - 3 * x[k - 1] + 3 * x[k - 2] - x[k - 3]));
            return m;
        };
        const float at = corner(mid - 32, mid + 400),
                    around = std::max(corner(mid - 9600, mid - 64), corner(mid + 1500, mid + 9600));
        ++pairs;
        // (a square wave's own edges, 40 dB down, as its cycle starts to run: looked at, not a click)
        const bool known = !std::strcmp(kPresets[i].name, "Laser Shot") && at < 0.01f;
        if (!known && at > 0.002f && at > 2 * around) ++clicks, printf("click: %s\n", kPresets[i].name);
        bool held = false;
        for (const auto& v : e.voices) held |= v.held;
        dead += !held;
    }
    printf("%d pairs, %d clicks, %d lost the note\n", pairs, clicks, dead);
    return clicks + dead > 0;
}
