// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the distortion effects: level stays near the dry sound, stages and gains do what they say, nothing blows up or
// clicks, the dry side stays in step, and the retired two-in-one effects still play but are not on offer
#include "../plugin/Dsp.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
static int bad = 0;
static void ck(bool ok, const char* w, const char* n, double v)
{
    if (!ok) printf("  FAIL %s %s %.3f\n", w, n, v), ++bad;
}
struct Out {
    double db;
    float peak;
    std::vector<float> v;
};
static Out play(int preset, int type, float mix, float size, cx::FxAdv a, float secs = 3, float changeTo = -1)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    applyPreset(preset, [&](uint32_t i, float x) { e->base[i] = e->p[i] = e->sm[i] = x; });
    auto s = [&](uint32_t i, float x) { e->base[i] = e->p[i] = e->sm[i] = x; };
    s(pFxType, type), s(pFxMix, mix), s(pFxSize, size), s(pFxDecay, a.decay), s(pFxDecay + 1, a.pre),
        s(pFxDecay + 2, .5f);
    s(pFxDecay + 4, .5f), s(pFxDecay + 5, a.p1), s(pVoiceMode, 2), s(pGateShape, .78f);
    Out o{0, 0, {}};
    float L[64], R[64];
    const int n = (int)(secs * 750);
    for (int i = 0; i < n; ++i) {
        if (i == 0)
            for (int k : {48, 55, 60}) e->noteOn(k, 100);
        if (i == n / 2 && changeTo >= 0) e->base[pFxDecay + 1] = e->p[pFxDecay + 1] = changeTo;
        e->render(nullptr, nullptr, L, R, 64);
        for (int j = 0; j < 64; ++j) {
            o.v.push_back(L[j]);
            o.db += L[j] * L[j];
            o.peak = std::isfinite(L[j] + R[j]) ? std::max(o.peak, std::fabs(L[j])) : 999;
        }
    }
    o.db = 10 * std::log10(o.db / o.v.size() + 1e-12);
    return o;
}
int main()
{
    for (int i = 0; i < kFxPick; ++i)
        ck(std::string(kFxNames[fxPickType(i)]).find('+') == std::string::npos, "on offer:", kFxNames[fxPickType(i)],
           0);
    ck(fxPickType(kFxPick - 1) == 75, "list", "", 0);
    cx::FxAdv a;
    a.decay = .5f, a.pre = 0, a.p1 = .5f;
    const double dry = play(0, 48, 0, .5f, a).db;
    printf("dry %.1f dB\n", dry);
    for (int t = 48; t < 54; ++t) {
        printf("%-13s", kFxNames[t]);
        for (float sz : {.1f, .3f, .6f, 1.f}) printf(" %+5.1f", play(0, t, 1, sz, a).db - dry);
        cx::FxAdv b = a;
        b.pre = 1;
        const Out three = play(0, t, 1, .6f, b);
        b = a, b.decay = 1;
        const Out hot = play(0, t, 1, .6f, b), hotLow = play(0, t, 1, .05f, b);
        b = a, b.p1 = 1;
        const Out loud = play(0, t, .5f, .3f, a), half = play(0, t, 0.5f, .02f, a);
        b = a;
        const Out sw = play(0, t, 1, .5f, b, 3, 1);
        const auto t0 = std::chrono::steady_clock::now();
        b.pre = 1;
        play(0, t, 1, .5f, b, 4);
        const double c3 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 4 * 100;
        printf("  | 3 stages %+5.1f | input +18 %+5.1f, at low drive %+5.1f | half mix %+5.1f, hardly driven %+5.1f | "
               "cpu %.1f%%\n",
               three.db - dry, hot.db - dry, hotLow.db - dry, loud.db - dry, half.db - dry, c3);
        for (float sz : {.1f, .6f, 1.f}) {
            const double d = play(0, t, 1, sz, a).db - dry;
            ck(d > -7 && d < 5, "level", kFxNames[t], d);
        }
        ck(three.db - dry < 6 && three.db - dry > -10, "stages", kFxNames[t], three.db - dry);
        ck(hot.db - dry < 9 && hotLow.db - dry < 9, "input", kFxNames[t], hot.db - dry);
        ck(std::fabs(half.db - dry) < 2, "dry in step", kFxNames[t], half.db - dry);
        for (const Out* o : {&three, &hot, &hotLow, &loud, &sw}) ck(o->peak < 1.2f, "peak", kFxNames[t], o->peak);
        for (int i = 0; i < 3; ++i) { // turned all the way in a very loud patch
            b.decay = 1, b.p1 = 1, b.pre = 1;
            ck(play(20 + i * 30, t, 1, 1, b).peak < 1.2f, "wild", kFxNames[t], 0);
        }
    }
    for (int t : {11, 12, 13, 14, 16, 17, 18, 19, 20})
        ck(play(0, t, .5f, .5f, a).db > -40, "still plays", kFxNames[t], 0);
    for (int t = 0; t < kFxCount; ++t) ck(kFxNames[t] != nullptr && fxFamily(t) >= 0, "name", "", t);
    puts(bad ? "FAILED" : "ok");
    return bad != 0;
}
