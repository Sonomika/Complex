// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the filter characters: about as loud as each other, really different, and safe at every setting and sample rate
#include "../plugin/Dsp.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
struct Out {
    double rms;
    float peak;
    bool sane;
    std::vector<float> x;
};
static Out play(int kind, float ring, float open, float sr, int note, int mode = 0, float fold = 0.2f, float shape = 1)
{
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    cx::Engine& e = *q;
    e.setSampleRate(sr);
    const auto set = [&](uint32_t p, float v) { e.base[p] = e.target[p] = e.p[p] = e.sm[p] = v; };
    set(pFilterKind, (float)kind);
    set(pLpgRes, ring);
    set(pCtrlLevel, open);
    set(pFilterBase, 0); // (Init has it open)
    set(pLpgMode, (float)mode);
    set(pCShape, shape);
    set(pCShapeTgt, 2);
    set(pCTimbre, fold);
    set(pVAnalog, 0);
    set(pVDrive, 0);
    set(pGateShape, 0.6f);
    e.noteOn(note, 110);
    Out o{0, 0, true, {}};
    float L[64], R[64];
    for (int b = 0; b < (int)(sr * 0.8f / 64); ++b) {
        e.render(0, 0, L, R, 64);
        for (float v : L) {
            o.sane &= std::isfinite(v);
            o.peak = std::max(o.peak, std::fabs(v));
            if (b > (int)(sr * 0.2f / 64)) o.x.push_back(v), o.rms += v * v;
        }
    }
    o.rms = std::sqrt(o.rms / o.x.size());
    return o;
}
int main()
{
    int bad = 0;
    std::vector<Out> at;
    for (int k = 0; k < kFilterKinds; ++k) {
        at.push_back(play(k, 0.4f, 0.65f, 48000, 45));
        const double lo = 20 * std::log10(play(k, 0.4f, 0.4f, 48000, 45).rms + 1e-9),
                     hi = 20 * std::log10(play(k, 0.9f, 0.65f, 48000, 45).rms + 1e-9);
        const double db = 20 * std::log10(at[k].rms / at[0].rms);
        double cent = 0, sum = 0; // how bright: change from sample to sample against level
        for (size_t i = 1; i < at[k].x.size(); ++i)
            cent += std::pow(at[k].x[i] - at[k].x[i - 1], 2), sum += std::pow(at[k].x[i], 2);
        const auto t0 = std::chrono::steady_clock::now();
        play(k, 0.4f, 0.65f, 48000, 45);
        const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 0.8 * 100;
        printf("%-8s %+5.1f dB  half open %6.1f  ringing %6.1f dBFS  bright %.3f  one voice %.1f%% cpu\n",
               kFilterNames[k], db, lo, hi, std::sqrt(cent / sum), ms);
        if (std::fabs(db) > 5) ++bad, puts("  FAIL level");
        float worst = 0;
        for (float sr : {44100.f, 96000.f, 192000.f})
            for (float r : {0.f, 0.5f, 1.f})
                for (float o : {0.f, 0.2f, 0.6f, 1.f})
                    for (int n : {24, 60, 100}) {
                        if (sr > 50000 && (n == 60 || r == 0.5f)) continue;
                        const Out z = play(k, r, o, sr, n, 0, 0.7f);
                        worst = std::max(worst, z.peak);
                        if (!z.sane || z.peak > 1.3f)
                            ++bad, printf("  FAIL %s sr %.0f ring %.1f open %.1f note %d peak %.2f\n", kFilterNames[k],
                                          sr, r, o, n, z.peak);
                    }
        printf("         loudest peak %.2f\n", worst);
    }
    for (int a = 0; a < kFilterKinds; ++a)
        for (int b = a + 1; b < kFilterKinds; ++b) {
            double xy = 0, xx = 0, yy = 0;
            for (size_t i = 0; i < at[a].x.size(); ++i)
                xy += at[a].x[i] * at[b].x[i], xx += at[a].x[i] * at[a].x[i], yy += at[b].x[i] * at[b].x[i];
            if (xy / std::sqrt(xx * yy) > 0.995)
                ++bad, printf("  FAIL %s and %s are the same\n", kFilterNames[a], kFilterNames[b]);
        }
    puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
