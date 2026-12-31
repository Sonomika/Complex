// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// A toy keyboard with wires soldered where they should not be, one per voice. Mostly it plays, a bit coarse; every so
// often something shorts: the clock jumps to another speed, the battery sags, a scrap of sound gets stuck, a bit sticks
// or the power sputters. Faults are short, and everything is scaled to the note's own level, so they end when it does.
#pragma once

#include "Filters.h"
#include "Math.h"
#include <cstdint>

namespace cx {

struct BentCircuit {
    enum Fault { None, Clock, Battery, Stuck, Bit, Sputter, kFaults };
    uint32_t seed = 1;
    int fault = None, was = None;
    float left = 0.4f, length = 1; // seconds of this state, still to go and in all
    float jump = 0, semis = 0;     // the clock's error, in semitones
    int mask = 8;                  // which bit is stuck
    float level = 0, caught = 0;   // of the note now, and when the loop was caught
    float hold = 0, holdPos = 1;
    DelayLine buf;
    float loop = 0, at = 0; // the stuck scrap: its length and where in it we are, in samples
    float sputPh = 0, sputHz = 30, gate = 1;

    void start(uint32_t s, float sr)
    {
        seed = s * 2246822519u + 977u;
        buf.init((int)(sr * 0.1f));
        left = 0.3f + uni();
    }
    void reset()
    {
        level = hold = 0;
        holdPos = gate = 1;
        fault = None;
        semis = 0;
        left = 0.3f;
        buf.clear();
    }
    float uni()
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return (float)(seed >> 8) * (1.0f / 16777216.0f);
    }

    void next(float amt, float sr)
    {
        was = fault;
        if (fault != None && uni() > 0.25f + 0.45f * amt) { // back to normal, for a while
            fault = None;
            left = (0.25f + 1.5f * uni()) * fpow(0.07f, amt) * 2.2f;
        } else {
            static const float jumps[8] = {12, 7, -5, -12, 5, 19, -24, 3};
            fault = 1 + std::min((int)kFaults - 2, (int)(uni() * (kFaults - 1)));
            left = (0.05f + 0.22f * uni()) * (0.7f + 0.8f * amt);
            const float u = uni();
            jump = jumps[(int)(u * (2.999f + 5.0f * amt))]; // the wilder ones only when turned up
            mask = 1 << (1 + (int)(uni() * (1.5f + 1.49f * amt)));
            loop = std::floor(sr * (0.006f + 0.05f * uni() * uni()));
            at = 0;
            caught = std::max(level, 1e-4f);
            sputHz = 14 + 60 * uni();
        }
        length = left;
    }

    // moves on by one sample; returns the pitch error in semitones
    float tick(float amt, float sr)
    {
        left -= 1.0f / sr;
        if (left <= 0) next(amt, sr);
        const float t = 1 - left / length;
        const float to = fault == Clock ? jump : fault == Battery ? -(2 + 9 * amt) * t * t : 0;
        semis += (to - semis) * std::min(1.0f, 700.0f / sr); // a clock takes a moment to follow
        return semis;
    }

    float run(float in, float amt, float sr)
    {
        const float now = std::fabs(in);
        level = now > level ? now : level + (now - level) * std::min(1.0f, 22.0f / sr);
        if (level < 1e-5f) return in;
        float x = in;
        if (fault == Stuck) {
            // round and round the last scrap, its ends softened a little, no louder than the note is by now
            const float p = at / loop, edge = std::min(1.0f, 40.0f * std::min(p, 1 - p));
            x = buf.tapInt((int)(loop - at)) * edge * std::min(1.0f, level / caught);
            at += 1;
            if (at >= loop) at = 0;
        } else
            buf.push(in);

        // the converter: few bits and a slow clock, both relative to the note
        const float hz = 26000.0f * fpow(0.24f, amt) * (fault == Battery ? 0.45f : 1.0f) * fexp2(semis / 24.0f);
        holdPos += std::min(1.0f, hz / sr);
        if (holdPos >= 1) {
            holdPos -= ffloor(holdPos);
            const float steps = 64.0f * fpow(0.14f, amt);
            int q = (int)std::lround(clampf(x / level, -1, 1) * steps);
            if (fault == Bit) q = q < 0 ? -((-q) ^ mask) : q ^ mask;
            hold = clampf((float)q / steps, -1.4f, 1.4f);
        }
        float y = hold * level;
        sputPh = frac(sputPh + sputHz / sr);
        const float open = fault == Sputter && sputPh > 0.45f ? 0.0f : 1.0f;
        gate += (open - gate) * std::min(1.0f, 2500.0f / sr);
        return y * gate;
    }
};

} // namespace cx
