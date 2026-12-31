// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The tags page of the browser. The factory sounds come with their tags; the user's presets are listened to in the
// background. Both can be changed by right-clicking a preset, which is kept in tags.txt beside the favourites.
#include "../presets/Folder.h"
#include "../presets/Tags.h"
#include "Panel.h"

START_NAMESPACE_DISTRHO

namespace {
constexpr float kTagX = 32, kTagW = 90, kTagH = 21, kTagY = 54, kTagHead = 27, kTagFoot = 590;
const uint64_t kUses = tags::groupMask(1);
} // namespace

// changes with the sound, so a preset that is saved again is listened to again
std::string ComplexUI::heardKey(const UserPreset& u) const
{
    uint32_t h = 2166136261u;
    for (float v : u.vals) {
        uint32_t b;
        std::memcpy(&b, &v, 4);
        h = (h ^ b) * 16777619u;
    }
    return u.name + "#" + std::to_string(h);
}

uint64_t ComplexUI::tagsFor(uint32_t i) const
{
    uint64_t t;
    if (i < ownFrom()) {
        t = i ? 0 : kPresetTags[0];
        if (i && readPack(packs[i - 1]))
            t = packs[i - 1].tags ? packs[i - 1].tags : tags::usesOf(packs[i - 1].vals.data());
    } else {
        const UserPreset& u = userPresets[i - ownFrom()];
        const auto it = heard.find(heardKey(u));
        t = it != heard.end() ? it->second : tags::usesOf(u.vals.data());
    }
    const auto own = ownTags.find(favKey(i));
    return own == ownTags.end() ? t : (t & kUses) | own->second;
}

// one preset at a time, on a thread of its own, while the browser is open
void ComplexUI::listen()
{
    if (hearing.valid()) {
        if (hearing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        heard[hearingKey] = hearing.get();
        if (menuOpen) repaint();
    }
    if (!menuOpen) return;
    for (const UserPreset& u : userPresets) {
        const std::string key = heardKey(u);
        if (heard.count(key)) continue;
        hearingKey = key;
        const std::vector<float> v = u.vals;
        hearing = std::async(std::launch::async, [v] { return tags::tagsOf(v.data()); });
        return;
    }
}

void ComplexUI::loadTags()
{
    FILE* f = openUtf8(settingsDir() + "/tags.txt", "rb");
    if (!f) return;
    char line[512];
    while (std::fgets(line, sizeof(line), f)) { // F:Spike Bass|bass dark
        const std::string s = line;
        const size_t bar = s.rfind('|');
        if (bar == std::string::npos) continue;
        uint64_t t = 0;
        const std::string words = " " + s.substr(bar + 1, s.find_first_of("\r\n", bar) - bar - 1) + " ";
        for (int k = 0; k < tags::kCount; ++k)
            if (words.find(std::string(" ") + tags::kNames[k] + " ") != std::string::npos) t |= tags::bit(k);
        ownTags[s.substr(0, bar)] = t & ~kUses;
    }
    std::fclose(f);
}

void ComplexUI::saveTags() const
{
    makeFolders(settingsDir());
    FILE* f = openUtf8(settingsDir() + "/tags.txt", "wb");
    if (!f) return;
    for (const auto& o : ownTags) {
        std::string s = o.first + "|";
        for (int k = 0; k < tags::kCount; ++k)
            if (o.second & tags::bit(k)) s += (s.back() == '|' ? "" : " ") + std::string(tags::kNames[k]);
        std::fprintf(f, "%s\n", s.c_str());
    }
    std::fclose(f);
}

// two to a row, under the word for their group; false for one that is not on the page
bool ComplexUI::tagRect(int t, float& x, float& y) const
{
    float top = kTagY;
    for (int g = 0; g < tags::kGroups; ++g) {
        const int a = tags::kGroupStart[g], b = tags::kGroupStart[g + 1];
        if (tagging != ~0u && g == 1) { // what it uses is a fact
            if (t >= a && t < b) return false;
            continue;
        }
        if (t < b) {
            x = kTagX + (float)((t - a) % 2) * kTagW;
            y = top + kTagHead + (float)((t - a) / 2) * kTagH;
            return true;
        }
        top += kTagHead + (float)((b - a + 1) / 2) * kTagH + 5;
    }
    return false;
}

int ComplexUI::tagAt(float x, float y) const
{
    if (y > kTagFoot - 12 && x > kTagX + kTagW && x < kTagX + 2 * kTagW) return tags::kCount; // the word at the bottom
    for (int t = 0; t < tags::kCount; ++t) {
        float a, b;
        if (tagRect(t, a, b) && x >= a && x < a + kTagW && y >= b && y < b + kTagH) return t;
    }
    return -1;
}

void ComplexUI::tagClick(int t)
{
    if (t < 0) return;
    if (tagging != ~0u) {
        if (t == tags::kCount)
            tagging = ~0u;
        else {
            ownTags[favKey(tagging)] = (tagsFor(tagging) & ~kUses) ^ tags::bit(t);
            saveTags();
        }
    } else {
        tagPick = t == tags::kCount ? 0 : tagPick ^ tags::bit(t);
        menuScroll = 0;
        menuHover = ~0u;
        showCurrent();
    }
    repaint();
}

void ComplexUI::drawTags()
{
    const Color dim = tint(Color(120, 140, 172)), txt = tint(Color(214, 224, 240));
    const bool edits = tagging < presetTotal();
    const uint64_t lit = edits ? tagsFor(tagging) : tagPick;
    textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
    for (int g = 0; g < tags::kGroups; ++g) {
        float x, y;
        if (!tagRect(tags::kGroupStart[g], x, y)) continue;
        fontSize(14);
        fillColor(dim);
        text(x + 6, y - 11, tags::kGroupNames[g], nullptr);
    }
    fontSize(12);
    for (int t = 0; t < tags::kCount; ++t) {
        float x, y;
        if (!tagRect(t, x, y)) continue;
        const bool on = lit & tags::bit(t);
        if (on || t == tagHover) {
            beginPath();
            roundedRect(x, y, kTagW - 3, kTagH - 2, 3);
            fillColor(on ? tint(Color(52, 124, 214)) : tint(Color(30, 36, 50)));
            fill();
        }
        fillColor(on ? onAccent() : txt);
        text(x + 6, y + kTagH * 0.5f - 0.5f, tags::kNames[t], nullptr);
    }
    fillColor(dim);
    if (!edits) text(kTagX + 6, kTagFoot, (std::to_string(menuList().size()) + " presets").c_str(), nullptr);
    if (edits || tagPick) {
        fillColor(tagHover == tags::kCount ? txt : dim);
        textAlign(ALIGN_RIGHT | ALIGN_MIDDLE);
        text(kTagX + 2 * kTagW - 9, kTagFoot, edits ? "done" : "clear", nullptr);
    }
}

// under what is known of a preset: its kind and its sound, in as many lines as it takes
void ComplexUI::drawTagsOf(uint32_t i, float y)
{
    const uint64_t t = tagsFor(i) & ~kUses;
    if (!t) return;
    fontSize(12);
    textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
    fillColor(tint(Color(120, 140, 172)));
    text(kInfoX, y, "tags", nullptr);
    fillColor(tint(Color(214, 224, 240)));
    std::string line;
    const auto put = [&] {
        text(kInfoX + 78, y, line.c_str(), nullptr);
        y += 18;
        line.clear();
    };
    for (int k = 0; k < tags::kCount; ++k) {
        if (!(t & tags::bit(k))) continue;
        const std::string word = tags::kNames[k];
        if (!line.empty() && line.size() + word.size() + 2 > 20) put();
        line += (line.empty() ? "" : ", ") + word;
    }
    put();
}

END_NAMESPACE_DISTRHO
