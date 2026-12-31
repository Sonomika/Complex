// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// circuit bent voice drive: how often it faults and which way, that it ends with the note, that voices fault on their
// own.  bent.cpp [out.raw] writes something to listen to
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
static const int SR = 48000;
int bad = 0;
void ck(bool ok, const char* f, double a = 0, double b = 0)
{
    printf(ok ? "PASS " : "FAIL ");
    printf(f, a, b);
    puts("");
    bad += !ok;
}
int main(int c, char** v)
{
    static const char* const n[6] = {"", "clock", "battery", "stuck", "bit", "sputter"};
    for (float amt : {.15f, .3f, .5f, .75f, 1.f}) {
        cx::BentCircuit b;
        b.start(3, SR);
        int count[6] = {}, last = 0;
        double in = 0, pk = 0, dc = 0;
        for (int i = 0; i < SR * 120; ++i) {
            const float s = b.tick(amt, SR), y = b.run(.3f * std::sin(i * .02f), amt, SR);
            in += b.fault != 0, pk = std::max(pk, (double)std::fabs(y)), dc += y;
            if (b.fault && (b.fault != last || b.at == 0) && !last) ++count[b.fault];
            last = b.fault;
            if (!std::isfinite(s + y)) ck(false, "not finite");
        }
        printf("amount %.2f: faulty %.0f%% of the time;", amt, 100 * in / (SR * 120));
        for (int k = 1; k < 6; ++k) printf(" %s %d", n[k], count[k] / 2);
        puts(" a minute");
        ck(pk < .5 && std::fabs(dc / (SR * 120)) < .01, "  peak %.2f from 0.30, dc %.4f", pk, dc / (SR * 120));
    }
    auto run = [&](float amt, std::vector<int> notes, float on, float off, FILE* f) {
        std::unique_ptr<cx::Engine> q(new cx::Engine);
        auto& e = *q;
        e.setSampleRate(SR);
        auto set = [&](uint32_t p, float x) { e.base[p] = e.p[p] = e.sm[p] = x; };
        set(pVoiceMode, 2), set(pGateShape, .62f), set(pCTimbre, .3f), set(pVDriveType, 5), set(pVDrive, amt), set(pEnvWidth, .3f);
        for (int k : notes) e.noteOn(k, 100);
        float L[64], R[64];
        double end = 0;
        const int N = (on + off) * 750;
        for (int i = 0; i < N; ++i) {
            if (i == (int)(on * 750))
                for (int k : notes) e.noteOff(k);
            e.render(nullptr, nullptr, L, R, 64);
            if (f) fwrite(L, 4, 64, f);
            if (i > N - 150)
                for (float x : L) end = std::max(end, (double)std::fabs(x));
        }
        return end;
    };
    double worst = 0;
    for (int k = 0; k < 12; ++k) worst = std::max(worst, run(1, {40 + k * 3}, .4f + .05f * k, 2.5f, nullptr));
    ck(worst < 1e-3, "silent after the note (%.5f)", worst);
    if (c > 1) {
        FILE* f = fopen(v[1], "wb");
        for (float a : {0.f, .25f, .5f, 1.f}) {
            run(a, {45, 57, 64}, 3.2f, .3f, f);
            for (int k : {57, 60, 64, 69, 57, 64, 72, 60}) run(a, {k}, .25f, .12f, f);
        }
        fclose(f);
    }
    puts(bad ? "FAIL" : "PASS all");
    return bad;
}
