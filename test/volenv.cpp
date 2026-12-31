// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// another envelope than the first on the volume: its attack, sustain and release are heard, and the voice ends
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
struct R {
    std::unique_ptr<cx::Engine> e{new cx::Engine};
    void set(uint32_t p, float v) { e->base[p] = e->target[p] = e->p[p] = e->sm[p] = v; }
    R(int env, bool free)
    {
        e->setSampleRate(48000);
        set(pVAnalog, 0), set(pVDrive, 0), set(pLpgMode, 2), set(pVactrol, 0), set(pCtrlLevel, 0.9f);
        set(pGateShape, 0), set(pEnvWidth, 0.3f); // the first is a short click
        set(pVolEnv, (float)env), set(pFilterFree, free);
        const uint32_t a = env == 2 ? pEnv3A : pEnv2A;
        set(a, 0.56f), set(a + 1, 0.4f), set(a + 2, 0.6f), set(a + 3, 0.53f); // 174 ms up, 40 ms, 60%, 132 ms
        run(0.05f);
        e->noteOn(48, 127);
    }
    float run(float s) // the level at the end of it
    {
        float l[64], r[64], p = 0;
        const int n = (int)(s * 750);
        for (int b = 0; b < n; ++b) {
            e->render(nullptr, nullptr, l, r, 64);
            if (b >= n - 20)
                for (float x : l) p += x * x;
        }
        return std::sqrt(p / 1280);
    }
};
int main()
{
    int bad = 0;
    const auto check = [&](bool ok, const char* what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what), bad += !ok;
    };
    for (int env : {1, 2})
        for (bool free : {false, true}) {
            R r(env, free);
            std::printf("env %d on the volume, cutoff %s\n", env + 1, free ? "free" : "by env 1");
            const float early = r.run(0.04f), top = r.run(0.15f), held = r.run(1), still = r.run(1);
            check(early < 0.6f * top, "it rises slowly");
            check(held < 0.85f * top && held > 0.2f * top && std::fabs(still - held) < 0.05f * held,
                  "and holds while the key is down");
            r.e->noteOff(48);
            const float off = r.run(0.03f), gone = r.run(1.5f);
            check(off > 0.15f * held && gone < 1e-4f && !r.e->voices[0].busy(), "goes on a little after it, and ends");
        }
    { // the first alone: a click
        R r(0, false);
        const float held = r.run(1);
        check(held < 1e-3f, "env 1 is still the click it was");
    }
    { // none: as long as the key
        R r(3, true);
        const float held = r.run(1), still = r.run(1);
        r.e->noteOff(48);
        const float gone = r.run(1.5f);
        check(held > 0.05f && std::fabs(still - held) < 0.05f * held && gone < 1e-4f && !r.e->voices[0].busy(),
              "with no envelope it lasts as long as the key");
    }
    std::puts(bad ? "FAIL" : "PASS all");
    return bad;
}
