// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Envelopes 2 and 3: the stages take as long as they say, keys and steps start them, each note has its own, they can't
// hold a sound that is over, and they do nothing until they are sent somewhere.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
struct Rig {
    std::unique_ptr<cx::Engine> q{new cx::Engine};
    cx::Engine& e = *q;
    float L[64], R[64];
    Rig()
    {
        e.setSampleRate(48000);
        for (uint32_t i = 0; i < kParamCount; ++i) set(i, P(i).def);
        set(pVAnalog, 0), set(pVDrive, 0);
    }
    void set(uint32_t i, float v) { e.base[i] = e.p[i] = e.sm[i] = v; }
    double run(double sec)
    {
        double s = 0;
        const int n = (int)(sec * 750);
        for (int b = 0; b < n; ++b) {
            e.render(0, 0, L, R, 64);
            for (float x : L) s += x * x;
        }
        return std::sqrt(s / 64 / std::max(1, n));
    }
    float env(int k, int v = 0) const { return e.voices[v].more[k].v; }
};
static float at(double sec)
{
    return (float)(std::log(sec * 1000) / std::log(10000.0));
}
int main()
{
    int bad = 0;
    const auto say = [&](bool ok, const char* what, double a, double b = 0) {
        printf("%s %s: %.3f %.3f\n", ok ? "ok  " : "FAIL", what, a, b);
        bad += !ok;
    };
    for (int k = 0; k < 2; ++k) {
        Rig r;
        const uint32_t p = k ? pEnv3A : pEnv2A;
        r.set(p, at(0.2)), r.set(p + 1, at(0.4)), r.set(p + 2, 0.5f), r.set(p + 3, at(0.3));
        r.run(0.1);
        say(r.env(k) == 0, "at rest", r.env(k));
        r.e.noteOn(48, 100);
        r.run(0.1);
        const double half = r.env(k);
        r.run(0.11);
        const double top = r.env(k);
        r.run(0.42);
        const double held = r.env(k);
        r.run(1);
        say(half > 0.4 && half < 0.8 && top > 0.93, "attack: halfway, at the end", half, top);
        say(std::fabs(held - 0.5) < 0.03 && std::fabs(r.env(k) - 0.5) < 0.01, "sustain", held, r.env(k));
        r.e.noteOff(48);
        r.run(0.3);
        const double out = r.env(k);
        r.run(1);
        say(out < 0.02 && r.env(k) == 0, "release", out, r.env(k));
    }
    { // pitch: two octaves up at full amount, then home
        Rig r;
        r.set(matParam(kSrcEnv2, 2), 1), r.set(pEnv2D, at(0.1));
        r.set(pEnvWidth, 0.8f);
        r.e.noteOn(48, 100);
        r.run(0.004);
        const double hi = r.e.leadHz;
        r.run(0.4);
        say(hi / r.e.leadHz > 3 && std::fabs(r.e.leadHz - 130.81) < 0.7, "pitch: above, then home", hi / r.e.leadHz,
            r.e.leadHz);
    }
    { // steps start them; a rest does not
        Rig r;
        r.set(pStOn, 1), r.set(pStTrig, 1), r.set(pStRate, 0.45f), r.set(pStLev1 + 2, 0), r.set(pEnv2D, at(0.03));
        r.set(pEnv2R, at(0.03));
        r.e.noteOn(48, 100);
        int hits = 0, steps = 0, was = -1;
        bool up = false;
        while (steps < 17) {
            r.e.render(0, 0, r.L, r.R, 16);
            const bool now = r.env(0) > 0.6f;
            hits += now && !up;
            up = now;
            if (r.e.stepIdx != was) was = r.e.stepIdx, ++steps;
        }
        say(hits >= 14 && hits <= 15, "16 steps, two rests: hits", hits);
    }
    { // each note its own
        Rig r;
        r.set(pVoiceMode, kVmPoly), r.set(pEnv2D, at(0.5));
        r.e.noteOn(48, 100);
        r.run(0.3);
        r.e.noteOn(55, 100);
        r.run(0.01);
        float a = 9, b = 0;
        for (int v = 0; v < 8; ++v)
            if (r.e.voices[v].held) a = std::min(a, r.env(0, v)), b = std::max(b, r.env(0, v));
        say(a < 0.2f && b > 0.8f, "old and new note", a, b);
    }
    for (int way = 0; way < 2; ++way) { // open the filter for ages: the sound still ends with its key
        Rig r;
        r.set(matParam(kSrcEnv3, 6), 1), r.set(pEnv3S, 1), r.set(pEnv3R, 1), r.set(pFilterFree, (float)way);
        r.set(pEnvWidth, 0.4f);
        r.e.noteOn(48, 100);
        const double on = r.run(0.3);
        r.e.noteOff(48);
        r.run(2);
        const double off = r.run(0.2);
        say(on > 0.01 && off < 0.0005, way ? "filter on its own: held, after" : "filter with the volume: held, after",
            on, off);
    }
    { // unused, they change nothing
        Rig a, b;
        b.set(pEnv2A, 0.7f), b.set(pEnv3S, 1);
        a.e.noteOn(48, 100), b.e.noteOn(48, 100);
        double diff = 0;
        for (int i = 0; i < 2000; ++i) {
            a.run(0.0014), b.run(0.0014);
            for (int k = 0; k < 64; ++k) diff = std::max(diff, (double)std::fabs(a.L[k] - b.L[k]));
        }
        say(diff == 0, "unused", diff);
    }
    return bad != 0;
}
