// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The motion effects: simple moves in time with the song. The first five and "pitch" follow a shape that goes round
// once per cycle; the other four cut the sound at every cycle and play the piece in another way. A pattern of eight
// cycles says which of them take part.
#pragma once

#include "Distortion.h"
#include "Filters.h"
#include "Grains.h"
#include "Math.h"

namespace cx {

enum MotionStyle {
    kMoVolume,
    kMoPan,
    kMoFilter,
    kMoNoise,
    kMoDrive,
    kMoPitch,
    kMoRepeat,
    kMoReverse,
    kMoHalf,
    kMoStop
};
static constexpr int kMotionShapes = 8;
inline int pickOf(float v, int n)
{
    return std::max(0, std::min(n - 1, (int)(v * ((float)n - 0.001f))));
}
inline int motionSync(float size)
{
    return std::min(15, (int)(size * 15.01f));
} // 4 bars .. 1/32, 1/4 in the middle
inline float motionHz(float size)
{
    return 0.1f * fpow(160.0f, size);
}
inline float motionCutoff(float v)
{
    return 40.0f * fpow(25.0f, v);
}
static constexpr int kMotionSemis[8] = {-24, -12, -7, -5, 5, 7, 12, 24};
static constexpr float kMotionSpeeds[4] = {0.25f, 0.5f, 0.6667f, 0.75f};

struct Motion {
    float sr = 48000;
    Rng rng;
    double phase = 0;
    int64_t cycle = -1;
    float m = 0.5f, steps = 0, follow = 0;
    Grains::Svf svf[2], noiseF[2];
    float sweep = 0;
    int64_t wp = 0; // written into the memory of the granular effects, which is idle meanwhile
    struct Head {   // what is being played of a piece: 0 the sound itself, else one of the four tricks
        int how = 0;
        int64_t start = 0, t = 0;
        float len = 1, speed = 1;
        double pos = 0;
    } now, before;
    float swap = 1; // from the piece before to this one
    int64_t caught = 0;

    void init(float rate) { sr = rate; }
    void clear()
    {
        phase = 0;
        cycle = -1;
        m = 0.5f;
        steps = follow = sweep = 0;
        wp = caught = 0;
        now = before = Head();
        swap = 1;
        for (int c = 0; c < 2; ++c) svf[c] = noiseF[c] = Grains::Svf();
    }
    static float shape(int k, float x, float step)
    {
        switch (k) {
        case 0: return 0.5f - 0.5f * fcos(k2Pi * x); // sine
        case 1: return x < 0.5f ? 2 * x : 2 - 2 * x; // triangle
        case 2: return 1 - x;                        // falling
        case 3: return x;                            // rising
        case 4: return x < 0.5f ? 1.0f : 0.0f;       // square
        case 5: return x < 0.22f ? 1.0f : 0.0f;      // short
        case 6: return (1 - x) * (1 - x) * (1 - x);  // pluck
        default: return step;                        // a new random level every cycle
        }
    }
    static bool plays(int64_t n, int pulses) // spread as evenly as they go over eight
    {
        const int k = (int)(((n % 8) + 8) % 8);
        return k * pulses % 8 < pulses;
    }
    // reads a piece; its ends are rounded off so nothing clicks
    float read(const Grains& g, const Head& h, int c) const
    {
        const float x = (float)h.t / h.len;
        if (h.how == 0) return at(g, c, wp);
        if (x >= 1) return 0;
        const float edge = std::min((float)h.t, h.len - (float)h.t) / (0.003f * sr);
        const float e = h.how == kMoStop ? std::min(1.0f, (1 - x) * 8) : std::min(1.0f, edge);
        return e * curve(g, c, h.pos);
    }
    static float at(const Grains& g, int c, int64_t i) { return i < 0 ? 0.0f : g.mem[c][(size_t)(i & g.mask)]; }
    static float curve(const Grains& g, int c, double pos)
    {
        const int64_t i = (int64_t)std::floor(pos);
        const float x = (float)(pos - (double)i), a = at(g, c, i - 1), b = at(g, c, i), d = at(g, c, i + 1),
                    e = at(g, c, i + 2);
        const float c1 = 0.5f * (d - a), c2 = a - 2.5f * b + 2.0f * d - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - d);
        return ((c3 * x + c2) * x + c1) * x + b;
    }
    void move(Head& h) const
    {
        if (h.how == 0) return;
        const float x = std::min(1.0f, (float)h.t / h.len);
        const double end = (double)h.start + h.len;
        switch (h.how) {
        case kMoRepeat:
            h.pos += h.speed;
            if (h.pos >= end) h.pos -= h.len;
            break;
        case kMoReverse: h.pos -= 1; break;
        case kMoHalf: h.pos += h.speed; break;
        case kMoStop: h.pos += 1 - h.speed * x; break;
        }
        ++h.t;
    }

    // song: where the song is, in beats (below zero = it is not playing); beats: of one cycle, 0 = free running
    void process(int how, float& l, float& r, float size, const FxAdv& a, double song, bool playing, double bpm,
                 bool sync, Grains& mem, Distortion& dirt)
    {
        const double beats = sync ? kSyncBeats[motionSync(size)] : 0;
        const double len = sync ? beats * 60.0 / bpm * sr : sr / motionHz(size);
        int64_t n = cycle;
        if (sync && playing) {
            const double at = song / beats;
            n = (int64_t)std::floor(at);
            phase = at - (double)n;
        } else if (cycle < 0)
            n = 0;
        else {
            phase += 1.0 / len;
            if (phase >= 1) {
                phase -= std::floor(phase);
                ++n;
            }
        }
        const bool turn = n != cycle;
        cycle = n;
        if (turn) steps = rng.uni();
        const int pulses = 1 + pickOf(a.p1, 8);
        const bool on = plays(cycle, pulses);
        const float depth = a.decay;

        if (how >= kMoRepeat) { // the pieces
            ++wp;
            mem.mem[0][(size_t)(wp & mem.mask)] = l;
            mem.mem[1][(size_t)(wp & mem.mask)] = r;
            if (turn) {
                before = now;
                swap = 0;
                now = Head();
                now.len = (float)std::min(len, (double)mem.mask * 0.45);
                now.start = wp;
                const int row = pulses; // for the repeats: how often each piece is heard
                const int64_t in = row > 1 ? ((cycle % row) + row) % row : 0;
                if (how == kMoRepeat) {
                    if (in == 0)
                        caught = wp;
                    else {
                        now.how = how;
                        now.start = caught;
                        now.speed = fexp2(std::round((a.p2 - 0.5f) * 24.0f) * (float)in / 12.0f);
                        now.speed = clampf(now.speed, 0.25f, 4.0f);
                    }
                } else if (on) {
                    now.how = how;
                    now.speed = how == kMoHalf ? kMotionSpeeds[pickOf(a.p2, 4)] : 1.0f;
                }
                now.pos = (double)now.start;
                if (wp - now.start > mem.mask - 64 || now.start <= 0) now.how = 0;
            }
            swap = std::min(1.0f, swap + 1.0f / (0.005f * sr));
            float out[2];
            for (int c = 0; c < 2; ++c) out[c] = lerpf(read(mem, before, c), read(mem, now, c), swap);
            move(now);
            if (swap < 1) move(before);
            l = lerpf(l, out[0], depth);
            r = lerpf(r, out[1], depth);
            return;
        }

        const float rest = how == kMoPan ? 0.5f : how == kMoVolume ? 0.0f : 0.0f;
        const float to = on ? shape(pickOf(a.pre, kMotionShapes), (float)phase, steps) : rest;
        m += (to - m) * (1 - fexp(-1.0f / (sr * (0.0012f + 0.06f * a.mod * a.mod))));
        switch (how) {
        case kMoVolume: {
            const float g = 1 - depth * (1 - m);
            l *= g;
            r *= g;
            break;
        }
        case kMoPan: {
            const float x = (0.5f + depth * (m - 0.5f)) * kPi * 0.5f, mid = 0.5f * (l + r), side = 0.5f * (l - r);
            l = (mid + side) * fcos(x) * 1.414f;
            r = (mid - side) * fsin(x) * 1.414f;
            break;
        }
        case kMoFilter: {
            const int kind = pickOf(a.p2, 4);
            const float hz = motionCutoff(a.tone) * fexp2(6.0f * depth * m), damp = 1.41f - 1.31f * a.low;
            for (int c = 0; c < 2; ++c) {
                float &x = c ? r : l, low, band;
                svf[c].set(std::min(hz, 19000.0f), damp, sr);
                svf[c].run(x, low, band);
                x = kind == 0   ? low
                    : kind == 1 ? band * (0.5f + 0.5f * damp) * 1.3f
                    : kind == 2 ? x - damp * band - low
                                : x - damp * band;
            }
            break;
        }
        case kMoNoise: { // as loud as the note is, so it goes away with it
            const float e = std::max(std::fabs(l), std::fabs(r));
            follow += (e - follow) * (e > follow ? 60.0f : 9.0f) / sr;
            const float hz = 250.0f * fpow(40.0f, a.p2);
            for (int c = 0; c < 2; ++c) {
                float low, band;
                noiseF[c].set(hz, 0.7f, sr);
                noiseF[c].run(rng.bi(), low, band);
                (c ? r : l) += band * follow * m * depth * 2.2f / std::sqrt(0.4f + hz / 2500.0f);
            }
            break;
        }
        case kMoDrive: {
            FxAdv plain;
            plain.decay = plain.p1 = 0.5f;
            plain.pre = 0;
            float dl, dr;
            dirt.process(pickOf(a.p2, 6), l, r, depth * m, 1, plain, dl, dr);
            break;
        }
        case kMoPitch: { // two crossing readers, as in the pitch shifter
            ++wp;
            mem.mem[0][(size_t)(wp & mem.mask)] = l;
            mem.mem[1][(size_t)(wp & mem.mask)] = r;
            const float bend = (float)kMotionSemis[pickOf(a.p2, 8)] * depth * m, win = 0.05f * sr;
            const float away = std::min(1.0f, std::fabs(bend) * 3.0f); // back at the note: the sound itself
            sweep = frac(sweep + (1.0f - fexp2(bend / 12.0f)) / win + 1.0f);
            const float s2 = frac(sweep + 0.5f), g1 = fsin(kPi * sweep), g2 = fsin(kPi * s2);
            for (int c = 0; c < 2; ++c) {
                float& x = c ? r : l;
                const float y = curve(mem, c, (double)wp - 3 - sweep * win) * g1 * g1 +
                                curve(mem, c, (double)wp - 3 - s2 * win) * g2 * g2;
                x = lerpf(x, y, away);
            }
            break;
        }
        }
    }
};

} // namespace cx
