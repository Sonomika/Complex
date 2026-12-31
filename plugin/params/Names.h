// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// What Complex calls its settings, in the host and on the panel: as in the table, but with words of its own for a few
// things. The symbols that songs and presets are saved with stay the same.
#pragma once
#include "../Params.h"
#include <cstring>
#include <string>

inline std::string plainName(uint32_t i)
{
    static const char* const words[][2] = {
        {"Uncertainty", "Wander"}, {"Cycler", "Cycle"}, {"cycler", "cycle"}, {"XLFO", "LFO"}, {"xlfo", "lfo"}};
    if (i == pCtrlLevel) return "Filter Cutoff";
    if (i == pFilterBase) return "Filter Cutoff (Env 1)";
    if (i == pLpgRes) return "Filter Resonance";
    if (i == pXShape) return "LFO Steps"; // (the wave of the lfo has the other name)
    std::string s = P(i).name;
    for (const auto& w : words)
        for (size_t at = s.find(w[0]); at != std::string::npos; at = s.find(w[0], at + std::strlen(w[1])))
            s.replace(at, std::strlen(w[0]), w[1]);
    return s;
}
