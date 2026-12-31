// The three places of the drive: "after filter" alone is the default, each place sounds, none clicks when it is
// switched, and nothing is left ringing or hissing when no key is held.
#include "engine/Engine.h"
#include <cstdio>
#include <memory>
#include <vector>
using std::vector;
static vector<float> play(int places, int type, float amt, bool chord, int flip = -1, bool tail = false)
{
    std::unique_ptr<cx::Engine> E(new cx::Engine);
    cx::Engine& e = *E;
    e.setSampleRate(48000);
    const auto set = [&](uint32_t i, float v) { e.base[i] = e.p[i] = e.sm[i] = v; };
    for (uint32_t i = 0; i < kParamCount; ++i) set(i, P(i).def);
    set(pVAnalog, 0), set(pVDrive, amt), set(pVDriveType, (float)type), set(pGateShape, 0.75f), set(pCTimbre, 0.3f);
    set(pCtrlLevel, 0.6f);
    if (chord) set(pVoiceMode, kVmPoly);
    for (int k = 0; k < 3; ++k)
        set(pDriveBefore + k, places >> k & 1 ? 1.f : 0.f), e.driveAt[k] = (float)(places >> k & 1);
    for (int n : {48, 55, 60})
        if (n == 48 || chord) e.noteOn(n, 100);
    vector<float> o;
    float L[64], R[64];
    for (int b = 0; b < (tail ? 6000 : 900); ++b) {
        if (tail && b == 300)
            for (int n : {48, 55, 60}) e.noteOff(n);
        if (flip >= 0 && b >= 300 && b % 60 == 0)
            e.p[pDriveBefore + flip] = e.base[pDriveBefore + flip] = (float)(b / 60 & 1);
        e.render(nullptr, nullptr, L, R, 64);
        o.insert(o.end(), L, L + 64);
    }
    return o;
}
static double rms(const vector<float>& a, size_t from, size_t to)
{
    double s = 0;
    for (size_t i = from; i < to; ++i) s += a[i] * a[i];
    return std::sqrt(s / (double)(to - from));
}
static double jump(const vector<float>& a) // the sharpest corner, which is what a click is
{
    double m = 0;
    for (size_t i = 9600; i + 2 < a.size(); ++i) m = std::max(m, (double)std::fabs(a[i] - 2 * a[i + 1] + a[i + 2]));
    return m;
}
int main()
{
    int bad = 0;
    for (int type = 0; type < 6; ++type) {
        const auto off = play(0, type, 0.6f, false);
        for (int chord = 0; chord < 2; ++chord) {
            printf("type %d %s level:", type, chord ? "chord" : "note ");
            const double none = rms(play(0, type, 0.6f, chord), 9600, 57600);
            for (int p = 1; p < 8; ++p) {
                const auto a = play(p, type, 0.6f, chord);
                const double r = rms(a, 9600, 57600), db = 20 * std::log10(r / none);
                for (float x : a)
                    if (!(std::fabs(x) <= 1.01f)) {
                        ++bad;
                        printf(" broken");
                        break;
                    }
                printf(" %+.1f", db);
                if (std::fabs(db) > 12) ++bad, printf("!");
            }
            printf("\n");
        }
        for (int k = 0; k < 3; ++k) {
            double d = 0;
            const auto a = play(1 << k, type, 0.6f, false);
            for (size_t i = 9600; i < a.size(); ++i) d += std::pow(a[i] - off[i], 2);
            d = std::sqrt(d / (double)a.size()) / rms(off, 9600, off.size());
            const double still = std::max(jump(off), jump(a)), sw = jump(play(0, type, 0.6f, false, k));
            const auto t = play(1 << k, type, 1.0f, true, -1, true);
            const double left = rms(t, t.size() - 48000, t.size());
            printf("  place %d: change %.2f, corner %.3f switching %.3f, left when silent %.1e\n", k, d, still, sw,
                   left);
            if (d < 0.05 || (type != 5 && sw > 1.6 * still + 0.02) || left > 1e-4) ++bad, printf("  ^ BAD\n");
        }
    }
    printf("%d bad\n", bad);
    return bad != 0;
}
