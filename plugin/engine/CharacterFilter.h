// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Filters with a character of their own, in place of the one in the low pass gate. The gate still opens and closes
// them: "open" is how far, 0 .. 1. All run at twice the sample rate, because most of them distort.
#pragma once

#include "Math.h"

namespace cx {

struct CharacterFilter {
    enum Kind { kGate, kLadder, kAcid, kScream, kSmooth, kBand, kThin, kVowel, kComb, kSnappy, kNotch, kKinds };
    static constexpr int kLen = 8192;
    static constexpr float kCombOctaves = 6.2f; // from closed to open

    float s[6] = {}, hp = 0, last = 0, fade = 1, damp = 0;
    float line[kLen] = {};
    int at = 0, kind = kGate;

    void clear()
    {
        for (float& v : s) v = 0;
        for (float& v : line) v = 0;
        hp = last = damp = 0;
        fade = 0;
    }

    float tick(float x, int which, float open, float octaves, float keys, float res, float sr)
    {
        if (which != kind) { // another filter: start it from silence and fade it in
            kind = which;
            clear();
        }
        const float sr2 = sr * 2.0f;
        // opening the thin one lets the bass in, so it moves the other way
        const float fc = clampf(kind == kThin ? 25.0f * fexp2((1.0f - open) * 8.6f - octaves + keys)
                                              : 25.0f * fexp2(open * 9.6f + octaves + keys),
                                16.0f, std::min(sr * 0.45f, 19000.0f));
        const float half = 0.5f * (last + x);
        last = x;
        float y;
        if (kind == kVowel)
            y = vowel(half, open + (octaves + keys) * 0.1f, res, sr2) +
                vowel(x, open + (octaves + keys) * 0.1f, res, sr2);
        else if (kind == kComb)
            y = 2.0f * comb(x, open + octaves * 0.1f + keys / kCombOctaves, res, sr);
        else {
            const float g = ftan(kPi * fc / sr2);
            y = step(half, g, res, sr2) + step(x, g, res, sr2);
        }
        if (fade < 1.0f) fade = std::min(1.0f, fade + 200.0f / sr);
        return y * 0.5f * fade;
    }

private:
    // a state variable filter: low and band pass
    static void svf(float x, float g, float k, float& a, float& b, float& low, float& band)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1;
        const float v3 = x - b;
        band = a1 * a + a2 * v3;
        low = b + g * band;
        a = 2 * band - a;
        b = 2 * low - b;
    }

    float step(float x, float g, float res, float sr2)
    {
        float low, band;
        switch (kind) {
        case kLadder: return ladder(x, g, res, false, sr2);
        case kAcid: return ladder(x, g, res, true, sr2);
        case kScream: { // two poles whose ring runs into a hard limit
            const float k = 1.9f - 2.35f * res;
            svf(1.6f * x, g, k, s[0], s[1], low, band);
            s[0] = clampf(s[0], -0.8f, 0.8f);
            return 0.75f * ftanh(1.7f * low);
        }
        case kSmooth: { // four clean poles
            float l2, b2;
            svf(x * (1.0f - 0.3f * res), g, 1.848f - 0.7f * res, s[0], s[1], low, band);
            svf(low, g, 0.765f - 0.69f * res, s[2], s[3], l2, b2);
            return 1.6f * ftanh(l2 * 0.625f);
        }
        case kBand: { // only what is around the cutoff
            const float k = 1.5f - 1.38f * res;
            svf(x, g, k, s[0], s[1], low, band);
            return 2.0f * ftanh(band * (0.55f + 1.3f * k));
        }
        case kSnappy: { // one pole, a transistor's edge; ring lifts what is around the cutoff
            const float G = g / (1.0f + g), in = ftanh(x * 1.15f) * 0.95f;
            const float v = (in - s[0]) * G, l1 = v + s[0];
            s[0] = l1 + v;
            const float w = (in - l1 - s[1]) * G, mid = w + s[1];
            s[1] = mid + w;
            return 1.25f * ftanh(l1 + 1.6f * res * mid);
        }
        case kNotch: { // all but what is around the cutoff; resonance makes the gap narrower
            const float k = 2.4f - 1.7f * res;
            svf(x, g, k, s[0], s[1], low, band);
            return 1.6f * ftanh((x - k * band) * 0.8f);
        }
        default: { // high pass: only what is above it
            const float k = 1.9f - 1.75f * res;
            svf(x, g, k, s[0], s[1], low, band);
            return 1.9f * ftanh((x - k * band - low) * 0.85f);
        }
        }
    }

    // four one-pole filters in a row, the end fed back to the start
    float ladder(float x, float g, float res, bool acid, float sr2)
    {
        const float G = g / (1.0f + g), k = acid ? 5.3f * res : 4.25f * res;
        const float in = 1.0f / (1.0f + g);
        const float S = in * (((s[0] * G + s[1]) * G + s[2]) * G + s[3]);
        float back = S;
        if (acid) { // the bass stays out of the ring: it squelches instead of swallowing the low end
            hp += (S - hp) * std::min(1.0f, 2.0f * kPi * 150.0f / sr2);
            back = S - hp;
        }
        const float drive = acid ? 1.9f : 1.25f;
        float u = (drive * x * (1.0f + (acid ? 0.35f : 0.5f) * k) - k * back) / (1.0f + k * G * G * G * G);
        u = acid ? ftanh(u + 0.12f) - 0.119f : ftanh(u); // a little lopsided
        float third = 0;
        for (int i = 0; i < 4; ++i) {
            const float v = (u - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            u = y;
            if (i == 2) third = y;
        }
        return acid ? 0.62f * (0.6f * third + 0.6f * u) : 1.1f * u;
    }

    // from "oo" through "oh", "ah" and "eh" to "ee" as it opens
    float vowel(float x, float open, float res, float sr2)
    {
        static const float f[5][3] = {
            {320, 800, 2250}, {450, 830, 2600}, {760, 1180, 2850}, {520, 1800, 2700}, {290, 2280, 3050}};
        static const float loud[3] = {1.0f, 0.75f, 0.42f};
        const float p = clampf(open, 0, 1) * 4.0f;
        const int i = std::min(3, (int)p);
        const float t = p - (float)i, k = 0.42f - 0.34f * res;
        float y = 0.06f * x;
        for (int n = 0; n < 3; ++n) {
            float low, band;
            const float hz = f[i][n] * (1.0f - t) + f[i + 1][n] * t;
            svf(x, ftan(kPi * hz / sr2), k, s[n * 2], s[n * 2 + 1], low, band);
            y += band * loud[n] * (0.35f + 1.1f * k);
        }
        return 1.5f * ftanh(1.25f * y);
    }

    // a short delay that rings like a string or a pipe
    float comb(float x, float open, float res, float sr)
    {
        const float hz = 45.0f * fexp2(clampf(open, 0, 1.1f) * kCombOctaves),
                    len = clampf(sr / hz, 4.0f, (float)kLen - 4);
        const float r = (float)at - len + (float)kLen;
        const int a = (int)r;
        const float t = r - (float)a, d = line[a & (kLen - 1)] * (1 - t) + line[(a + 1) & (kLen - 1)] * t;
        damp += (d - damp) * std::min(1.0f, 2.0f * kPi * 6500.0f / sr);
        const float back = 0.45f + 0.535f * res;
        const float y = ftanh(0.8f * x + back * damp);
        line[at] = y;
        at = (at + 1) & (kLen - 1);
        return y * (1.15f - 0.35f * res);
    }
};

} // namespace cx
