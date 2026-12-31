// The filters as an effect: what they let through, how loud they are, clean and driven, single and double.
#include <cmath>
#include <cstdio>
#include <memory>

#include "Dsp.h"

static cx::FxAdv set(float res, float drive, float wide, bool twice)
{
    cx::FxAdv a;
    a.decay = res, a.pre = drive, a.mod = wide, a.tone = twice;
    return a;
}
static double tone(int type, double hz, float size, cx::FxAdv a, float amp = .3f, double* side = nullptr)
{
    static std::unique_ptr<cx::FxUnit> u;
    if (!u) u.reset(new cx::FxUnit), u->init(48000);
    u->clear();
    u->adv = a;
    double q = 0, r = 0;
    for (int i = 0; i < 24000; ++i) {
        const float x = amp * std::sin(6.283185307 * hz * i / 48000);
        float L, R;
        u->process(x, x, L, R, type, 1, size);
        if (!std::isfinite(L + R) || std::fabs(L) > 4) return 999;
        if (i > 12000) q += L * L, r += R * R;
    }
    if (side) *side = 10 * std::log10(r / 12000 / (amp * amp / 2) + 1e-9);
    return 10 * std::log10(q / 12000 / (amp * amp / 2) + 1e-9);
}
int main()
{
    int bad = 0;
    const auto check = [&](bool ok, const char* what, const char* who) {
        if (!ok) std::printf("  BAD %s: %s\n", who, what), ++bad;
    };
    std::printf("%-11s", "Hz");
    const double at[7] = {60, 150, 350, 700, 1500, 4000, 10000};
    for (double f : at) std::printf("%7.0f", f);
    std::puts("");
    for (int t = 65; t <= 75; ++t) {
        const char* name = kFxNames[t];
        double g[2][7];
        for (int two = 0; two < 2; ++two) {
            std::printf("%-11s", two ? "  double" : name);
            for (int k = 0; k < 7; ++k)
                std::printf("%7.1f", g[two][k] = tone(t, at[k], t == 71 ? .56f : .5f, set(.25f, 0, 0, two)));
            std::puts("");
        }
        const int k = t - 65;
        using C = cx::CharacterFilter;
        const bool low =
            k == C::kGate || k == C::kLadder || k == C::kAcid || k == C::kScream || k == C::kSmooth || k == C::kSnappy;
        if (low) check(g[0][0] > -5 && g[0][0] < 5 && g[0][6] < g[0][0] - 20, "lets the bass through only", name);
        if (low) check(g[1][5] < g[0][5] - 6 && g[1][0] > g[0][0] - 6, "steeper when double", name);
        if (k == C::kThin) check(g[0][6] > -5 && g[0][6] < 5 && g[0][0] < -25, "lets the top through only", name);
        if (k == C::kBand) check(g[0][3] > g[0][0] + 12 && g[0][3] > g[0][6] + 12, "lets the middle through", name);
        if (k == C::kNotch) check(g[0][3] < g[0][0] - 10 && g[0][3] < g[0][6] - 10, "takes the middle out", name);
        const double soft = tone(t, 150, .7f, set(.25f, 0, 0, false), .05f),
                     loud = tone(t, 150, .7f, set(.25f, 0, 0, false), .8f),
                     pushed = tone(t, 150, .7f, set(.25f, 1, 0, false), .3f),
                     plain = tone(t, 150, .7f, set(.25f, 0, 0, false), .3f);
        double other;
        const double one = tone(t, 1500, t == 71 ? .6f : .5f, set(.25f, 0, 1, false), .3f, &other);
        std::printf("            loud against soft %+.1f dB   driven %+.1f dB   left %.1f right %.1f\n", loud - soft,
                    pushed - plain, one, other);
        check(std::fabs(loud - soft) < 3.5, "stays clean when loud", name);
        if (k != C::kThin && k != C::kBand && k != C::kVowel && k != C::kComb)
            check(std::fabs(pushed - plain) < 7.5, "about as loud when driven", name);
        check(std::fabs(one - other) > .5, "stereo moves the sides apart", name);
        for (float size : {0.f, .3f, 1.f})
            for (float res : {0.f, 1.f})
                for (float dr : {0.f, 1.f})
                    check(tone(t, 440, size, set(res, dr, 1, true)) < 20, "stays in hand", name);
    }
    std::puts(bad ? "FAIL" : "PASS");
    return bad != 0;
}
