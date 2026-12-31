// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The six kinds of voice drive as an effect on the whole sound, in stereo, with gain stages: how hot the sound goes in,
// up to three of them in a row, and the level that comes out.
#pragma once

#include "Reverb.h"
#include "VoiceDrive.h"

namespace cx {

inline float stageDb(float v)
{
    return (v - 0.5f) * 36.0f;
} // the input and output knobs: -18 .. +18 dB
inline int stageCount(float v)
{
    return 1 + std::min(2, (int)(v * 2.999f));
}

struct Distortion {
    static constexpr int kStages = 3;
    float sr = 48000;
    VoiceDrive d[kStages][2];
    float on[kStages] = {1, 0, 0}; // stages fade in and out
    DelayLine strip[2];            // tape only: the speed bends the whole sound, dry included, so nothing can flange
    float lag = 0, bend = 0;

    void init(float rate)
    {
        sr = rate;
        for (int s = 0; s < kStages; ++s)
            for (int c = 0; c < 2; ++c) { // the same dice left and right: a fault stays in the middle
                d[s][c].bent.start(701 + s, sr);
                d[s][c].tape.start(701 + s);
                d[s][c].os.init(sr);
                d[s][c].osDry.init(sr);
            }
        for (auto& l : strip) l.init((int)(sr * 0.05f));
        clear();
    }
    void clear()
    {
        for (int s = 0; s < kStages; ++s) wake(s);
        for (auto& l : strip) l.clear();
        lag = 0;
        on[0] = 1;
        on[1] = on[2] = 0;
    }
    // a chord is hotter than one voice, so it is squashed more: this gives the level back (test/distortion.cpp)
    static float lift(int type, float amt)
    {
        static const float db[6][4] = {{0, 0.8f, 3.2f, 4.6f}, {0, 3, 4.5f, 5}, {0, 0, 4, 5.4f},
                                       {0, 0, 0.6f, 1.6f},    {0, 0, 2, 3.8f}, {0, 0, 0.6f, 1.6f}};
        const float* d = db[type];
        const float x = amt < 0.3f   ? lerpf(d[0], d[1], amt / 0.3f)
                        : amt < 0.6f ? lerpf(d[1], d[2], (amt - 0.3f) / 0.3f)
                                     : lerpf(d[2], d[3], (amt - 0.6f) / 0.4f);
        return fpow(10.0f, x / 20);
    }
    void wake(int s)
    {
        for (VoiceDrive& v : d[s]) {
            v.reset();
            v.os.clear();
            v.osDry.clear();
        }
    }
    // l, r: in and distorted; dryL, dryR: the clean sound, kept in step with it
    void process(int type, float& l, float& r, float amt, float mix, const FxAdv& a, float& dryL, float& dryR)
    {
        const int want = stageCount(a.pre);
        const float gin = fpow(10.0f, stageDb(a.decay) / 20), gout = fpow(10.0f, stageDb(a.p1) / 20);
        // hardly driven, the gain is taken off again; driven, the ceiling holds the level
        const float after = lift(type, amt) * gout / (gin > 1 ? lerpf(gin, 1.0f, std::min(1.0f, amt * 4)) : 1.0f);
        const float fade = 1.0f / (0.012f * sr);
        float x[2] = {l * gin, r * gin}, dry[2] = {l, r};
        bend = 0;
        for (int s = 0; s < kStages; ++s) {
            if (s >= want && on[s] <= 0) continue;
            if (on[s] <= 0) wake(s);
            on[s] = clampf(on[s] + (s < want ? fade : -fade), 0, 1);
            if (type == 4) {
                bend += d[s][0].tape.tick(amt, sr);
                d[s][1].tape = follow(d[s][1].tape, d[s][0].tape);
            }
            for (int c = 0; c < 2; ++c) {
                VoiceDrive& v = d[s][c];
                if (type == 5) v.bent.tick(amt, sr);
                x[c] = lerpf(x[c], v.process(x[c], amt, type, 0.5f, 1.0f, sr), on[s]);
                if (mix < 0.999f) dry[c] = lerpf(dry[c], v.osDry.run(dry[c], [](float y) { return y; }), on[s]);
            }
        }
        l = x[0] * after;
        r = x[1] * after;
        dryL = dry[0];
        dryR = dry[1];
    }
    // the tape's uneven speed, on the finished mix: it runs a little ahead or behind
    void transport(float& l, float& r, float mix)
    {
        lag += (1.0f - fexp2(bend / 12.0f)) - lag * 0.8f / sr;
        const float back = std::max(3.0f, mix * (0.009f * sr + clampf(lag, -0.008f * sr, 0.03f * sr)));
        strip[0].push(l);
        strip[1].push(r);
        l = strip[0].tap(back);
        r = strip[1].tap(back);
    }
    static TapeWear follow(const TapeWear& mine, const TapeWear& other) // one tape, two tracks
    {
        TapeWear t = other;
        t.lp = mine.lp;
        return t;
    }
};

} // namespace cx
