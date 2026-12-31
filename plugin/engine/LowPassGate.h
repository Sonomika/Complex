// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The low pass gate: a vactrol that opens fast and closes slowly, into a filter, a volume control, or both.
#pragma once

#include "CharacterFilter.h"
#include "Math.h"

namespace cx {

struct LowPassGate {
    // what it is: 0 filter, 1 both, 2 volume; and which filter
    struct Setup {
        int mode, kind;
        bool operator==(const Setup& o) const { return mode == o.mode && (kind == o.kind || mode == 2); }
    };
    // Two of them can sound at once, each by its weight: the two sides of a morph, or the one before a switch was
    // clicked while it fades out over 30 ms. Mostly only one does.
    struct Lane {
        Setup is = {-1, 0};
        float weight = 0, ic1 = 0, ic2 = 0;
        CharacterFilter other;
    };
    static constexpr float kFade = 0.03f;
    float c = 0, cutNow = 0;
    Lane lanes[2];

    // how long it takes to follow, in seconds. vactrol: fast-ish on, slow and nonlinear off. The snappy one (snap = 1)
    // has transistors where the others have a light: next to no lag
    static float lag(bool opening, float c, float vactrol, float snap, float opens)
    {
        if (opening) return snap == 0 ? opens : opens * (1 - 0.76f * snap);
        const float v = softRelease(std::max(vactrol, kTight));
        const float slow = (0.045f + 0.35f * (1.0f - c) * (1.0f - c)) * fpow(10.0f, (v - 0.5f)),
                    quick = 0.002f + 0.05f * v * v;
        const float some = snap == 0 ? slow : slow + (quick - slow) * snap;
        if (vactrol >= kTight) return some;
        // at the very bottom there is no light left in it: the envelope is heard as it is
        const float x = vactrol / kTight, tight = 0.001f;
        return tight + (std::max(some, tight) - tight) * x;
    }
    // side: how far a morph is from setup a to setup b. own: how far the filter goes its own way, to cut, and leaves
    // the opening to the volume. keys: octaves that the filter follows the key by
    float tick(float x, float control, Setup a, Setup b, float side, float sr, float res = 0.4f, float vactrol = 0.5f,
               float octaves = 0.0f, float own = 0.0f, float cut = 0.0f, float keys = 0.0f, float opens = 0.0025f)
    {
        const auto snaps = [](Setup s) { return s.kind == CharacterFilter::kSnappy && s.mode != 2 ? 1.0f : 0.0f; };
        const float snap = snaps(a) == snaps(b) ? snaps(a) : snaps(a) + (snaps(b) - snaps(a)) * clampf(side, 0, 1);
        c += (control - c) * onePoleK(lag(control > c, c, vactrol, snap, opens), sr);
        const float cc = clampf(c, 0, 1);
        cutNow += ((own > 0 ? cut : cc) - cutNow) * (own > 0 ? onePoleK(0.001f, sr) : 1.0f);
        const float fc = own > 0 ? cc + (clampf(cutNow, 0, 1) - cc) * own : cc;

        if (side >= 1) a = b;
        const bool two = side > 0 && side < 1 && !(a == b);
        const int na = lane(a, two ? &b : nullptr), nb = two ? lane(b, &a) : na;
        const float step = c > 1e-3f ? 1.0f / (kFade * sr) : 1.0f; // silent: no need to fade
        float sum = 0, all = 0;
        for (int i = 0; i < 2; ++i) {
            Lane& l = lanes[i];
            const float want = two ? (i == na ? 1 - side : side) : (i == nb ? 1.0f : 0.0f);
            l.weight = want > l.weight ? std::min(want, l.weight + step) : std::max(want, l.weight - step);
            if (l.weight <= 0) continue;
            const float y = (l.is.mode == 2 ? x : filter(l, x, fc, sr, res, octaves, keys)) * level(cc, l.is.mode);
            sum += l.weight == 1 ? y : y * l.weight;
            all += l.weight;
        }
        return all == 1 || all <= 0 ? sum : sum / all;
    }
    float level() const { return c; }
    float loud() const { return fpow(clampf(c, 0, 1), 1.1f); } // for what goes beside the filter
    // the same slow light for an envelope that moves the filter and not the volume
    float follow(float to, float vactrol, float snap, float sr, float opens)
    {
        return light += (to - light) * onePoleK(lag(to > light, light, vactrol, snap, opens), sr);
    }
    float light = 0;

private:
    // the lane that has this setup; if none has, the quieter one takes it on (but not the one that keep is using)
    int lane(Setup s, const Setup* keep)
    {
        for (int i = 0; i < 2; ++i)
            if (lanes[i].is.mode >= 0 && lanes[i].is == s) return i;
        int n = lanes[1].weight < lanes[0].weight ? 1 : 0;
        if (keep && lanes[n].is.mode >= 0 && lanes[n].is == *keep) n = 1 - n;
        const Lane& o = lanes[1 - n];
        Lane& l = lanes[n];
        const bool same = o.is.mode >= 0 && o.is.mode != 2 && s.mode != 2 && o.is.kind == s.kind;
        if (same && s.kind == 0) { // the same filter goes on from where the other one is
            l.ic1 = o.ic1;
            l.ic2 = o.ic2;
        } else if (same)
            l.other = o.other;
        else {
            l.ic1 = l.ic2 = 0;
            if (s.kind) l.other.clear();
        }
        l.is = s;
        l.weight = o.weight > 0 ? 0.0f : 1.0f;
        return n;
    }
    // how the opening sets the volume in each mode
    static float level(float cc, int mode)
    {
        return mode == 0 ? std::min(1.0f, cc * 6.0f)          // lpg: filter does the closing
                         : fpow(cc, mode == 2 ? 1.7f : 1.1f); // combo / vca
    }

public:
    static float filter(Lane& l, float x, float cc, float sr, float res, float octaves, float keys)
    {
        if (l.is.kind > 0) return l.other.tick(x, l.is.kind, cc, octaves, keys, clampf(res, 0, 1), sr);
        const float fc = 25.0f * fexp2(cc * 9.6f + octaves + keys);
        const float g = ftan(kPi * std::min(fc, sr * 0.45f) / sr);
        const float k = 2.0f - 1.85f * clampf(res, 0, 1); // resonance, Sallen-Key-ish
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = ftanh(x) - l.ic2;
        const float v1 = a1 * l.ic1 + a2 * v3, v2 = l.ic2 + a2 * l.ic1 + a3 * v3;
        l.ic1 = 2 * v1 - l.ic1;
        l.ic2 = 2 * v2 - l.ic2;
        return v2;
    }
};

} // namespace cx
