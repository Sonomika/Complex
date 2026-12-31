// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The cycler: the west coast style looping shape that modulates everything, with uncertainty.
#pragma once

#include "../Params.h"
#include "Math.h"

namespace cx {

struct Cycler {
    float phase = 0, periodMul = 1, ampMul = 1, shapeOff = 0, widthOff = 0, out = 0;
    float uni = 0;        // the output as a 0 .. 1 shape
    float syncPeriod = 0; // > 0: tempo sync, seconds per cycle (replaces the speed scale)
    float lockPhase = -1; // >= 0: follow the host's beat position exactly (transport running)
    bool wrapped = false; // true on the sample a new cycle starts
    bool running = true;  // false once a one-shot (key trig) cycle has finished
    Rng rng;

    bool whole = false;
    bool once = false; // one cycle for every reset, as long as the speed says
    void reset()
    {
        phase = 0;
        running = true;
        newCycle(once); // one that runs once has only this moment to be unsure
    }
    void trigger()
    {
        reset();
        wrapped = true;
    } // one cycle, like an envelope
    // Each cycle draws its own luck; how far that takes it is up to the uncertainty amounts, which are heard at once.
    float luck[4] = {0, 0, 0, 0}, used[4] = {0, 0, 0, 0};
    void newCycle(bool unsure = true)
    {
        for (int k = 0; k < 4; ++k) luck[k] = unsure ? (k < 3 ? rng.bi() : rng.uni()) : 0.0f;
        apply(used);
    }
    void apply(const float* u) // {speed, cycle, width, height}
    {
        for (int k = 0; k < 4; ++k) used[k] = u[k];
        periodMul = fexp2(luck[0] * used[0] * 1.6f);
        shapeOff = luck[1] * used[1] * 0.5f;
        widthOff = luck[2] * used[2] * 0.8f;
        ampMul = 1.0f - used[3] * luck[3];
    }
    // the same as a move of the speed dial
    float speedOff() const { return -luck[0] * used[0] * 1.6f / (5.0f * 2.3219281f); }
    // the cycle slider, top to bottom: LFO shapes up top, percussive envelopes at the bottom
    // b = the width point: each shape has a point that width moves; b = 0.5 gives the standard shapes
    static float shapeAt(int i, float p, float b = 0.5f)
    {
        b = clampf(b, 0.04f, 0.96f);
        switch (i) {
        case 0: return frac(p * 4.0f) < b ? 1.0f : -1.0f; // burst: duty of each pulse
        case 1: return p < b ? 1.0f : -1.0f;              // square: duty cycle
        case 2: return p < 0.7f * b ? 1.0f : -1.0f;       // pulse: narrower duty
        case 3:
            return p < b ? -1.0f + 2.0f * p / b
                         : 1.0f - 2.0f * (p - b) / (1.0f - b); // triangle: rises to its peak (the point), falls back
        case 4: return p < b ? -1.0f + p / b : (p - b) / (1.0f - b);        // rise: bend point
        case 5: return p < b ? 1.0f - p / b : -(p - b) / (1.0f - b);        // fall: bend point
        case 6: return (p > 0.06f && p < 0.06f + 0.98f * b) ? 1.0f : -1.0f; // gate: how long it holds
        default: return p < 0.12f * b ? 1.0f : -1.0f;                       // trigger: spike length
        }
    }
    // where the width point sits on each shape (for the dot on the display)
    static void pointAt(int i, float b, float& x, float& y)
    {
        b = clampf(b, 0.04f, 0.96f);
        switch (i) {
        case 0:
            x = b * 0.25f;
            y = 1;
            break;
        case 1:
            x = b;
            y = -1;
            break; // square: where it drops (marks the bottom of the drop)
        case 2:
            x = 0.7f * b;
            y = -1;
            break;
        case 3:
            x = b;
            y = 1;
            break; // triangle: the peak
        case 4:
        case 5:
            x = b;
            y = 0;
            break;
        case 6:
            x = 0.06f + 0.98f * b;
            y = -1;
            break;
        default:
            x = 0.12f * b;
            y = 1;
            break;
        }
    }
    static float evalAt(float shape01, float p, float b)
    {
        const float s = (1.0f - clampf(shape01, 0, 1)) * 7.0f;
        const int i = std::min(6, (int)s);
        const float f = s - (float)i;
        return lerpf(shapeAt(i, p, b), shapeAt(i + 1, p, b), f);
    }
    // speed01 at the bottom (key trig zone) = one cycle per trigger. width moves each shape's point.
    float tick(float dt, float speed01, float shape01, float shape2, float mix, float width01, const float* u)
    {
        wrapped = false;
        if (u[0] != used[0] || u[1] != used[1] || u[2] != used[2] || u[3] != used[3]) apply(u);
        const bool oneShot = once || speed01 < kKeyTrigZone;
        if (running && !oneShot && lockPhase >= 0) { // locked to the song position
            if (lockPhase < phase - 0.5f) {
                wrapped = true;
                newCycle();
            }
            phase = lockPhase;
        } else if (running) {
            const float period =
                speed01 < kKeyTrigZone ? 1.0f : (syncPeriod > 0 ? syncPeriod : cyclerPeriod(speed01)) * periodMul;
            phase += dt / period;
            if (phase >= 1.0f) {
                if (oneShot) {
                    phase = 1.0f;
                    running = false;
                } else {
                    phase -= ffloor(phase);
                    wrapped = true;
                    newCycle();
                }
            }
        } else if (!oneShot) {
            running = true;
            phase = 0;
        }
        const float b = clampf(width01 + widthOff, 0.0f, 1.0f); // width = the shape's point
        const float p = std::min(phase, 0.9999f);
        float sh = clampf(shape01 + shapeOff, 0, 1), sh2 = clampf(shape2 + shapeOff, 0, 1);
        if (whole) { // one shape or the next, nothing in between
            sh = std::round(sh * 7) / 7;
            sh2 = std::round(sh2 * 7) / 7;
        }
        float v = mix > 0.001f ? lerpf(evalAt(sh, p, b), evalAt(sh2, p, b), mix) : evalAt(sh, p, b);
        if (once && !running) v = -1; // over: at rest, whatever the shape ends on
        out = v * ampMul;
        uni = (0.5f + 0.5f * v) *
              ampMul; // the same shape standing on the floor: 0 at the bottom, whatever the height rolls
        return out;
    }
    static float periodFor(float speed01)
    {
        if (speed01 < kKeyTrigZone) return 1.0f;
        return cyclerPeriod(speed01);
    }
};

} // namespace cx
