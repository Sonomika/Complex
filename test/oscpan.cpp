// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// each oscillator stands where its pan says, equally loud everywhere, and nothing clicks when it leaves the middle
#include "../plugin/Dsp.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
struct Heard {
    float l = 0, r = 0, jump = 0;
    double took = 0;
};
static Heard play(float one, float two, float blend, bool sweep = false, float drive = 0)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; };
    set(pVAnalog, 0), set(pVSpread, 0), set(pVDrive, drive), set(pGateShape, 0.6f), set(pBlend, blend);
    set(pModDepth, 0), set(pCTimbre, 0), set(pSub, 0), set(pCycOnce, 1);
    set(pPanOne, sweep ? 0.5f : one), set(pPanTwo, sweep ? 0.5f : two);
    float l[64], r[64], was = 0;
    Heard k;
    e->noteOn(48, 127);
    for (int b = 0; b < 300; ++b) e->render(nullptr, nullptr, l, r, 64);
    if (sweep) e->base[pPanOne] = e->p[pPanOne] = one, e->base[pPanTwo] = e->p[pPanTwo] = two;
    const auto t = std::chrono::steady_clock::now();
    for (int b = 0; b < 1500; ++b) {
        e->render(nullptr, nullptr, l, r, 64);
        for (int i = 0; i < 64; ++i) {
            k.l += l[i] * l[i], k.r += r[i] * r[i];
            if (b | i) k.jump = std::max(k.jump, std::fabs(r[i] - was));
            was = r[i];
        }
    }
    k.took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / 2;
    k.l = std::sqrt(k.l / 96000), k.r = std::sqrt(k.r / 96000);
    return k;
}
int main()
{
    int bad = 0;
    const auto check = [&](bool ok, const char* what, const Heard& k) {
        std::printf("%s  %-34s left %.4f right %.4f  %.1f%% of a core\n", ok ? "PASS" : "FAIL", what, k.l, k.r,
                    100 * k.took);
        bad += !ok;
    };
    const Heard mid = play(0.5f, 0.5f, 1);
    check(std::fabs(mid.l - mid.r) < 1e-6f, "middle", mid);
    for (float drive : {0.f, 0.5f}) {
        const Heard a = play(0, 0.5f, 1, false, drive), b = play(1, 0.5f, 1, false, drive),
                    c = play(0, 1, 1, false, drive);
        check(a.r < 0.01f * a.l && a.l > 0.05f, "osc 1 left", a);
        check(b.l < 0.01f * b.r, "osc 1 right", b);
        check(c.r < 0.01f * c.l, "osc 2 has no say when unheard", c);
        const Heard d = play(0.5f, 0, 0, false, drive), f = play(0, 1, 0.5f, false, drive);
        check(d.r < 0.01f * d.l, "osc 2 left", d);
        check(f.l > 0.02f && f.r > 0.02f, "one on each side", f);
    }
    { // every source can move it: a key played hard stands on the other side than a soft one
        float side[2];
        for (int hard : {0, 1}) {
            std::unique_ptr<cx::Engine> e(new cx::Engine);
            e->setSampleRate(48000);
            const auto set = [&](uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; };
            set(pVAnalog, 0), set(pVSpread, 0), set(pGateShape, 0.6f), set(pVelSens, 0), set(pPanOne, 0);
            set(matParam(5, kDstPan), 2);
            float l[64], r[64], a = 0, b = 0;
            e->noteOn(48, hard ? 127 : 10);
            for (int k = 0; k < 750; ++k) {
                e->render(nullptr, nullptr, l, r, 64);
                for (int i = 0; i < 64; ++i) a += l[i] * l[i], b += r[i] * r[i];
            }
            side[hard] = b / (a + b);
        }
        const bool ok = side[0] < 0.1f && side[1] > 0.95f;
        std::printf("%s  velocity moves it: %.2f and %.2f to the right\n", ok ? "PASS" : "FAIL", side[0], side[1]);
        bad += !ok;
    }
    const Heard s = play(0.8f, 0.5f, 1, true), still = play(0.8f, 0.5f, 1);
    check(s.jump < 1.15f * std::max(still.jump, mid.jump), "no click on the way", s);
    return bad;
}
