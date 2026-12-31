// The levels with a length and a speed of their own, against the steps.
#include <cmath>
#include <cstdio>
#include <memory>

#include "Dsp.h"

static int bad = 0;
static void check(bool ok, const char* what)
{
    if (!ok) std::printf("BAD %s\n", what), ++bad;
}
int main()
{
    float l[60], r[60];
    const int lens[4] = {0, 3, 5, 0}, rates[4] = {4, 4, 6, 1}; // with 8 steps: the same, 3, 5 twice as fast, a third
    for (int song = 0; song < 2; ++song)
        for (int t = 0; t < 4; ++t) {
            std::unique_ptr<cx::Engine> e(new cx::Engine);
            e->setSampleRate(48000);
            const auto set = [&](uint32_t k, float v) { e->base[k] = e->p[k] = e->sm[k] = v; };
            for (uint32_t k = 0; k < kParamCount; ++k)
                if (!P(k).output) set(k, P(k).def);
            set(pStOn, 1), set(pStTrig, 1), set(pStSync, 1), set(pStRate, 10 / 15.f); // eighths at 120: 4 a second
            set(pLvLen, (float)lens[t]), set(pLvRate, (float)rates[t]);
            const int n = lens[t] ? lens[t] : 8;
            if (!song) e->noteOn(48, 100);
            int steps = 0, hits = 0, was = e->stepIdx, wasL = e->levelIdx;
            bool order = true, place = true;
            for (int b = 0; b < 800 * 6; ++b) { // six seconds
                if (song) {
                    const double beat = 16 + b * 60 / 48000. * 2;
                    e->setTransport(true, 120, beat);
                    if (b == 0) e->noteOn(48, 100);
                }
                e->render(nullptr, nullptr, l, r, 60);
                if (e->stepIdx != was) order &= e->stepIdx == (was + 1) % 8 || b < 5, was = e->stepIdx, ++steps;
                if (e->levelIdx != wasL) order &= e->levelIdx == (wasL + 1) % n || b < 5, wasL = e->levelIdx, ++hits;
                if (song && b % 97 == 50) {
                    const double at = (16 + b * 60 / 48000. * 2) * 2 * kLvRate[rates[t]];
                    if (at - std::floor(at) > .05 && at - std::floor(at) < .95)
                        place &= e->levelIdx == (int)((long long)std::floor(at) % n);
                }
            }
            const int want = (int)std::lround(24 * kLvRate[rates[t]]);
            std::printf("%s len %d speed %.2f: %d steps, %d levels (%d)\n", song ? "song" : "free", n,
                        kLvRate[rates[t]], steps, hits, want);
            check(std::abs(steps - 24) <= 1, "the steps keep their pace"),
                check(std::abs(hits - want) <= 1, "and the levels theirs");
            check(order, "one after the other"), check(place, "at their place in the song");
        }
    std::puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
