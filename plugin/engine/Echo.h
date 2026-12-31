// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The echoes: one delay loop that can sound like eight kinds of machine. Everything that colours the sound sits
// inside the loop, so each repeat is a little more worn than the last, and a loop turned up past itself sings instead
// of blowing up, because the saturation holds it.
#pragma once

#include "Filters.h"
#include "Math.h"
#include "Reverb.h"
#include "TapeWear.h"

namespace cx {

struct EchoStyle {
    float lowHz, highHz;       // what gets through the machine
    float drive, bias;         // how hot it runs with saturation at zero; lopsidedness (even harmonics)
    float hot;                 // how much earlier the treble saturates than the rest
    float satTo;               // drive added with saturation at full
    float wowHz, wow;          // slow speed swing, and its depth in ms
    float flutHz, flut;        // fast swing
    float wander;              // random drift, in ms
    float apart;               // 0 = left and right swing together (one tape), 1 = against each other (chorus)
    float blur;                // smears every repeat a little more
    float peakHz, peakQ, peak; // a resonance on the way out
    float dips;                // dropouts
};
static constexpr int kEchoStyles = 8;
inline const EchoStyle& echoStyle(int i)
{
    static const EchoStyle s[kEchoStyles] = {
        // low  high   drive  bias  hot  satTo wowHz  wow  flutHz flut  wander apart blur peakHz  Q  peak dips
        {28, 15000, 0.45f, 0.02f, 1.2f, 5.0f, 0.55f, 0.10f, 9.0f, 0.004f, 0.10f, 0, 0, 90, 0.7f, 0.20f,
         0}, // studio tape
        {70, 6500, 0.80f, 0.14f, 0.8f, 7.0f, 0.80f, 0.35f, 7.3f, 0.012f, 0.35f, 0, 0, 1100, 0.6f, 0.30f,
         0}, // vintage tape
        {110, 4200, 0.95f, 0.08f, 0.5f, 8.0f, 0.65f, 0.55f, 5.2f, 0.020f, 0.50f, 0, 0, 320, 0.7f, 0.35f, 0}, // dub tape
        {90, 9000, 1.50f, 0.10f, 1.8f, 11.0f, 0.90f, 0.90f, 6.4f, 0.045f, 1.10f, 0.1f, 0, 3200, 0.8f, 0.45f,
         0.55f},                                                                                          // worn tape
        {60, 3000, 0.70f, 0.05f, 0.0f, 6.0f, 0.75f, 0.90f, 0.0f, 0.0f, 0.10f, 1, 0, 700, 0.6f, 0.15f, 0}, // analog
        {90, 7000, 0.50f, 0.03f, 0.3f, 5.0f, 0.45f, 1.10f, 0.0f, 0.0f, 0.40f, 1, 1, 500, 0.5f, 0.0f, 0},  // ambient
        {420, 3200, 3.20f, 0.20f, 0.0f, 16.0f, 0.60f, 0.10f, 0.0f, 0.0f, 0.15f, 0.2f, 0, 1500, 2.2f, 1.60f, 0}, // radio
        {20, 20000, 0.05f, 0.0f, 0.0f, 4.0f, 0.50f, 0.06f, 0.0f, 0.0f, 0.02f, 1, 0, 1000, 0.7f, 0.0f,
         0}, // digital: clean
    };
    return s[std::max(0, std::min(kEchoStyles - 1, i))];
}
inline float echoLowHz(float v) // the low cut knob
{
    return 20.0f * fpow(50.0f, v);
}
inline float echoHighHz(float v) // the high cut knob
{
    return 1000.0f * fpow(20.0f, v);
}
inline int echoStereo(float v) // 0 normal, 1 wide, 2 ping pong
{
    return v < 1.0f / 3 ? 0 : v < 2.0f / 3 ? 1 : 2;
}
inline float echoFeedback(float v) // a gentle half, then up to a loop that keeps itself going
{
    return v < 0.5f ? 0.9f * v : 0.45f + 1.3f * (v - 0.5f);
}

struct Echo {
    struct Side {
        float hp = 0, lp1 = 0, lp2 = 0, preLp = 0, deLp = 0, back = 0, dcX = 0, dcY = 0;
        Biquad peak;
        DelayLine ap[3];
        Oversampler4 os;
    } s[2];
    TapeWear wear;
    float wowPh = 0, flutPh = 0;
    float at = 0;                     // where the head is, in samples
    float from = 0, to = 0, fade = 1; // glide off: two heads crossfade instead of one moving
    int style = -1;

    void init(float sr)
    {
        static const float ms[2][3] = {{11.3f, 19.7f, 31.1f}, {13.7f, 17.9f, 28.3f}};
        for (int c = 0; c < 2; ++c) {
            s[c].os.init(sr);
            for (int i = 0; i < 3; ++i) s[c].ap[i].init((int)(sr * ms[c][i] * 0.001f) + 2);
        }
        wear.start(77);
        style = -1;
        at = 0;
        clear();
    }
    void clear()
    {
        for (Side& c : s) {
            c.hp = c.lp1 = c.lp2 = c.preLp = c.deLp = c.back = c.dcX = c.dcY = 0;
            c.peak.reset();
            c.os.clear();
            for (DelayLine& d : c.ap) d.clear();
        }
        wear.reset();
        at = 0;
        fade = 1;
    }

    // inL/inR in, wl/wr = the echoes. t = time in samples; dl, dr = the two delay lines
    void process(int which, float inL, float inR, float t, const FxAdv& a, DelayLine& dl, DelayLine& dr, float sr,
                 float& wl, float& wr)
    {
        static const float apMs[2][3] = {{11.3f, 19.7f, 31.1f}, {13.7f, 17.9f, 28.3f}};
        const EchoStyle& e = echoStyle(which);
        if (which != style) {
            style = which;
            for (Side& c : s) peaking(c.peak, e, sr);
        }
        const int stereo = echoStereo(a.p1);

        // the head: glide on = it moves, and the pitch with it; off = a second head fades in at the new place
        if (at < 1) at = from = to = t;
        float head = at;
        if (a.p2 > 0.04f) {
            at += (t - at) * (1.0f - fexp(-1.0f / ((0.02f + 1.2f * a.p2 * a.p2) * sr)));
            head = from = to = at;
            fade = 1;
        } else {
            if (fade >= 1 && std::fabs(t - to) > 0.5f) {
                from = to;
                to = t;
                fade = 0;
            }
            fade = std::min(1.0f, fade + 1.0f / (0.045f * sr));
            head = at = to;
        }

        // speed errors
        const float w = a.mod < 0.3f ? a.mod / 0.3f : 1.0f + 5.0f * (a.mod - 0.3f), ms = 0.001f * sr;
        wear.tick(0.25f + 0.75f * a.mod, sr);
        wowPh = frac(wowPh + e.wowHz / sr);
        flutPh = frac(flutPh + e.flutHz / sr);
        const float common = (e.flut * fsin(k2Pi * flutPh) + e.wander * wear.wander) * ms * w;
        const float swL = common + e.wow * ms * w * fsin(k2Pi * wowPh),
                    swR = common + e.wow * ms * w * fsin(k2Pi * (wowPh + 0.5f * e.apart));
        const float off = stereo == 1 ? 0.017f * sr : 0.0f; // wide: one side a little late
        const float longest = (float)dl.mask - 4;
        const auto read = [&](DelayLine& d, float sway) {
            const auto one = [&](float h) { return d.tap(clampf(h + sway, 2.0f, longest)); };
            if (fade >= 1) return one(head);
            return lerpf(one(from), one(to), fade * fade * (3 - 2 * fade));
        };
        const float yl = read(dl, swL), yr = read(dr, swR + off);

        // what goes back round, and what goes in
        const float fb = echoFeedback(a.decay), mid = 0.5f * (inL + inR), side = 0.5f * (inL - inR);
        float recL, recR;
        if (stereo == 2) {
            recL = mid + yr * fb;
            recR = yl * fb;
        } else {
            const float open = stereo == 1 ? 1.0f : 0.4f;
            recL = mid + side * open + yl * fb;
            recR = mid - side * open + yr * fb;
        }
        const float g = e.drive * 1.0f + e.satTo * a.pre * a.pre;
        const float loK = 1.0f - fexp(-k2Pi * std::max(e.lowHz, echoLowHz(a.low)) / sr),
                    hiK = 1.0f - fexp(-k2Pi * std::min(e.highHz * 1.5f, echoHighHz(a.tone) * 1.5f) / sr),
                    preK = 1.0f - fexp(-k2Pi * 2800.0f / sr);
        const float hot = e.hot * (0.5f + 0.5f * a.pre);
        const float gone = 1.0f - 0.85f * e.dips * std::min(1.0f, w) * wear.dip;
        for (int c = 0; c < 2; ++c) {
            Side& q = s[c];
            float x = c ? recR : recL;
            q.hp += (x - q.hp) * loK; // low cut
            x -= q.hp;
            q.lp1 += (x - q.lp1) * hiK; // high cut, 12 dB per octave
            q.lp2 += (q.lp1 - q.lp2) * hiK;
            x = q.lp2;
            // the treble is pushed up into the saturation and pulled down again after it, as tape machines do
            q.preLp += (x - q.preLp) * preK;
            x += hot * (x - q.preLp);
            const float b = e.bias, tb = ftanh(b), slope = g * (1 - tb * tb);
            x = q.os.run(x, [&](float v) { return (ftanh(g * v + b) - tb) / slope; });
            x = (x + hot * (1 - preK) * q.deLp) / (1 + hot - hot * preK);
            q.deLp += (x - q.deLp) * preK;
            q.dcY = x - q.dcX + (1.0f - 60.0f / sr) * q.dcY;
            q.dcX = x;
            x = q.dcY;
            if (e.blur > 0)
                for (int i = 0; i < 3; ++i) {
                    const float d = q.ap[i].tapInt((int)(apMs[c][i] * ms)), y = d - 0.55f * e.blur * x;
                    q.ap[i].push(x + 0.55f * e.blur * y);
                    x = y;
                }
            (c ? dr : dl).push(x * gone);
        }
        // pushed hard, the loop gets quieter as it squashes: give the level back on the way out only
        const float up = std::sqrt(1.0f + g) * (which == 7 ? 1.0f : 0.8f);
        wl = s[0].peak.process(yl) * up;
        wr = s[1].peak.process(yr) * up;
    }
    static void peaking(Biquad& f, const EchoStyle& e, float sr) // 1 = 6 dB
    {
        const float w = k2Pi * std::min(e.peakHz, sr * 0.4f) / sr, A = std::pow(2.0f, e.peak * 0.5f),
                    al = std::sin(w) / (2 * e.peakQ), n = 1 / (1 + al / A);
        f.b0 = (1 + al * A) * n;
        f.b1 = f.a1 = -2 * std::cos(w) * n;
        f.b2 = (1 - al * A) * n;
        f.a2 = (1 - al / A) * n;
    }
};

} // namespace cx
