// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The preset folder: moving out of the old single file, odd names, and a move that can't finish.
#include "../plugin/presets/Folder.h"
#include <set>
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s: %s\n", ok ? "PASS" : "FAIL", what); bad += !ok; }
int main(int c, char** v)
{
    const std::string t = c > 2 ? v[2] : "/tmp/folder-test", dir = t + "/Docs é/Sonomika/Complex", old = t + "/old";
    for (const std::string& f : listPresetFiles(dir)) deleteFile(dir + "/" + f + kPresetExt);
    makeFolders(old);
    const std::string file = old + "/user-presets.txt";
    std::vector<UserPreset> a;
    if (c > 1) readPresetFile(v[1], a); // someone's real file
    const size_t real = a.size();
    for (const char* n : {"Same", "same", "a/b: c?", "con", " lead ", "dots...", "Same"}) {
        UserPreset u; u.name = n; u.vals.resize(kParamCount);
        for (uint32_t i = 0; i < kParamCount; ++i) u.vals[i] = P(i).def;
        u.vals[pCPitch] = 0.01f * a.size(); a.push_back(u);
    }
    writePresetFile(file, a); a.clear(); readPresetFile(file, a);
    check(moveOldPresets(file, dir) && !fileExists(file), "moved, old file gone");
    std::vector<UserPreset> b;
    for (const std::string& f : listPresetFiles(dir)) { UserPreset u; if (readUserPreset(dir, f, u)) b.push_back(u); }
    check(b.size() == a.size(), "none lost"); printf("%d real + %d made up\n", (int)real, (int)(a.size() - real));
    size_t found = 0; for (const UserPreset& u : a) for (const UserPreset& w : b) if (u.vals == w.vals && w.name.find(tidyName(u.name)) == 0) { ++found; break; }
    check(found == a.size(), "every sound the same, under its name");
    for (const UserPreset& w : b) printf("  %s%s%s\n", w.file.c_str(), w.file == w.name ? "" : "  shown as ", w.file == w.name ? "" : w.name.c_str());
    check(moveOldPresets(file, dir), "nothing left to move is fine");
    UserPreset u = b[0]; setUniqueName(u, u.name, b, dir, &b[0]); check(u.name == b[0].name, "a rename to itself keeps the name");
    std::string up = b[0].name; for (char& ch : up) ch = (char)toupper((unsigned char)ch);
    u = b[0]; setUniqueName(u, up, b, dir, &b[0]); check(u.name == up && renameFile(presetPath(dir, b[0]), presetPath(dir, u)) && fileExists(presetPath(dir, u)), "a rename in capitals");
    renameFile(presetPath(dir, u), dir + "/From outside.complex"); UserPreset o; check(readUserPreset(dir, "From outside", o) && o.name == "From outside", "a file renamed outside shows its new name");
    writePresetFile(file, a); FILE* f = fopen((t + "/blocked").c_str(), "wb"); fclose(f);
    check(!moveOldPresets(file, t + "/blocked/x") && fileExists(file), "a move that can't finish keeps the old file");
    // read-only: still goes; and a second look finds nothing to copy again
#ifdef _WIN32
    _wchmod(widenUtf8(file).c_str(), 0400);
#endif
    const size_t before = listPresetFiles(dir).size();
    moveOldPresets(file, dir); moveOldPresets(file, dir);
    check(!fileExists(file) && listPresetFiles(dir).size() == before + a.size(), "a read-only old file is moved once, not again and again");
    printf("%s\n", bad ? "FAIL" : "ALL PASS"); return bad != 0;
}
