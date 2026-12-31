// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The tags of the preset browser: what kind of sound it is, what it uses, and what it sounds like. What it uses is read
// from the settings and what it sounds like is measured by playing a note, so they are true for the user's presets too.
// The kind is given by hand: TagTable.h for the factory sounds (made by test/tags.cpp), the user for their own.
#pragma once
#include "../Dsp.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>
#include <vector>

namespace tags {
enum Tag {
    kBass,
    kLead,
    kKeys,
    kPluck,
    kArp,
    kPad,
    kDrums,
    kPerc,
    kRhythm,
    kGenerative,
    kTexture,
    kFx, // the kind
    kMono,
    kPoly,
    kUnison,
    kGlide,
    kSteps,
    kLoops,
    kLfo,
    kFold,
    kFm,
    kSync,
    kSub,
    kNoise,
    kVelocity,
    kPressure, // what it uses
    kBright,
    kDark,
    kClean,
    kDirty,
    kPunchy,
    kSoft,
    kShort,
    kLong,
    kStill,
    kMoving,
    kDeep,
    kNoisy,
    kMetallic,
    kWide,
    kCount
};
static constexpr int kGroups = 3;
static constexpr int kGroupStart[kGroups + 1] = {kBass, kMono, kBright, kCount};
static const char* const kGroupNames[kGroups] = {"TYPE", "USES", "SOUND"};
static const char* const kNames[kCount] = {
    "bass",    "lead", "keys",  "pluck", "arp",      "pad",      "drums",  "perc",  "rhythm",   "generative",
    "texture", "fx",   "mono",  "poly",  "unison",   "glide",    "steps",  "loops", "lfo",      "fold",
    "fm",      "sync", "sub",   "noise", "velocity", "pressure", "bright", "dark",  "clean",    "dirty",
    "punchy",  "soft", "short", "long",  "still",    "moving",   "deep",   "noisy", "metallic", "wide"};
inline uint64_t bit(int t)
{
    return (uint64_t)1 << t;
}
inline uint64_t groupMask(int g)
{
    return (bit(kGroupStart[g + 1]) - 1) & ~(bit(kGroupStart[g]) - 1);
}

// what a sound uses, from its settings
inline uint64_t usesOf(const float* v)
{
    uint64_t t = 0;
    const auto on = [&](Tag g, bool yes) { t |= yes ? bit(g) : 0; };
    const auto from = [&](uint32_t s) { // does this source go anywhere?
        for (uint32_t d = 0; d < kMatEvery; ++d)
            if (std::fabs(v[matParam(s, d)]) > 0.01f) return true;
        return false;
    };
    const int mode = (int)std::lround(v[pVoiceMode]);
    const float both = 4 * v[pBlend] * (1 - v[pBlend]); // is there any of osc 1 and of what it is blended with?
    const bool osc2 = v[pBlendSrc] < 0.5f && v[pBlend] < 0.95f;
    on(kMono, mode == 0 || mode == 1);
    on(kPoly, mode == kVmPoly);
    on(kUnison, mode == kVmUnison);
    on(kGlide, v[pGlide] > 0.02f);
    on(kSteps, v[pStOn] > 0.5f && (from(kSrcSteps) || from(kSrcLevels)));
    on(kLoops, v[pGateCyc] > 0.5f || gateZone(v[pGateShape]) == 2);
    on(kLfo, from(1));
    on(kFold, v[pCTimbre] > 0.15f && v[pBlend] > 0.1f);
    on(kFm, (v[pModFM] > 0.5f && v[pModDepth] > 0.08f) || v[pModXFm] > 0.03f);
    on(kSync, v[pModSync] > 0.5f && osc2);
    on(kSub, v[pSub] > 0.05f);
    on(kNoise, v[pNoise] > 0.03f || (v[pBlendSrc] > 1.5f && both + (1 - v[pBlend]) > 0.05f));
    on(kVelocity, from(5)); // (for the volume nearly all of them do)
    on(kPressure, gateZone(v[pGateShape]) == 1 || from(6));
    return t;
}

// what a sound is like: a C is played for a second and let go, and listened to
struct Heard {
    float centre = 0;   // where the middle of its spectrum is, in octaves above 100 Hz
    float attack = 0;   // seconds until it is there
    float drop = 0;     // dB it falls in the 0.2 s after its loudest moment
    float tail = 0;     // seconds it goes on after the key is let go
    float whole = 0;    // seconds it is there in all
    float low = 0;      // share below 100 Hz
    float flat = 0;     // 0 = clear tones, 1 = noise
    float harmonic = 0; // share that fits one row of harmonics
    float pure = 0;     // share of its strongest partial
    float drift = 0;    // how much its colour moves, in octaves
    float wobble = 0;   // and its level, in dB
    float side = 0;     // how much differs between left and right
};
// how much of a spectrum fits one row of harmonics; what noise would give it is taken off
inline double harmonicShare(const std::vector<double>& s, double power, double hz)
{
    double best = 0;
    for (double f = 40; f < 700; f *= 1.003) {
        double in = 0;
        for (int m = 1; m * f < 10000; ++m) {
            const int k = (int)std::lround(m * f / hz);
            in += s[k - 1] + s[k] + s[k + 1];
        }
        const double cover = 3 * hz / f;
        best = std::max(best, (in / (power + 1e-12) - cover) / (1 - cover));
    }
    return best;
}
inline Heard hear(const float* v)
{
    static constexpr int kBlock = 64, kN = 8192, kHop = 1024, kLen = 48000 * 5 / 2;
    std::unique_ptr<cx::Engine> e(new cx::Engine);
    e->setSampleRate(48000);
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output) e->base[i] = e->p[i] = e->sm[i] = v[i];
    std::vector<float> L(kLen), R(kLen);
    if (gateZone(v[pGateShape]) == 1) e->press = 1; // one that is played by pressing harder
    e->noteOn(48, 100);
    for (int i = 0; i + kBlock <= kLen; i += kBlock) {
        if (i == 48000) e->noteOff(48);
        e->render(nullptr, nullptr, &L[i], &R[i], kBlock);
    }
    Heard h;
    // the level, every 5 ms
    std::vector<float> level;
    double mid = 0, side = 0;
    for (int i = 0; i + 240 <= kLen; i += 240) {
        double p = 0;
        for (int k = i; k < i + 240; ++k) {
            const double m = 0.5 * (L[k] + R[k]), d = 0.5 * (L[k] - R[k]);
            p += m * m + d * d;
            mid += m * m, side += d * d;
        }
        level.push_back((float)(10 * std::log10(p / 240 + 1e-12)));
    }
    h.side = (float)(side / (mid + side + 1e-12));
    const int n = (int)level.size();
    std::vector<float> smooth(level);
    for (int i = 2; i + 2 < n; ++i)
        smooth[i] = 0.2f * (level[i - 2] + level[i - 1] + level[i] + level[i + 1] + level[i + 2]);
    const int top = (int)(std::max_element(smooth.begin(), smooth.end()) - smooth.begin());
    const float most = smooth[top];
    int first = 0;
    while (first < n && smooth[first] < most - 4) ++first;
    h.attack = first * 0.005f;
    h.drop = most - smooth[std::min(n - 1, first + 40)];
    int last = 0, there = 0;
    for (int i = 0; i < n; ++i)
        if (smooth[i] > most - 24) last = i, ++there;
    h.whole = there * 0.005f;
    h.tail = std::max(0.0f, last * 0.005f - 1.0f);
    { // its level while the key is held, past the start
        float lo = 0, hi = -200;
        for (int i = 60; i < 200; ++i) lo = std::min(lo, smooth[i]), hi = std::max(hi, smooth[i]);
        h.wobble = hi - std::max(lo, most - 40);
    }
    // the spectrum
    std::vector<double> sum(kN / 2), now(kN / 2);
    double fits = 0, loud = 0;
    std::vector<float> centres;
    std::vector<std::complex<float>> z(kN);
    for (int at = 0; at + kN <= kLen; at += kHop) {
        double power = 0;
        for (int i = 0; i < kN; ++i) {
            const float x = 0.5f * (L[at + i] + R[at + i]);
            power += x * x;
            z[i] = x * (0.5f - 0.5f * std::cos(6.2831853f * i / kN));
        }
        if (10 * std::log10(power / kN + 1e-12) < most - 24) continue;
        for (int i = 1, j = 0; i < kN; ++i) {
            int b = kN >> 1;
            for (; j & b; b >>= 1) j ^= b;
            j ^= b;
            if (i < j) std::swap(z[i], z[j]);
        }
        for (int len = 2; len <= kN; len <<= 1) {
            const std::complex<float> w = std::polar(1.0f, -6.2831853f / len);
            for (int i = 0; i < kN; i += len) {
                std::complex<float> q = 1;
                for (int k = 0; k < len / 2; ++k, q *= w) {
                    const auto a = z[i + k], b = z[i + k + len / 2] * q;
                    z[i + k] = a + b, z[i + k + len / 2] = a - b;
                }
            }
        }
        double c = 0, all = 0, power2 = 0;
        for (int k = 2; k < kN / 2; ++k) {
            const double p = std::norm(z[k]), a = std::sqrt(p);
            sum[k] += now[k] = p;
            c += a * std::log2(k * 48000.0 / kN / 100), all += a, power2 += p;
        }
        centres.push_back((float)(c / (all + 1e-12)));
        if (centres.size() % 3 == 1) fits += power2 * harmonicShare(now, power2, 48000.0 / kN), loud += power2;
    }
    if (centres.empty()) return h;
    const double hz = 48000.0 / kN;
    double c = 0, all = 0, lows = 0, power = 0;
    for (int k = 2; k < kN / 2; ++k) {
        const double a = std::sqrt(sum[k]);
        c += a * std::log2(k * hz / 100), all += a, power += sum[k];
        if (k * hz < 100) lows += sum[k];
    }
    h.centre = (float)(c / (all + 1e-12));
    h.low = (float)(lows / (power + 1e-12));
    { // noise: between 150 Hz and 6 kHz the ear hears it as such; in bands, so a slope does not count
        double flat = 0, weight = 0;
        for (double f = 150; f < 9000; f *= 1.5) {
            const int a = (int)(f / hz), b = (int)(f * 1.5 / hz);
            double lg = 0, m = 0;
            for (int k = a; k < b; ++k) lg += std::log(sum[k] + 1e-15), m += sum[k];
            flat += m * std::exp(lg / (b - a)) / (m / (b - a) + 1e-15), weight += m;
        }
        h.flat = (float)(flat / (power + 1e-15));
    }
    h.harmonic = (float)(fits / (loud + 1e-12));
    for (int k = 4; k < kN / 2 - 3; ++k)
        h.pure =
            std::max(h.pure, (float)((sum[k - 2] + sum[k - 1] + sum[k] + sum[k + 1] + sum[k + 2]) / (power + 1e-12)));
    double mean = 0, var = 0;
    const size_t from = std::min<size_t>(3, centres.size() - 1);
    for (size_t i = from; i < centres.size(); ++i) mean += centres[i];
    mean /= (double)(centres.size() - from);
    for (size_t i = from; i < centres.size(); ++i) var += (centres[i] - mean) * (centres[i] - mean);
    h.drift = (float)std::sqrt(var / (double)(centres.size() - from));
    return h;
}
inline uint64_t soundOf(const float* v, const Heard& h)
{
    uint64_t t = 0;
    const auto on = [&](Tag g, bool yes) { t |= yes ? bit(g) : 0; };
    const float drive = v[pVDrive];
    const int kind = (int)std::lround(v[pVDriveType]);
    const bool dirty = drive > (kind == 0 || kind == 4 ? 0.45f : 0.15f) || (v[pFilterKind] == 3 && v[pLpgRes] > 0.3f),
               noise = v[pNoise] > 0.1f || (v[pBlendSrc] > 1.5f && v[pBlend] < 0.8f),
               noisy = h.flat > (noise ? 0.12f : 0.45f), brief = h.whole < 0.55f;
    on(kBright, h.centre > 3.1f);
    on(kDark, h.centre < 1.2f);
    on(kDirty, dirty);
    on(kClean, !dirty && !noisy && !noise && h.pure > 0.8f);
    on(kPunchy, h.attack < 0.02f && h.drop > 9);
    on(kSoft, h.attack > 0.06f);
    on(kShort, brief);
    on(kLong, h.tail > 0.6f);
    on(kStill, h.drift < 0.2f && h.wobble < 3 && !brief);
    on(kMoving, h.drift > 0.65f && !brief);
    on(kDeep, h.low > 0.5f);
    on(kNoisy, noisy);
    // bells and metal: partials out of line, and two oscillators, or a comb, that put them there
    on(kMetallic, !noisy && h.harmonic < 0.85f && h.low < 0.4f &&
                      (v[pModDepth] > 0.15f || v[pModXFm] > 0.1f || v[pFilterKind] == 8));
    on(kWide, h.side > 0.06f);
    return t;
}
inline uint64_t tagsOf(const float* v) // all but the kind
{
    return usesOf(v) | soundOf(v, hear(v));
}
} // namespace tags
