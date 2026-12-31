// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// a note that starts while the last one is still sounding must not click, in any voice mode, at any velocity
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
int main()
{
    int bad = 0;
    for (int mode = 0; mode < 4; ++mode)
        for (float spread : {0.f, .78f, 1.f})
            for (int vels = 0; vels < 2; ++vels)
                for (float shape : {.68f, .78f, .45f}) {
                    std::unique_ptr<cx::Engine> q(new cx::Engine);
                    auto& e = *q;
                    e.setSampleRate(48000);
                    applyPreset(0, [&](uint32_t i, float x) { e.base[i] = e.p[i] = e.sm[i] = x; });
                    auto s = [&](uint32_t i, float x) { e.base[i] = e.p[i] = e.sm[i] = x; };
                    s(pVoiceMode, mode), s(pVSpread, spread), s(pGateShape, shape), s(pEnvWidth, .45f), s(pCShape, 0),
                        s(pCTimbre, 0);
                    s(pGlide, .2f), s(pFxOn, 0), s(pModDepth, 0);
                    std::vector<float> v[2];
                    static const int notes[8] = {48, 55, 43, 60, 48, 36, 36, 60};
                    float L[64], R[64];
                    double at = 0, later = 0;
                    for (int n = 0; n < 8; ++n) {
                        const size_t o = v[0].size();
                        e.noteOn(notes[n], vels ? (n & 1 ? 30 : 120) : 100);
                        for (int i = 0; i < 260; ++i) {
                            if (i == 180) e.noteOff(notes[n]);
                            e.render(nullptr, nullptr, L, R, 64);
                            v[0].insert(v[0].end(), L, L + 64), v[1].insert(v[1].end(), R, R + 64);
                        }
                        if (n == 0) continue;
                        for (auto& w : v)
                            for (size_t i = o; i < o + 9600; ++i) {
                                const double d = std::fabs(w[i] - 3 * w[i - 1] + 3 * w[i - 2] - w[i - 3]);
                                (i < o + 480 ? at : later) = std::max(i < o + 480 ? at : later, d);
                            }
                    }
                    if (at > .004 + 4 * later)
                        printf("FAIL mode %d spread %.2f velocities %d shape %.2f: %.4f, normally %.4f\n", mode, spread,
                               vels, shape, at, later),
                            ++bad;
                }
    puts(bad ? "FAILED" : "ok");
    return bad != 0;
}
