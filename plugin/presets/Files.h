// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// User preset files: one preset per line, "name|symbol=value,symbol=value..."
#pragma once
#include "../Params.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdio>
#include <cstdlib>

struct UserPreset {
    std::string name;
    std::vector<float> vals;
    std::string file; // its file in the preset folder, without the ending
    std::string tags; // as written in the file, for the ones in packs
};

#ifdef _WIN32
inline std::wstring widenUtf8(const std::string& u) // no windows.h, which clashes with DPF's names
{
    std::wstring w;
    size_t i = 0;
    while (i < u.size()) {
        const unsigned char c = (unsigned char)u[i];
        uint32_t cp = c;
        int extra = 0;
        if (c >= 0xF0) {
            cp = c & 0x07;
            extra = 3;
        } else if (c >= 0xE0) {
            cp = c & 0x0F;
            extra = 2;
        } else if (c >= 0xC0) {
            cp = c & 0x1F;
            extra = 1;
        }
        ++i;
        for (int k = 0; k < extra && i < u.size(); ++k, ++i) cp = (cp << 6) | ((unsigned char)u[i] & 0x3F);
        if (cp >= 0x10000) {
            cp -= 0x10000;
            w += (wchar_t)(0xD800 + (cp >> 10));
            w += (wchar_t)(0xDC00 + (cp & 0x3FF));
        } else
            w += (wchar_t)cp;
    }
    return w;
}
#endif

// paths are UTF-8; on Windows files are opened by wide names, so any folder name works
inline FILE* openUtf8(const std::string& path, const char* mode)
{
#ifdef _WIN32
    return _wfopen(widenUtf8(path).c_str(), widenUtf8(mode).c_str());
#else
    return std::fopen(path.c_str(), mode);
#endif
}

// one patch as "symbol=value,symbol=value" (the same text as a preset file line after the name)
inline std::string patchText(const float* vals)
{
    std::string out;
    char b[64];
    for (uint32_t i = 0; i < kParamCount; ++i) {
        if (P(i).output) continue;
        std::snprintf(b, sizeof(b), "%s%s=%g", out.empty() ? "" : ",", P(i).symbol, vals[i]);
        out += b;
    }
    return out + ",patch_v=8";
}
template <class Fn> inline void parsePatchText(const char* text, Fn set)
{
    const std::string line = text ? text : "";
    float old[kParamCount] = {};
    bool any = false, hasAnalog = false; // sessions saved before v1.11: variation knobs -> analog
    const bool v8 = line.find("patch_v=") != std::string::npos; // sessions saved before v1.12 have the old gate shapes
    size_t q = 0;
    while (q < line.size()) {
        size_t c = line.find(',', q);
        if (c == std::string::npos) c = line.size();
        const std::string kv = line.substr(q, c - q);
        q = c + 1;
        const size_t eq = kv.find('=');
        if (eq == std::string::npos) continue;
        const std::string sym = kv.substr(0, eq);
        const float v = (float)std::atof(kv.c_str() + eq + 1);
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (sym == P(i).symbol) {
                if (isRetiredVoiceParam(i)) {
                    old[i] = v;
                    any = any || v != P(i).def;
                } else if (!P(i).output) {
                    const float cv = std::max(P(i).min, std::min(P(i).max, v));
                    set(i, (i == pGateShape && !v8) ? gateShapeV5toV6(cv) : cv);
                    if (i == pVAnalog) hasAnalog = true;
                }
                break;
            }
    }
    if (any && !hasAnalog) set(pVAnalog, std::max(0.0f, std::min(1.0f, analogFromOld(old))));
}

inline const std::unordered_map<std::string, uint32_t>& paramBySymbol()
{
    static const std::unordered_map<std::string, uint32_t> all = [] {
        std::unordered_map<std::string, uint32_t> m;
        for (uint32_t i = 0; i < kParamCount; ++i) m.emplace(P(i).symbol, i);
        return m;
    }();
    return all;
}

inline bool readPresetFile(const std::string& path, std::vector<UserPreset>& out)
{
    FILE* f = openUtf8(path, "rb");
    if (!f) return false;
    std::string all;
    char chunk[4096];
    size_t n;
    while ((n = std::fread(chunk, 1, sizeof(chunk), f)) > 0) all.append(chunk, n);
    std::fclose(f);
    int version = 1; // header "#c0mpl3x-presets vN"; files without one are old
    {
        const size_t h = all.find("#c0mpl3x-presets v");
        if (h == 0) version = std::atoi(all.c_str() + 18);
    }
    size_t pos = 0;
    while (pos < all.size()) {
        size_t end = all.find('\n', pos);
        if (end == std::string::npos) end = all.size();
        std::string line = all.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const size_t bar = line.find('|');
        if (bar == std::string::npos || bar == 0) continue;
        UserPreset up;
        up.name = line.substr(0, bar);
        up.vals.resize(kParamCount);
        for (uint32_t i = 0; i < kParamCount; ++i) up.vals[i] = unsaidValue(i);
        size_t q = bar + 1;
        while (q < line.size()) {
            size_t c = line.find(',', q);
            if (c == std::string::npos) c = line.size();
            const std::string kv = line.substr(q, c - q);
            q = c + 1;
            const size_t eq = kv.find('=');
            if (eq == std::string::npos) continue;
            const std::string sym = kv.substr(0, eq);
            if (sym == "tags") {
                up.tags = kv.substr(eq + 1);
                continue;
            }
            const auto at = paramBySymbol().find(sym);
            if (at == paramBySymbol().end() || P(at->second).output) continue;
            const uint32_t i = at->second;
            up.vals[i] = std::max(P(i).min, std::min(P(i).max, (float)std::atof(kv.c_str() + eq + 1)));
        }
        if (version < 10) up.vals[pVactrol] = releaseV9toV10(up.vals[pVactrol]);     // tight at the bottom (v10)
        if (version < 5) up.vals[pGateShape] = gateShapeV4toV5(up.vals[pGateShape]); // low-sustain shape added in v5
        if (version < 8) up.vals[pGateShape] = gateShapeV5toV6(up.vals[pGateShape]); // the gate shapes (v8)
        if (version < 11) burstV10toV11(up.vals[pGateShape], up.vals[pEnvWidth]);    // the first shape falls (v11)
        if (version < 7) {
            if (up.vals[pVAnalog] == 0) up.vals[pVAnalog] = analogFromOld(up.vals.data());
            for (uint32_t i = 0; i < kParamCount; ++i)
                if (isRetiredVoiceParam(i)) up.vals[i] = P(i).def;
        } // simplified voices
        if (version < 6) {
            up.vals[pCycPoint] = 0.5f * std::max(0.1f, std::min(1.0f, up.vals[pCycWidth]));
            up.vals[pCycWidth] = 1.0f;
        } // width became the shape point in v6
        if (version < 9 && fxIsCombo((int)up.vals[pFxType]) &&
            up.vals[pFx2Mix] == 0.0f) { // combined effect -> FX 1 + FX 2 (same pair)
            static const int a[21] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 6, 0, 0, 0, 0, 16, 18},
                             b2[21] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0};
            const int t = (int)up.vals[pFxType], m = up.vals[pFxMix] > 0 ? 1 : 0;
            up.vals[pFxType] = (float)a[t];
            if (t == 13 || t == 14 || t == 19 || t == 20) {
                up.vals[pFx2Type] = (float)(t == 13 || t == 20 ? 0 : b2[t]);
                up.vals[pFx2Mix] = up.vals[pFxMix] * 0.7f * m;
                up.vals[pFx2Size] = 0.45f;
            }
        }
        if (up.vals[pGatePress] > 0.5f) { // retired switch -> same behaviour through the matrix
            up.vals[pGatePress] = 0;
            if (up.vals[matParam(6, 6)] == 0.0f) up.vals[matParam(6, 6)] = 1.0f;
        }
        out.push_back(up);
    }
    return true;
}

inline bool writePresetFile(const std::string& path, const std::vector<UserPreset>& list)
{
    FILE* f = openUtf8(path, "wb");
    if (!f) return false;
    std::fprintf(f, "#c0mpl3x-presets v11\n"); // format/meaning version, so later versions can convert old presets
    for (const UserPreset& up : list) {
        std::fprintf(f, "%s|", up.name.c_str());
        bool first = true;
        for (uint32_t i = 0; i < kParamCount; ++i) {
            if (P(i).output) continue;
            std::fprintf(f, "%s%s=%g", first ? "" : ",", P(i).symbol, up.vals[i]);
            first = false;
        }
        std::fprintf(f, "\n");
    }
    const bool ok = !std::ferror(f);
    return std::fclose(f) == 0 && ok;
}
