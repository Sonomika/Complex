// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The hardware knobs, kept beside the other settings, so they are the same in every song: a line for each, "74
// lpg_open".
#pragma once
#include "../engine/Links.h"
#include "Folder.h"
#include <cstring>

inline std::string linkFile()
{
    return systemFolder(false) + "/Sonomika/Complex/midi.txt";
}
inline void readLinks(cx::Links& l)
{
    FILE* f = openUtf8(linkFile(), "rb");
    if (!f) return;
    int cc = 0;
    char name[64];
    while (std::fscanf(f, "%d %63s", &cc, name) == 2)
        for (uint32_t i = 0; cx::linkable(cc) && i < kParamCount; ++i)
            if (!P(i).output && !std::strcmp(P(i).symbol, name)) l.link(cc, i);
    std::fclose(f);
}
inline bool writeLinks(const cx::Links& l)
{
    makeFolders(systemFolder(false) + "/Sonomika/Complex");
    FILE* f = openUtf8(linkFile(), "wb");
    if (!f) return false;
    for (int cc = 0; cc < 128; ++cc)
        if (l.to[cc] >= 0) std::fprintf(f, "%d %s\n", cc, P((uint32_t)l.to[cc]).symbol);
    return std::fclose(f) == 0;
}
