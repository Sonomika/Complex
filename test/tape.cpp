// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// tape voice drive: how far the pitch wanders, how often and how deep it drops out, that it does not comb (flange),
// that voices wear independently, and that mix 0 leaves the pitch alone.  tape.cpp [out.raw] writes a chord to listen to
#include "../plugin/Dsp.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
typedef std::vector<float> V;
static const int SR = 48000;
int bad = 0;
void ck(bool ok, const char* f, double a, double b = 0)
{
    printf(ok ? "PASS " : "FAIL ");
    printf(f, a, b);
    puts("");
    bad += !ok;
}
V run(float amt, float mix, std::vector<int> notes, float secs, float timbre = 0, float noise = 0)
{
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    auto& e = *q;
    e.setSampleRate(SR);
    auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
    set(pVoiceMode, 2), set(pVAnalog, 0), set(pVSpread, 0), set(pGateShape, .62f), set(pLpgMode, 2);
    set(pVDriveType, 4), set(pVDrive, amt), set(pVDriveMix, mix), set(pCTimbre, timbre), set(pFxOn, 0);
    if (noise > 0) set(pBlend, 0), set(pBlendSrc, 2);
    for (int n : notes) e.noteOn(n, 100);
    V o((size_t)(secs * SR) / 64 * 64), R(64);
    for (size_t i = 0; i < o.size(); i += 64) e.render(nullptr, nullptr, &o[i], R.data(), 64);
    return o;
}
int main(int c, char** v)
{
    for (float amt : {.15f, .3f, .5f, .75f, 1.f}) {
        V o = run(amt, 1, {57}, 60);
        std::vector<double> cents, lev; // pitch from rising zero crossings, level per 10 ms
        double last = -1;
        for (size_t i = SR / 2; i < o.size(); ++i)
            if (o[i - 1] < 0 && o[i] >= 0) {
                const double t = i - o[i] / (o[i] - o[i - 1]);
                if (last > 0) cents.push_back(1200 * std::log2(SR / (t - last) / 220.0));
                last = t;
            }
        for (size_t i = SR / 2; i + 480 < o.size(); i += 480) {
            double s = 0;
            for (int k = 0; k < 480; ++k) s += o[i + k] * o[i + k];
            lev.push_back(10 * std::log10(s / 480 + 1e-9));
        }
        std::vector<double> s = cents, l = lev;
        std::sort(s.begin(), s.end()), std::sort(l.begin(), l.end());
        const double top = l[l.size() * 9 / 10];
        int drops = 0;
        bool in = false;
        for (double x : lev) {
            if (!in && x < top - 3.5) in = true, ++drops;
            if (in && x > top - 2) in = false;
        }
        printf("amount %.2f: pitch %+.1f .. %+.1f cents (98%%), %.0f dropouts a minute, deepest %.1f dB\n", amt,
               s[s.size() / 100], s[s.size() * 99 / 100], (double)drops, l[2] - top);
        ck(s[s.size() * 99 / 100] < 45 && s[s.size() / 100] > -50, "  stays in tune enough (%.1f)", s[s.size() * 99 / 100]);
        ck(l[2] - top > -24, "  never gone altogether (%.1f dB)", l[2] - top);
    }
    { // a comb would leave regular notches in the long-term spectrum of noise: compare neighbouring bands
        V o = run(.6f, 1, {57}, 20, 0, 1);
        double worst = 0, prev = 0;
        for (int b = 0; b < 40; ++b) {
            double p = 0;
            const double f = 300 + 100 * b;
            for (size_t s = SR; s + 4096 < o.size(); s += 4096) {
                double re = 0, im = 0;
                for (int k = 0; k < 4096; ++k) {
                    const double w = .5 - .5 * std::cos(2 * M_PI * k / 4096), a = 2 * M_PI * f * k / SR;
                    re += o[s + k] * w * std::cos(a), im += o[s + k] * w * std::sin(a);
                }
                p += re * re + im * im;
            }
            p = 10 * std::log10(p);
            if (b) worst = std::max(worst, std::fabs(p - prev));
            prev = p;
        }
        ck(worst < 3, "no flanging: neighbouring bands of noise within %.1f dB", worst);
    }
    {
        V a = run(0, 1, {57}, 4), b = run(.8f, 0, {57}, 4);
        double e = 1e9;
        for (int d = 0; d < 12; ++d) {
            double x = 0, y = 0;
            for (int i = SR; i < 3 * SR; ++i) x += std::pow(a[i] - b[i + d], 2), y += a[i] * a[i];
            e = std::min(e, x / y);
        }
        ck(e < .02, "mix 0 = the clean voice in tune (error %.4f)", e);
    }
    if (c > 1) {
        FILE* f = fopen(v[1], "wb");
        for (float amt : {0.f, .3f, .6f, 1.f}) {
            V o = run(amt, 1, {45, 52, 57, 60, 64}, 8, .35f);
            fwrite(o.data(), 4, o.size(), f);
        }
        fclose(f);
    }
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
