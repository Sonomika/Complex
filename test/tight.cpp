// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// with the release at the bottom a pluck starts at once and is over at once, whichever envelope makes it
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
struct Pluck {
    float peak = 0;
    int start = 0, end = 0; // ms: when it is near its peak, and 20 dB under it
};
static Pluck pluck(int env, int mode, float length, float release)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; };
    set(pVAnalog, 0), set(pVDrive, 0), set(pLpgMode, (float)mode), set(pVactrol, release), set(pCtrlLevel, 1);
    set(pGateShape, 0), set(pEnvWidth, length), set(pVolEnv, (float)env);
    set(pEnv2A, 0), set(pEnv2A + 1, 0.325f), set(pEnv2A + 2, 0), set(pEnv2A + 3, 0);
    float l[48], r[48], level[900];
    for (int i = 0; i < 100; ++i) e->render(nullptr, nullptr, l, r, 48);
    e->noteOn(84, 127); // a cycle a millisecond
    Pluck k;
    for (float& v : level) {
        e->render(nullptr, nullptr, l, r, 48);
        v = 0;
        for (float x : l) v = std::max(v, std::fabs(x));
        k.peak = std::max(k.peak, v);
    }
    while (level[k.start] < 0.7f * k.peak) ++k.start;
    for (int i = 0; i < 900; ++i)
        if (level[i] > 0.1f * k.peak) k.end = i;
    return k;
}
int main()
{
    int bad = 0;
    for (int env : {0, 1})
        for (int mode : {1, 2})
            for (float length : {0.f, 0.3f, 0.6f}) {
                const Pluck a = pluck(env, mode, length, 0), b = pluck(env, mode, length, 0.5f);
                const bool ok = a.start <= 2 && (length > 0.5f || a.end < 25) && b.end >= a.end && a.peak < 1;
                std::printf("%s  env %d mode %d length %.1f: peak %.2f at %d ms, over at %d (soft: %d)\n",
                            ok ? "PASS" : "FAIL", env + 1, mode, length, a.peak, a.start, a.end, b.end);
                bad += !ok;
            }
    return bad;
}
