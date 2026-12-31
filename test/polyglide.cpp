// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// glide out of the box: Init slides every note, the first note slides from nowhere, and chords slide note by note
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
struct R {
    std::unique_ptr<cx::Engine> q{new cx::Engine};
    cx::Engine& e = *q;
    void set(uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; }
    R(int mode)
    {
        e.setSampleRate(48000);
        set(pVAnalog, 0), set(pVDetune, 0), set(pVoiceMode, mode), set(pGlide, .4f);
    }
    void run(float s)
    {
        float l[16], r[16];
        for (int i = 0; i < s * 3000; ++i) e.render(0, 0, l, r, 16);
    }
    double from(int note)
    {
        for (cx::Voice& v : e.voices)
            if (v.held && v.note == note) return v.curNote;
        return -1;
    }
};
int main()
{
    int bad = 0;
    static const char* names[4] = {"mono", "legato", "poly", "unison"};
    const auto check = [&](double got, double want, const char* mode, const char* what) {
        const bool ok = std::fabs(got - want) < 0.3;
        std::printf("%s  %-7s %s (starts at %.1f)\n", ok ? "PASS" : "FAIL", mode, what, got);
        bad += !ok;
    };
    for (int m = 0; m < 4; ++m) {
        R r(m);
        r.e.noteOn(48, 100);
        check(r.from(48), 48, names[m], "the first note starts on its pitch");
        r.run(1), r.e.noteOff(48), r.run(2);
        r.e.noteOn(60, 100);
        check(r.from(60), 48, names[m], "a separate note slides from the one before");
        r.run(8);
        check(r.from(60), 60, names[m], "and arrives");
    }
    R r(2);
    const int a[3] = {48, 52, 55}, b[3] = {53, 57, 60};
    for (int n : a) r.e.noteOn(n, 100);
    for (int n : a) check(r.from(n), n, "poly", "the first chord starts on its pitches");
    r.run(2);
    for (int n : a) r.e.noteOff(n);
    r.run(3);
    for (int n : b) r.e.noteOn(n, 100);
    for (int k = 0; k < 3; ++k) check(r.from(b[k]), a[k], "poly", "each note slides from its own in the last chord");
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
