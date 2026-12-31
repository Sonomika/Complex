// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Loading, storing and naming presets, the user's preset folder and random sounds.
#include "Panel.h"
#include "../presets/Folder.h"
#include "WindowsCalls.h"

START_NAMESPACE_DISTRHO

const char* ComplexUI::presetName(uint32_t i) const
{
    if (i < ownFrom()) return i ? packs[i - 1].name.c_str() : kPresets[0].name;
    if (i - ownFrom() < userPresets.size()) return userPresets[i - ownFrom()].name.c_str();
    return "";
}

void ComplexUI::loadPreset(int idx)
{
    const OnA a(this);
    if (armMode == kArmSuspend) disarm(false);
    armMode = kArmNone;
    const int total = (int)presetTotal();
    const std::vector<float> before(vals, vals + kParamCount);
    preset = (uint32_t)((idx % total + total) % total);
    // the whole patch goes to the plugin in one message; it then has the host re-read every parameter
    // (hundreds of separate edits at once were being undone by the host)
    if (preset < ownFrom()) {
        const bool ok = preset && readPack(packs[preset - 1]);
        if (preset && !ok) flash("could not read this preset's file", 3000);
        const std::vector<float> v = ok ? packs[preset - 1].vals : builtIn(0);
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!P(i).output) vals[i] = v[i];
    } else {
        const UserPreset& u = userPresets[preset - ownFrom()];
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!P(i).output) vals[i] = i < u.vals.size() ? u.vals[i] : P(i).def;
    }
    runSteps(vals);
    vals[pMorph] = 0;
    vals[pKeepFx] = before[pKeepFx];
    vals[pRandClose] = before[pRandClose];
    std::fill(&fxKnown[0][0], &fxKnown[0][0] + 2 * kFxFams, false);
    mixWas[0] = mixWas[1] = -1;
    for (uint32_t d = 0; d < kMatAll; ++d) autoLfo[d] = preset < ownFrom() ? vals[matParam(1, d)] : 0.f;
    panelName.clear();
    keepLocked(before);
    if (autoB) hasMorph = false;
    pushPatch();
    for (uint32_t a = 0; a < kMatRows; ++a)
        if (vals[matParam(a, kDstMorph)] != 0.f) {
            ensureMorph();
            break;
        } // this one modulates its morph
    browse = (int)preset;
    repaint();
}

void ComplexUI::finishNaming()
{
    naming = false;
    if (preset >= ownFrom() && !nameBuf.empty()) renameUserPreset(preset - ownFrom(), nameBuf);
    flash("saved as " + userPresets[preset - ownFrom()].name);
    repaint();
}

bool ComplexUI::lfoByHand() const
{
    for (uint32_t d = 0; d < kMatAll; ++d) {
        const float v = vals[matParam(1, d)];
        if (std::fabs(v) > 0.001f && std::fabs(v - autoLfo[d]) > 0.0005f) return true;
    }
    return false;
}

void ComplexUI::keepLfo(const float* from, float* to) const
{
    for (uint32_t d = 0; d < kMatAll; ++d) to[matParam(1, d)] = from[matParam(1, d)];
    to[pXlfoRate] = from[pXlfoRate];
}

void ComplexUI::randomise()
{
    const OnA a(this);
    const bool keep = lfoByHand();
    std::mt19937 g((uint32_t)std::chrono::steady_clock::now().time_since_epoch().count());
    std::uniform_real_distribution<float> u(0.f, 1.f);
    const std::vector<float> before(vals, vals + kParamCount);
    // thrown again and again, they stay near the sound you had, not near the last throw
    bool asThrown = diceGave.size() == before.size();
    for (uint32_t i = 0; asThrown && i < kParamCount; ++i)
        asThrown = isShared(i) || std::fabs(diceGave[i] - before[i]) < 1e-5f;
    if (!asThrown) diceFrom = before;
    diceFrom.resize(kParamCount);
    for (int roll = 0; roll < 8; ++roll) { // again if there is next to nothing to hear
        std::copy(before.begin(), before.end(), vals);
        randomizePatch([&] { return u(g); }, [this](uint32_t i, float v) { vals[i] = v; });
        runSteps(vals);
        stayNear(diceFrom.data(), vals, before[pRandClose], [&] { return u(g); });
        vals[pMorph] = 0;
        if (keep)
            keepLfo(before.data(), vals);
        else
            for (uint32_t d = 0; d < kMatAll; ++d) autoLfo[d] = vals[matParam(1, d)];
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (locked[i]) vals[i] = before[i];
        if (loudness::level(vals)) break; // as loud as the presets
    }
    panelName.clear();
    keepLocked(before);
    diceGave.assign(vals, vals + kParamCount);
    pushPatch();
    flash("randomised");
    repaint();
}

void ComplexUI::store(bool asNew)
{
    const OnA a(this);
    bakeMorph();
    panelName.clear(); // store what you hear
    UserPreset up;
    up.vals.assign(vals, vals + kParamCount);
    bool ok;
    if (!asNew && preset >= ownFrom()) {
        UserPreset& u = userPresets[preset - ownFrom()];
        up.name = u.name;
        up.file = u.file;
        if (up.file.empty())
            setUniqueName(up, up.name, userPresets, presetDir()); // from an old file that couldn't be moved
        ok = writePresetFile(presetPath(presetDir(), up), {up});
        u = up;
    } else {
        char nm[32];
        std::snprintf(nm, sizeof(nm), "User %02u", (unsigned)userPresets.size() + 1);
        up.name = nm;
        ok = addUserPreset(up);
        if (ok) preset = ownFrom() + (uint32_t)userPresets.size() - 1;
    }
    browse = (int)preset;
    if (!ok) {
        flash("could not save the preset");
        repaint();
        return;
    }
    naming = true;
    typedName = false;
    nameBuf = userPresets[preset - ownFrom()].name;
    flash("type a name, enter", 2500);
    repaint();
}

std::string ComplexUI::presetDir()
{
    return systemFolder(true) + "/Sonomika/Complex";
}

std::string ComplexUI::settingsDir()
{
    return systemFolder(false) + "/Sonomika/Complex";
}

void ComplexUI::loadUserPresets()
{
    // up to 1.x everything sat in one hidden folder with the synth's first name
    const std::string old = systemFolder(false) + "/C0MPL3X", oldFile = old + "/user-presets.txt";
    moveSettingFile(old, settingsDir(), "favourites.txt");
    moveSettingFile(old, settingsDir(), "skin.txt");
    if (moveOldPresets(oldFile, presetDir())) {
        for (const char* n : {"favourites.txt", "skin.txt"})
            if (fileExists(settingsDir() + "/" + n)) deleteFile(old + "/" + n);
        deleteFile(old + "/hostlog.txt");
        deleteFile(old + "/settings.txt");
        deleteEmptyFolder(old); // stays if there is anything else in it
    }
    unpackPresets(presetDir(), settingsDir());
    findPresets();
    userPresets.clear();
    for (const std::string& f : listPresetFiles(presetDir())) {
        UserPreset up;
        if (readUserPreset(presetDir(), f, up)) userPresets.push_back(up);
    }
    readPresetFile(oldFile, userPresets); // only there if the move failed: at least they can be played
}

void ComplexUI::findPresets()
{
    std::vector<PackPreset> now;
    findPacks(presetDir(), now);
    if (now.empty()) // the folder can't be used: they can still be played
        for (uint32_t i = 1; i < kPresetCount; ++i) {
            PackPreset p;
            p.folder = kPresets[i].category;
            p.name = kPresets[i].name;
            p.vals = builtIn(i);
            p.tags = kPresetTags[i];
            p.read = true;
            now.push_back(p);
        }
    packs.swap(now);
    folders.assign(1, "Init");
    firstPack = 1;
    for (const PackPreset& p : packs)
        if (std::find(folders.begin(), folders.end(), p.folder) == folders.end()) {
            folders.push_back(p.folder);
            if (folderPlace(p.folder) < kFirstPack) firstPack = (uint32_t)folders.size();
        }
}

void ComplexUI::refreshPacks()
{
    std::vector<PackPreset> now;
    findPacks(presetDir(), now);
    bool same = now.empty() || now.size() == packs.size();
    for (size_t i = 0; same && i < now.size(); ++i) same = now[i].path == packs[i].path;
    if (same) return;
    // everything that is known by its number is found again by its file
    const uint32_t own = ownFrom();
    const std::vector<PackPreset> was = packs;
    const std::string folder = menuFolder < folders.size() ? folders[menuFolder] : "";
    findPresets();
    const auto moved = [&](uint32_t i) {
        if (i == 0) return 0u;
        if (i >= own) return i - own + ownFrom();
        for (size_t k = 0; k < packs.size(); ++k)
            if (packs[k].path == was[i - 1].path) return (uint32_t)k + 1;
        return 0u;
    };
    const uint32_t p = moved(preset);
    if (p == 0 && preset != 0 && panelName.empty()) panelName = was[preset - 1].name; // the sound is still on the panel
    preset = p;
    browse = (int)moved((uint32_t)std::max(0, browse));
    for (Parent& q : parents)
        if (q.from >= 0) q.from = (int)moved((uint32_t)q.from);
    if (!folder.empty()) {
        const auto at = std::find(folders.begin(), folders.end(), folder);
        menuFolder = at == folders.end() ? kFolderAll : (uint32_t)(at - folders.begin());
    }
    folderTop = 0;
}

void ComplexUI::refreshUserPresets()
{
    if (naming) return;
    refreshPacks();
    const std::vector<std::string> files = listPresetFiles(presetDir());
    std::vector<std::string> had;
    for (const UserPreset& u : userPresets) had.push_back(u.file);
    std::vector<std::string> now = files;
    std::sort(had.begin(), had.end());
    std::sort(now.begin(), now.end());
    if (had == now) return;
    std::vector<UserPreset> list;
    for (const std::string& f : files) {
        const auto it =
            std::find_if(userPresets.begin(), userPresets.end(), [&](const UserPreset& u) { return u.file == f; });
        UserPreset up;
        if (it != userPresets.end())
            list.push_back(*it);
        else if (readUserPreset(presetDir(), f, up))
            list.push_back(up);
    }
    for (const UserPreset& u : userPresets)
        if (u.file.empty()) list.push_back(u);
    const auto moved = [&](uint32_t i) { // the same preset's place in the new list
        if (i < ownFrom() || i >= presetTotal()) return i;
        const UserPreset& was = userPresets[i - ownFrom()];
        for (size_t k = 0; k < list.size(); ++k)
            if (list[k].file == was.file && list[k].name == was.name) return ownFrom() + (uint32_t)k;
        return 0u;
    };
    const uint32_t p = moved(preset);
    if (p == 0 && preset != 0) panelName = presetName(preset); // its file is gone, the sound is still on the panel
    browse = (int)moved((uint32_t)std::max(0, browse));
    preset = p;
    userPresets.swap(list);
}

bool ComplexUI::addUserPreset(UserPreset up)
{
    makeFolders(presetDir());
    setUniqueName(up, up.name, userPresets, presetDir());
    if (!writePresetFile(presetPath(presetDir(), up), {up})) return false;
    userPresets.push_back(up);
    return true;
}

void ComplexUI::renameUserPreset(uint32_t u, const std::string& name)
{
    UserPreset& now = userPresets[u];
    UserPreset up = now;
    setUniqueName(up, name, userPresets, presetDir(), &now);
    if (up.name == now.name) return;
    if (!now.file.empty() && up.file != now.file &&
        !renameFile(presetPath(presetDir(), now), presetPath(presetDir(), up)))
        return;
    writePresetFile(presetPath(presetDir(), up), {up});
    for (std::string& f : favs)
        if (f == "U:" + now.name) f = "U:" + up.name;
    saveFavs();
    now = up;
}

void ComplexUI::openPresetFolder()
{
    makeFolders(presetDir());
#ifdef _WIN32
    std::wstring w = widenUtf8(presetDir());
    std::replace(w.begin(), w.end(), L'/', L'\\');
    ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, 1);
#elif defined(__APPLE__)
    if (std::system(("open \"" + presetDir() + "\" &").c_str())) {}
#else
    if (std::system(("xdg-open \"" + presetDir() + "\" >/dev/null 2>&1 &").c_str())) {}
#endif
}

END_NAMESPACE_DISTRHO
