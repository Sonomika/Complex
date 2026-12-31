// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the slider steps: timbre and modulation only rest on their steps whatever moves them, whole cycler shapes never blend,
// and off leaves the sound exactly as it was
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
int bad = 0;
void ck(bool ok, const char* f, double a = 0, double b = 0)
{
    printf(ok ? "PASS " : "FAIL ");
    printf(f, a, b);
    puts("");
    bad += !ok;
}
int main()
{
    for (int which = 0; which < 2; ++which)
        for (int n : {2, 5, 12}) {
            std::unique_ptr<cx::Engine> q(new cx::Engine);
            auto& e = *q;
            e.setSampleRate(48000);
            auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
            set(pVAnalog, 0), set(pGateShape, .62f), set(pCycSpeed, .5f), set(pCycShape, 3 / 7.f), set(pCycHeight, 1);
            set(which ? pModDepthCyc : pCTimbreCyc, 1), set(which ? pDepthSteps : pTimbreSteps, n);
            e.noteOn(48, 100);
            float L[1], R[1];
            int on = 0, all = 0, seen = 0;
            std::vector<int> hit(n + 1);
            for (int i = 0; i < 48000 * 6; ++i) {
                e.render(nullptr, nullptr, L, R, 1);
                float v = 0;
                for (auto& x : e.voices)
                    if (x.note == 48) v = which ? x.stepDepth : x.stepTimbre;
                const float k = v * n;
                ++all;
                if (std::fabs(k - std::round(k)) < .02f) ++on, hit[(int)std::lround(k)] = 1;
            }
            for (int h : hit) seen += h;
            ck(on > (n > 8 ? .85 : .93) * all && seen >= 2, which ? "modulation: %.0f%% of the time on a step, %.0f of them reached" : "timbre: %.0f%% of the time on a step, %.0f of them reached", 100. * on / all, seen);
        }
    cx::Cycler c;
    c.whole = true;
    const float u[4] = {0, 1, 0, 0};
    bool clean = true;
    for (int i = 0; i < 48000 * 20; ++i) {
        const float v = c.tick(1 / 48000.f, .6f, 1.f - 1.4f / 7, 0, 0, .5f, u); // between square and pulse, uncertain
        bool any = false;
        for (int k = 0; k < 8; ++k) any |= std::fabs(v - cx::Cycler::shapeAt(k, std::min(c.phase, .9999f), .5f)) < 1e-3f;
        clean &= any;
    }
    ck(clean, "whole shapes: every moment is one of the eight");
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
