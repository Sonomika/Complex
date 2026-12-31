// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the "keep fx" switch: on = morphing leaves everything about the effects alone, off = it all goes to b
#include "../plugin/Params.h"
#include <cstdio>
#include <string>
#include <vector>
int main()
{
    std::vector<float> a(kParamCount), b(kParamCount), o(kParamCount);
    for (uint32_t i = 0; i < kParamCount; ++i) a[i] = P(i).min, b[i] = P(i).max;
    int bad = 0, fx = 0;
    for (int keep = 0; keep < 2; ++keep) {
        a[pKeepFx] = keep;
        for (float m : {.3f, 1.f}) {
            morphParams(a.data(), b.data(), m, o.data());
            for (uint32_t i = 0; i < kParamCount; ++i) {
                if (P(i).output || i == pMorph || i == pBendRange || i == pMpe || i == pModCh2 || i == pKeepFx || i == pTune || i == pRandClose || P(i).min == P(i).max) continue;
                const bool same = o[i] == a[i], should = (keep && isFxParam(i)) || (m < .5f && P(i).kind != kCont);
                if (same != should && !(i == pGateShape || i == pCycSpeed)) printf("FAIL %s\n", P(i).symbol), ++bad;
            }
        }
    }
    for (uint32_t i = 0; i < kParamCount; ++i) {
        const bool named = std::string(P(i).name).find("FX") != std::string::npos || std::string(P(i).name).find("fx") != std::string::npos ||
                           std::string(P(i).name).find("Delay Tempo") != std::string::npos;
        if (named && !isFxParam(i) && i != pKeepFx) printf("not counted as fx: %s\n", P(i).name);
        fx += isFxParam(i);
    }
    printf("%d settings belong to the effects; %s\n", fx, bad ? "FAILED" : "ok");
    return bad != 0 || std::string(P(pKeepFx).symbol) != "morph_keep_fx";
}
