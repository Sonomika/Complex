// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// one broken number anywhere: a few samples of silence, then the synth plays again (built with -ffast-math, as the
// plugin is)
#include "../plugin/Dsp.h"
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <vector>
int main()
{
    const uint32_t nanBits = 0x7fc00000u;
    float bad[2] = {0, 1e30f};
    std::memcpy(&bad[0], &nanBits, 4); // (0 / 0 would be optimised away)
    using E = cx::Engine;
    struct Case {
        const char* name;
        std::function<void(E&, float)> poke;
    };
    const std::vector<Case> cases = {
        {"low pass gate", [](E& e, float x) { e.voices[0].lpg.lanes[0].ic1 = x; }},
        {"envelope", [](E& e, float x) { e.voices[0].env.v = x; }},
        {"glide", [](E& e, float x) { e.voices[0].curNote = x; }},
        {"dc filter", [](E& e, float x) { e.dcL.z1 = x; }},
        {"reverb",
         [](E& e, float x) {
             for (float& b : e.fx2.sky.line[3].buf) b = x;
         }},
        {"smoothed setting", [](E& e, float x) { e.sm[pCTimbre] = x; }},
        {"setting", [](E& e, float x) { e.base[pLpgRes] = e.p[pLpgRes] = x; }},
    };
    int failures = 0;
    for (const Case& c : cases)
        for (const float& value : bad) {
            auto engine = std::make_unique<E>();
            E& e = *engine;
            float l[64], r[64];
            float loudest = 0, after = 0;
            e.setSampleRate(48000);
            e.base[pFx2Mix] = e.p[pFx2Mix] = e.sm[pFx2Mix] = 0.4f;
            e.noteOn(48, 100);
            for (int i = 0; i < 200; ++i) e.render(nullptr, nullptr, l, r, 64);
            c.poke(e, value);
            for (int i = 0; i < 400; ++i) {
                e.render(nullptr, nullptr, l, r, 64);
                for (float x : l) {
                    if (E::isBroken(x))
                        loudest = 99;
                    else
                        loudest = std::max(loudest, std::fabs(x));
                }
            }
            e.noteOn(60, 100);
            for (int i = 0; i < 200; ++i) {
                e.render(nullptr, nullptr, l, r, 64);
                for (float x : l) after = E::isBroken(x) ? 99 : std::max(after, std::fabs(x));
            }
            const bool ok = loudest <= 1.0f && after > 0.05f && after <= 1.0f;
            if (!ok) ++failures;
            std::printf("%s %-17s %s: loudest %.2f, next note %.2f, resets %d\n", ok ? "ok  " : "FAIL", c.name,
                        &value == &bad[1] ? "huge" : "nan ", loudest, after, e.recoveries);
        }
    std::puts(failures ? "FAIL" : "PASS");
    return failures;
}
