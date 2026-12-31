// The six destinations that came last: each source reaches them, and up and down differ.
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

#include "Dsp.h"

static std::vector<float> play(int dst, float amount, uint32_t from = 5)
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    for (uint32_t k = 0; k < kParamCount; ++k)
        if (!P(k).output) e->base[k] = P(k).def;
    const auto set = [&](uint32_t k, float v) { e->base[k] = v; };
    set(pNoise, .3f), set(pBlend, .5f), set(pCTimbre, .4f), set(pParallel, 1), set(pFoldMix, .5f), set(pVDrive, .5f);
    set(pVDriveMix, .5f), set(pKeyTrack, .5f), set(pFilterBase, .3f), set(pStOn, 1), set(pStTrig, 1);
    set(pStRate, .9f), set(pStCorrupt, dst == (int)kDstCorrupt ? .0f : 0.f), set(matParam(kSrcSteps, 2), .5f);
    for (int k = 0; k < 8; ++k) set(pStep1 + k, (k % 4) * .2f);
    if (dst >= 0) set(matParam(from, (uint32_t)dst), amount);
    std::copy(e->base, e->base + kParamCount, e->p);
    std::copy(e->base, e->base + kParamCount, e->sm);
    e->noteOn(88, 127);
    std::vector<float> x(48000), r(48000);
    e->render(nullptr, nullptr, x.data(), r.data(), 48000);
    return x;
}
static double apart(const std::vector<float>& a, const std::vector<float>& b)
{
    double d = 0;
    for (size_t k = 0; k < a.size(); ++k) d += (a[k] - b[k]) * (a[k] - b[k]);
    return std::sqrt(d / (double)a.size());
}
int main()
{
    int bad = 0;
    for (uint32_t k = 0; k < kParamCount; ++k)
        if (isMatParam(k) && matParam((uint32_t)matSrcOf(k), (uint32_t)matDstOf(k)) != k) ++bad;
    if (bad) std::puts("BAD numbers of the matrix");
    const auto plain = play(-1, 0);
    for (uint32_t d = kDstMore; d < kMatEvery; ++d) {
        const auto up = play((int)d, 1), down = play((int)d, -1);
        const double a = apart(up, plain), b = apart(up, down);
        const bool ok = a > 1e-3 && b > 1e-3;
        std::printf("%s %-12s %.4f %.4f\n", ok ? "ok " : "BAD", kMatDstNames[d], a, b);
        bad += !ok;
        for (float x : up) bad += !std::isfinite(x);
    }
    for (uint32_t d = 0; d < kMatEvery; ++d) { // the levels of the steps reach everything too
        if ((d >= 7 && d < 40 && d != 18 && d != 25) || (d >= 40 && d != kDstShape && d < kDstPan))
            continue; // (what has no part in this sound)
        const auto up = play((int)d, 1, kSrcLevels);
        const double a = apart(up, plain);
        std::printf("%s levels > %-12s %.4f\n", a > 1e-4 ? "ok " : "BAD", kMatDstNames[d], a);
        bad += !(a > 1e-4);
    }
    std::puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
