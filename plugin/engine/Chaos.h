// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Three chaotic modulators: Lorenz, Roessler and the logistic map.
#pragma once

#include "Math.h"

namespace cx {

struct Chaos {
    double x = 0.1, y = 0.0, z = 0.0;
    float lx = 0.4f, out = 0, tgt = 0, timer = 0;
    float tick(int type, float rate01, float dt)
    {
        const float speed = 0.05f * fpow(400.0f, clampf(rate01, 0, 1)); // 0.05 .. 20
        if (type == 0) {
            const double h = speed * dt * 0.6;
            const double dx = 10.0 * (y - x), dy = x * (28.0 - z) - y, dz = x * y - 8.0 / 3.0 * z;
            x += dx * h;
            y += dy * h;
            z += dz * h;
            out = clampf((float)(x / 20.0), -1, 1);
        } else if (type == 1) {
            const double h = speed * dt * 4.0;
            const double dx = -y - z, dy = x + 0.2 * y, dz = 0.2 + z * (x - 5.7);
            x += dx * h;
            y += dy * h;
            z += dz * h;
            out = clampf((float)(x / 11.0), -1, 1);
        } else {
            timer -= dt * speed * 4.0f;
            if (timer <= 0) {
                timer += 1;
                lx = 3.99f * lx * (1 - lx);
                if (lx <= 0 || lx >= 1) lx = 0.37f;
                tgt = lx * 2 - 1;
            }
            out += (tgt - out) * 0.004f;
        }
        if (!std::isfinite(x) || std::fabs(x) > 1e3) {
            x = 0.1;
            y = z = 0;
        }
        return out;
    }
};

} // namespace cx
