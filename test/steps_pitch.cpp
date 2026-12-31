// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// every step size, every key: the slider only lands on whole steps from the played note; keyboard off: from the root
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
int main()
{
    int bad = 0;
    for (int st = 1; st < kStepCount; ++st)
        for (int key = 0; key < 2; ++key)
            for (int note = 48; note < 60; note += key ? 1 : 4) {
                for (int k = 0; k <= 48; k += key ? 1 : 3) {
                    auto q = std::make_unique<cx::Engine>();
                    auto& e = *q;
                    e.setSampleRate(48000);
                    auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
                    set(pVAnalog, 0);
                    set(pVSpread, 0);
                    set(pQuantize, 0);
                    set(pPitchStep, st);
                    set(pScale, 3);
                    const int root = note % 12;
                    set(pScaleRoot, key ? 5 : root);
                    set(pCPitchKey, key);
                    set(pCPitch, k / 48.f);
                    e.noteOn(note, 100);
                    float l[256], r[256];
                    e.render(nullptr, nullptr, l, r, 256);
                    e.render(nullptr, nullptr, l, r, 256);
                    const float d = 69 + 12 * std::log2(e.leadHz / 440.f) - (key ? note : 60 + root);
                    if (std::fabs(d - stepSnap(st, d)) > .02f ||
                        (key && std::fabs(d - (k - 24)) > (st == 1 ? 12.1f : (st - 1) * .5f + .1f))) {
                        if (++bad < 8) printf("%s key%d note %d pos %d: %.2f\n", kStepNames[st], key, note, k, d);
                    }
                }
            }
    puts(bad ? "FAIL" : "PASS all step sizes");
    return bad;
}
