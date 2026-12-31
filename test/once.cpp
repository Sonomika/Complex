// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The cycler and the xlfo as envelopes: one shot for every key and every step, as long as their speed says, at rest in
// between; and a filter that leaves the envelope to the volume.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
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
};
int main()
{
    int bad = 0;
    const auto say = [&](bool ok, const char* what, double a, double b = 0) {
        printf("%s %s: %.3f %.3f\n", ok ? "ok  " : "FAIL", what, a, b);
        bad += !ok;
    };
    for (int lfo = 0; lfo < 2; ++lfo) { // a key: up at once, down to nothing, and it stays there
        double len[2];
        for (int fast = 0; fast < 2; ++fast) {
            Rig r;
            r.set(lfo ? pXlfoOnce : pCycOnce, 1);
            r.set(lfo ? pXlfoRate : pCycSpeed, fast ? 0.9f : 0.6f);
            r.set(lfo ? pXlfoShape : pCycShape, lfo ? 0.5f : 0.2857f);
            for (int b = 0; b < 9000; ++b) r.e.render(0, 0, r.L, r.R, 64);
            const auto now = [&] { return lfo ? r.e.mSrc[1] * 2 - 1 : r.e.cyc.uni; };
            const double rest = now();
            r.e.noteOn(48, 100);
            double top = 0, late = 0;
            len[fast] = 0;
            for (int b = 0; b < 12000; ++b) {
                r.e.render(0, 0, r.L, r.R, 64);
                top = std::max(top, (double)now());
                if (now() > 0.02) len[fast] = (b + 1) * 64 / 48000.0;
                if (b > 11000) late = std::max(late, (double)now());
            }
            say(std::fabs(rest) < 0.01 && top > 0.9 && late < 0.01, lfo ? "lfo rests, peaks" : "cycle rests, peaks", rest,
                top);
        }
        say(len[0] > 1.5 * len[1] && len[1] > 0.005, "its length, slow and fast", len[0], len[1]);
    }
    { // with the steps: a shot for each one that isn't a rest
        Rig r;
        r.set(pCycOnce, 1), r.set(pXlfoOnce, 1), r.set(pCycSpeed, 0.95f), r.set(pXlfoRate, 1), r.set(pXlfoShape, 0.5f);
        r.set(pCycShape, 0.2857f), r.set(pStOn, 1), r.set(pStTrig, 1), r.set(pStRate, 0.45f), r.set(pStLev1 + 2, 0);
        r.e.noteOn(48, 100);
        int c = 0, x = 0, s = 0, was = 0;
        float c0 = 0, x0 = 0;
        for (int b = 0; b < 48000 * 4; ++b) {
            r.e.render(0, 0, r.L, r.R, 1);
            const float cn = r.e.cyc.uni, xn = r.e.mSrc[1];
            c += cn > c0 + 0.15f, x += r.e.xlfoPhase < x0 - 0.05f;
            if (r.e.stepIdx != was) was = r.e.stepIdx, s += was != 2;
            c0 = cn, x0 = r.e.xlfoPhase;
            (void)xn;
        }
        say(std::abs(c - s) <= 1 && std::abs(x - s) <= 1 && s > 5, "shots of the cycle and the lfo", c, x);
    }
    { // the filter on its own: as bright at the end of the note as at the start; a shot of the cycle moves it alone
        double bright[2][2];
        for (int own = 0; own < 2; ++own) {
            Rig r;
            r.set(pFilterFree, own), r.set(pCShape, 1), r.set(pCShapeTgt, 2), r.set(pCtrlLevel, 0.7f);
            r.set(pGateShape, 0.05f), r.set(pEnvWidth, 0.6f), r.set(pVactrol, 0.9f);
            r.e.freeNow = (float)own;
            r.e.noteOn(48, 100);
            std::vector<float> o;
            for (int b = 0; b < 700; ++b) r.e.render(0, 0, r.L, r.R, 64), o.insert(o.end(), r.L, r.L + 64);
            for (int k = 0; k < 2; ++k) {
                double d = 0, a = 0;
                for (size_t i = k ? 14000 : 1000, n = i + 6000; i < n; ++i) d += std::pow(o[i + 1] - o[i], 2), a += o[i] * o[i];
                bright[own][k] = std::sqrt(d / a) * 48000 / 6.2832;
            }
        }
        say(bright[0][1] < 0.6 * bright[0][0], "together: it darkens as it fades", bright[0][0], bright[0][1]);
        say(bright[1][1] > 0.8 * bright[1][0], "separate: it stays as bright", bright[1][0], bright[1][1]);
        Rig r;
        r.set(pFilterFree, 1), r.set(pCtrlLevel, 0.9f), r.set(matParam(1, 6), 1), r.set(matParam(0, 6), 1);
        r.e.freeNow = 1;
        r.e.noteOn(48, 100);
        for (int b = 0; b < 700; ++b) r.e.render(0, 0, r.L, r.R, 64);
        r.e.noteOff(48);
        double left = 0;
        for (int b = 0; b < 4000; ++b) {
            r.e.render(0, 0, r.L, r.R, 64);
            if (b > 3000)
                for (float s : r.L) left = std::max(left, (double)std::fabs(s));
        }
        say(left < 1e-4, "separate: silent after the key", left);
    }
    return bad != 0;
}
