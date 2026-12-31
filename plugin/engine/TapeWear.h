// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// A worn strip of tape for one voice: how far its speed is off, and how much of the signal is getting through.
// The speed bends the oscillators' own pitch. Nothing is delayed and mixed back in, so it cannot flange.
#pragma once

#include "Math.h"
#include <cstdint>

namespace cx {

struct TapeWear {
    uint32_t seed = 1;
    float wowPhase = 0, flutPhase = 0;        // slow swing and the faint fast one on top
    float wander = 0, wanderTo = 0;           // slow random drift
    float rate = 0.6f;                        // of the swing: a new one each time round
    int wanderLeft = 0;                       // samples until the drift turns
    float gap = 1, dip = 0, dipTo = 0;        // seconds to the next dropout; how deep it is now and where it heads
    float dipLeft = 0, inK = 0.f, outK = 0.f; // seconds it still lasts; how fast it comes and goes
    float level = 0, levelTo = 0;             // the small unevenness between dropouts
    float lp = 0;

    void start(uint32_t s)
    {
        seed = s * 2654435761u + 12345u;
        wowPhase = uni();
        flutPhase = uni();
        gap = 0.3f + uni();
    }
    void reset() { lp = dip = dipTo = dipLeft = 0; }
    float uni() // 0 .. 1; its own dice, so the other random parts of the synth stay as they were
    {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return (float)(seed >> 8) * (1.0f / 16777216.0f);
    }

    // moves the tape on by one sample; returns the pitch error in semitones
    float tick(float amt, float sr)
    {
        const float dt = 1.0f / sr;
        wowPhase += rate * dt;
        if (wowPhase >= 1) {
            wowPhase -= 1;
            rate = 0.35f + 0.75f * uni();
        }
        flutPhase += 6.3f * dt;
        if (flutPhase >= 1) flutPhase -= 1;
        if (--wanderLeft <= 0) {
            wanderLeft = (int)(sr * (0.25f + 0.9f * uni()));
            wanderTo = 2 * uni() - 1;
            levelTo = uni();
        }
        const float slow = std::min(1.0f, 3.0f * dt);
        wander += (wanderTo - wander) * slow;
        level += (levelTo - level) * slow;

        // dropouts: now and then, sometimes a few close together
        if (dipLeft > 0) {
            dipLeft -= dt;
            dip += (dipTo - dip) * inK;
        } else {
            dip -= dip * outK;
            gap -= dt * (0.25f + 1.1f * amt);
            if (gap <= 0) {
                const float u = uni();
                dipTo = (0.25f + 0.75f * u * u) * std::min(1.0f, 0.35f + 0.8f * amt); // mostly shallow
                dipLeft = 0.03f + 0.16f * uni();
                inK = std::min(1.0f, dt / (0.004f + 0.016f * uni()));
                outK = std::min(1.0f, dt / (0.02f + 0.07f * uni()));
                gap = uni() < 0.3f ? 0.05f + 0.15f * uni() : 0.5f + 2.0f * uni();
            }
        }
        const float a = amt * std::sqrt(amt);
        return a * (0.16f * fsin(k2Pi * wowPhase) + 0.22f * wander - 0.12f * dip) +
               0.025f * amt * fsin(k2Pi * flutPhase);
    }

    // what is left of the signal: in a dropout the treble goes first, then the level
    float pass(float in, float amt, float sr)
    {
        const float hz = 15000.0f * fpow(0.045f, std::min(1.0f, dip * 1.1f)) * (1.0f - 0.55f * amt);
        lp += (in - lp) * std::min(1.0f, 1.0f - fexp(-k2Pi * hz / sr));
        return lp * (1.0f - 0.85f * dip) * (1.0f - 0.16f * amt * level);
    }
};

} // namespace cx
