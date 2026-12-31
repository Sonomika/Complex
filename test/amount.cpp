// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the first envelope on the filter: the cutoff says where it stands, the amount how far and which way it is moved
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
struct Seen {
    float early = 0, held = 0, loud = 0, off = 0; // where the filter is just after the key, and later; the volume
};
static Seen play(float cutoff, float up, float down, float lfo = 0)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    const auto set = [&](uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; };
    set(pVAnalog, 0), set(pVDrive, 0), set(pLpgMode, 1), set(pGateAttack, 0), set(pVactrol, 0.2f);
    set(pGateShape, 0.35f), set(pEnvWidth, 0.45f); // a peak, then 55% while the key is down
    set(pFilterBase, cutoff), set(pCtrlLevel, up), set(pEnvDown, down), set(matParam(1, 6), lfo);
    float l[48], r[48];
    const auto run = [&](int ms) {
        float s = 0;
        for (int i = 0; i < ms; ++i) {
            e->render(nullptr, nullptr, l, r, 48);
            for (float x : l) s += x * x;
        }
        return std::sqrt(s / (48.f * ms));
    };
    run(100);
    e->noteOn(48, 127);
    Seen k;
    run(5);
    k.early = e->voices[0].lpg.cutNow;
    run(600);
    k.held = e->voices[0].lpg.cutNow;
    k.loud = run(200);
    e->noteOff(48);
    run(1500);
    k.off = run(50);
    return k;
}
int main()
{
    int bad = 0;
    const auto check = [&](bool ok, const char* what, const Seen& k) {
        std::printf("%s  %-46s %.3f -> %.3f, volume %.3f, after %.5f\n", ok ? "PASS" : "FAIL", what, k.early, k.held,
                    k.loud, k.off);
        bad += !ok;
    };
    for (float at : {0.1f, 0.3f, 0.6f}) {
        const Seen still = play(at, 0, 0), up = play(at, 0.4f, 0), down = play(at, 0, 0.3f);
        std::printf("cutoff %.1f\n", at);
        check(std::fabs(still.held - at) < 0.05f && still.loud > 0.001f && still.off < 1e-4f,
              "no amount: it stands there", still);
        check(up.early > at + 0.2f && up.held < up.early && up.held > at && up.off < 1e-4f,
              "up: it opens and falls back", up);
        check(down.early < at - 0.05f && down.off < 1e-4f, "down: it closes", down);
    }
    { // both sides of zero sound alike: nothing jumps when the dial leaves the bottom
        const Seen a = play(0, 0.7f, 0), b = play(0.004f, 0.7f, 0);
        check(std::fabs(a.loud / b.loud - 1) < 0.05f && std::fabs(a.held - b.held) < 0.03f, "just off the bottom", b);
    }
    return bad;
}
