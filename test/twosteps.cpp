// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the pitch dial of the second oscillator in steps: with the keys its distance to osc 1 is one of them
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
static float heard(int step, int range, float dial, int key) // semitones from the note
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; };
    set(pVAnalog, 0), set(pVDrive, 0), set(pLpgMode, 2), set(pBlend, 0), set(pModDepth, 0), set(pModXFm, 0);
    set(pGateShape, 0.6f), set(pEnvWidth, 0.2f), set(pModWave, 0), set(pModRange, (float)range), set(pModFreq, dial);
    set(pModPitchStep, (float)step), set(pModShape, 0);
    float l[64], r[64], was = 0;
    e->noteOn(key, 127);
    int n = 0, first = -1, last = 0, count = 0;
    for (int b = 0; b < 1500; ++b) {
        e->render(nullptr, nullptr, l, r, 64);
        for (float x : l) {
            if (b > 100 && was <= 0 && x > 0) {
                if (first < 0)
                    first = n;
                else
                    ++count;
                last = n;
            }
            was = x, ++n;
        }
    }
    const float hz = count * 48000.f / (last - first);
    return 69 + 12 * std::log2(hz / 440) - key;
}
int main()
{
    int bad = 0;
    const auto check = [&](int step, int range, float dial, float want) {
        const float a = heard(step, range, dial, 48), b = heard(step, range, dial, 53),
                    other = range == 2 ? want : want - 5;
        const bool ok = std::fabs(a - want) < 0.1f && std::fabs(b - other) < 0.1f;
        std::printf("%s  step %d range %d dial %.2f: %.2f and %.2f\n", ok ? "PASS" : "FAIL", step, range, dial, a, b);
        bad += !ok;
    };
    check(0, 2, 0.6f, 7.2f); // free
    check(1, 2, 0.6f, 7), check(1, 2, 0.66f, 12), check(1, 2, 0.4f, -5), check(1, 2, 0.52f, 0);
    check(2, 2, 0.6f, 7), check(5, 2, 0.6f, 8), check(13, 2, 0.6f, 12);
    check(13, 1, 0.5f, 12), check(1, 1, 0.42f, 7); // without the keys: from the root
    return bad;
}
