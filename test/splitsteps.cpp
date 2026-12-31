// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The steps as a source of their own: every sound that used them as a shape of the xlfo stays the same, and the two run
// side by side at their own speeds.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
using V = std::vector<float>;
static V play(const V& p, int seed, bool song)
{
    srand((unsigned)seed);
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    cx::Engine& e = *q;
    e.setSampleRate(48000);
    for (uint32_t i = 0; i < kParamCount; ++i) e.base[i] = e.p[i] = e.sm[i] = p[i];
    V o;
    float L[64], R[64];
    if (song) e.playing = true, e.bpm = 126;
    for (int i = 0; i < 1500; ++i) {
        if (i == 4) e.noteOn(48, 100);
        if (i == 500) e.noteOn(55, 90);
        if (i == 900) e.noteOff(48);
        if (i == 1200) e.noteOff(55);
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
    int bad = 0, n = 0;
    double most = 0;
    for (uint32_t k = 0; k < kPresetCount; ++k) {
        V p(kParamCount);
        for (uint32_t i = 0; i < kParamCount; ++i) p[i] = P(i).def;
        applyPreset(k, [&](uint32_t i, float x) { p[i] = x; });
        if (p[pXShape] < 0.5f) continue;
        p[pLvLen] = 0, p[pLvRate] = 4; // (the old clock has no levels of their own)
        for (int mode = 0; mode < 2; ++mode) {
            V a = p;
            a[pXlfoSync] = a[pXlfoSync] > 0.5f || mode ? 1.f : 0.f;
            V b = a;
            splitSteps(b.data());
            const double d = apart(play(a, 1, mode), play(b, 1, mode));
            most = std::max(most, d);
            if (d > 0.002) printf("FAIL %s%s: %.4f apart\n", kPresets[k].name, mode ? " with the song" : "", d), ++bad;
        }
        ++n;
    }
    printf("%d sounds with steps, at most %.5f apart\n", n, most);

    // side by side: the xlfo on the pitch, the steps on the fold; each alone, and both
    V p(kParamCount);
    for (uint32_t i = 0; i < kParamCount; ++i) p[i] = P(i).def;
    p[pStOn] = 1;
    p[pXlfoRate] = 0.9f;
    V both = p, lfo = p, steps = p;
    both[matParam(1, 2)] = lfo[matParam(1, 2)] = 0.2f;
    both[matParam(kSrcSteps, 3)] = steps[matParam(kSrcSteps, 3)] = 0.9f;
    const V o = play(p, 1, false), x = play(both, 1, false);
    const double l = apart(o, play(lfo, 1, false)), s = apart(o, play(steps, 1, false)),
                 bl = apart(x, play(lfo, 1, false)), bs = apart(x, play(steps, 1, false));
    const bool ok = l > 0.05 && s > 0.05 && bl > 0.05 && bs > 0.05;
    printf("%s xlfo alone %.2f, steps alone %.2f, both against each %.2f %.2f\n", ok ? "ok  " : "FAIL", l, s, bl, bs);
    bad += !ok;
    // their speed can be moved, by the xlfo for one
    V m = steps;
    m[matParam(1, kDstStepRate)] = 0.8f;
    const double sp = apart(play(steps, 1, false), play(m, 1, false));
    printf("%s step speed moved: %.2f\n", sp > 0.02 ? "ok  " : "FAIL", sp);
    bad += sp <= 0.02;
    // the wave of the xlfo: every place on the dial sounds different, none of them clicks on its own edges
    V w = p;
    w[pStOn] = 0;
    w[matParam(1, 3)] = 0.6f;
    const V tri = play(w, 1, false);
    w[pXlfoShape] = 0.5f;
    const V saw = play(w, 1, false);
    w[pXlfoShape] = 1;
    const V square = play(w, 1, false);
    const double ts = apart(tri, saw), sq = apart(saw, square);
    printf("%s xlfo triangle, saw, square: %.2f %.2f apart\n", ts > 0.05 && sq > 0.05 ? "ok  " : "FAIL", ts, sq);
    bad += !(ts > 0.05 && sq > 0.05);
    return bad;
}
