// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the motion effects: each one does something, in time with the song, without clicks, and never gets out of hand
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
static const int SR = 48000;
static int bad = 0;
static void ck(bool ok, const char* w, int k, double v)
{
    if (!ok) printf("  FAIL %s %s %.3f\n", w, kFxNames[54 + k], v), ++bad;
}
typedef std::vector<float> V;
static void play(int k, cx::FxAdv a, float size, V& L, V& R, V& in, float secs = 4, bool song = true, bool sync = true,
                 float mix = 1)
{
    std::unique_ptr<cx::FxUnit> u(new cx::FxUnit);
    u->init(SR);
    u->adv = a;
    u->syncT = sync ? 1 : 0;
    u->bpm = 120;
    u->songPlays = song;
    L.clear(), R.clear(), in.clear();
    double ph = 0;
    for (int i = 0; i < secs * SR; ++i) {
        ph += (220.0 + 60 * std::sin(i / 9000.0)) / SR; // never the same twice
        const float x =
            0.25f * (std::sin(6.2831853 * ph) + 0.4f * std::sin(6.2831853 * 3 * ph)) * std::min(1.f, i / 2000.f);
        float l, r;
        u->songBeat = i / (double)SR * 2;
        u->process(x, x, l, r, 54 + k, mix, size);
        L.push_back(l), R.push_back(r), in.push_back(x);
    }
}
static double rms(const V& v, double a, double b)
{
    double s = 0;
    const int i0 = a * SR, i1 = b * SR;
    for (int i = i0; i < i1; ++i) s += v[i] * v[i];
    return std::sqrt(s / (i1 - i0) + 1e-12);
}
static float jump(const V& v)
{
    float p = 0;
    for (size_t i = 4800; i < v.size(); ++i) p = std::max(p, std::isfinite(v[i]) ? std::fabs(v[i] - v[i - 1]) : 99.f);
    return p;
}
int main()
{
    V l, r, in;
    puts("changes the sound by, level, steepest step (dry .02)");
    for (int k = 0; k < 10; ++k) {
        cx::FxAdv a;
        a.decay = fxStartValue(54 + k, 0), a.pre = fxStartValue(54 + k, 1), a.tone = fxStartValue(54 + k, 2),
        a.mod = fxStartValue(54 + k, 3);
        a.low = fxStartValue(54 + k, 4), a.p1 = fxStartValue(54 + k, 5), a.p2 = fxStartValue(54 + k, 6);
        play(k, a, .5f, l, r, in);
        double d = 0, s = 0;
        for (size_t i = 0; i < l.size(); ++i)
            d += std::fabs(l[i] - in[i]) + std::fabs(r[i] - in[i]), s += 2 * std::fabs(in[i]);
        const double lev = 10 * std::log10((rms(l, .5, 4) * rms(l, .5, 4) + rms(r, .5, 4) * rms(r, .5, 4)) / 2 /
                                           (rms(in, .5, 4) * rms(in, .5, 4)));
        printf("%-10s %.2f  %+5.1f dB  %.3f\n", kFxNames[54 + k], d / s, lev, jump(l));
        ck(d / s > .1, "does nothing", k, d / s);
        ck(lev > -8 && lev < 5, "level", k, lev);
        if (k != 3 && k != 4) ck(jump(l) < .06f, "click", k, jump(l));
        // stopped song, free rate: still moves
        play(k, a, .5f, l, r, in, 4, false, false);
        d = 0;
        for (size_t i = 0; i < l.size(); ++i) d += std::fabs(l[i] - in[i]) + std::fabs(r[i] - in[i]);
        ck(d / s > .1, "free running", k, d / s);
        // depth at zero leaves the sound alone (the filter always filters)
        a.decay = 0;
        play(k, a, .5f, l, r, in, 2);
        d = 0;
        for (size_t i = 9600; i < l.size(); ++i) d = std::max(d, (double)std::fabs(l[i] - in[i]));
        if (k != 2) ck(d < .02, "depth 0", k, d);
    }
    { // volume, square, a quarter note: loud on the first half of each beat, silent on the second
        cx::FxAdv a;
        a.decay = 1, a.pre = .55f, a.mod = 0, a.p1 = 1;
        play(0, a, .5f, l, r, in);
        printf("gate: %.3f then %.3f\n", rms(l, 1.02, 1.24), rms(l, 1.27, 1.49));
        ck(rms(l, 1.02, 1.24) > .15 && rms(l, 1.27, 1.49) < .002, "in time", 0, 0);
        a.p1 = .4f; // four of eight: every other beat
        play(0, a, .5f, l, r, in);
        ck(rms(l, 1.02, 1.24) > .15 && rms(l, 1.52, 1.74) < .002, "pattern", 0, rms(l, 1.52, 1.74));
    }
    cx::Rng g;
    for (int k = 0; k < 10; ++k)
        for (int i = 0; i < 30; ++i) {
            cx::FxAdv a;
            a.decay = g.uni(), a.pre = g.uni(), a.tone = g.uni(), a.mod = g.uni(), a.low = g.uni(), a.p1 = g.uni(),
            a.p2 = g.uni();
            play(k, a, i < 3 ? (float)i / 2 : g.uni(), l, r, in, 3, g.uni() < .5f, g.uni() < .5f, .3f + .7f * g.uni());
            float p = 0;
            for (size_t j = 0; j < l.size(); ++j)
                p = std::max(p, std::isfinite(l[j] + r[j]) ? std::max(std::fabs(l[j]), std::fabs(r[j])) : 99.f);
            ck(p < 2.5f, "wild", k, p);
        }
    puts(bad ? "FAILED" : "ok");
    return bad != 0;
}
