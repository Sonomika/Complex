// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// One effect slot. The synth has two of these in a row: FX 1 into FX 2.
#pragma once

#include "../Params.h"
#include "Distortion.h"
#include "Echo.h"
#include "FilterFx.h"
#include "Filters.h"
#include "Grains.h"
#include "Math.h"
#include "Motion.h"
#include "Reverb.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cx {

struct FxUnit {
    float sr = 48000;
    DelayLine fdn[8], ap[4], dl, dr, chL, chR, shim;
    float fdnLp[8] = {}, apLen[4] = {}, lfo = 0, lfo2 = 0, shimPh = 0, dubLp = 0, dubLpR = 0, fbL = 0, fbR = 0;
    float svf[4] = {}, panPh = 0;
    float toneL = 0, toneR = 0, dcX = 0, dcY = 0, crushHold = 0, crushPh = 0;
    bool dcFresh = false; // just switched on: start the dc blocker at rest, so the fuzz does not thump
    Rng rng;
    int lastType = -1;
    Sky sky;
    Echo echo;
    Grains grains;
    Distortion dirt;
    Motion motion;
    FilterFx filter;
    double songBeat = 0, bpm = 120; // for the motion effects
    bool songPlays = false;
    FxAdv adv;
    float eqT[2] = {}, eqL[2] = {}; // tone and low end on the wet signal
    float syncT = 0;                // > 0: tempo-synced delay time in samples (replaces the size scale)
    Oversampler4 os;                // for drive / fuzz

    void init(float rate)
    {
        sr = rate;
        os.init(rate);
        sky.init(rate);
        echo.init(rate);
        grains.init(rate);
        dirt.init(rate);
        motion.init(rate);
        for (auto& d : fdn) d.init((int)(sr * 0.30f));
        const float apMs[4] = {4.77f, 3.59f, 12.73f, 9.31f};
        for (int i = 0; i < 4; ++i) {
            ap[i].init((int)(sr * 0.03f));
            apLen[i] = apMs[i] * 0.001f * sr;
        }
        dl.init((int)(sr * 2.1f));
        dr.init((int)(sr * 2.1f));
        chL.init((int)(sr * 0.05f));
        chR.init((int)(sr * 0.05f));
        shim.init((int)(sr * 0.2f));
        clear();
    }
    void clear()
    {
        os.clear();
        sky.clear();
        echo.clear();
        grains.clear();
        dirt.clear();
        motion.clear();
        filter.clear();
        eqT[0] = eqT[1] = eqL[0] = eqL[1] = 0;
        for (auto& d : fdn) d.clear();
        for (auto& d : ap) d.clear();
        dl.clear();
        dr.clear();
        chL.clear();
        chR.clear();
        shim.clear();
        std::memset(fdnLp, 0, sizeof(fdnLp));
        std::memset(svf, 0, sizeof(svf));
        dubLp = dubLpR = fbL = fbR = 0;
        toneL = toneR = dcX = dcY = crushHold = crushPh = 0;
    }

    void reverb(float in, float& oL, float& oR, float scale, float rt60, float damp, float shimmer)
    {
        static const float base[8] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f};
        // input diffusion
        float x = in;
        for (int i = 0; i < 4; ++i) {
            const float dly = ap[i].tapInt((int)apLen[i]);
            const float y = -0.6f * x + dly;
            ap[i].push(x + 0.6f * y);
            x = y;
        }
        lfo += 0.7f / sr;
        if (lfo > 1) lfo -= 1;
        const float m = fsin(k2Pi * lfo) * 0.0011f * sr;
        float o[8];
        for (int i = 0; i < 8; ++i) {
            const float len = base[i] * 0.001f * sr * scale + (i < 2 ? (i ? -m : m) : 0.0f);
            o[i] = fdn[i].tap(std::max(2.0f, len));
            fdnLp[i] += (o[i] - fdnLp[i]) * damp;
            const float g = fpow(10.0f, -3.0f * (base[i] * 0.001f * scale) / std::max(0.05f, rt60));
            o[i] = fdnLp[i] * g;
        }
        // 8x8 Hadamard
        float h[8];
        for (int i = 0; i < 8; ++i) h[i] = o[i];
        for (int len = 1; len < 8; len <<= 1)
            for (int i = 0; i < 8; i += len << 1)
                for (int j = i; j < i + len; ++j) {
                    const float a = h[j], b = h[j + len];
                    h[j] = a + b;
                    h[j + len] = a - b;
                }
        const float nrm = 0.35355339f;
        float sh = 0;
        if (shimmer > 0) {
            // octave-up pitch shifter on the tank output, fed back in
            shim.push(o[0] + o[3]);
            shimPh += 1.0f / (0.08f * sr);
            if (shimPh >= 1) shimPh -= 1;
            const float win = 0.08f * sr;
            const float p1 = shimPh, p2 = frac(shimPh + 0.5f);
            sh = shim.tap(2 + (1 - p1) * win) * fsin(kPi * p1) + shim.tap(2 + (1 - p2) * win) * fsin(kPi * p2);
            sh = ftanh(sh * shimmer * 0.35f);
        }
        for (int i = 0; i < 8; ++i)
            fdn[i].push(h[i] * nrm + x * (i & 1 ? 0.5f : -0.5f) +
                        ((i == 0 || i == 5) ? sh * 0.22f : 0.0f)); // shimmer into two lines only: tail always dies away
        oL = (o[0] + o[2] + o[4] + o[6]) * 0.6f;
        oR = (o[1] + o[3] + o[5] + o[7]) * 0.6f;
    }

    // drive: asymmetric tube-style soft clip, size = drive; tone darkens a little as drive goes up
    float drive(float in, float size)
    {
        const float g = 1.5f + 38.0f * size * size;
        const float x = in * g + 0.12f;
        float y = x > 0 ? ftanh(x) : ftanh(x * 0.7f) / 0.7f * 0.85f;
        y -= ftanh(0.12f);
        if (dcFresh) {
            dcX = y;
            dcFresh = false;
        }
        dcY = y - dcX + 0.99974f * dcY;
        dcX = y; // dc blocker, 8 Hz: this runs at the 4x oversampled rate
        toneL += (dcY - toneL) * (0.55f - 0.35f * size);
        return toneL * (0.9f / (0.6f + 0.4f * std::sqrt(size + 0.05f)));
    }
    // fuzz: hard clipped with a rectified (octave-up) blend, size = gain and octave amount
    float fuzz(float in, float size)
    {
        const float g = 4.0f + 80.0f * size * size;
        const float x = in * g;
        float y = clampf(x, -1, 1);
        y = y * (1.0f - 0.45f * size) + (std::fabs(clampf(x * 0.5f, -1, 1)) * 2.0f - 1.0f) * 0.45f * size;
        if (dcFresh) {
            dcX = y;
            dcFresh = false;
        }
        dcY = y - dcX + 0.99974f * dcY;
        dcX = y;
        toneL += (dcY - toneL) * 0.35f;
        return toneL * 0.55f;
    }
    // bitcrush: sample rate and bit depth fall together as size goes up
    float crush(float in, float size)
    {
        const float rateHz = 22000.0f * fpow(0.03f, size); // 22 kHz .. ~660 Hz
        crushPh += rateHz / sr;
        if (crushPh >= 1.0f) {
            crushPh -= ffloor(crushPh);
            const float bits = 12.0f - 9.0f * size, q = fexp2(bits);
            crushHold = std::round(clampf(in * 1.2f, -1, 1) * q) / q;
        }
        return crushHold * 0.8f;
    }

    void process(float inL, float inR, float& L, float& R, int type, float mix, float size)
    {
        const float in =
            0.5f * (inL + inR); // effects work on the mid signal, the dry path keeps the voices' stereo spread
        if (type != lastType) {
            // between two echoes, or two granular players, what is in there carries on
            if (!(fxEcho(type) >= 0 && fxEcho(lastType) >= 0) && !(fxGrain(type) >= 0 && fxGrain(lastType) >= 0))
                clear();
            lastType = type;
        }
        size = clampf(size, 0, 1);
        float wl = 0, wr = 0, dryG = 1, cleanL = inL, cleanR = inR;
        const int dirtType = fxDirt(type), moves = fxMotion(type), passes = fxFilter(type);
        // delays: the feedback knob scales each type's own feedback (middle = as designed), wow above .3 wobbles the
        // time
        auto fbk = [&](float b) {
            return adv.decay <= 0.5f ? b * adv.decay * 2.0f : lerpf(b, 0.96f, adv.decay * 2.0f - 1.0f);
        };
        float wob = 1.0f;
        if (fxIsDelay(type) && fxEcho(type) < 0 && fxGrain(type) < 0 && adv.mod > 0.301f) {
            lfo += 0.6f / sr;
            if (lfo > 1) lfo -= 1;
            const float d = (adv.mod - 0.3f) / 0.7f;
            wob = 1.0f + 0.008f * d * d * fsin(k2Pi * lfo);
        }
        const int machine = fxSky(type);
        if (dirtType >= 0) {
            wl = inL;
            wr = inR;
            dirt.process(dirtType, wl, wr, size, mix, adv, cleanL, cleanR);
        } else if (passes >= 0) {
            wl = inL;
            wr = inR;
            filter.process(passes, wl, wr, size, adv.decay, adv.pre, adv.mod, adv.tone > 0.5f, sr);
        } else if (moves >= 0) {
            wl = inL;
            wr = inR;
            motion.process(moves, wl, wr, size, adv, songBeat, songPlays, bpm, syncT > 0, grains, dirt);
        } else if (machine >= 0)
            dryG = sky.process(machine, inL, inR, size, adv, syncT, wl, wr);
        else if (fxGrain(type) >= 0)
            dryG = grains.process(fxGrain(type), inL, inR, syncT > 0 ? syncT : (0.06f + 1.15f * size * size) * sr, adv,
                                  wl, wr);
        else if (fxEcho(type) >= 0)
            echo.process(fxEcho(type), inL, inR, syncT > 0 ? syncT : (0.06f + 1.15f * size * size) * sr, adv, dl, dr,
                         sr, wl, wr);
        else
            switch (type) {
            case 3:
            case 4:
            case 5: { // delays
                const float t = (syncT > 0 ? syncT : (0.06f + 1.15f * size * size) * sr) * wob;
                if (type == 3) {
                    const float yl = dl.tap(t), yr = dr.tap(t * 1.5f);
                    dl.push(in + yl * fbk(0.45f));
                    dr.push(in + yr * fbk(0.45f));
                    wl = yl;
                    wr = yr;
                } else if (type == 4) {
                    const float yl = dl.tap(t), yr = dr.tap(t);
                    dl.push(in + yr * fbk(0.55f));
                    dr.push(yl * fbk(0.55f));
                    wl = yl;
                    wr = yr;
                } else {
                    lfo2 += 0.37f / sr;
                    if (lfo2 > 1) lfo2 -= 1;
                    const float wow = 1.0f + 0.004f * fsin(k2Pi * lfo2);
                    const float yl = dl.tap(t * wow), yr = dr.tap(t * 0.75f * wow);
                    dubLp += (yl - dubLp) * 0.18f;
                    dubLpR += (yr - dubLpR) * 0.18f;
                    const float dfb = fbk(
                        0.62f + 0.16f * (1.0f - size)); // long times get less feedback so the tail stays a few seconds
                    dl.push(in + ftanh(dubLpR * dfb));
                    dr.push(ftanh(dubLp * dfb));
                    wl = yl;
                    wr = yr;
                }
                break;
            }
            case 6:
            case 7: { // chorus / flanger
                const float rate = type == 6 ? 0.15f + 1.2f * size : 0.05f + 0.6f * size;
                lfo2 += rate / sr;
                if (lfo2 > 1) lfo2 -= 1;
                const float s1 = fsin(k2Pi * lfo2), s2 = fsin(k2Pi * lfo2 + 1.9f);
                if (type == 6) {
                    chL.push(in);
                    chR.push(in);
                    wl = chL.tap((0.008f + 0.004f * s1) * sr);
                    wr = chR.tap((0.011f + 0.004f * s2) * sr);
                } else {
                    const float fb = 0.55f + 0.3f * size;
                    wl = chL.tap((0.0035f + 0.003f * s1) * sr);
                    wr = chR.tap((0.0035f + 0.003f * s2) * sr);
                    chL.push(in + wl * fb);
                    chR.push(in + wr * fb);
                }
                break;
            }
            case 8: { // jet flanger
                lfo2 += (0.03f + 0.15f * size) / sr;
                if (lfo2 > 1) lfo2 -= 1;
                const float s1 = 0.5f + 0.5f * fsin(k2Pi * lfo2), s2 = 0.5f + 0.5f * fsin(k2Pi * lfo2 + 0.7f);
                wl = chL.tap((0.0004f + 0.009f * s1 * s1) * sr);
                wr = chR.tap((0.0004f + 0.009f * s2 * s2) * sr);
                chL.push(in - wl * 0.86f);
                chR.push(in - wr * 0.86f);
                break;
            }
            case 9: { // pitch shift
                const float semis = std::round(-12.0f + 24.0f * size);
                const float ratio = fexp2(semis / 12.0f);
                shim.push(in);
                const float win = 0.06f * sr;
                shimPh = frac(shimPh + (ratio - 1.0f) / win);
                const float p1 = shimPh, p2 = frac(shimPh + 0.5f);
                const float y =
                    shim.tap(2 + (1 - p1) * win) * fsin(kPi * p1) + shim.tap(2 + (1 - p2) * win) * fsin(kPi * p2);
                wl = wr = y * 0.75f;
                break;
            }
            case 10: { // detune (dual micro shift)
                const float cents = 4.0f + 40.0f * size;
                const float rU = fexp2(cents / 1200.0f), rD = fexp2(-cents / 1200.0f);
                dl.push(in);
                const float win = 0.04f * sr;
                fbL = frac(fbL + (rU - 1.0f) / win);
                fbR = frac(fbR + (rD - 1.0f) / win);
                auto tapw = [&](float ph) {
                    const float q = frac(ph + 0.5f);
                    return dl.tap(2 + (1 - ph) * win) * fsin(kPi * ph) + dl.tap(2 + (1 - q) * win) * fsin(kPi * q);
                };
                wl = tapw(fbL) * 0.75f;
                wr = tapw(fbR) * 0.75f;
                break;
            }
            case 11: { // auto pan
                panPh += (0.1f + 7.9f * size * size) / sr;
                if (panPh > 1) panPh -= 1;
                const float a = (0.5f + 0.5f * fsin(k2Pi * panPh)) * kPi * 0.5f;
                wl = in * fcos(a) * 1.41f;
                wr = in * fsin(a) * 1.41f;
                break;
            }
            case 12: { // filter sweep (resonant lowpass, stereo offset lfo)
                panPh += (0.04f + 2.0f * size * size) / sr;
                if (panPh > 1) panPh -= 1;
                for (int ch = 0; ch < 2; ++ch) {
                    const float l = 0.5f + 0.5f * fsin(k2Pi * panPh + ch * 0.9f);
                    const float fc = 120.0f * fexp2(l * 6.5f);
                    const float g = ftan(kPi * std::min(fc, sr * 0.45f) / sr), k = 0.35f;
                    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
                    float& ic1 = svf[ch * 2];
                    float& ic2 = svf[ch * 2 + 1];
                    const float v3 = in - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                    ic1 = 2 * v1 - ic1;
                    ic2 = 2 * v2 - ic2;
                    (ch ? wr : wl) = ftanh(v2 * 0.9f);
                }
                break;
            }
            case 13: { // delay + room
                const float t = syncT > 0 ? syncT : (0.08f + 0.6f * size) * sr;
                const float yl = dl.tap(t), yr = dr.tap(t * 1.33f);
                dl.push(in + yl * 0.4f);
                dr.push(in + yr * 0.4f);
                float rl, rr;
                reverb((yl + yr) * 0.5f + in * 0.3f, rl, rr, 0.6f + 0.4f * size, 0.6f + 1.8f * size, 0.4f, 0);
                wl = yl * 0.8f + rl * 0.7f;
                wr = yr * 0.8f + rr * 0.7f;
                break;
            }
            case 14: { // chorus + delay
                lfo2 += 0.4f / sr;
                if (lfo2 > 1) lfo2 -= 1;
                const float s1 = fsin(k2Pi * lfo2), s2 = fsin(k2Pi * lfo2 + 1.9f);
                chL.push(in);
                chR.push(in);
                const float cl = chL.tap((0.008f + 0.003f * s1) * sr), cr = chR.tap((0.011f + 0.003f * s2) * sr);
                const float t = syncT > 0 ? syncT : (0.1f + 0.8f * size) * sr;
                const float yl = dl.tap(t), yr = dr.tap(t);
                dl.push(cl + yr * 0.45f);
                dr.push(cr + yl * 0.45f);
                wl = cl * 0.7f + yl * 0.7f;
                wr = cr * 0.7f + yr * 0.7f;
                break;
            }
            case 15: { // pan delay (echoes swing across the field)
                const float t = (syncT > 0 ? syncT : (0.09f + 0.7f * size) * sr) * wob;
                const float y = dl.tap(t);
                dl.push(in + y * fbk(0.55f));
                panPh += 0.23f / sr;
                if (panPh > 1) panPh -= 1;
                const float a = (0.5f + 0.5f * fsin(k2Pi * panPh * 3.0f)) * kPi * 0.5f;
                wl = y * fcos(a) * 1.41f;
                wr = y * fsin(a) * 1.41f;
                break;
            }
            case 16: wl = wr = os.run(in, [&](float x) { return drive(x, size); }); break; // drive (4x oversampled)
            case 17: wl = wr = os.run(in, [&](float x) { return fuzz(x, size); }); break;  // fuzz (4x oversampled)
            case 18: wl = wr = crush(in, size); break;                                     // bitcrush
            case 19: { // drive + delay (size = drive, echoes fixed at dotted feel)
                const float d = os.run(in, [&](float x) { return drive(x, 0.25f + 0.75f * size); });
                const float t = syncT > 0 ? syncT : 0.36f * sr;
                const float yl = dl.tap(t), yr = dr.tap(t * 0.75f);
                dl.push(d + yr * 0.45f);
                dr.push(yl * 0.45f);
                wl = d * 0.8f + yl * 0.6f;
                wr = d * 0.8f + yr * 0.6f;
                break;
            }
            case 20: { // crush + room
                const float c = crush(in, 0.2f + 0.7f * size);
                float rl, rr;
                reverb(c * 0.8f, rl, rr, 0.6f, 1.2f, 0.4f, 0);
                wl = c * 0.8f + rl * 0.6f;
                wr = c * 0.8f + rr * 0.6f;
                break;
            }
            }
        // tone (middle = flat; down = darker, up = brighter) and low end (down = thinner, up = fuller) on the wet
        // signal
        if (fxEcho(type) >= 0 || fxGrain(type) >= 0 || moves == kMoFilter || passes >= 0) {
            // its own cuts, inside the loop
        } else if (std::fabs(adv.tone - 0.5f) > 0.004f || std::fabs(adv.low - 0.5f) > 0.004f) {
            const float t = adv.tone * 2.0f - 1.0f, b = adv.low * 2.0f - 1.0f;
            const float kt = 1.0f - fexp(-k2Pi * (t < 0 ? 16000.0f * fpow(0.045f, -t) : 3000.0f) / sr),
                        kl = 1.0f - fexp(-k2Pi * (b < 0 ? 40.0f * fpow(14.0f, -b) : 220.0f) / sr);
            for (int c = 0; c < 2; ++c) {
                float& w = c ? wr : wl;
                eqT[c] += (w - eqT[c]) * kt;
                eqL[c] += (w - eqL[c]) * kl;
                const float x = w, low = eqL[c];
                w = t < 0 ? eqT[c] : x + (x - eqT[c]) * t * 1.4f;
                w += b < 0 ? -low : low * b * 1.2f;
            }
        } else {
            eqT[0] = wl;
            eqT[1] = wr;
            eqL[0] = eqL[1] = 0;
        }
        if (dirtType >= 0 || moves >= 0 || passes >= 0) { // the same sound twice, so a plain crossfade keeps the level
            L = lerpf(cleanL, wl, mix);
            R = lerpf(cleanR, wr, mix);
            if (dirtType == 4) dirt.transport(L, R, mix);
            return;
        }
        // equal-power-ish dry/wet
        const float dry = fcos(mix * kPi * 0.5f), wet = fsin(mix * kPi * 0.5f);
        L = inL * dry * dryG + wl * wet;
        R = inR * dry * dryG + wr * wet;
    }
};

} // namespace cx
