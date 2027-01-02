// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// factory presets come without effects, with the usual delay and reverb waiting at zero mix. The Wet pack is the other
// way round: each has an effect on.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <cstring>
#include <vector>
int main()
{
    int bad = 0;
    for (uint32_t k = 0; k < kPresetCount; ++k) {
        std::vector<float> v(kParamCount);
        applyPreset(k, [&](uint32_t i, float x) { v[i] = x; });
        bool ok = v[pFxMix] == 0 && v[pFx2Mix] == 0 && v[pFxType] == kDelayType && v[pFx2Type] == P(pFx2Type).def;
        for (uint32_t s = 0; s < kMatSrc; ++s) ok &= v[matParam(s, 15)] == 0 && v[matParam(s, 16)] == 0;
        if (!std::strcmp(kPresets[k].category, "Wet")) ok = v[pFxMix] > 0 || v[pFx2Mix] > 0;
        if (!ok) printf("FAIL %s\n", kPresets[k].name), ++bad;
    }
    printf("%u presets, %d wrong\n", kPresetCount, bad);
    return bad != 0;
}
