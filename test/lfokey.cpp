// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the xlfo stands still while it is paused, and starts over with every note when asked to
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
int main()
{
    int bad = 0;
    const auto ck = [&](bool ok, const char* s) {
        printf("%s  %s\n", ok ? "PASS" : "FAIL", s);
        bad += !ok;
    };
    for (int steps = 0; steps < 2; ++steps)
        for (int sync = 0; sync < 2; ++sync) {
            std::unique_ptr<cx::Engine> q(new cx::Engine);
            cx::Engine& e = *q;
            e.setSampleRate(48000);
            const auto set = [&](uint32_t p, float v) { e.base[p] = e.p[p] = e.sm[p] = v; };
            const auto run = [&](int blocks) {
                float L[16], R[16];
                for (int i = 0; i < blocks; ++i) {
                    e.setTransport(true, 120, i * 16 / 48000.0 * 2);
                    e.render(0, 0, L, R, 16);
                }
            };
            const auto at = [&] { return steps ? e.stepIdx + e.stepPhase : e.xlfoPhase; };
            set(pXShape, (float)steps);
            set(pXlfoSync, (float)sync);
            set(pXlfoRate, 0.5f);
            run(2000);
            const float a = at();
            run(900);
            ck(std::fabs(at() - a) > 0.001f, "runs");
            set(pXlfoPause, 1);
            const float b = at();
            run(900);
            ck(at() == b, "stands still when paused");
            set(pXlfoPause, 0);
            set(pXlfoKey, 1);
            run(700);
            e.noteOn(60, 100);
            run(2);
            ck(at() < 0.02f, "starts over with a note");
        }
    return bad;
}
