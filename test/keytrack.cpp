// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the key as a matrix source: nothing at middle C, more above, less below, and each voice by its own key
#include "../plugin/Dsp.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
int bad = 0;
void ck(bool ok, const char* t)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", t), bad += !ok;
}
std::vector<float> play(std::vector<int> notes, uint32_t p, float v, uint32_t q, float w, int mode)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    applyPreset(0, [&](uint32_t i, float x) { e->base[i] = e->p[i] = e->sm[i] = x; });
    auto set = [&](uint32_t i, float x) { e->base[i] = e->p[i] = e->sm[i] = x; };
    set(pVAnalog, 0), set(pVSpread, 0), set(pFxSync, 0), set(pFxSize, .3f), set(pModDepth, 0), set(pVoiceMode, mode),
        set(pGateShape, .78f), set(pCTimbre, .3f), set(p, v), set(q, w);
    std::vector<float> o;
    float L[64], R[64];
    for (int i = 0; i < 900; ++i) {
        if (i == 5)
            for (int n : notes) e->noteOn(n, 100);
        e->render(nullptr, nullptr, L, R, 64);
        o.insert(o.end(), L, L + 64);
    }
    return o;
}
double diff(const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0, s = 0;
    for (size_t i = 0; i < a.size(); ++i) d += std::fabs(a[i] - b[i]), s += std::fabs(a[i]);
    return d / s;
}
int main()
{
    std::vector<bool> seen(kParamCount);
    bool ids = true;
    for (uint32_t s = 0; s < kMatSrc; ++s)
        for (uint32_t d = 0; d < kMatAll; ++d) {
            const uint32_t i = matParam(s, d);
            ids &= i < kParamCount && !seen[i] && isMatParam(i) && matSrcOf(i) == (int)s && matDstOf(i) == (int)d;
            char t[32];
            snprintf(t, sizeof t, "mat_%u_%u", s, d);
            ids &= std::string(t) == P(i).symbol;
            seen[i] = true;
        }
    ck(ids && !isMatParam(pFxOrder) && std::string(P(pFxOrder).symbol) == "fx_order",
       "every matrix cell has one parameter of its own");
    const uint32_t k = matParam(9, 3), none = pMorph;
    auto plain = [&](int n) { return play({n}, k, 0, none, 0, 0); };
    ck(diff(plain(60), play({60}, k, .5f, none, 0, 0)) < 1e-3, "middle C is not moved");
    // timbre +.5 by three octaves: an octave up is the same as moving the slider by a third of that times its reach
    double best = 9, at = 0;
    for (float t = .3f; t < .6f; t += .01f) {
        const double d = diff(play({72}, k, .6f, none, 0, 0), play({72}, pCTimbre, t, none, 0, 0));
        if (d < best) best = d, at = t;
    }
    printf("     an octave up with 60%%: timbre .30 becomes %.2f\n", at);
    ck(at > .33 && best < .1, "higher keys: more");
    best = 9;
    for (float t = .0f; t < .4f; t += .01f) {
        const double d = diff(play({48}, k, .6f, none, 0, 0), play({48}, pCTimbre, t, none, 0, 0));
        if (d < best) best = d, at = t;
    }
    printf("     an octave down with 60%%: timbre .30 becomes %.2f\n", at);
    ck(at < .27 && best < .1, "lower keys: less");
    ck(diff(play({60, 84}, k, 0, none, 0, 2), play({60, 84}, k, .8f, none, 0, 2)) > .02, "poly: moves the high voice");
    for (uint32_t d : {9u, 15u, 25u, 29u, 30u}) {
        const auto a = play({84}, pFxMix, .5f, none, 0, 0), b = play({84}, pFxMix, .5f, matParam(9, d), .8f, 0);
        printf("     %-10s change %.3f\n", kMatDstNames[d], diff(a, b));
        ck(diff(a, b) > 1e-4, "reaches the other pages");
    }
    return bad != 0;
}
