// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The mod osc in sync: whatever its own pitch, the sound repeats with the complex osc, with few false tones; and it is
// off unless asked for.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
static std::vector<float> play(int wave, float sync, float freq, float bend)
{
    std::unique_ptr<cx::Engine> q(new cx::Engine);
    cx::Engine& e = *q;
    e.setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
    set(pModWave, (float)wave);
    set(pModShape, bend);
    set(pModSync, sync);
    set(pModFreq, freq);
    set(pBlend, 0); // only the mod osc
    set(pVAnalog, 0);
    set(pVDrive, 0);
    set(pGateShape, 0.75f);
    set(pLpgMode, 2);
    set(pLevelOffset, 1);
    e.noteOn(57, 127); // 220 Hz
    std::vector<float> o;
    float L[64], R[64];
    for (int i = 0; i < 1500; ++i) {
        e.render(0, 0, L, R, 64);
        if (i >= 375) o.insert(o.end(), L, L + 64);
    }
    return o;
}
// how much of the sound is not a harmonic of hz, in dB
static double wrong(const std::vector<float>& x, double hz)
{
    const int n = (int)std::lround(std::floor(48000 / 48000.0 * 220) * 48000 / 220 / 4); // a whole number of cycles
    double all = 0, real = 0;
    std::vector<double> w((size_t)n);
    for (int i = 0; i < n; ++i)
        w[(size_t)i] = x[(size_t)i] * (0.5 - 0.5 * std::cos(2 * M_PI * i / n)), all += w[(size_t)i] * w[(size_t)i];
    for (int h = 0; h * hz < 24000; ++h)
        for (int side = -2; side <= 2; ++side) { // the window spreads every harmonic over its neighbours
            const double f = 2 * M_PI * (h * hz / 48000 + (double)side / n);
            if (h * hz + side * 48000.0 / n < 0) continue;
            double c = 0, s = 0;
            for (int i = 0; i < n; ++i) c += w[(size_t)i] * std::cos(f * i), s += w[(size_t)i] * std::sin(f * i);
            real += (h == 0 && side == 0 ? 1 : 2) * (c * c + s * s) / n;
        }
    return 10 * std::log10(std::max(1e-9, (all - real) / all));
}
int main()
{
    int bad = 0;
    static const char* const name[3] = {"saw", "square", "triangle"};
    for (int w = 0; w < 3; ++w)
        for (float f : {0.62f, 0.75f, 0.93f}) {
            const double free = wrong(play(w, 0, f, 0.2f), 220), locked = wrong(play(w, 1, f, 0.2f), 220);
            const bool ok = locked < -24 && free > locked + 6;
            printf("%s %-8s pitch %.2f: off the note %.0f dB when free, %.0f dB in sync\n", ok ? "ok  " : "FAIL",
                   name[w], f, free, locked);
            bad += !ok;
        }
    return bad;
}
