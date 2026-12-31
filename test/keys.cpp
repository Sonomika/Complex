// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Factory sounds on a panel for keys: silent before the first one, heard while it is down, gone some time after it.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
int main()
{
    int bad = 0;
    for (uint32_t k = 0; k < kPresetCount; ++k) {
        std::vector<float> v(kParamCount);
        for (uint32_t i = 0; i < kParamCount; ++i) v[i] = P(i).def;
        applyPreset(k, [&](uint32_t i, float x) { v[i] = x; });
        runSteps(v.data());
        const bool alone = v[pGateKey] < 0.5f || v[pLevelOffset] > 0.001f || gateZone(v[pGateShape]) == 2;
        playedByKeys(v.data());
        v[pFxMix] = v[pFx2Mix] = 0; // a long reverb is not a note that hangs
        if (!alone && k % 20) continue; // the others are as they were: a few of them will do
        if (gateZone(v[pGateShape]) == 1) continue;
        std::unique_ptr<cx::Engine> q(new cx::Engine);
        q->setSampleRate(48000);
        for (uint32_t i = 0; i < kParamCount; ++i) q->base[i] = q->p[i] = q->sm[i] = v[i];
        float L[64], R[64];
        double loud[3];
        for (int part = 0; part < 3; ++part) {
            if (part == 1) q->noteOn(48, 100);
            if (part == 2) q->noteOff(48);
            const int skip = part == 2 ? 750 * 6 : 0, n = part == 1 ? 1500 : 500;
            double s = 0;
            for (int b = 0; b < skip + n; ++b) {
                q->render(0, 0, L, R, 64);
                if (b >= skip)
                    for (float x : L) s += x * x;
            }
            loud[part] = 10 * std::log10(s / n / 64 + 1e-10);
        }
        if (loud[0] > -70 || loud[1] < -45 || loud[2] > -60)
            ++bad, printf("%s: before %.0f, held %.0f, after %.0f dB\n", kPresets[k].name, loud[0], loud[1], loud[2]);
    }
    printf("%d bad\n", bad);
    return bad != 0;
}
