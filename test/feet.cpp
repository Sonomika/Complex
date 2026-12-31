// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// steps oct + 5th: every key, every slider position lands on 16' 8' 5 1/3' 4' 2 2/3' 2' of the played note; the cycler
// / matrix steps through them too
#include "../plugin/Dsp.h"
#include <cstdio>
#include <set>
#include <memory>
int main()
{
    int bad = 0;
    for (int tune = 0; tune < 4; tune += 3)
        for (int note = 48; note < 60; ++note) {
            std::set<int> got;
            for (int k = 0; k <= 48; ++k) {
                auto q = std::make_unique<cx::Engine>();
                auto& e = *q;
                e.setSampleRate(48000);
                auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
                set(pVAnalog, 0);
                set(pVSpread, 0);
                set(pQuantize, 0);
                set(pPitchStep, 1);
                set(pScaleRoot, 5);
                set(pTuning, tune);
                set(pCPitch, k / 48.f);
                e.noteOn(note, 100);
                float l[256], r[256];
                e.render(nullptr, nullptr, l, r, 256);
                e.render(nullptr, nullptr, l, r, 256);
                const float st = 69 + 12 * std::log2(e.leadHz / 440.f) - note;
                const int i = (int)std::lround(st);
                if (std::fabs(st - i) > .02f) {
                    ++bad;
                    if (bad < 9) printf("note %d pos %d: %.3f\n", note, k, st);
                }
                got.insert(i);
            }
            if (got != std::set<int>{-12, 0, 7, 12, 19, 24}) {
                ++bad;
                printf("note %d:", note);
                for (int g : got) printf(" %d", g);
                puts("");
            }
        }
    // cycler moving the pitch: steps only
    {
        auto q = std::make_unique<cx::Engine>();
        auto& e = *q;
        e.setSampleRate(48000);
        auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
        set(pVAnalog, 0);
        set(pQuantize, 0);
        set(pPitchStep, 1);
        set(matParam(0, 2), .8f);
        set(pCycHeight, 1);
        set(pCycSpeed, .6f);
        e.noteOn(50, 100);
        std::set<int> g;
        float l[32], r[32];
        for (int i = 0; i < 6000; ++i) {
            e.render(nullptr, nullptr, l, r, 32);
            float st = 69 + 12 * std::log2(e.leadHz / 440.f) - 50;
            g.insert((int)std::lround(st));
            if (std::fabs(st - std::lround(st)) > .02f) ++bad;
        }
        printf("cycler steps:");
        for (int x : g) {
            printf(" %d", x);
            if (!std::set<int>{-12, 0, 7, 12, 19, 24}.count(x)) ++bad;
        }
        puts("");
    }
    puts(bad ? "FAIL" : "PASS");
    return bad;
}
