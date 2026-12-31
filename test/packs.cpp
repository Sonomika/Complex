// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The preset folder with packs in it: what comes with the synth is put there once, sounds the same from its file, and
// nothing of the user's is written over
#include "../plugin/presets/Packs.h"
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s: %s\n", ok ? "PASS" : "FAIL", what); bad += !ok; }
static std::vector<PackPreset> look(const std::string& d) { std::vector<PackPreset> p; findPacks(d, p); return p; }
int main()
{
    const std::string t = "/tmp/packs-test", dir = t + "/Docs é/Sonomika/Complex", set = t + "/settings";
    if (std::system(("rm -rf '" + t + "'").c_str())) return 1;
    unpackPresets(dir, set);
    std::vector<PackPreset> p = look(dir);
    check(p.size() == kPresetCount - 1, "all of them are there");
    size_t same = 0, tagged = 0;
    for (PackPreset& q : p) {
        uint32_t i = 1;
        while (i < kPresetCount && !(q.folder == kPresets[i].category && q.name == kPresets[i].name)) ++i;
        if (i == kPresetCount || !readPack(q)) continue;
        std::vector<float> a = builtIn(i), b = q.vals;
        runSteps(b.data());
        bool ok = true;
        for (uint32_t k = 0; k < kParamCount; ++k)
            if (!P(k).output) ok = ok && std::fabs(a[k] - b[k]) <= 1e-5f * (P(k).max - P(k).min);
        same += ok, tagged += q.tags == kPresetTags[i];
    }
    check(same == p.size(), "each the same from its file");
    check(tagged == p.size(), "with its tags");
    check(p[0].folder == kCategories[1] && p.back().folder == "West Coast", "kinds of sound first, then the packs");
    // the user deletes one, changes one, and has a pack in a folder of its own
    deleteFile(p[0].path);
    PackPreset mine = p[1];
    readPack(mine);
    mine.vals[pCPitch] = 0.123f;
    writePack(mine.path, mine.name, mine.vals, 0);
    makeFolders(dir + "/A zip/Alpha pack");
    writePack(dir + "/A zip/Alpha pack/One.complex", "One", builtIn(1), 3);
    unpackPresets(dir, set);
    std::vector<PackPreset> q = look(dir);
    check(q.size() == p.size(), "what is deleted stays deleted, a new pack is found");
    check(!fileExists(p[0].path), "it did not come back");
    PackPreset again = mine;
    again.read = false;
    check(readPack(again) && std::fabs(again.vals[pCPitch] - 0.123f) < 1e-6f, "a changed one is left alone");
    bool alpha = false;
    for (size_t i = 0; i < q.size(); ++i) alpha = alpha || (q[i].folder == "Alpha pack" && q[i].name == "One" && i + 1 < q.size() && q[i + 1].folder == "West Coast");
    check(alpha, "in its place, by name");
    // everything thrown away: they come back
    if (std::system(("rm -rf '" + dir + "'").c_str())) return 1;
    unpackPresets(dir, set);
    check(look(dir).size() == kPresetCount - 1, "an empty folder is filled again");
    // a folder that can't be written
    FILE* f = fopen((t + "/blocked").c_str(), "wb");
    fclose(f);
    unpackPresets(t + "/blocked/x", t + "/blocked/s");
    check(look(t + "/blocked/x").empty(), "a folder that can't be used does no harm");
    printf("%s\n", bad ? "FAIL" : "ALL PASS");
    return bad != 0;
}
