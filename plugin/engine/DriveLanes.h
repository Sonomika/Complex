// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The drive of one voice, able to sound as two types at once: the two sides of a morph, or the type before the last
// change while it fades out. Mostly only one runs.
#pragma once

#include "VoiceDrive.h"

namespace cx {

struct DriveLanes {
    VoiceDrive d[2];
    int type[2] = {-1, -1};
    float weight[2] = {};

    void start(uint32_t no, float sr)
    {
        d[0].bent.start(no, sr);
        d[0].tape.start(no);
        d[0].os.init(sr);
        d[0].osDry.init(sr);
        d[1] = d[0];
    }
    // sets what sounds now; returns how far the speed error of tape and bent moves the pitch, in semitones
    float tick(int a, int b, float side, float amt, float mix, bool sounding, float sr)
    {
        if (side >= 1) a = b;
        const bool two = side > 0 && side < 1 && a != b;
        const int na = lane(a, two ? b : -1), nb = two ? lane(b, a) : na;
        const float step = sounding ? 1.0f / (0.03f * sr) : 1.0f;
        float wow = 0;
        for (int i = 0; i < 2; ++i) {
            const float want = two ? (i == na ? 1 - side : side) : (i == nb ? 1.0f : 0.0f);
            weight[i] = want > weight[i] ? std::min(want, weight[i] + step) : std::max(want, weight[i] - step);
            if (weight[i] <= 0) continue;
            if (type[i] == 4)
                wow += weight[i] * d[i].tape.tick(amt, sr) * mix;
            else if (type[i] == 5)
                wow += weight[i] * d[i].bent.tick(amt, sr) * std::min(1.0f, 3 * mix);
        }
        return wow;
    }
    float process(float in, float amt, float tone, float mix, float sr)
    {
        float sum = 0, all = 0;
        for (int i = 0; i < 2; ++i)
            if (weight[i] > 0) {
                const float y = d[i].process(in, amt, type[i], tone, mix, sr);
                sum += weight[i] == 1 ? y : y * weight[i];
                all += weight[i];
            }
        return all == 1 ? sum : all > 0 ? sum / all : in;
    }

private:
    int lane(int t, int keep)
    {
        for (int i = 0; i < 2; ++i)
            if (type[i] == t) return i;
        int n = weight[1] < weight[0] ? 1 : 0;
        if (type[n] >= 0 && type[n] == keep) n = 1 - n;
        if (weight[1 - n] > 0) d[n] = d[1 - n]; // goes on from the state of the other
        type[n] = t;
        weight[n] = weight[1 - n] > 0 ? 0.0f : 1.0f;
        return n;
    }
};

} // namespace cx
