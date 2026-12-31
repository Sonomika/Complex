// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The volumes for presets/LevelTrim.h that bring presets to the mark, from the given one on: levels.cpp 482
#define COMPLEX_LEVELS // the table may be shorter than the presets while this makes the rest of it
#include "../plugin/presets/Loudness.h"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
int main(int argc, char** argv)
{
    const uint32_t from = argc > 1 ? (uint32_t)std::atoi(argv[1]) : kPresetCount;
    std::vector<float> trim(kPresetCount, 1.0f);
    std::vector<char> good(kPresetCount, 1);
    const auto some = [&](uint32_t first) {
        for (uint32_t i = first; i < kPresetCount; i += 2) {
            std::vector<float> v(kParamCount);
            applyPreset(i, [&](uint32_t k, float x) { v[k] = x; });
            runSteps(v.data());
            playedByKeys(v.data());
            good[i] = loudness::level(v.data());
            trim[i] = v[pVolume] / P(pVolume).def;
        }
    };
    std::thread other(some, from + 1);
    some(from);
    other.join();
    for (uint32_t i = from; i < kPresetCount; ++i) {
        std::printf("%.3ff,%s", trim[i], (i - from) % 14 == 13 ? "\n" : " ");
        if (!good[i]) std::fprintf(stderr, "too quiet: %s\n", kPresets[i].name);
    }
    std::puts("");
}
