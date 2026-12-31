// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// steps + scale lock: every result is in the scale and at most 6 semitones (nearest scale note) from the step
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
int main()
{
    int bad = 0;
    for (int sc : {0, 1, 2, 8})
        for (int st : {0, 1, 4, 8})
            for (int note = 48; note < 60; ++note)
                for (int k = 0; k <= 48; k += 2) {
                    auto q = std::make_unique<cx::Engine>();
                    auto& e = *q;
                    e.setSampleRate(48000);
                    auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
                    set(pVAnalog, 0);
                    set(pQuantize, 1);
                    set(pPitchStep, st);
                    set(pScale, sc);
                    set(pScaleRoot, 2);
                    set(pCPitch, k / 48.f);
                    e.noteOn(note, 100);
                    float l[256], r[256];
                    e.render(nullptr, nullptr, l, r, 256);
                    e.render(nullptr, nullptr, l, r, 256);
                    const float n = 69 + 12 * std::log2(e.leadHz / 440.f),
                                want = note + (st ? stepSnap(st, k - 24.f) : k - 24.f);
                    const int i = (int)std::lround(n);
                    if (std::fabs(n - i) > .02f || !(kScaleMasks[sc] >> (((i - 2) % 12 + 12) % 12) & 1) ||
                        std::fabs(n - want) > 2.6f) {
                        if (++bad < 8)
                            printf("scale %s step %s note %d pos %d: %.2f want near %.1f\n", kScaleNames[sc],
                                   kStepNames[st], note, k, n, want);
                    }
                }
    puts(bad ? "FAIL" : "PASS steps + scale lock");
    return bad;
}
