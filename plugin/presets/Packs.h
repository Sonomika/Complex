// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Packs: every folder inside the preset folder, one file per preset. The presets that come with the synth are put there
// the first time it opens, so all of them can be sorted, shared and deleted like any other file. Nothing here writes
// over a file that is already there.
#pragma once
#include "Folder.h"
#include "TagTable.h"
#include "Tags.h"
#include "Tools.h"
#include <set>

struct PackPreset {
    std::string folder, name; // as shown: the folder it is in, and its file's name
    std::string path;         // the whole path
    bool read = false;
    std::vector<float> vals;
    uint64_t tags = 0;
};

static_assert(sizeof(kPresetTags) / sizeof(kPresetTags[0]) == kPresetCount, "run test/tags.cpp gen");

// a preset that comes with the synth, as it goes on the panel
inline std::vector<float> builtIn(uint32_t index)
{
    std::vector<float> v(kParamCount);
    for (uint32_t i = 0; i < kParamCount; ++i) v[i] = P(i).def;
    applyPreset(index, [&](uint32_t i, float x) { v[i] = x; });
    runSteps(v.data());
    if (index) playedByKeys(v.data());
    v[pMorph] = 0;
    for (uint32_t i = 0; i < kParamCount; ++i) v[i] = std::max(P(i).min, std::min(P(i).max, v[i]));
    return v;
}

// the same file as a preset of the user's, with its tags. What is off is left out: most of the matrix
inline bool writePack(const std::string& path, const std::string& name, const std::vector<float>& vals, uint64_t tags)
{
    FILE* f = openUtf8(path, "wb");
    if (!f) return false;
    std::fprintf(f, "#c0mpl3x-presets v11\n%s|tags=", name.c_str());
    bool first = true;
    for (int k = 0; k < tags::kCount; ++k)
        if (tags & tags::bit(k)) {
            std::fprintf(f, "%s%s", first ? "" : " ", tags::kNames[k]);
            first = false;
        }
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output && !(vals[i] == 0 && unsaidValue(i) == 0)) std::fprintf(f, ",%s=%g", P(i).symbol, vals[i]);
    std::fprintf(f, "\n");
    const bool ok = !std::ferror(f);
    return std::fclose(f) == 0 && ok;
}

inline bool readPack(PackPreset& p)
{
    if (p.read) return true;
    std::vector<UserPreset> in;
    if (!readPresetFile(p.path, in) || in.empty()) return false;
    p.vals = in[0].vals;
    p.tags = 0;
    const std::string words = " " + in[0].tags + " ";
    for (int k = 0; k < tags::kCount; ++k)
        if (words.find(std::string(" ") + tags::kNames[k] + " ") != std::string::npos) p.tags |= tags::bit(k);
    return p.read = true;
}

// where a kind of sound stands among the folders; the packs come after those, by name
inline uint32_t folderPlace(const std::string& name)
{
    for (uint32_t c = 0; c < kFirstPack; ++c)
        if (name == kCategories[c]) return c;
    return kFirstPack;
}

// every preset in a folder of the preset folder. A pack may sit in a folder of its own, as unpacking a zip can do
inline void findPacks(const std::string& dir, std::vector<PackPreset>& out, int deep = 0)
{
    for (const std::string& n : listFolders(dir)) {
        for (const std::string& f : listPresetFiles(dir + "/" + n)) {
            PackPreset p;
            p.folder = n;
            p.name = f;
            p.path = dir + "/" + n + "/" + f + kPresetExt;
            out.push_back(p);
        }
        if (deep < 2) findPacks(dir + "/" + n, out, deep + 1);
    }
    if (deep) return;
    std::stable_sort(out.begin(), out.end(), [](const PackPreset& a, const PackPreset& b) {
        const uint32_t x = folderPlace(a.folder), y = folderPlace(b.folder);
        return x != y ? x < y : lowerCase(a.folder) < lowerCase(b.folder);
    });
}

// Puts the presets that come with the synth in the folder: each of them once, so what is deleted stays deleted, and a
// new version only adds what is new. With no pack left at all they are all put back.
inline void unpackPresets(const std::string& dir, const std::string& settings)
{
    const std::string list = settings + "/unpacked.txt";
    std::set<std::string> had;
    std::vector<PackPreset> there;
    findPacks(dir, there);
    if (!there.empty())
        if (FILE* f = openUtf8(list, "rb")) {
            char line[256];
            while (std::fgets(line, sizeof(line), f)) {
                std::string s = line;
                while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
                had.insert(s);
            }
            std::fclose(f);
        }
    bool more = false;
    for (uint32_t i = 1; i < kPresetCount; ++i) {
        const std::string folder = dir + "/" + kPresets[i].category,
                          key = std::string(kPresets[i].category) + "/" + kPresets[i].name;
        if (had.count(key)) continue;
        const std::string path = folder + "/" + fileNameFor(kPresets[i].name) + kPresetExt;
        if (!fileExists(path)) {
            makeFolders(folder);
            if (!writePack(path, kPresets[i].name, builtIn(i), kPresetTags[i])) {
                deleteFile(path);
                continue;
            }
        }
        had.insert(key);
        more = true;
    }
    if (!more) return;
    makeFolders(settings);
    if (FILE* f = openUtf8(list, "wb")) {
        for (const std::string& s : had) std::fprintf(f, "%s\n", s.c_str());
        std::fclose(f);
    }
}
