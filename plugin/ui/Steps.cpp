// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The eight steps of the xlfo.
#include "Panel.h"

START_NAMESPACE_DISTRHO

float ComplexUI::stepSemis() const
{
    return 24.f * vals[matParam(1, 2)];
}

void ComplexUI::setStep(const Ctl& c, float y)
{
    float v = 1.f - (y - c.y) / c.a;
    v = std::max(0.f, std::min(1.f, v));
    if (c.val < 8) {
        v = v * 2 - 1;
        const float s = std::fabs(stepSemis());
        if (s >= 1.f)
            v = std::max(-1.f, std::min(1.f, std::round(v * s) / s));
        else if (std::fabs(v) < 0.04f)
            v = 0;
    } else if (v < 0.06f)
        v = 0;
    setParam(c.p, v);
    showValue(c.p);
}

END_NAMESPACE_DISTRHO
