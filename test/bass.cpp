// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Every sound in the bass folder is one: an octave under the key, and its lowest note is as strong as anything above
// it.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
int main()
{
    int bad = 0;
    for (uint32_t k = 0; k < kPresetCount; ++k) {
        if (std::strcmp(kPresets[k].category, "Bass")) continue;
        for (int key : {36, 43, 48}) {
            std::unique_ptr<cx::Engine> q(new cx::Engine);
            q->setSampleRate(48000);
            applyPreset(k, [&](uint32_t i, float x) { q->base[i] = q->p[i] = q->sm[i] = x; });
            q->noteOn(key, 100);
            std::vector<float> out;
            float L[64], R[64];
            for (int b = 0; b < 750; ++b) q->render(0, 0, L, R, 64), out.insert(out.end(), L, L + 64);
            const double root = 440 * std::pow(2.0, (key - 12 - 69) / 12.0);
            const auto part = [&](double hz) { // the strength of one partial, a little either side of its pitch
                double best = 0;
                for (int c = -3; c <= 3; ++c) {
                    const double w = 2 * M_PI * hz * (1 + c * 0.006) / 48000;
                    double re = 0, im = 0;
                    for (size_t i = 0; i < out.size(); ++i) {
                        const double h = 0.5 - 0.5 * std::cos(2 * M_PI * (double)i / (double)out.size());
                        re += out[i] * h * std::cos(w * (double)i), im += out[i] * h * std::sin(w * (double)i);
                    }
                    best = std::max(best, re * re + im * im);
                }
                return best;
            };
            double over = 0;
            for (int h = 2; h < 12; ++h) over = std::max(over, part(root * h));
            const double db = 10 * std::log10(part(root) / std::max(over, 1e-20));
            if (db < -3)
                ++bad,
                    printf("%s, key %d: the low note is %.0f dB under what is above it\n", kPresets[k].name, key, -db);
        }
    }
    printf("%d bad\n", bad);
    return bad != 0;
}
