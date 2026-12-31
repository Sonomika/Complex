// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the granular effects: every one sounds, stays in bounds at any setting, dies away, holds, and is not the same as
// another
#include "../plugin/Dsp.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
static const int SR = 48000;
int bad = 0;
typedef std::vector<float> V;
double rms(const V& v, double a, double b)
{
    double s = 0;
    int n = 0;
    for (int i = a * SR; i < b * SR && i < (int)v.size(); ++i) s += v[i] * v[i], ++n;
    return 20 * std::log10(std::sqrt(s / (n + 1)) + 1e-9);
}
float peak(const V& v)
{
    float p = 0;
    for (float x : v) p = std::isfinite(x) ? std::max(p, std::fabs(x)) : 999;
    return p;
}
float click(const V& v) // the biggest jump between neighbours in the difference: a cut shows up here
{
    float p = 0;
    for (size_t i = 3; i < v.size(); ++i) p = std::max(p, std::fabs(v[i] - 3 * v[i - 1] + 3 * v[i - 2] - v[i - 3]));
    return p;
}
V play(int g, cx::FxAdv a, float size, float secs, float stop, float holdAt = 1e9f, float sync = 0)
{
    std::unique_ptr<cx::FxUnit> u(new cx::FxUnit);
    u->init(SR);
    u->adv = a;
    u->syncT = sync;
    V o;
    static const float f[4] = {220, 330, 262, 392};
    float ph = 0;
    for (int i = 0; i < secs * SR; ++i) {
        const float t = i / (float)SR, n = std::fmod(t, 0.4f);
        ph += f[(int)(t / 0.4f) & 3] / SR;
        const float x = t < stop ? 0.35f * std::sin(6.2831853f * ph) * std::min(1.f, n * 300) * std::exp(-n * 7) *
                                       std::min(1.f, (0.4f - n) * 300)
                                 : 0;
        u->adv.freeze = t >= holdAt;
        float L, R;
        u->process(x, x, L, R, 37 + g, 1, size);
        o.push_back(L);
        if (i % 7 == 0) o.back() = 0.5f * (L + R), o.back() = L;
        if (!std::isfinite(R)) o.back() = 999;
    }
    return o;
}
void ck(bool ok, const char* what, int g, int k, double v)
{
    if (!ok) printf("  FAIL %s %s/%s: %.3f\n", what, kFxNames[37 + g], grainKindName(g, k), v), ++bad;
}
int main()
{
    puts("level while playing, 1 s after, 8 s after, held 6 s; peak; worst jump; cpu %");
    for (int g = 0; g < 11; ++g)
        for (int k = 0; k < 4; ++k) {
            cx::FxAdv a;
            a.p2 = (k + .5f) / 4;
            a.pre = .4f;
            const auto t0 = std::chrono::steady_clock::now();
            const V v = play(g, a, .5f, 13, 4), h = play(g, a, .5f, 10, 4, 3.9f);
            const double cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 23 * 100;
            const double on = rms(v, 1.5, 4), off = rms(v, 12, 13), hold = rms(h, 8, 10);
            printf("%-8s %-15s %6.1f %6.1f %6.1f %6.1f  %.2f  %.3f  %.1f\n", kFxNames[37 + g], grainKindName(g, k), on,
                   rms(v, 4.5, 5.5), off, hold, peak(v), click(v), cpu);
            ck(on > -32 && on < -8, "level", g, k, on);
            ck(off < -55, "tail", g, k, off);
            if (g != 7) ck(hold > -40, "hold", g, k, hold);
            ck(peak(v) < 1.3f, "peak", g, k, peak(v));
            ck(click(v) < 0.02f, "click", g, k, click(v));
        }
    for (int g = 0; g < 11; ++g) // with many repeats and little going on it still has to die away
        for (int k = 0; k < 4; ++k) {
            cx::FxAdv a;
            a.p2 = (k + .5f) / 4, a.pre = 0, a.decay = .8f;
            const double off = rms(play(g, a, .5f, 14, 2), 13, 14);
            ck(off < -55, "long tail", g, k, off);
        }
    cx::Rng r;
    for (int g = 0; g < 11; ++g) { // anything goes
        float top = 0;
        for (int i = 0; i < 24; ++i) {
            cx::FxAdv a;
            a.decay = i < 4 ? 1 : r.uni(), a.pre = i < 4 ? 1 : r.uni(), a.tone = r.uni(), a.mod = r.uni(),
            a.low = i < 4 ? 0.5f : r.uni();
            a.p1 = r.uni(), a.p2 = i < 4 ? (i + .5f) / 4 : r.uni();
            top = std::max(top, peak(play(g, a, r.uni(), 5, 5, r.uni() * 8, i & 1 ? 2.f * SR * r.uni() : 0)));
        }
        printf("%-8s anything goes: peak %.2f\n", kFxNames[37 + g], top);
        ck(top < 4, "wild", g, 0, top);
    }
    puts(bad ? "FAILED" : "ok");
    return bad != 0;
}
