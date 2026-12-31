// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The preset browser: folders, list, details and the buttons under them.
#include "../presets/Folder.h"
#include "../presets/Tags.h"
#include "Panel.h"

START_NAMESPACE_DISTRHO

uint32_t ComplexUI::folderRow(int row) const
{
    if (row < 3) return row == 0 ? kFolderAll : row == 1 ? kFolderFav : kFolderUser;
    const uint32_t f = (uint32_t)row - 3;
    return f < firstPack ? f : f == firstPack ? kFolderTitle : f - 1; // the word over the packs has a row too
}

const char* ComplexUI::folderName(uint32_t f) const
{
    return f < folders.size() ? folders[f].c_str() : f == kFolderAll ? "All" : f == kFolderFav ? "Favourites" : "User";
}

uint32_t ComplexUI::folderOf(uint32_t presetIndex) const
{
    if (presetIndex >= ownFrom()) return kFolderUser;
    if (presetIndex)
        for (uint32_t c = 0; c < folders.size(); ++c)
            if (folders[c] == packs[presetIndex - 1].folder) return c;
    return 0;
}

void ComplexUI::toggleFav(uint32_t i)
{
    const std::string k = favKey(i);
    const auto it = std::find(favs.begin(), favs.end(), k);
    if (it != favs.end())
        favs.erase(it);
    else
        favs.push_back(k);
    saveFavs();
    repaint();
}

void ComplexUI::saveFavs() const
{
    std::string all;
    for (const std::string& f : favs) all += f + "\n";
    makeFolders(settingsDir());
    if (FILE* f = openUtf8(settingsDir() + "/favourites.txt", "wb")) {
        std::fwrite(all.data(), 1, all.size(), f);
        std::fclose(f);
    }
}

void ComplexUI::loadFavs()
{
    FILE* f = openUtf8(settingsDir() + "/favourites.txt", "rb");
    if (!f) return;
    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        std::string s = line;
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        if (!s.empty()) favs.push_back(s);
    }
    std::fclose(f);
}

std::string ComplexUI::lower(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

std::vector<uint32_t> ComplexUI::folderPresets(uint32_t f) const
{
    std::vector<uint32_t> v;
    const uint32_t n = presetTotal();
    for (uint32_t i = 0; i < n; ++i)
        if (f == kFolderAll || (f == kFolderFav ? isFav(i) : folderOf(i) == f)) v.push_back(i);
    return v;
}

std::vector<uint32_t> ComplexUI::menuList() const
{
    if (query.empty() && !tagPage) return folderPresets(menuFolder);
    std::vector<uint32_t> v;
    const std::string q = lower(query);
    const uint64_t pick = tagPage ? tagPick : 0, kind = pick & tags::groupMask(0), rest = pick ^ kind;
    uint64_t word = 0; // a tag can be searched for by its name
    for (int t = 0; t < tags::kCount; ++t)
        if (q == tags::kNames[t]) word = tags::bit(t);
    for (uint32_t i = 0; i < presetTotal(); ++i) {
        if ((pick || word) && i != tagging) {
            const uint64_t t = tagsFor(i);
            if ((kind && !(t & kind)) || (t & rest) != rest) continue;
            if (t & word) {
                v.push_back(i);
                continue;
            }
        }
        if (q.empty() || lower(presetName(i)).find(q) != std::string::npos ||
            lower(folderName(folderOf(i))).find(q) != std::string::npos)
            v.push_back(i);
    }
    return v;
}

void ComplexUI::scrollMenu(int d)
{
    menuScroll = std::max(0, std::min(std::max(0, menuCols() - kListCols), menuScroll + d));
    repaint();
}

void ComplexUI::showCurrent()
{
    const std::vector<uint32_t> l = menuList();
    menuScroll = std::max(0, std::min(menuScroll, std::max(0, menuCols() - kListCols)));
    for (size_t k = 0; k < l.size(); ++k)
        if (l[k] == preset) {
            const int c = (int)k / kListRows;
            if (c < menuScroll) menuScroll = c;
            if (c >= menuScroll + kListCols) menuScroll = c - kListCols + 1;
        }
}

void ComplexUI::openBrowser(uint32_t folder, bool forB)
{
    bigMat = false;
    hideTip();
    refreshUserPresets();
    ctxOpen = false;
    dropOpen = nullptr;
    pickB = forB;
    menuOpen = true;
    menuHover = ~0u;
    folderHover = -1;
    actHover = -1;
    query.clear();
    menuScroll = 0;
    menuFolder = folder;
    for (int r = 0; r < (int)folderCount(); ++r)
        if (folderRow(r) == folder && (r < folderTop || r >= folderTop + kFoldersShown))
            scrollFolders(r - kFoldersShown / 2);
    deleteArmed = false;
    searchFocus = false;
    tagging = ~0u;
    showCurrent();
    repaint();
}

void ComplexUI::stepInList(int d)
{
    const std::vector<uint32_t> l = menuList();
    if (l.empty()) return;
    int k = -1;
    for (size_t i = 0; i < l.size(); ++i)
        if (pickB ? bName() == presetName(l[i]) : l[i] == preset) k = (int)i;
    const uint32_t to = l[(size_t)(k < 0 ? 0 : std::max(0, std::min((int)l.size() - 1, k + d)))];
    if (pickB) {
        const OnA a(this);
        presetValues(to, morphVals);
        sendMorph(presetName(to));
    } else
        pickPreset((int)to);
    showCurrent();
}

std::vector<ComplexUI::MenuItem> ComplexUI::menuLayout() const
{
    std::vector<MenuItem> items;
    const std::vector<uint32_t> list = menuList();
    for (size_t k = (size_t)(menuScroll * kListRows);
         k < list.size() && k < (size_t)((menuScroll + kListCols) * kListRows); ++k) {
        const int i = (int)k - menuScroll * kListRows;
        items.push_back({kListX + (float)(i / kListRows) * kColW, kListY + (float)(i % kListRows) * kRowH, kColW - 6,
                         kRowH, list[k]});
    }
    return items;
}

const char* ComplexUI::actName(int i)
{
    static const char* const n[kActCount] = {"rename",      "delete", "export",   "import",
                                             "save as new", "init",   "favourite"};
    return n[i];
}

void ComplexUI::actRect(int i, float& x, float& y, float& w) const
{
    static const int order[kActCount] = {2, 3, 4, 5, 0, 1, -1}; // slot of each action; favourite sits by the name
    if (order[i] < 0) {
        x = kInfoX;
        y = 128;
        w = kActW;
        return;
    }
    x = kInfoX + (order[i] % 2) * (kActW + kActGap);
    y = kActY + (order[i] / 2) * (kActH + 8);
    w = kActW;
}

int ComplexUI::actionAt(float mx, float my) const
{
    for (int i = 0; i < kActCount; ++i) {
        float x, y, w;
        actRect(i, x, y, w);
        if (mx >= x && mx <= x + w && my >= y && my <= y + kActH) return i;
    }
    return -1;
}

void ComplexUI::star(float x, float y, float r, bool on)
{
    beginPath();
    for (int k = 0; k < 10; ++k) {
        const float a = PI * k / 5.f, q = k % 2 ? r * 0.45f : r;
        const float px = x + std::sin(a) * q, py = y - std::cos(a) * q;
        k ? lineTo(px, py) : moveTo(px, py);
    }
    closePath();
    if (on) {
        fillColor(tint(Color(255, 190, 60)));
        fill();
    } else {
        strokeColor(tint(Color(110, 130, 165)));
        strokeWidth(1);
        stroke();
    }
}

void ComplexUI::drawActions()
{
    for (int i = 0; i < kActCount; ++i) {
        float ax, ay, aw;
        actRect(i, ax, ay, aw);
        const bool en = actEnabled(i), hov = i == actHover && en;
        const bool armed = i == 1 && deleteArmed && std::chrono::steady_clock::now() < deleteUntil;
        beginPath();
        roundedRect(ax, ay, aw, kActH, 4);
        fillColor(armed            ? tint(Color(170, 50, 40))
                  : tapped(ax, ay) ? tint(Color(74, 144, 232))
                                   : (hov ? tint(Color(40, 70, 120)) : tint(Color(24, 28, 38))));
        fill();
        strokeColor(en ? tint(Color(52, 124, 214)) : tint(Color(50, 56, 70)));
        strokeWidth(1);
        stroke();
        fontSize(12);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        fillColor(en ? tint(Color(225, 235, 250)) : tint(Color(90, 98, 115)));
        text(ax + aw * 0.5f + (i == 6 ? 8 : 0), ay + kActH * 0.5f, armed ? "confirm" : actName(i), nullptr);
        if (i == 6) star(ax + 15, ay + kActH * 0.5f, 6.5f, isFav(preset));
    }
}

void ComplexUI::doAction(int a)
{
    if (!actEnabled(a)) return;
    if (a == 4) {
        menuOpen = false;
        store(true);
        return;
    }
    if (a == 5) {
        loadPreset(0);
        menuFolder = 0;
        query.clear();
        menuScroll = 0;
        repaint();
        return;
    }
    if (a == 6) {
        toggleFav(preset);
        return;
    }
    if (a == 0) { // rename: type on the display, enter to keep
        menuOpen = false;
        naming = true;
        typedName = false;
        nameBuf = userPresets[preset - ownFrom()].name;
        flash("type a new name, enter", 2500);
    } else if (a == 1) { // delete, needs a second click
        const auto now = std::chrono::steady_clock::now();
        if (!deleteArmed || now > deleteUntil) {
            deleteArmed = true;
            deleteUntil = now + std::chrono::milliseconds(3000);
            flash("click again to delete " + userPresets[preset - ownFrom()].name, 3000);
        } else {
            deleteArmed = false;
            const uint32_t u = preset - ownFrom();
            const std::string gone = userPresets[u].name;
            if (!deleteFile(presetPath(presetDir(), userPresets[u])) &&
                fileExists(presetPath(presetDir(), userPresets[u]))) {
                flash("could not delete " + gone, 2500);
                repaint();
                return;
            }
            userPresets.erase(userPresets.begin() + u);
            if (userPresets.empty())
                loadPreset(0);
            else
                loadPreset((int)(ownFrom() + std::min<uint32_t>(u, (uint32_t)userPresets.size() - 1)));
            flash("deleted " + gone, 2500);
        }
    } else { // export / import through the system file dialog
        fileAction = a;
        FileBrowserOptions o;
        o.saving = a == 2;
        o.defaultName = "Complex presets.txt";
        o.title = a == 2 ? "Export Complex user presets" : "Import Complex presets";
        const std::string docs = documentsDir();
        if (!docs.empty()) o.startDir = docs.c_str();
        if (!openFileBrowser(o)) {
            fileAction = -1;
            flash("could not open the file dialog");
        }
    }
    repaint();
}

std::string ComplexUI::documentsDir()
{
    return systemFolder(true);
}

void ComplexUI::uiFileBrowserSelected(const char* filename)
{
    const int a = fileAction;
    fileAction = -1;
    if (!filename || !*filename) {
        repaint();
        return;
    }
    if (a == 2) {
        std::string path = filename;
        if (path.size() < 4 ||
            (path.compare(path.size() - 4, 4, ".txt") != 0 && path.compare(path.size() - 4, 4, ".TXT") != 0))
            path += ".txt";
        flash(writePresetFile(path, userPresets) ? "exported " + std::to_string(userPresets.size()) + " presets"
                                                 : "export failed",
              2500);
    } else if (a == 3) {
        std::vector<UserPreset> in;
        if (!readPresetFile(filename, in) || in.empty()) {
            flash("no presets found in that file", 2500);
            repaint();
            return;
        }
        size_t n = 0;
        for (const UserPreset& up : in) n += addUserPreset(up);
        openBrowser(kFolderUser);
        flash("imported " + std::to_string(n) + (n == 1 ? " preset" : " presets"), 2500);
    }
    repaint();
}

int ComplexUI::folderAt(float x, float y) const
{
    if (tagPage || x < kFolderX || x > kFolderX + kFolderW || y < kFolderY) return -1;
    const int row = (int)((y - kFolderY) / kFolderH), r = row + folderTop;
    return row < kFoldersShown && r < (int)folderCount() && folderRow(r) != kFolderTitle ? (int)folderRow(r) : -1;
}

void ComplexUI::folderIcon(float x, float y, bool open)
{
    beginPath();
    moveTo(x, y + 2);
    lineTo(x + 6, y + 2);
    lineTo(x + 8, y + 4);
    lineTo(x + 16, y + 4);
    lineTo(x + 16, y + 13);
    lineTo(x, y + 13);
    closePath();
    fillColor(open ? tint(Color(170, 210, 255)) : tint(Color(80, 120, 180)));
    fill();
}

std::vector<std::pair<std::string, std::string>> ComplexUI::presetFacts(uint32_t idx) const
{
    float v[kParamCount];
    if (idx == preset)
        std::copy(sideA(), sideA() + kParamCount, v);
    else
        presetValues(idx, v);
    std::vector<std::pair<std::string, std::string>> f;
    std::string vo = kVoiceModeNames[(int)v[pVoiceMode]];
    if ((int)v[pVoiceMode] == kVmUnison) vo += " " + std::to_string((int)v[pVUnison]);
    f.push_back({"voices", vo});
    const char* src = (int)v[pBlendSrc] == 0 ? "mod osc" : (int)v[pBlendSrc] == 1 ? "aux in" : "noise";
    f.push_back({"source", v[pBlend] > 0.97f   ? "complex osc"
                           : v[pBlend] < 0.03f ? src
                                               : std::string("complex + ") + src});
    if (v[pSub] > 0.01f) f.push_back({"sub", kSubOctNames[(int)v[pSubOct]]});
    f.push_back({"gate", std::string(kLpgNames[(int)v[pLpgMode]]) + (v[pGateCyc] > 0.5f ? ", cycler plays it"
                                                                     : gateZone(v[pGateShape]) == 1 ? ", pressure"
                                                                                                    : "")});
    std::string mod;
    int routes = 0;
    for (uint32_t s = 0; s < kMatRows; ++s) {
        bool on = false;
        for (uint32_t d = 0; d < kMatEvery; ++d)
            if (std::fabs(v[matParam(s, d)]) > 0.001f) on = true;
        if (s == 0 &&
            (v[pModFreqCyc] > 0.5f || v[pModDepthCyc] > 0.5f || v[pCPitchCyc] > 0.5f || v[pCTimbreCyc] > 0.5f))
            on = true;
        if (on && ++routes <= 3) mod += (mod.empty() ? "" : ", ") + std::string(kMatSrcNames[s]);
    }
    f.push_back({"movement", routes ? mod + (routes > 3 ? " +" + std::to_string(routes - 3) : std::string()) : "none"});
    if (v[pPitchStep] > 0.5f) f.push_back({"steps", kStepNames[(int)v[pPitchStep]]});
    if (v[pQuantize] > 0.5f)
        f.push_back({"scale", std::string(kNoteNames[(int)v[pScaleRoot]]) + " " + kScaleNames[(int)v[pScale]]});
    std::string fx;
    if (v[pFxOn] > 0.5f && v[pFxMix] > 0.01f) fx = kFxNames[(int)v[pFxType]];
    if (v[pFx2Mix] > 0.01f && v[pFxOn] > 0.5f) {
        const std::string two = kFxNames[(int)v[pFx2Type]];
        fx = fx.empty() ? two : v[pFxOrder] > 0.5f ? two + ", " + fx : fx + ", " + two;
    }
    f.push_back({"fx", fx.empty() ? "dry" : fx});
    if (v[pVDrive] > 0.01f) f.push_back({"voice drive", kVDriveNames[(int)v[pVDriveType]]});
    return f;
}

void ComplexUI::drawMenu()
{
    const Color bg = tint(Color(16, 18, 24)), rule = tint(Color(44, 52, 68)), dim = tint(Color(120, 140, 172)),
                txt = tint(Color(214, 224, 240)), blue = tint(Color(52, 124, 214));
    beginPath();
    rect(0, -kTopPad, W, kWinH);
    fillColor(bg);
    fill();
    beginPath();
    rect(0, -kTopPad, W, 44 + kTopPad);
    fillColor(tint(Color(24, 28, 38)));
    fill();
    fontFaceId(fBold);
    textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
    fontSize(18);
    fillColor(txt);
    text(kFolderX + 6, 22, pickB ? "MORPH TO (B)" : "PRESETS", nullptr);
    // search
    beginPath();
    roundedRect(kListX - 6, 10, 320, 24, 4);
    fillColor(tint(Color(10, 12, 16)));
    fill();
    strokeColor(searchFocus ? blue : rule);
    strokeWidth(1);
    stroke();
    beginPath();
    circle(kListX + 7, 21, 4.5f);
    strokeColor(dim);
    strokeWidth(1.4f);
    stroke();
    line(kListX + 10.5f, 24.5f, kListX + 14, 28, 1.4f, dim);
    fontSize(14);
    fillColor(query.empty() ? tint(Color(90, 104, 130)) : txt);
    text(kListX + 22, 22,
         query.empty() && !searchFocus ? "click to search" : (query + (searchFocus && blinkOn() ? "_" : "")).c_str(),
         nullptr);
    if (!query.empty()) {
        fillColor(dim);
        textAlign(ALIGN_RIGHT | ALIGN_MIDDLE);
        text(kListX + 304, 22, "x", nullptr);
    }
    if (searchFocus) {
        fontSize(12);
        fillColor(dim);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        text(kListX + 330, 22, "enter = play", nullptr);
    }
    {
        const float cx = 958;
        beginPath();
        moveTo(cx - 5, 17);
        lineTo(cx + 5, 27);
        moveTo(cx - 5, 27);
        lineTo(cx + 5, 17);
        strokeColor(txt);
        strokeWidth(1.8f);
        stroke();
    }
    const auto page = [&](float bx, float bw, bool on, const char* name) { // page switches
        beginPath();
        roundedRect(bx, 10, bw, 24, 4);
        fillColor(on ? blue : tint(Color(24, 30, 42)));
        fill();
        strokeColor(blue);
        strokeWidth(1);
        stroke();
        fontSize(14);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        fillColor(on ? onAccent() : txt);
        text(bx + bw * 0.5f, 22, name, nullptr);
    };
    page(676, 104, tagPage, "tags");
    if (!pickB) page(790, 104, genome, "genome");
    beginPath();
    moveTo(222, 44);
    lineTo(222, H);
    moveTo(kInfoX - 14, 44);
    lineTo(kInfoX - 14, H);
    strokeColor(rule);
    strokeWidth(1);
    stroke();
    // directories
    if (tagPage) drawTags();
    if (!tagPage && (int)folderCount() > kFoldersShown) { // where you are in them
        const float all = kFoldersShown * kFolderH, h = all * kFoldersShown / folderCount();
        beginPath();
        roundedRect(kFolderX + kFolderW + 3, kFolderY + all * folderTop / folderCount(), 3, h, 1.5f);
        fillColor(dim);
        fill();
    }
    for (int row = 0; !tagPage && row < kFoldersShown && row + folderTop < (int)folderCount(); ++row) {
        const uint32_t f = folderRow(row + folderTop);
        const float y = kFolderY + row * kFolderH;
        if (f == kFolderTitle) {
            textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
            fontSize(14);
            fillColor(dim);
            text(kFolderX + 6, y + 14, "PACKS", nullptr);
            continue;
        }
        const bool sel = f == menuFolder && query.empty(), hov = (int)f == folderHover;
        if (sel || hov) {
            beginPath();
            roundedRect(kFolderX, y, kFolderW, kFolderH - 3, 4);
            fillColor(sel ? tint(Color(38, 72, 122)) : tint(Color(30, 36, 50)));
            fill();
        }
        if (f == kFolderFav)
            star(kFolderX + 16, y + 12, 7, true);
        else
            folderIcon(kFolderX + 8, y + 4, sel);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fontSize(14);
        fillColor(sel ? tint(Color(240, 246, 255)) : txt);
        char shownAs[40];
        std::snprintf(shownAs, sizeof(shownAs), f > 0 && f < firstPack ? "%02u %s" : "%.0u%s", f < firstPack ? f : 0u,
                      folderName(f));
        text(kFolderX + 34, y + 12, shownAs, nullptr);
        char n[12];
        std::snprintf(n, sizeof(n), "%d", (int)folderPresets(f).size());
        textAlign(ALIGN_RIGHT | ALIGN_MIDDLE);
        fontSize(12);
        fillColor(dim);
        text(kFolderX + kFolderW - 10, y + 12, n, nullptr);
    }
    // the list
    const std::vector<MenuItem> items = menuLayout();
    if (items.empty()) {
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fontSize(14);
        fillColor(dim);
        text(kListX, kListY + 12,
             !query.empty() || tagPage  ? "nothing found"
             : menuFolder == kFolderFav ? "right-click a preset and choose add favourite"
                                        : "no presets here yet",
             nullptr);
    }
    for (const MenuItem& it : items) {
        const int par = genome && !pickB ? parentOf(it.preset) : -1;
        const bool cur = genome && !pickB ? par >= 0 : it.preset == (tagging < presetTotal() ? tagging : preset),
                   hov = it.preset == menuHover; // breeding: the selected ones are lit
        if (cur || hov) {
            beginPath();
            roundedRect(it.x - 6, it.y, it.w, it.h - 2, 3);
            fillColor(cur ? blue : tint(Color(30, 36, 50)));
            fill();
        }
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fontSize(14);
        fillColor(cur ? onAccent() : txt);
        text(it.x, it.y + 10.5f, presetName(it.preset), nullptr);
        if (par >= 0) { // its place among the parents
            beginPath();
            circle(it.x + it.w - 18, it.y + 10.5f, 7.5f);
            fillColor(tint(Color(255, 255, 255)));
            fill();
            const char n[2] = {(char)('1' + par), 0};
            textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
            fontSize(12);
            fillColor(onAccent());
            text(it.x + it.w - 18, it.y + 11, n, nullptr);
        } else if (isFav(it.preset))
            star(it.x + it.w - 16, it.y + 10.5f, 5, true);
    }
    const int cols = menuCols();
    if (cols > kListCols) { // where you are, when there is more than fits
        const float tw = kListCols * kColW - 12, w = tw * kListCols / cols, x = kListX - 6 + tw * menuScroll / cols;
        beginPath();
        roundedRect(kListX - 6, 552, tw, 4, 2);
        fillColor(tint(Color(30, 36, 50)));
        fill();
        beginPath();
        roundedRect(x, 552, w, 4, 2);
        fillColor(blue);
        fill();
    }
    textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
    fontSize(12);
    fillColor(dim);
    text(kListX - 6, 590,
         pickB    ? "click the preset to morph to"
         : genome ? "click up to 3 presets   ·   click again to take one out   ·   then generate"
                  : "click = load  ·  double-click = close  ·  right-click = menu  ·  ctrl-click = breed",
         nullptr);
    if (genome && !pickB)
        drawGenome();
    else {
        // info: the preset under the mouse, else the loaded one
        const uint32_t who = tagging < presetTotal() ? tagging : menuHover < presetTotal() ? menuHover : preset;
        fontSize(18);
        fillColor(tint(Color(240, 246, 255)));
        text(kInfoX, 74, presetName(who), nullptr);
        {
            char b[64];
            std::snprintf(b, sizeof(b), "%s", who < ownFrom() ? folderName(folderOf(who)) : "User   ·   your preset");
            fontSize(12);
            fillColor(dim);
            text(kInfoX, 100, b, nullptr);
        }
        float y = 182;
        for (const auto& f : presetFacts(who)) {
            fontSize(12);
            textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
            fillColor(dim);
            text(kInfoX, y, say(f.first.c_str()), nullptr);
            fillColor(txt);
            text(kInfoX + 78, y, say(f.second.c_str()), nullptr);
            y += 24;
        }
        drawTagsOf(who, y);
        if (!pickB) drawActions();
    }
    if (!message.empty()) {
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fontSize(12);
        fillColor(tint(Color(255, 190, 60)));
        text(kInfoX, genome ? 540 : 470, message.c_str(), nullptr);
    }
}

END_NAMESPACE_DISTRHO
