// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Twelve reverb machines: room, hall, plate, spring, swell, bloom, cloud, chorale, shimmer, magneto
// (multi-head echo), nonlinear and reflections. One modulated 8-line feedback network makes the tails; the
// special machines wrap around it.
#pragma once

#include "Filters.h"
#include "Math.h"
#include "Shimmer.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cx {

struct FxAdv {
    float decay = 0.5f, pre = 0, tone = 0.5f, mod = 0.3f, low = 0.5f, p1 = 0.5f, p2 = 0.5f;
    bool freeze = false;
};

struct Sky {
    enum Machine { Room, Hall, Plate, Spring, Swell, Bloom, Cloud, Chorale, Shimmer, Magneto, Nonlinear, Reflections };
    float sr = 48000;
    DelayLine preL, preR, line[8], loopAp[8], moreAp[2][8], inAp[2][4], bloomAp[6], heads[2], outAp[2][4];
    float lp[8] = {}, lo[8] = {}, ph[8] = {}, wow = 0, sizeSm = -1, preSm = -1, tSm = -1;
    float swellG = 0, swellEnv = 0, fbL = 0, fbR = 0, hpS = 0, lpS = 0, dcX = 0, dcY = 0;
    float vf[2][3][2] = {}, mid[2][2] = {}, hallLp[2][2] = {};
    ShimmerVerb shimmer;
    static constexpr int kStages = 56; // spring dispersion
    DelayLine spD[3];
    float spAp[3][kStages][8] = {};
    int spW = 0;
    float spFb[3] = {}, spLp[3][2] = {};
    static constexpr int kTaps = 40;
    int tapT[2][kTaps] = {};
    float tapG[2][kTaps] = {};
    float tk[3] = {-1, -1, -1};

    void init(float rate)
    {
        sr = rate;
        preL.init((int)(sr * 1.6f));
        preR.init((int)(sr * 1.6f));
        for (auto& l : line) l.init((int)(sr * 0.36f));
        for (auto& l : loopAp) l.init((int)(sr * 0.05f));
        for (auto& c : moreAp)
            for (auto& l : c) l.init((int)(sr * 0.08f));
        for (auto& c : inAp)
            for (auto& l : c) l.init((int)(sr * 0.03f));
        for (auto& c : outAp)
            for (auto& l : c) l.init((int)(sr * 0.06f));
        for (auto& l : bloomAp) l.init((int)(sr * 0.42f));
        for (auto& l : heads) l.init((int)(sr * 2.2f));
        for (auto& l : spD) l.init((int)(sr * 0.2f));
        shimmer.init(sr);
        clear();
    }
    void clear()
    {
        preL.clear();
        preR.clear();
        for (auto& l : line) l.clear();
        for (auto& l : loopAp) l.clear();
        for (auto& c : moreAp)
            for (auto& l : c) l.clear();
        for (auto& c : inAp)
            for (auto& l : c) l.clear();
        for (auto& c : outAp)
            for (auto& l : c) l.clear();
        for (auto& l : bloomAp) l.clear();
        for (auto& l : heads) l.clear();
        for (auto& l : spD) l.clear();
        shimmer.clear();
        std::memset(lp, 0, sizeof(lp));
        std::memset(lo, 0, sizeof(lo));
        std::memset(vf, 0, sizeof(vf));
        std::memset(mid, 0, sizeof(mid));
        std::memset(hallLp, 0, sizeof(hallLp));
        std::memset(spAp, 0, sizeof(spAp));
        std::memset(spFb, 0, sizeof(spFb));
        std::memset(spLp, 0, sizeof(spLp));
        for (int i = 0; i < 8; ++i) ph[i] = i * 0.137f;
        swellG = swellEnv = fbL = fbR = hpS = lpS = dcX = dcY = 0;
        sizeSm = preSm = tSm = -1;
    }
    // decay time in seconds: the size knob sets the space and its natural decay, the decay knob scales it (x1/5 .. x5)
    static float seconds(int m, float size, float decay)
    {
        static const float lo[12] = {0.35f, 1.7f, 0.8f, 0.9f, 1.8f, 2.0f, 3.5f, 2.2f, 2.5f, 0, 0, 0};
        static const float hi[12] = {2.2f, 9.4f, 5.0f, 4.0f, 9.0f, 9.0f, 18.0f, 9.0f, 10.0f, 0, 0, 0};
        return lo[m] * std::pow(hi[m] / std::max(0.01f, lo[m]), size) * std::pow(5.0f, (decay - 0.5f) * 2.0f);
    }
    static float allpass(DelayLine& d, float x, float len, float g)
    {
        const float dl = d.tap(std::max(3.0f, len)), y = dl - g * x;
        d.push(x + g * y);
        return y;
    }
    // the network. size scales the lines, rt60 sets the gain, hf / lf shape how highs and lows die, diff = density
    // more = extra allpasses in every line, for the small spaces: a short loop has few resonances of its own, far
    // enough apart to be heard as a ring; these add several times as many. 1 = the lengths below
    void tank(float xL, float xR, float size, float rt, float hf, float lf, float diff, float mod, bool freeze,
              float& oL, float& oR, float& loopG, float bassMul = 1.0f, float bassHz = 180.0f, float rate = 1.0f,
              float more = 0.0f)
    {
        static const float base[8] = {31.7f, 37.3f, 41.9f, 47.7f, 53.9f, 60.1f, 66.7f, 73.3f};
        static const float apB[8] = {7.1f, 5.3f, 8.9f, 6.1f, 9.7f, 7.9f, 11.3f, 10.1f};
        static const float apM[2][8] = {{19.3f, 23.9f, 17.3f, 28.1f, 21.7f, 15.1f, 25.3f, 18.1f},
                                        {31.3f, 26.9f, 37.9f, 24.1f, 34.7f, 40.3f, 29.3f, 35.9f}};
        if (sizeSm < 0) sizeSm = size;
        sizeSm += (size - sizeSm) * 0.00008f;
        const float khf = 1.0f - std::exp(-k2Pi * std::min(hf, sr * 0.4f) / sr),
                    klf = 1.0f - std::exp(-k2Pi * bassHz / sr);
        float h[8];
        for (int i = 0; i < 8; ++i) {
            ph[i] += (0.23f + 0.071f * i) * rate / sr;
            if (ph[i] >= 1) ph[i] -= 1;
            const float depth = mod * mod * 0.0035f * sr;
            const float len =
                std::min(0.35f * sr, base[i] * 0.001f * sr * sizeSm + depth * (1.0f + std::sin(k2Pi * ph[i])));
            float o = line[i].tap(len);
            float apl = apB[i] * 0.001f * sr * std::min(1.6f, 0.5f + 0.5f * sizeSm);
            o = allpass(loopAp[i], o, apl, 0.62f * diff);
            if (more > 0)
                for (int k = 0; k < 2; ++k) {
                    const float m = apM[k][i] * 0.001f * sr * more +
                                    depth * 0.6f * (1.0f + std::sin(k2Pi * (ph[i] * (k ? 1.0f : -1.0f) + 0.3f * k)));
                    o = allpass(moreAp[k][i], o, m, (k ? 0.45f : 0.55f) * diff);
                    apl += m;
                }
            const float g = freeze ? 1.0f : std::pow(10.0f, -3.0f * (len + apl) / (rt * sr));
            if (freeze) {
                lp[i] = o;
            } else {
                lp[i] += (o - lp[i]) * khf;
                o = lp[i];
                lo[i] += (o - lo[i]) * klf;
                o -= lo[i] * (1.0f - lf) * 0.35f; // lows die sooner when lf < 1
                if (bassMul > 1.0f)
                    o += lo[i] * (std::pow(10.0f, 3.0f * (len + apl) / (rt * sr) * (1.0f - 1.0f / bassMul)) -
                                  1.0f); // or ring that much longer (the loop stays below one)
            }
            h[i] = o * g;
            if (i == 3) loopG = g;
        }
        const float outL = h[0] - h[2] + h[4] - h[6], outR = h[1] - h[3] + h[5] - h[7];
        for (int n = 1; n < 8; n <<= 1)
            for (int i = 0; i < 8; i += n << 1)
                for (int j = i; j < i + n; ++j) {
                    const float a = h[j], b = h[j + n];
                    h[j] = a + b;
                    h[j + n] = a - b;
                }
        // long decays would pile up: feed in less as the loop gain rises
        const float in = freeze ? 0.0f : std::pow(std::max(0.0002f, 1.0f - loopG * loopG), 0.32f);
        for (int i = 0; i < 8; ++i) {
            const float x = h[i] * 0.35355339f + ((i & 1) ? xR : xL) * ((i & 2) ? -0.5f : 0.5f) * in;
            line[i].push(std::fabs(x) > 1.5f ? 1.5f * std::tanh(x / 1.5f) : x);
        }
        oL = outL * 0.75f;
        oR = outR * 0.75f;
    }
    void diffuse(float& l, float& r, float g, float scale = 1.0f)
    {
        static const float t[2][4] = {{4.77f, 3.59f, 12.73f, 9.31f}, {4.31f, 3.91f, 11.97f, 9.97f}};
        for (int i = 0; i < 4; ++i) {
            l = allpass(inAp[0][i], l, t[0][i] * 0.001f * sr * scale, g);
            r = allpass(inAp[1][i], r, t[1][i] * 0.001f * sr * scale, g);
        }
    }
    void smear(float& l, float& r, float g, float scale = 1.0f)
    {
        static const float t[2][4] = {{13.3f, 21.1f, 31.7f, 43.9f}, {14.9f, 19.3f, 34.1f, 41.3f}};
        if (g < 0.01f) return;
        for (int i = 0; i < 4; ++i) {
            l = allpass(outAp[0][i], l, t[0][i] * 0.001f * sr * scale, g);
            r = allpass(outAp[1][i], r, t[1][i] * 0.001f * sr * scale, g);
        }
    }
    static uint32_t hash(uint32_t x)
    {
        x ^= x >> 16;
        x *= 0x7feb352dU;
        x ^= x >> 15;
        x *= 0x846ca68bU;
        return x ^ (x >> 16);
    }
    static float rnd(uint32_t n) { return (hash(n + 77) & 0xFFFFFF) / 16777216.0f; }
    void nonlinearTaps(float len, int shape)
    {
        if (tk[0] == len && tk[1] == (float)shape && tk[2] == 1) return;
        tk[0] = len;
        tk[1] = (float)shape;
        tk[2] = 1;
        for (int c = 0; c < 2; ++c) {
            float e = 0;
            for (int i = 0; i < kTaps; ++i) {
                const float t = (i + rnd(i * 2 + c * 991)) / kTaps;
                float g;
                switch (shape) {
                case 0: g = t < 0.75f ? std::pow(t / 0.75f, 1.5f) : std::pow((1 - t) / 0.25f, 0.5f); break; // swoosh
                case 1: g = std::pow(t, 2.2f); break;                                                       // reverse
                case 2: g = 1.0f - t; break;                                                                // ramp down
                case 3: g = 1.0f; break;                                                                    // gate
                case 4: {
                    const float u = (t - 0.5f) / 0.18f;
                    g = std::exp(-0.5f * u * u);
                    break;
                } // gauss
                default: {
                    const float u = frac(t * 4.0f);
                    g = (1.0f - u) * std::pow(0.72f, std::floor(t * 4.0f));
                    break;
                } // bounce
                }
                tapT[c][i] = 2 + (int)(t * len);
                tapG[c][i] = (hash(i * 7 + c * 131) & 1) ? g : -g;
                e += g * g;
            }
            for (int i = 0; i < kTaps; ++i) tapG[c][i] /= std::sqrt(std::max(0.01f, e));
        }
    }
    void reflectionTaps(float size, float shape, float pos, float absorb)
    {
        const float key = size + shape * 10.0f + pos * 100.0f + absorb * 1000.0f;
        if (tk[0] == key && tk[2] == 2) return;
        tk[0] = key;
        tk[2] = 2;
        // image sources of a shoebox: shape = long corridor .. wide chamber, position = close to the source .. far back
        const float V = 4.0f + 22.0f * size, w = V * (0.35f + 0.9f * shape), d = V * (1.5f - 0.8f * shape),
                    hgt = 2.4f + 4.0f * size;
        const float sx = 0.42f * w, sy = 0.15f * d, lx = 0.55f * w, ly = d * (0.25f + 0.65f * pos),
                    direct = std::hypot(lx - sx, ly - sy);
        int n[2] = {0, 0};
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < kTaps; ++i) {
                tapT[c][i] = 2;
                tapG[c][i] = 0;
            }
        float e[2] = {0, 0};
        for (int o = 1; o <= 4; ++o)
            for (int ix = -o; ix <= o; ++ix)
                for (int iy = -(o - std::abs(ix)); iy <= o - std::abs(ix); ++iy) {
                    const int iz = o - std::abs(ix) - std::abs(iy);
                    const float x = (ix & 1) ? (ix + 1) * w - sx : ix * w + sx,
                                y = (iy & 1) ? (iy + 1) * d - sy : iy * d + sy;
                    for (int c = 0; c < 2; ++c) {
                        const float dx = x - (lx + (c ? 0.11f : -0.11f)), dy = y - ly, dz = iz * hgt;
                        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
                        const float pan = clampf(0.5f + (c ? 0.5f : -0.5f) * dx / std::max(0.5f, dist), 0.12f, 1.0f);
                        if (n[c] >= kTaps) continue;
                        const int k = n[c]++;
                        tapT[c][k] = 2 + (int)std::min(1.9f * sr, std::max(0.0f, dist - direct) / 343.0f * sr);
                        tapG[c][k] = std::pow(absorb, (float)o) * direct / dist * pan * ((o & 1) ? 1.0f : -1.0f);
                        e[c] += tapG[c][k] * tapG[c][k];
                    }
                }
        const float nrm = 0.95f / std::sqrt(std::max(1e-4f, 0.5f * (e[0] + e[1])));
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < kTaps; ++i) tapG[c][i] *= nrm;
    }
    float springOne(int s, float x, float ms, float g, bool freeze)
    {
        const int k = std::max(1, std::min(7, (int)std::lround(sr / 9600.0f))); // dispersion up to ~4.8 kHz
        float y = x + spFb[s] * -g;
        for (int i = 0; i < kStages; ++i) { // stretched allpasses: the spring's chirp
            float* z = spAp[s][i];
            const float d = z[(spW - k) & 7];
            const float v = y - 0.6f * d;
            z[spW & 7] = v;
            y = 0.6f * v + d;
        }
        const float kl = 1.0f - std::exp(-k2Pi * 4200.0f / sr);
        spLp[s][0] += (y - spLp[s][0]) * kl;
        spLp[s][1] += (spLp[s][0] - spLp[s][1]) * kl;
        spD[s].push(freeze ? y : spLp[s][1]);
        spFb[s] = spD[s].tap(ms * 0.001f * sr);
        return spFb[s];
    }

    // returns the gain for the dry signal (only swell changes it)
    float process(int m, float inL, float inR, float size, const FxAdv& a, float syncT, float& oL, float& oR)
    {
        // pre-delay, 0 .. 1.5 s
        const float pt = a.pre * a.pre * 1.5f * sr;
        if (preSm < 0) preSm = pt;
        preSm += (pt - preSm) * 0.0002f;
        preL.push(inL);
        preR.push(inR);
        float l = inL, r = inR;
        if (m != Magneto && m != Nonlinear && preSm > 1.0f) {
            l = preL.tap(preSm + 1);
            r = preR.tap(preSm + 1);
        }
        const float rt = m < Magneto ? std::min(120.0f, seconds(m, size, a.decay)) : 1.0f;
        float g = 0, dry = 1;
        oL = oR = 0;
        const float hf = 2400.0f * std::pow(7.0f, a.tone); // how long the highs last follows tone
        switch (m) {
        case Room: {
            nonlinearTapsRoom(size);
            float el = 0, er = 0;
            for (int i = 0; i < 12; ++i) {
                el += preL.tapInt(tapT[0][i] + (int)preSm) * tapG[0][i];
                er += preR.tapInt(tapT[1][i] + (int)preSm) * tapG[1][i];
            }
            smear(el, er, 0.65f * a.p1, 0.16f); // the first reflections come off rough walls
            diffuse(l, r, 0.7f * a.p1);
            tank(l, r, 0.28f + 0.55f * size, rt, hf, 0.9f, 0.4f + 0.6f * a.p1, a.mod * 0.9f, a.freeze, oL, oR, g, 1.0f,
                 180.0f, 1.6f, 0.35f + 0.75f * size);
            oL += el * a.p2 * 1.0f;
            oR += er * a.p2 * 1.0f;
            break;
        }
        case Hall: {
            // in the manner of the late 70s / early 80s digital halls. With the knobs in the middle: 4 s, 20 ms before
            // it starts, lows under 300 Hz ringing 1.5 times as long, highs damped from 6 kHz, fully dense, a 2.5 Hz
            // drifting chorus, cut at 8 kHz
            const float dn = std::min(1.0f, a.p1 * 2.0f), md = 0.3f * std::pow(a.mod / 0.3f, 0.58f);
            l = preL.tap(preSm + 0.02f * sr);
            r = preR.tap(preSm + 0.02f * sr);
            diffuse(l, r, 0.75f * dn);
            tank(l, r, 1.05f + 1.1f * size, rt, hf * 0.945f, 1.0f, 0.4f + 0.6f * dn, md, a.freeze, oL, oR, g, 1.5f,
                 300.0f, 5.3f);
            {
                float sL = oL, sR = oR;
                smear(sL, sR, 0.4f * dn);
                oL = 0.72f * oL + 0.6f * sL + 0.10f * l;
                oR = 0.72f * oR + 0.6f * sR + 0.10f * r;
            } // the network at once, a denser copy just behind it, and a little of the first reflections
            for (int c = 0; c < 2; ++c) {
                float& o = c ? oR : oL;
                hallLp[c][0] += (o - hallLp[c][0]) * onePole(10500);
                hallLp[c][1] += (hallLp[c][0] - hallLp[c][1]) * onePole(10500);
                o = hallLp[c][1];
            } // the converters' soft top
            for (int c = 0; c < 2; ++c) {
                float& o = c ? oR : oL;
                mid[c][0] += (o - mid[c][0]) * onePole(1400);
                mid[c][1] += (o - mid[c][1]) * onePole(320);
                o += (mid[c][0] - mid[c][1]) * (a.p2 - 0.5f) * 2.4f;
            }
            break;
        }
        case Plate: {
            diffuse(l, r, 0.78f * (0.3f + 0.7f * a.p1), 0.62f);
            tank(l, r, 0.42f + 0.35f * size, rt, hf * 1.5f, 0.75f, 0.5f + 0.5f * a.p1, a.mod * 0.9f, a.freeze, oL, oR,
                 g, 1.0f, 180.0f, 1.6f, 0.7f + 0.6f * size);
            width(a.p2);
            break;
        }
        case Spring: {
            const float dw = 0.6f + 5.0f * a.p1 * a.p1, x = std::tanh(0.5f * (l + r) * dw) / std::sqrt(dw);
            const int ns = 1 + std::min(2, (int)(a.p2 * 2.999f));
            static const float ms[3] = {41.0f, 33.7f, 48.3f};
            for (int s = 0; s < ns; ++s) {
                const float t =
                    ms[s] * (0.75f + 0.6f * size) + a.mod * a.mod * 0.8f * std::sin(k2Pi * (wow + s * 0.31f));
                const float gg =
                    a.freeze ? 0.9995f : std::min(0.96f, std::pow(10.0f, -3.0f * (t + 9.0f) * 0.001f / rt));
                const float y = springOne(s, a.freeze ? 0.0f : x * std::pow(1.0f - gg * gg, 0.4f), t, gg, a.freeze);
                const float pan = ns == 1 ? 0.5f : (float)s / (ns - 1);
                oL += y * std::cos(pan * kPi * 0.5f);
                oR += y * std::sin(pan * kPi * 0.5f);
            }
            spW = (spW + 1) & 7;
            oL *= 1.7f;
            oR *= 1.7f;
            break;
        }
        case Swell: {
            const float lev = std::max(std::fabs(inL), std::fabs(inR));
            swellEnv = lev > swellEnv ? lev : swellEnv + (lev - swellEnv) * onePoleS(0.08f);
            const float rise = 0.08f * std::pow(50.0f, a.p1); // 80 ms .. 4 s
            if (swellEnv > 0.006f)
                swellG = std::min(1.0f, swellG + 1.0f / (rise * sr));
            else
                swellG += (0 - swellG) * onePoleS(0.12f);
            const float sg = swellG * swellG * (3 - 2 * swellG);
            l *= sg;
            r *= sg;
            dry = lerpf(1.0f, sg, a.p2);
            diffuse(l, r, 0.7f);
            tank(l, r, 1.0f + 0.9f * size, rt, hf, 1.0f, 1.0f, a.mod, a.freeze, oL, oR, g);
            break;
        }
        case Bloom: {
            static const float t[6] = {61.0f, 89.0f, 113.0f, 149.0f, 97.0f, 127.0f};
            const float len = 0.25f + 1.9f * a.p1, norm = std::sqrt(std::max(0.0002f, 1.0f - lastG * lastG));
            const float back = 0.5f * (fbL + fbR);
            hpS += (back - hpS) *
                   onePole(240); // only the top half goes round again: the lows would pile up on a few notes
            float x = 0.5f * (l + r) + std::tanh((back - hpS) * a.p2 * 0.62f * norm);
            float y = x;
            for (int i = 0; i < 6; ++i) {
                y = allpass(bloomAp[i], y,
                            t[i] * 0.001f * sr * len + (0.2f + a.mod) * 0.0012f * sr *
                                                           (1 + std::sin(k2Pi * (wow * (i & 1 ? 1 : 2) + 0.17f * i))),
                            0.66f);
                if (i == 2) l = y;
            }
            r = y;
            tank(l, r, 1.1f + 0.8f * size, rt, hf, 0.95f, 1.0f, a.mod, a.freeze, oL, oR, g, 1.0f, 180.0f, 1.0f, 1.1f);
            lastG = g;
            fbL = oL;
            fbR = oR;
            break;
        }
        case Cloud: {
            diffuse(l, r, 0.8f * a.p1, 1.0f);
            smear(l, r, 0.72f * a.p1);
            tank(l, r, 1.7f + 1.4f * size, rt, hf * 0.75f, 1.0f, 0.55f + 0.45f * a.p1, 0.25f + 0.75f * a.mod, a.freeze,
                 oL, oR, g);
            width(a.p2);
            break;
        }
        case Chorale: {
            diffuse(l, r, 0.72f);
            tank(l, r, 1.0f + 0.9f * size, rt, hf * 1.3f, 1.0f, 1.0f, 0.3f + 0.7f * a.mod, a.freeze, oL, oR, g);
            static const float F[5][3] = {{320, 800, 2300},
                                          {520, 880, 2500},
                                          {760, 1180, 2700},
                                          {560, 1800, 2550},
                                          {300, 2250, 3000}}; // oo oh ah eh ee
            const float v = a.p1 * 4.0f;
            const int i = std::min(3, (int)v);
            const float f = v - i, q = 3.0f + 13.0f * a.p2;
            for (int c = 0; c < 2; ++c) {
                float& o = c ? oR : oL;
                float sum = 0;
                static const float gn[3] = {1.0f, 0.75f, 0.45f};
                for (int b = 0; b < 3; ++b) {
                    const float fc = lerpf(F[i][b], F[i + 1][b], f) *
                                     (1.0f + 0.03f * a.mod * std::sin(k2Pi * (wow * 7 + c * 0.25f + b * 0.2f)));
                    const float gg = std::tan(kPi * fc / sr), k = 1.0f / q, a1 = 1.0f / (1.0f + gg * (gg + k)),
                                a2 = gg * a1, a3 = gg * a2;
                    float& i1 = vf[c][b][0];
                    float& i2 = vf[c][b][1];
                    const float v3 = o - i2, v1 = a1 * i1 + a2 * v3, v2 = i2 + a2 * i1 + a3 * v3;
                    i1 = 2 * v1 - i1;
                    i2 = 2 * v2 - i2;
                    sum += v1 * k * gn[b];
                }
                o = o * 0.18f * (1 - a.p2) + sum * (2.2f + 2.2f * a.p2);
            }
            break;
        }
        case Shimmer: { // a loop of its own; with the amount all the way up everything in it is shifted
            static const float iv[7][2] = {{-12, -12}, {5, 12}, {7, 12}, {12, 12}, {12, 19}, {12, 24}, {12, -12}};
            const int k = std::min(6, (int)(a.p2 * 6.999f));
            shimmer.process(l, r, size, rt, hf * 1.25f, a.mod, a.p1, iv[k][0], iv[k][1], a.freeze, oL, oR);
            break;
        }
        case Magneto: {
            const float t = syncT > 0 ? syncT : (0.09f + 1.4f * size * size) * sr;
            if (tSm < 0) tSm = t;
            tSm += (t - tSm) * 0.00012f;
            const float w =
                1.0f + a.mod * a.mod * (0.004f * std::sin(k2Pi * wow) + 0.0007f * std::sin(k2Pi * wow * 13.0f));
            const int nh = 1 + std::min(5, (int)(a.p1 * 5.999f));
            float last = 0;
            for (int i = 0; i < nh; ++i) {
                const float y = heads[0].tap(std::min(2.1f * sr, std::max(4.0f, tSm * w * (i + 1) / nh))),
                            gn = 1.25f / std::sqrt((float)nh);
                if (nh == 1) {
                    oL = oR = y;
                } else if (i & 1) {
                    oL += y * gn * 0.35f;
                    oR += y * gn;
                } else {
                    oL += y * gn;
                    oR += y * gn * 0.35f;
                }
                last = y;
            }
            const float fb = a.freeze ? 1.0f : 1.02f * a.decay;
            lpS += (last - lpS) * onePole(5200);
            hpS += (lpS - hpS) * onePole(90);
            const float x =
                a.freeze ? last : std::tanh((a.freeze ? 0.0f : 0.5f * (inL + inR)) + (lpS - hpS) * std::min(0.97f, fb));
            heads[0].push(x);
            smear(oL, oR, 0.75f * a.p2);
            break;
        }
        case Nonlinear: {
            const float len = (0.12f + 1.2f * size) * sr;
            nonlinearTaps(std::floor(len / 32) * 32, std::min(5, (int)(a.p1 * 5.999f)));
            l = inL + fbL * a.pre * 0.75f;
            r = inR + fbR * a.pre * 0.75f; // as on the pedal, pre-delay is feedback here
            diffuse(l, r, 0.75f * a.p2, 1.3f);
            heads[0].push(std::tanh(l));
            heads[1].push(std::tanh(r));
            for (int i = 0; i < kTaps; ++i) {
                oL += heads[0].tapInt(tapT[0][i]) * tapG[0][i];
                oR += heads[1].tapInt(tapT[1][i]) * tapG[1][i];
            }
            fbL = heads[0].tapInt((int)len);
            fbR = heads[1].tapInt((int)len);
            smear(oL, oR, 0.5f * a.p2);
            break;
        }
        case Reflections: {
            reflectionTaps(std::floor(size * 200) / 200, std::floor(a.p1 * 100) / 100, std::floor(a.p2 * 100) / 100,
                           0.55f + 0.42f * std::floor(a.decay * 50) / 50);
            heads[0].push(l);
            heads[1].push(r);
            for (int i = 0; i < kTaps; ++i) {
                oL += heads[0].tapInt(tapT[0][i]) * tapG[0][i];
                oR += heads[1].tapInt(tapT[1][i]) * tapG[1][i];
            }
            break;
        }
        }
        wow += 0.55f / sr;
        if (wow >= 1) wow -= 1;
        static const float gain[12] = {1.25f, 1.15f, 2.45f, 0.9f, 1.0f,  1.75f,
                                       0.9f,  2.0f,  1.0f,  1.2f, 0.75f, 1.05f}; // measured: all sit near the dry level
        if (wp != 1.0f) {
            const float M = 0.5f * (oL + oR), S = 0.5f * (oL - oR) * wp;
            oL = M + S;
            oR = M - S;
            wp = 1.0f;
        }
        oL *= gain[m];
        oR *= gain[m];
        return dry;
    }

private:
    float lastG = 0.9f;
    float onePole(float hz) const { return 1.0f - std::exp(-k2Pi * hz / sr); }
    float onePoleS(float sec) const { return 1.0f - std::exp(-1.0f / (sec * sr)); }
    float wp = 1; // stereo width of the machine just run
    void width(float w) { wp = w * 2.0f; }
    void nonlinearTapsRoom(float size)
    {
        const float s = std::floor(size * 100) / 100;
        if (tk[0] == s && tk[2] == 3) return;
        tk[0] = s;
        tk[2] = 3;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 12; ++i) {
                const float t = (i + 0.2f + 0.7f * rnd(i * 5 + c * 313)) / 12.0f;
                tapT[c][i] = 2 + (int)((0.004f + t * (0.02f + 0.05f * s)) * sr);
                tapG[c][i] = (0.42f * std::pow(0.82f, (float)i)) * ((hash(i * 3 + c) & 1) ? 1 : -1);
            }
    }
};

} // namespace cx
