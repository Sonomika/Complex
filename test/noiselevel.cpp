// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the noise dial adds noise to a note, more as it goes up, and is silent when nothing is played
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
static double level(float noise, bool key, float& peak)
{
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    cx::Engine& e = *q;
    e.setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
    set(pLpgMode, 2);
    set(pNoise, noise);
    set(pVAnalog, 0);
    if (key) e.noteOn(48, 100);
    std::vector<float> out;
    float L[64], R[64];
    peak = 0;
    for (int b = 0; b < 700; ++b) {
        e.render(0, 0, L, R, 64);
        for (float v : L) {
            peak = std::max(peak, std::fabs(v));
            if (b > 300) out.push_back(v);
        }
    }
    double hf = 0; // what changes from sample to sample: the noise, hardly the low note
    for (size_t i = 2; i < out.size(); ++i) hf += std::pow(out[i] - 2 * out[i - 1] + out[i - 2], 2);
    return std::sqrt(hf / out.size());
}
int main()
{
    float pk[4];
    const double a = level(0, true, pk[0]), b = level(0.5f, true, pk[1]), c = level(1, true, pk[2]),
                 d = level(1, false, pk[3]);
    printf("noise 0: %.5f  half: %.5f  full: %.5f  no key: %.5f   peaks %.2f %.2f %.2f %.2f\n", a, b, c, d, pk[0],
           pk[1], pk[2], pk[3]);
    const bool ok = b > a * 3 && c > b * 1.5 && d < 1e-4 && pk[2] < 1.2f;
    puts(ok ? "PASS" : "FAIL");
    return !ok;
}
