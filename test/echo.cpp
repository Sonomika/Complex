// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the seven echoes: on time, level, die away or sing without blowing up, the cuts, the stereo modes, glide
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
static const int SR = 48000;
int bad = 0;
void ck(bool ok, const char* f, double a = 0, double b = 0, double c = 0)
{
    printf(ok ? "  PASS " : "  FAIL ");
    printf(f, a, b, c);
    puts("");
    bad += !ok;
}
typedef std::vector<float> V;
struct Out {
    V l, r;
};
struct Set {
    float fb = .5f, sat = 0, tone = .5f, mod = .3f, low = .5f, st = .5f, gl = .5f, size = .5f;
};
template <class In, class Mv> Out run(int st, Set s, float secs, In in, Mv move)
{
    std::unique_ptr<cx::FxUnit> u(new cx::FxUnit);
    u->init(SR);
    Out o;
    for (int i = 0; i < secs * SR; ++i) {
        move(s, i / (float)SR);
        u->adv.decay = s.fb, u->adv.pre = s.sat, u->adv.tone = s.tone, u->adv.mod = s.mod, u->adv.low = s.low,
        u->adv.p1 = s.st, u->adv.p2 = s.gl;
        const float x = in(i);
        float L, R;
        u->process(x, x, L, R, 30 + st, 1, s.size);
        o.l.push_back(L), o.r.push_back(R);
    }
    return o;
}
double rms(const V& v, double a, double b)
{
    double s = 0;
    int n = 0;
    for (int i = a * SR; i < b * SR && i < (int)v.size(); ++i) s += v[i] * v[i], ++n;
    return std::sqrt(s / n + 1e-20);
}
double dB(double x) { return 20 * std::log10(x + 1e-12); }
double tone(const V& v, double f, double a, double b)
{
    double re = 0, im = 0;
    int n = 0;
    for (int i = a * SR; i < b * SR; ++i, ++n) re += v[i] * std::cos(2 * M_PI * f * i / SR), im += v[i] * std::sin(2 * M_PI * f * i / SR);
    return 2 * std::hypot(re, im) / n;
}
int main()
{
    auto still = [](Set&, float) {};
    auto burst = [](int i) { return i < 4800 ? .3f * std::sin(2 * M_PI * 440 * i / SR) * std::sin(M_PI * i / 4800.) : 0.f; };
    auto sine = [](double f, double a) { return [=](int i) { return (float)(a * std::sin(2 * M_PI * f * i / SR)); }; };
    const double T = 0.06 + 1.15 * .25, dry = .3 / std::sqrt(2) / std::sqrt(2);
    for (int s = 0; s < 7; ++s) {
        printf("%s\n", kFxNames[30 + s]);
        Set n;
        n.st = 0;
        Out o = run(s, n, 6, burst, still);
        int at = 0;
        float pk = 0;
        for (int i = 0; i < SR; ++i) // centre of the first repeat
            if (std::fabs(o.l[i]) > pk) pk = std::fabs(o.l[i]), at = i;
        double e = 0, m = 0;
        for (int i = 0; i < (T + .2) * SR; ++i) e += o.l[i] * o.l[i], m += (double)i * o.l[i] * o.l[i];
        const double when = m / e / SR - .05;
        ck(std::fabs(when - T) < (s == 5 ? .08 : .012), "first repeat at %.0f ms (set %.0f)", when * 1000, T * 1000);
        // the smeared one is measured over a longer window, for the same energy
        const double w1 = s == 5 ? .3 : .1, sp = std::sqrt(w1 / .1), r1 = sp * rms(o.l, T, T + w1),
                     r2 = sp * rms(o.l, 2 * T, 2 * T + w1), r3 = sp * rms(o.l, 3 * T, 3 * T + w1);
        ck(std::fabs(dB(r1 / dry)) < 4.5, "level: repeats %+.1f, %.1f, %.1f dB against the dry sound", dB(r1 / dry), dB(r2 / dry), dB(r3 / dry));
        ck(rms(o.l, 5.5, 6) < 1e-3, "dies away (%.5f)", rms(o.l, 5.5, 6));
        Set f = n;
        f.fb = 1;
        f.st = 1;
        Out q = run(s, f, 30, burst, still);
        double top = 0, dc = 0;
        for (size_t i = 0; i < q.l.size(); ++i) top = std::max(top, (double)std::max(std::fabs(q.l[i]), std::fabs(q.r[i]))), dc += q.l[i];
        ck(top < 2 && std::isfinite(dc) && std::fabs(dc / q.l.size()) < .003, "feedback full: peak %.2f, still at %.1f dB after 30 s", top, dB(rms(q.l, 28, 30)));
        double lv[3];
        for (int k = 0; k < 3; ++k) {
            Set z = n;
            z.fb = 0, z.sat = k * .5f;
            Out w = run(s, z, 2, sine(220, .3), still);
            lv[k] = dB(rms(w.l, 1, 2));
        }
        ck(std::fabs(lv[1] - lv[0]) < 4 && std::fabs(lv[2] - lv[0]) < 5, "saturation at 50%% %+.1f dB, at 100%% %+.1f dB", lv[1] - lv[0], lv[2] - lv[0]);
        Set z = n;
        z.fb = 0;
        auto at2 = [&](float t, float l, double fr) { Set y = z; y.tone = t, y.low = l, y.mod = 0; Out w = run(s, y, 1.4, sine(fr, .05), still); return dB(tone(w.l, fr, .8, 1.3)); };
        ck(at2(0, 0, 5000) < at2(1, 0, 5000) - 8 && at2(1, 1, 100) < at2(1, 0, 100) - (s == 6 ? 4 : 10), "high cut takes %.0f dB at 5 kHz, low cut %.0f dB at 100 Hz", at2(0, 0, 5000) - at2(1, 0, 5000), at2(1, 1, 100) - at2(1, 0, 100));
        Set p = n;
        p.st = 1;
        Out b = run(s, p, 2, burst, still);
        ck(rms(b.l, T, T + .1) > 5 * rms(b.r, T, T + .1) && rms(b.r, 2 * T, 2 * T + .1) > 3 * rms(b.l, 2 * T, 2 * T + .1), "ping pong: left, then right");
        // glide: change the time while a tone plays, look at the pitch in between
        for (int g = 0; g < 2; ++g) {
            Set y = z;
            y.gl = g ? .5f : 0;
            y.mod = 0;
            y.tone = 1;
            Out w = run(s, y, 3, sine(440, .1), [](Set& v, float t) { v.size = t < 1.5f ? .5f : .6f; });
            double lo = 1e9, hi = 0, last = -1;
            for (int i = 1.2 * SR; i < 2.8 * SR; ++i)
                if (w.l[i - 1] < 0 && w.l[i] >= 0) {
                    const double tt = i - w.l[i] / (w.l[i] - w.l[i - 1]);
                    if (last > 0 && (tt < 1.5 * SR || tt > 1.56 * SR)) lo = std::min(lo, SR / (tt - last)), hi = std::max(hi, SR / (tt - last));
                    last = tt;
                }
            if (g) ck(lo < 400, "glide on: pitch dips to %.0f Hz and returns", lo);
            else ck(lo > 430 && hi < 450, "glide off: pitch stays at %.0f .. %.0f Hz", lo, hi);
        }
    }
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
