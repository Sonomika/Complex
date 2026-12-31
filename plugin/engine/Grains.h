// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The granular effects: the last ten seconds of sound are always being remembered, and eleven players cut pieces out
// of that memory and put them back together. Everything they play is made of grains (one short piece of memory with a
// speed, a fade shape and a place in the stereo field), so holding the memory still freezes all of them.
#pragma once

#include "Filters.h"
#include "Math.h"
#include "Reverb.h"
#include <cstdint>
#include <vector>

namespace cx {

enum GrainStyle {
    kGrLayers,
    kGrShuffle,
    kGrGlide,
    kGrMist,
    kGrDrone,
    kGrChain,
    kGrStutter,
    kGrBreak,
    kGrArp,
    kGrTaps,
    kGrWarp
};
static constexpr int kGrainStyles = 11, kGrainShapes = 8, kGrainKinds = 4;
inline int grainShape(float v) // square, swell, pluck, soft, then the same four backwards
{
    return std::max(0, std::min(kGrainShapes - 1, (int)(v * 7.999f)));
}
inline int grainKind(float v) // every player comes in four versions
{
    return std::max(0, std::min(kGrainKinds - 1, (int)(v * 3.999f)));
}
// the filter knob: open in the middle, low pass to the left, high pass to the right
inline float grainLowPassHz(float v)
{
    return 18000.0f * fpow(0.007f, clampf((0.48f - v) / 0.48f, 0, 1));
}
inline float grainHighPassHz(float v)
{
    return 20.0f * fpow(200.0f, clampf((v - 0.52f) / 0.48f, 0, 1));
}

struct Grains {
    enum { kSquare, kSwell, kPluck, kSoft, kHann };
    struct Svf {
        float a = 0, b = 0, g = 0, k = 1, n = 1; // two states; frequency, damping
        void set(float hz, float damp, float sr)
        {
            g = ftan(kPi * std::min(hz, sr * 0.45f) / sr);
            k = damp;
            n = 1.0f / (1.0f + g * (g + k));
        }
        void run(float x, float& low, float& band)
        {
            const float v3 = x - b, v1 = n * (a + g * v3), v2 = b + g * v1;
            a = 2 * v1 - a;
            b = 2 * v2 - b;
            low = v2;
            band = v1;
        }
    };
    struct Grain {
        bool on = false;
        double pos = 0;          // where it reads, in samples since the start of the memory
        float inc = 1, bend = 1; // speed, and what the speed is multiplied by every sample
        int t = 0, n = 0;        // age and length
        float gl = 0, gr = 0, dn = 0;
        int shape = kSoft, filter = 0; // filter: 0 none, 1 low pass, 2 band pass
        Svf f[2];
    };
    struct Loop { // the same piece again and again
        bool on = false, smooth = false;
        int64_t start = 0;
        float len = 0, from = 1, to = 1, wait = 0, g = 0, mul = 1, pan = 0;
        int left = 0, filter = 0;
        float hz = 0;
    };
    struct Run { // a phrase of single hits
        int left = 0, i = 0;
        float wait = 0, gap = 0, squeeze = 1, g = 0, mul = 1;
    };
    static constexpr int kPool = 40, kLoops = 8, kHits = 8;

    float sr = 48000;
    std::vector<float> mem[2];
    int64_t mask = 0, wp = 0, filled = 0;
    Grain grain[kPool];
    Loop loop[kLoops];
    Run run;
    Rng rng;
    int64_t hit[kHits] = {}; // where the last notes began, newest first
    int hits = 0, sinceHit = 0;
    float fast = 0, slow = 0, level = 0;
    float beat = 0, untilMist = 0, untilTap = 0, roam = 0;
    int step = 0, style = -1, turn = 0;
    float write = 1, duck = 0, wob = 0, fbL = 0, fbR = 0;
    int cut = 0; // samples left of an interruption
    int64_t bar = 0;
    int rounds = 0, order[8] = {};
    float speed[8] = {};
    Svf outLo[2], outHi[2];
    float loAt = -1, hiAt = -1, resAt = -1;

    void init(float rate)
    {
        sr = rate;
        int64_t n = 1;
        while (n < (int64_t)(sr * 10.0f)) n <<= 1;
        for (auto& m : mem) m.assign((size_t)n, 0.0f);
        mask = n - 1;
        clear();
    }
    void quiet() // stop whatever is being played; grains already sounding fade out by themselves
    {
        for (Loop& l : loop) l.on = false;
        run.left = 0;
        cut = rounds = 0;
        step = turn = 0;
        beat = untilMist = untilTap = 0;
    }
    void clear() // forgetting is only a matter of remembering that nothing is remembered
    {
        quiet();
        for (Grain& g : grain) g.on = false;
        wp = filled = 0;
        hits = 0;
        sinceHit = 1 << 28;
        fast = slow = level = duck = fbL = fbR = roam = 0;
        write = 1;
        for (int c = 0; c < 2; ++c) outLo[c] = outHi[c] = Svf();
        loAt = hiAt = resAt = -1;
        style = -1;
    }

    float at(int c, int64_t i) const { return i < 0 || i > wp || wp - i > filled ? 0.0f : mem[c][(size_t)(i & mask)]; }
    float read(int c, double pos) const // four point curve: clean at any speed
    {
        const int64_t i = (int64_t)std::floor(pos);
        const float x = (float)(pos - (double)i), a = at(c, i - 1), b = at(c, i), d = at(c, i + 1), e = at(c, i + 2);
        const float c1 = 0.5f * (d - a), c2 = a - 2.5f * b + 2.0f * d - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - d);
        return ((c3 * x + c2) * x + c1) * x + b;
    }

    // plays len samples of memory from start, at a speed that may slide from one value to another
    void launch(int64_t start, float len, float from, float to, float g, float pan, int shape, bool back, bool held,
                int filter = 0, float hz = 0, float damp = 1)
    {
        if (len < 32 || g < 1e-4f) return;
        Grain* q = nullptr;
        for (Grain& x : grain)
            if (!x.on) {
                q = &x;
                break;
            }
        if (!q) return;
        const float r = to / from, mean = std::fabs(r - 1) < 1e-3f ? from : from * (r - 1) / std::log(r);
        const float n = len / mean;
        // it must never read past what has been recorded, nor something about to be recorded over
        const float need = back ? len + 4 : held ? len + 4 : std::max(4.0f, n * (std::max(from, to) - 1) + 4);
        if ((float)(wp - start) < need) start = wp - (int64_t)need;
        if (start < 0 || (double)(wp - start) + (held ? 0 : n) + 64 > (double)mask || wp - start > filled) return;
        q->on = true;
        q->t = 0;
        q->n = std::max(32, (int)n);
        q->dn = 1.0f / (float)q->n;
        q->pos = back ? (double)start + len : (double)start;
        q->inc = back ? -from : from;
        q->bend = r == 1 ? 1.0f : std::pow(r, q->dn);
        q->gl = g * fcos((pan + 1) * kPi * 0.25f) * 1.414f;
        q->gr = g * fsin((pan + 1) * kPi * 0.25f) * 1.414f;
        q->shape = shape;
        q->filter = filter;
        if (filter)
            for (Svf& f : q->f) {
                f.a = f.b = 0;
                f.set(hz, damp, sr);
            }
    }
    float contour(const Grain& q) const
    {
        const float x = (float)q.t * q.dn, edge = 0.004f * sr * q.dn; // 4 ms is enough to hide a cut
        const auto ramp = [](float v) { return v >= 1 ? 1.0f : v <= 0 ? 0.0f : v * v * (3 - 2 * v); };
        const float in = ramp(x / std::min(0.5f, edge)), out = ramp((1 - x) / std::min(0.5f, edge));
        switch (q.shape) {
        case kSquare: return in * out;
        case kSwell: return x * x * 1.5f * out;
        case kPluck: return in * (1 - x) * (1 - x) * 1.3f;
        case kSoft: return ramp(x * 3.5f) * ramp((1 - x) * 3.5f);
        default: return ramp(2 * x) * ramp(2 - 2 * x);
        }
    }
    Loop* freeLoop(int among) // a free place, or that of the quietest
    {
        Loop* q = &loop[0];
        for (int i = 0; i < among; ++i) {
            if (!loop[i].on) return &loop[i];
            if (loop[i].g < q->g) q = &loop[i];
        }
        return q;
    }
    int64_t noteAt(int i) const { return hits ? hit[std::min(i, hits - 1)] : wp; }

    // inL/inR in, wl/wr = what the players make; returns how much of the dry sound is left
    float process(int which, float inL, float inR, float T, const FxAdv& a, float& wl, float& wr)
    {
        if (which != style) {
            style = which;
            quiet();
        }
        T = clampf(T, 0.05f * sr, 2.0f * sr);
        const bool held = a.freeze && filled > (int64_t)(0.25f * sr);
        const float act = a.pre, rep = a.decay;
        const int kind = grainKind(a.p2), knob = grainShape(a.p1);
        const bool back = knob >= 4;
        const int shape = back ? 7 - knob : knob;

        // listening: how loud, and where notes begin
        const float x = std::max(std::fabs(inL), std::fabs(inR));
        fast += (x - fast) * (x > fast ? 0.02f : 60.0f / sr);
        slow += (x - slow) * (x > slow ? 25.0f / sr : 18.0f / sr);
        level = std::max(std::max(x, std::max(std::fabs(fbL), std::fabs(fbR))), level * (1 - 0.6f / sr));
        ++sinceHit;
        bool struck = false;
        const bool sustained = (held || fast > 0.004f) && (float)sinceHit > std::max(4 * T, 0.5f * sr); // no new notes
        if ((!held && fast > 1.7f * slow + 0.004f && (float)sinceHit > 0.07f * sr) || sustained) {
            for (int i = kHits - 1; i > 0; --i) hit[i] = hit[i - 1];
            hit[0] = sustained ? wp - (int64_t)std::min(T, (float)filled) : wp - (int64_t)(0.004f * sr);
            hits = std::min(kHits, hits + 1);
            sinceHit = 0;
            struck = true;
            slow = std::max(slow, fast);
        }

        // the memory: a hold fades the recording out, stops it, and fades it in again afterwards
        write = clampf(write + (held ? -1.0f : 1.0f) / (0.005f * sr), 0, 1);
        if (write > 0) {
            ++wp;
            filled = std::min(filled + 1, mask - 8);
            mem[0][(size_t)(wp & mask)] = (inL + fbL) * write;
            mem[1][(size_t)(wp & mask)] = (inR + fbR) * write;
        }
        const bool still = write <= 0;
        // held still, the players walk round the last stretch of it instead of following the sound
        const float stretch = std::min(4 * T, (float)filled * 0.45f);
        roam = still ? roam + 1 : 0;
        if (roam >= stretch) roam -= stretch;
        const int64_t head = still ? wp - (int64_t)(stretch - roam) : wp;
        const bool alive = still || level > 2e-4f;

        // the clock: four steps to one time
        bool tick = false;
        const float S = 0.25f * T;
        if ((beat -= 1) <= 0) {
            beat += S;
            if (beat < 1) beat = S;
            tick = true;
            ++step;
        }
        float feed = 0;
        const auto pick = [&](const float* s, int n) { return s[std::min(n - 1, (int)(rng.uni() * (float)n))]; };
        const auto die = [](int n) { return std::pow(0.12f, 1.0f / (float)std::max(1, n)); }; // -18 dB over n

        switch (which) {
        case kGrLayers: { // loops of what was just played, on top of each other, at different speeds
            static const float sp[4][4] = {{1, 0.5f, 1, 0.5f}, {1, 2, 1, 2}, {0.5f, 1, 2, 1}, {0.25f, 2, 0.5f, 4}};
            if (tick && alive && step % (act > 0.6f ? 2 : 4) == 0) {
                Loop& l = *freeLoop(2 + (int)(act * 5.0f));
                l = Loop();
                l.on = true;
                l.len = rng.uni() < act * 0.6f ? 0.5f * T : T;
                l.start = head - (int64_t)l.len;
                l.from = l.to = sp[kind][turn % 4];
                l.left = 1 + (int)(rep * rep * 15.0f + rep * 2);
                l.mul = die(l.left);
                l.g = 0.75f / std::sqrt(1.0f + 1.5f * act);
                l.pan = (turn & 1 ? 0.6f : -0.6f) * (0.5f + 0.5f * rng.uni());
                ++turn;
            }
            break;
        }
        case kGrShuffle: { // two times' worth, cut into eight and played in another order
            if (!tick || !alive) break;
            const int s = step % 8;
            if (s == 0) {
                if (rounds > 0)
                    --rounds;
                else {
                    bar = head - (int64_t)(2 * T);
                    rounds = (int)(rep * 4.99f);
                    for (int i = 0; i < 8; ++i) {
                        order[i] = rng.uni() < 0.25f + 0.75f * act ? (int)(rng.uni() * 7.99f) : i;
                        speed[i] = 1;
                        if (rng.uni() < 0.15f + 0.5f * act)
                            speed[i] = kind == 0   ? 0.5f
                                       : kind == 1 ? (rng.uni() < 0.5f ? 2.0f : 0.5f)
                                       : kind == 2 ? -2
                                                   : -1;
                    }
                }
            }
            const float v = speed[s], pan = (s & 1 ? 0.45f : -0.45f);
            const int64_t from = bar + (int64_t)((float)order[s] * S);
            if (v == -2) // twice in one step
                for (int i = 0; i < 2; ++i) {
                    if (i == 0)
                        launch(from, 0.5f * S, 1, 1, 0.9f, pan, shape, back, still);
                    else {
                        run = Run();
                        run.left = 1;
                        run.wait = 0.5f * S;
                        run.gap = 0.5f * S;
                        run.g = 0.8f;
                        run.i = order[s];
                    }
                }
            else if (kind == 3)
                launch(from, S, 1, 1, 1.0f, pan, shape, back, still, v == -1 ? 2 : 1, 300.0f * fexp2(5 * rng.uni()),
                       0.35f);
            else
                launch(from, S * v, v, v, 0.9f, pan, shape, back, still);
            break;
        }
        case kGrGlide: { // loops that slide from one speed to another
            static const float sp[4][2] = {{0.5f, 1}, {2, 0.5f}, {1, 2}, {0.5f, 2}};
            const float dur = T * (1.5f - 1.1f * act);
            if (alive && tick && step % 4 == 0) {
                Loop& l = *freeLoop(3);
                l = Loop();
                l.on = true;
                l.from = sp[kind][0];
                l.to = sp[kind][1];
                if (kind == 3 && turn & 1) std::swap(l.from, l.to);
                l.len = dur * (l.to - l.from) / std::log(l.to / l.from);
                l.start = head - (int64_t)l.len;
                l.left = 1 + (int)(rep * 9.0f);
                l.mul = die(l.left);
                l.g = 0.65f;
                l.pan = turn & 1 ? 0.55f : -0.55f;
                ++turn;
            }
            break;
        }
        case kGrMist: { // clouds of tiny pieces of the recent past
            static const float sp[4][6] = {{1, 1, 1, 1, 1, 1},
                                           {1, 1, 2, 1, 0.5f, 2},
                                           {1, 1.5f, 2, 1, 0.75f, 1.5f},
                                           {0.5f, 0.5f, 1, 0.25f, 0.5f, 1}};
            const float len = clampf(T * (kind == 3 ? 0.6f : 0.25f), 0.03f * sr, 0.35f * sr), dens = 3 + act * 13;
            if ((untilMist -= 1) <= 0) {
                untilMist = len / dens * (0.4f + 1.2f * rng.uni());
                if (alive) {
                    const float s = pick(sp[kind], 6);
                    const float past = std::min(T * (0.6f + 1.4f * rep), (float)filled * 0.8f) * rng.uni();
                    launch(head - (int64_t)(len * s + past), len * s, s, s, 1.15f / std::sqrt(dens), rng.bi() * 0.9f,
                           shape == kSoft ? kHann : shape, back != (rng.uni() < 0.3f * act), still);
                }
            }
            feed = 0.8f * rep;
            break;
        }
        case kGrDrone: { // very short loops that blur into held tones
            static const float sp[4][4] = {
                {1, 1, 0.997f, 1.003f}, {1, 0.5f, 0.998f, 0.5f}, {1, 1.5f, 0.5f, 0.75f}, {1, 2, 0.5f, 3}};
            if ((tick && step % 16 == 0 && alive) || (struck && (float)step > 2)) {
                const int voices = 2 + (int)(act * 2.99f);
                for (int i = 0; i < voices; ++i) {
                    Loop& l = *freeLoop(kLoops);
                    l = Loop();
                    l.on = l.smooth = true;
                    l.len = clampf(0.25f * T, 0.03f * sr, 0.22f * sr) * (1.0f + 0.13f * (float)i);
                    l.start = std::min(head, struck ? wp : head) - (int64_t)l.len;
                    l.from = l.to = sp[kind][i % 4];
                    l.wait = (struck ? l.len : 0.0f) + 8; // let the start of a new note into the loop
                    const float secs = 0.4f + 8.5f * rep * rep;
                    l.left = 1 + (int)(secs * sr / (0.5f * l.len / l.from));
                    l.mul = std::pow(0.03f, 1.0f / (float)l.left);
                    l.g = 1.3f / std::sqrt((float)voices);
                    l.pan = voices < 2 ? 0 : -0.8f + 1.6f * (float)i / (float)(voices - 1);
                    l.filter = 1;
                    l.hz = 0.07f + 0.11f * (float)i; // how fast its filter opens and closes
                }
                ++turn;
            }
            break;
        }
        case kGrChain:   // the last few notes, strummed
        case kGrStutter: // the newest note, broken up
        case kGrArp:     // the newest note, as a run of pitches
            if (struck && (which != kGrArp || run.left <= 2)) {
                run = Run();
                const float div = which == kGrChain ? 4 + 4 * act
                                  : act < 0.25f     ? 2.0f
                                  : act < 0.5f      ? 4.0f
                                  : act < 0.75f     ? 6.0f
                                                    : 8.0f;
                run.gap = which == kGrArp ? (act > 0.66f ? 0.5f * S : S) : T / div;
                run.wait = which == kGrStutter ? 0.5f * run.gap : run.gap;
                run.left = which == kGrChain ? (3 + (int)(5 * act)) * (1 + (int)(3 * rep))
                                             : 3 + (int)(rep * (which == kGrArp ? 21 : 13));
                run.g = 0.95f;
                run.mul = die(run.left);
                if (which == kGrStutter && kind == 1) run.squeeze = 0.86f;
                if (which == kGrChain && kind == 1) run.squeeze = 1.12f;
            }
            break;
        case kGrBreak: // cuts in and puts something else there for a moment
            if (tick && cut <= 0 && alive && filled > (int64_t)T && rng.uni() < 0.06f + 0.6f * rep * rep + 0.1f * rep) {
                const int steps = 1 + (int)(rng.uni() * (1.5f + 2.4f * act));
                cut = (int)((float)steps * S);
                run = Run();
                const int parts = kind == 3 ? 1 : 1 << (int)(rng.uni() * (1.5f + 2.4f * act));
                run.gap = kind == 3 ? (float)cut : S / (float)std::max(1, parts);
                run.left = std::max(1, (int)((float)cut / run.gap + 0.5f));
                run.g = 1;
                bar = head;
                turn = (int)(rng.uni() * 4);
            }
            break;
        case kGrTaps:
        case kGrWarp: { // a row of echoes, each made of overlapping grains
            static const float at4[4][8] = {{0.5f, 1, 1.5f, 2, 2.5f, 3, 3.5f, 4},
                                            {0.75f, 1, 1.75f, 2, 2.75f, 3, 3.75f, 4},
                                            {0.25f, 0.5f, 1, 1.25f, 1.5f, 2, 2.25f, 3},
                                            {1, 1.75f, 2.375f, 2.8125f, 3.125f, 3.375f, 3.5f, 3.5625f}};
            const float len = clampf(which == kGrWarp ? 0.5f * T : 0.25f * T, 0.02f * sr, 0.08f * sr);
            const float many = 2 + act * 6;
            float sum = 0;
            const bool now = (untilTap -= 1) <= 0;
            if (now) untilTap += 0.5f * len;
            for (int i = 0; i < 8; ++i) {
                const float in = clampf(many - (float)i, 0, 1);
                if (in <= 0) break;
                const float fall = shape == kSquare  ? 0.8f
                                   : shape == kSwell ? 0.25f + 0.75f * (float)(i + 1) / many
                                   : shape == kPluck ? std::pow(0.62f, (float)i)
                                                     : std::pow(0.84f, (float)i);
                sum += in * fall;
                if (!now || !alive) continue;
                const float d = T * at4[which == kGrWarp ? 0 : kind][i], pan = i & 1 ? 0.65f : -0.65f;
                float s = 1, hz = 0;
                int filter = 0;
                if (which == kGrWarp) {
                    if (kind == 0) filter = 1, hz = 9000.0f * std::pow(0.62f, (float)i);
                    if (kind == 1) filter = 2, hz = 260.0f * std::pow(1.62f, (float)i);
                    if (kind == 2) s = i % 3 == 0 ? 1.0f : i % 3 == 1 ? 1.5f : 2.0f;
                    if (kind == 3) s = i % 3 == 0 ? 1.0f : i % 3 == 1 ? 0.75f : 0.5f;
                }
                launch(head - (int64_t)d - (back ? (int64_t)len : 0), len * s, s, s,
                       0.72f * in * fall * (filter == 2 ? 1.7f : 1.0f), pan, kHann, back, still, filter, hz,
                       filter == 2 ? 0.25f : 0.9f);
            }
            feed = 0.95f * rep / std::max(1.0f, sum * 0.72f);
            if (which == kGrWarp && kind == 1) feed /= 1.6f * 1.7f; // the resonant ones ring louder: or it never ends
            break;
        }
        }

        // loops: each goes round when its piece has ended
        for (Loop& l : loop)
            if (l.on && (l.wait -= 1) <= 0) {
                const float mean = l.from == l.to ? l.from : (l.to - l.from) / std::log(l.to / l.from),
                            n = l.len / mean;
                if (l.left-- <= 0) {
                    l.on = false;
                    continue;
                }
                float hz = 0;
                if (l.filter) {
                    const float turnIt = fsin(k2Pi * frac(l.hz * (float)(step % 4096) * S / sr + l.pan));
                    hz = 1500.0f * fexp2(2.0f * (1 - act) + act * 2.6f * turnIt);
                }
                launch(l.start, l.len, l.from, l.to, l.g, l.pan, l.smooth ? (int)kHann : shape, back, still, l.filter,
                       hz, l.filter ? 1.2f - 0.8f * act : 1.0f);
                l.g *= still && l.smooth ? 1.0f : l.mul; // a held drone does not die
                if (still && l.smooth) ++l.left;
                l.wait += std::max(16.0f, l.smooth ? 0.5f * n : n);
            }

        // single hits
        if (run.left > 0 && (run.wait -= 1) <= 0) {
            const float gap = run.gap;
            const float pan = (run.i & 1 ? 0.5f : -0.5f);
            switch (which) {
            case kGrShuffle:
                launch(bar + (int64_t)((float)run.i * S), 0.5f * S, 1, 1, run.g, 0.45f, shape, back, still);
                break;
            case kGrChain: {
                const int n = 3 + (int)(5 * act), k = run.i % n;
                const float s = kind == 2 ? (k & 1 ? 1.5f : 1.0f) : kind == 3 ? (k & 1 ? 2.0f : 0.5f) : 1.0f;
                launch(noteAt(kind == 1 ? n - 1 - k : k), std::min(2.2f * gap, 0.6f * sr) * s, s, s, run.g * 0.8f, pan,
                       shape, back, still);
                break;
            }
            case kGrStutter: {
                float s = 1;
                if (kind == 2) s = fexp2((float)(run.i % 5) / 4.0f * (run.i / 5 & 1 ? -1.0f : 1.0f));
                if (kind == 3) {
                    static const float r[5] = {0.5f, 1, 2, 4, 1};
                    s = pick(r, 5);
                    const float bit = (0.02f + 0.05f * rng.uni()) * sr;
                    launch(noteAt(0) + (int64_t)(rng.uni() * 0.15f * sr), bit * s, s, s, run.g, rng.bi() * 0.8f, shape,
                           back, still);
                    run.wait += gap * (0.25f + 0.9f * rng.uni()) - gap;
                } else
                    launch(noteAt(0), gap * s, s, s, run.g, pan * 0.7f, shape, back, still);
                break;
            }
            case kGrArp: {
                static const float semi[4][4] = {{0, 12, 24, 12}, {0, 7, 12, 19}, {0, 5, 12, 17}, {0, -12, 0, 12}};
                const float s = fexp2(semi[kind][run.i % 4] / 12.0f);
                const int which4 = rng.uni() < act * 0.5f ? 1 + (int)(rng.uni() * 2.99f) : 0; // sometimes an older note
                launch(noteAt(which4), std::min(1.3f * gap, 0.7f * sr) * s, s, s, run.g * 0.85f, pan, shape, back,
                       still);
                break;
            }
            case kGrBreak: {
                static const float up[4] = {2, 0.5f, 1.5f, 4};
                const int64_t here = bar - (int64_t)gap;
                if (kind == 0) { // a burst at another pitch
                    const float s = up[(turn + (run.i & (act > 0.5f ? 3 : 0))) % 4];
                    launch(bar - (int64_t)(gap * s), gap * s, s, s, 0.95f, pan, shape, back, still);
                } else if (kind == 1) // stuck
                    launch(here, gap, 1, 1, 0.95f, 0, shape, back, still);
                else if (kind == 2) // pieces of what came before, some backwards
                    launch(bar - (int64_t)(gap + rng.uni() * std::min(3 * T, 0.7f * (float)filled)), gap, 1, 1, 0.95f,
                           pan, shape, rng.uni() < 0.5f, still);
                else // the tape stops
                    launch(bar - (int64_t)(0.4f * gap), 0.36f * gap, 1, 0.06f, 1, 0, kSquare, back, still);
                break;
            }
            }
            run.g *= run.mul;
            run.gap = std::max(0.018f * sr, run.gap * run.squeeze);
            run.wait += gap;
            ++run.i;
            --run.left;
        }

        // the speed of everything drifts together
        wob = frac(wob + (0.25f + 0.9f * a.mod) / sr);
        const float sway = 1.0f + 0.03f * a.mod * a.mod * fsin(k2Pi * wob);
        wl = wr = 0;
        for (Grain& q : grain) {
            if (!q.on) continue;
            const float e = contour(q);
            float l = read(0, q.pos), r = read(1, q.pos), low, band;
            if (q.filter) {
                q.f[0].run(l, low, band);
                l = q.filter == 1 ? low : band * q.f[0].k * 1.6f;
                q.f[1].run(r, low, band);
                r = q.filter == 1 ? low : band * q.f[1].k * 1.6f;
            }
            wl += l * e * q.gl;
            wr += r * e * q.gr;
            q.pos = std::min(q.pos + (double)(q.inc * sway), (double)wp);
            q.inc *= q.bend;
            if (++q.t >= q.n) q.on = false;
        }
        // back into the memory, gently held so it can wash for a long time but never run away
        const float fk = feed * write;
        fbL = ftanh(wl * fk);
        fbR = ftanh(wr * fk);

        // the filter
        if (std::fabs(a.tone - loAt) > 1e-3f || std::fabs(a.low - resAt) > 1e-3f) {
            loAt = a.tone;
            resAt = a.low;
            const float damp = 1.41f - 1.29f * a.low * a.low;
            for (int c = 0; c < 2; ++c) {
                outLo[c].set(grainLowPassHz(a.tone), damp, sr);
                outHi[c].set(grainHighPassHz(a.tone), damp, sr);
            }
        }
        for (int c = 0; c < 2; ++c) {
            float& w = c ? wr : wl;
            float low, band;
            if (a.tone < 0.48f) {
                outLo[c].run(w, low, band);
                w = low;
            } else if (a.tone > 0.52f) {
                outHi[c].run(w, low, band);
                w = w - outHi[c].k * band - low;
            }
        }
        if (which != kGrBreak && duck < 1e-4f) return 1;
        if (cut > 0) --cut;
        duck += ((which == kGrBreak && cut > 0 ? 1.0f : 0.0f) - duck) * (1.0f - fexp(-1.0f / (0.002f * sr)));
        if (which == kGrBreak) { // it interrupts the sound itself, so the sound is part of what it plays
            wl += inL * (1 - duck);
            wr += inR * (1 - duck);
        }
        return 1 - duck;
    }
};

} // namespace cx
