// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// how many notes at once and how far apart in poly; which held key plays when there is one note at a time
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
struct R {
    std::unique_ptr<cx::Engine> q{new cx::Engine};
    cx::Engine& e = *q;
    void set(uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; }
    R(int mode)
    {
        e.setSampleRate(48000);
        set(pVAnalog, 0);
        set(pGlide, 0);
        set(pVoiceMode, mode);
    }
    void run(float s)
    {
        float L[16], Q[16];
        for (int i = 0; i < s * 3000; i++) e.render(0, 0, L, Q, 16);
    }
    int held()
    {
        int n = 0;
        for (auto& v : e.voices) n += v.held;
        return n;
    }
};
int main()
{
    int bad = 0;
    auto ck = [&](bool ok, const char* s) {
        printf("%s  %s\n", ok ? "PASS" : "FAIL", s);
        bad += !ok;
    };
    for (int lim : {2, 5, 8}) {
        R r(kVmPoly);
        r.set(pPolyVoices, lim);
        for (int k = 0; k < 8; k++) r.e.noteOn(48 + k * 3, 100), r.run(.02f);
        printf("limit %d: %d held\n", lim, r.held());
        ck(r.held() == lim, "poly keeps to its limit");
        for (int k = 0; k < 8; k++) r.e.noteOff(48 + k * 3);
        ck(r.held() == 0, "nothing hangs");
    }
    for (int m : {0, 1, 3})
        for (int pr = 0; pr < 3; pr++) {
            R r(m);
            r.set(pNotePrio, pr);
            r.e.noteOn(60, 100), r.run(.05f);
            r.e.noteOn(55, 100), r.run(.05f);
            const int a = r.e.voices[0].note;
            r.e.noteOn(50, 100), r.run(.05f);
            const int b = r.e.voices[0].note;
            r.e.noteOff(50), r.run(.05f);
            const int c = r.e.voices[0].note;
            r.e.noteOff(55), r.run(.05f);
            const int d = r.e.voices[0].note;
            r.e.noteOff(60);
            printf("mode %d prio %d: %d %d %d %d\n", m, pr, a, b, c, d);
            const int A = pr == 2 ? 60 : 55, B = pr == 2 ? 60 : 50, C = pr == 2 ? 60 : 55;
            ck(a == A && b == B && c == C && d == 60 && r.held() == 0, "the right key plays");
        }
    double diff[2]; // two notes on the same key in turn: poly detune puts them apart
    for (int k = 0; k < 2; k++) {
        double f[2];
        R r(kVmPoly);
        r.set(pPolyDetune, k ? 1.f : 0.f);
        for (int i = 0; i < 2; i++) {
            r.e.noteOn(60, 100);
            r.run(.1f);
            f[i] = r.e.leadHz;
            r.e.noteOff(60);
            r.run(3);
        }
        diff[k] = 1200 * std::log2(f[1] / f[0]);
    }
    printf("detune 0: %.2f cents, full: %.2f cents\n", diff[0], diff[1]);
    ck(std::fabs(diff[0]) < .5 && diff[1] > 20 && diff[1] < 50, "poly detune");
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
