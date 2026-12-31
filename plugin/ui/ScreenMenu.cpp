// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The right-click menus of the screen and the preset browser.
#include "Panel.h"

START_NAMESPACE_DISTRHO

namespace {
constexpr int kCtxSaveNew = 4, kCtxTags = 5;
}

std::vector<int> ComplexUI::ctxItems() const
{
    std::vector<int> v;
    if (ctxBrowser) {
        if (ctxPreset < presetTotal()) {
            v.push_back(2);
            v.push_back(kCtxTags);
        }
        v.push_back(3);
    } else {
        v.push_back(0);
        if (lockCount()) v.push_back(1);
        v.push_back(kCtxSaveNew);
        v.push_back(3);
    }
    return v;
}

int ComplexUI::ctxAt(float x, float y) const
{
    if (x < ctxX || x > ctxX + ctxW() || y < ctxY + 2) return -1;
    const int i = (int)((y - ctxY - 2) / kCtxRow);
    return i < ctxCount() ? i : -1;
}

void ComplexUI::ctxPick(int i)
{
    const std::vector<int> items = ctxItems();
    if (i < 0 || i >= (int)items.size()) return;
    switch (items[i]) {
    case 0:
        if (armMode != kArmNone) disarm(false);
        assignPage = voicePage = false;
        loadPreset(0);
        flash("init");
        break;
    case 1:
        std::fill(locked, locked + kParamCount, false);
        sendLocks();
        flash("all unlocked");
        break;
    case 2: toggleFav(ctxPreset); break;
    case 3: openPresetFolder(); break;
    case kCtxSaveNew: store(true); break;
    case kCtxTags:
        tagPage = true;
        tagging = ctxPreset;
        break;
    }
}

void ComplexUI::drawCtx()
{
    const std::vector<int> items = ctxItems();
    const char* const t[kCtxTags + 1] = {"init",
                                         "unlock all",
                                         ctxBrowser && isFav(ctxPreset) ? "remove favourite" : "add favourite",
                                         "open presets folder",
                                         "save as new",
                                         "edit tags"};
    const int n = (int)items.size();
    const float W2 = ctxW(), h = n * kCtxRow + 4;
    beginPath();
    roundedRect(ctxX + 2, ctxY + 3, W2, h, 4);
    fillColor(tint(Color(0, 0, 0, 0.3f)));
    fill();
    beginPath();
    roundedRect(ctxX, ctxY, W2, h, 4);
    fillColor(tint(Color(16, 16, 22)));
    fill();
    strokeColor(tint(Color(52, 124, 214)));
    strokeWidth(1);
    stroke();
    for (int i = 0; i < n; ++i) {
        const float ry = ctxY + 2 + i * kCtxRow;
        if (i == ctxHover) {
            beginPath();
            roundedRect(ctxX + 2, ry, W2 - 4, kCtxRow, 2);
            fillColor(tint(Color(52, 124, 214)));
            fill();
        }
        label(ctxX + 9, ry + kCtxRow * 0.5f, t[items[i]], 12, ALIGN_LEFT | ALIGN_MIDDLE, tint(Color(225, 232, 245)));
    }
}

END_NAMESPACE_DISTRHO
