// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The shape of the mod osc: keeps its average at zero (or fm would go out of tune), stays in range, makes no more false
// tones than the plain wave, changes the sound, and the matrix reaches it.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
using V = std::vector<float>;
static V play(int wave, float bend, float mat, float blend, float depth)
{
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    cx::Engine& e = *q;
    e.setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
    set(pModWave, (float)wave);
    set(pModShape, bend);
    set(matParam(5, kDstShape), mat); // velocity
    set(pBlend, blend);
    set(pModDepth, depth);
    set(pVAnalog, 0);
    e.noteOn(57, 127);
    V o;
    float L[64], R[64];
    for (int i = 0; i < 750; ++i) {
        e.render(0, 0, L, R, 64);
        o.insert(o.end(), L, L + 64);
    }
    return o;
}
static double apart(const V& a, const V& b)
{
    double d = 0, r = 0;
    for (size_t i = 0; i < a.size(); ++i) d += std::fabs(a[i] - b[i]), r += std::fabs(a[i]);
    return d / (r + 1e-9);
}
int main()
{
    int bad = 0;
    static const char* const name[3] = {"saw", "square", "triangle"};
    for (int w = 0; w < 3; ++w)
        for (float b : {0.0f, 0.1f, 0.5f, 1.0f}) {
            // on its own: the average, the peak, and what is not a harmonic (a cycle is exactly 100.5 samples: 2 in
            // 201)
            const int n = 201 * 40;
            const float dt = 2.0f / 201;
            float ph = 0;
            double mean = 0, peak = 0, all = 0, real = 0;
            std::vector<double> x((size_t)n);
            for (int i = 0; i < n; ++i) {
                x[(size_t)i] = cx::Engine::modOsc(ph, dt, w, b);
                mean += x[(size_t)i] / n;
                peak = std::max(peak, std::fabs(x[(size_t)i]));
                ph += dt;
                if (ph >= 1) ph -= 1;
            }
            for (double v : x) all += (v - mean) * (v - mean) / n;
            for (int h = 1; h * dt < 0.5f; ++h) {
                double c = 0, s = 0;
                for (int i = 0; i < n; ++i)
                    c += x[(size_t)i] * std::cos(2 * M_PI * h * i * 2.0 / 201),
                        s += x[(size_t)i] * std::sin(2 * M_PI * h * i * 2.0 / 201);
                real += 2 * (c * c + s * s) / n / n;
            }
            const double wrong = 10 * std::log10(std::max(1e-12, (all - real) / all));
            const bool ok = std::fabs(mean) < 0.01 && peak < 1.6 && wrong < -28;
            printf("%s %-8s %.1f: average %+.4f, peak %.2f, false tones %.0f dB\n", ok ? "ok  " : "FAIL", name[w], b,
                   mean, peak, wrong);
            bad += !ok;
        }
    for (int w = 0; w < 3; ++w) {
        const double heard = apart(play(w, 0, 0, 0, 0), play(w, 1, 0, 0, 0)),
                     fm = apart(play(w, 0, 0, 1, 0.5f), play(w, 1, 0, 1, 0.5f)),
                     mat = apart(play(w, 0, 0, 0, 0), play(w, 0, 1, 0, 0));
        const bool ok = heard > 0.1 && fm > 0.1 && mat > 0.05;
        printf("%s %-8s changes the sound by %.2f, in the fm %.2f, from the matrix %.2f\n", ok ? "ok  " : "FAIL",
               name[w], heard, fm, mat);
        bad += !ok;
    }
    return bad;
}
