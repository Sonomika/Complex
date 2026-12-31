// Steps that rewrite themselves, and the fold beside the filter.
#include <cmath>
#include <cstdio>
#include <memory>

#include "Dsp.h"

static int bad = 0;
static void check(bool ok, const char* what)
{
    if (!ok) std::printf("BAD %s\n", what), ++bad;
}
static std::unique_ptr<cx::Engine> made()
{
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    for (uint32_t k = 0; k < kParamCount; ++k)
        if (!P(k).output) e->base[k] = e->p[k] = e->sm[k] = P(k).def;
    return e;
}
static void set(cx::Engine& e, uint32_t k, float v)
{
    e.base[k] = e.p[k] = e.sm[k] = v;
}

int main()
{
    float l[60], r[60];
    int before = -1;
    for (float c : {0.f, .25f, .5f, 1.f}) {
        auto e = made();
        set(*e, pStOn, 1), set(*e, pStTrig, 1), set(*e, pStRate, .8f), set(*e, pStCorrupt, c);
        for (int k = 0; k < 8; ++k) set(*e, pStep1 + k, (k % 4) * .2f);
        e->noteOn(60, 100);
        int last = -1, steps = 0, pitches = 0, levels = 0;
        while (steps < 400) {
            float was[2] = {e->stepPitch((e->stepIdx + 1) % 8), e->stepLevel((e->stepIdx + 1) % 8)};
            e->render(0, 0, l, r, 60);
            if (e->stepIdx == last) continue;
            last = e->stepIdx, ++steps;
            if (steps > 1) pitches += e->stepPitch(last) != was[0], levels += e->stepLevel(last) != was[1];
        }
        check(c > 0 ? pitches > before : pitches == 0, "more corrupt, more change");
        check(c > .5f ? levels > 50 : levels == 0, "the rhythm only past the middle");
        before = pitches;
        set(*e, pStCorrupt, 0);
        e->render(0, 0, l, r, 60);
        for (int k = 0; k < 8; ++k) check(e->stepPitch(k) == (k % 4) * .2f, "the pattern is back");
    }
    for (float pan : {.5f, .2f}) {
        auto e = made();
        set(*e, pCTimbre, .5f), set(*e, pFilterBase, .4f), set(*e, pPanOne, pan), set(*e, pParallel, 1);
        e->noteOn(48, 100);
        const auto loud = [&](int blocks) {
            double q = 0;
            for (int b = 0; b < blocks; ++b) {
                e->render(0, 0, l, r, 60);
                for (float x : l) q += x * x;
            }
            return std::sqrt(q / blocks / 60);
        };
        for (float mix : {0.f, .5f, 1.f}) {
            set(*e, pFoldMix, mix);
            loud(20);
            const double q = loud(40);
            check(q > .05 && q < .6, "sounds at every balance");
        }
        e->noteOff(48);
        loud(4000);
        check(loud(50) < 1e-4, "silent afterwards");
    }
    std::puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
