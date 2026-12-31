// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The screen: scope, values, shapes, uncertainty and assign pages, and the level meter.
#include "Panel.h"

START_NAMESPACE_DISTRHO

bool ComplexUI::screenMode() const
{
    return !naming && (voicePage || assignPage || armMode == kArmUncert || armMode == kArmAssign);
}

bool ComplexUI::overScreenX(float x, float y) const
{
    return screenMode() && std::fabs(x - kLcdX - kXAt) < 11 && y >= kLcdY && y < kLcdY + 19;
}

void ComplexUI::closeScreenMode()
{
    if (armMode == kArmUncert || armMode == kArmAssign) disarm(true);
    voicePage = assignPage = false;
    readName.clear();
    message.clear();
    repaint();
}

void ComplexUI::flash(const std::string& m, int ms)
{
    message = m;
    messageUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
}

bool ComplexUI::uncPageShown() const
{
    const bool readout = !readName.empty() && std::chrono::steady_clock::now() < readUntil;
    return !naming && message.empty() &&
           ((armMode == kArmUncert && !readout) || (readout && readParam >= pUncSpeed && readParam <= pUncHeight));
}

END_NAMESPACE_DISTRHO
