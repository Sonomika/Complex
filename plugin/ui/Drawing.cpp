// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Basic drawing: text and lines.
#include "Panel.h"

START_NAMESPACE_DISTRHO

void ComplexUI::label(float x, float y, const char* s, float size, int align, Color c)
{
    if (c.alpha <= 0.f) c = ink();
    s = say(s);
    save();
    translate(x, y);
    if (s == nullptr || s[0] == '\0') {
        restore();
        return;
    }
    fontFaceId(fBold);
    fontSize(size);
    textAlign(align);
    fillColor(c);
    text(0, 0, s, nullptr);
#ifdef COMPLEX_LINT
    {
        Rectangle<float> r;
        textBounds(0, 0, s, nullptr, r);
        const float sk = 0.f;
        lintText.push_back(
            {x + r.getX() - sk, y + r.getY(), x + r.getX() + r.getWidth() + sk, y + r.getY() + r.getHeight(), s});
    }
#endif
    restore();
}

void ComplexUI::line(float x0, float y0, float x1, float y1, float w, Color c)
{
    if (c.alpha <= 0.f) c = ink();
    beginPath();
    moveTo(x0, y0);
    lineTo(x1, y1);
    strokeColor(c);
    strokeWidth(w);
    stroke();
#ifdef COMPLEX_LINT
    if (std::hypot(x1 - x0, y1 - y0) > 60 && w >= 1.f)
        lintLines.push_back({std::min(x0, x1), std::min(y0, y1), std::max(x0, x1), std::max(y0, y1), ""});
#endif
}

float ComplexUI::norm(uint32_t p) const
{
    if (p == pFxType || p == pFx2Type) return (float)fxFamily((int)vals[p]) / (kFxFams - 1);
    const ParamInfo& i = P(p);
    return (vals[p] - i.min) / (i.max - i.min);
}

END_NAMESPACE_DISTRHO
