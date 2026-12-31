// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The genome page of the browser: breeding new sounds from up to three presets.
#include "Panel.h"

START_NAMESPACE_DISTRHO

int ComplexUI::genAt(float x, float y) const
{
    if (!genome || x < kInfoX - 6 || x > kInfoX + kGenW) return -1;
    for (int i = 0; i < 3; ++i)
        if (y >= kSlotY + i * 27 && y < kSlotY + i * 27 + 23)
            return !parents[i].name.empty() && x > kInfoX + kGenW - 24 ? 10 + i : i;
    for (int i = 0; i < 2; ++i)
        if (std::fabs(y - (kSlideY + i * 22)) < 10) return 20 + i;
    if (y >= kGenBtnY && y < kGenBtnY + 28) return 30;
    if (std::fabs(y - (kKidY - 13)) < 9 && x > kInfoX + kGenW - 44) return x < kInfoX + kGenW - 20 ? 60 : 61;
    if (gen >= 0 && y >= kKidY && y < kKidY + (float)gens[(size_t)gen].size() * kKidH)
        return 40 + (int)((y - kKidY) / kKidH);
    if (y >= kKeepY && y < kKeepY + 24) return x < kInfoX + kGenW * 0.5f ? 50 : 51;
    return -1;
}

int ComplexUI::parentOf(uint32_t k) const
{
    for (int i = 0; i < 3; ++i)
        if (parents[i].from == (int)k && parents[i].name == presetName(k)) return i;
    return -1;
}

int ComplexUI::parentCount() const
{
    int n = 0;
    for (const Parent& q : parents) n += !q.name.empty();
    return n;
}

void ComplexUI::dropParent(int i)
{
    for (int k = i; k < 2; ++k) parents[k] = parents[k + 1];
    parents[2] = Parent();
}

void ComplexUI::toggleParent(uint32_t k)
{
    const int at = parentOf(k);
    if (at >= 0) {
        dropParent(at);
        return;
    }
    Parent& q = parents[std::min(2, parentCount())];
    q.name = presetName(k);
    q.from = (int)k;
    q.v.resize(kParamCount);
    presetValues(k, q.v.data());
    q.v[pMorph] = 0;
    loadPreset((int)k);
}

void ComplexUI::setParent(int i)
{
    const OnA a(this);
    parents[i].from = -1;
    parents[i].name = aName();
    parents[i].v.assign(vals, vals + kParamCount);
    if (morphing()) morphParams(vals, morphVals, vals[pMorph], parents[i].v.data());
    parents[i].v[pMorph] = 0;
    repaint();
}

void ComplexUI::generate()
{
    // free slots are filled with surprises from the directory that is open
    std::vector<uint32_t> pool = menuList();
    pool.erase(std::remove_if(pool.begin(), pool.end(), [this](uint32_t i) { return i == 0; }), pool.end());
    if (pool.size() < 2) {
        pool.clear();
        for (uint32_t i = 1; i < ownFrom(); ++i) pool.push_back(i);
    }
    int have = 0;
    for (const Parent& q : parents) have += !q.name.empty();
    for (int i = 0; i < 3 && have < 2; ++i)
        if (parents[i].name.empty()) {
            uint32_t k = pool[genRng() % pool.size()];
            for (int t = 0; t < 9 && (parents[0].name == presetName(k) || parents[1].name == presetName(k) ||
                                      parents[2].name == presetName(k));
                 ++t)
                k = pool[genRng() % pool.size()];
            parents[i].name = presetName(k);
            parents[i].from = (int)k;
            parents[i].v.resize(kParamCount);
            presetValues(k, parents[i].v.data());
            ++have;
        }
    std::vector<genes::Patch> ps;
    std::vector<std::string> names;
    for (const Parent& q : parents)
        if (!q.name.empty()) {
            ps.push_back(q.v);
            names.push_back(q.name);
        }
    std::vector<Kid> kids;
    for (int k = 0; k < kKids; ++k) {
        Kid c;
        if (!genes::child(ps, genMix, genMutate, genRng, c.v)) continue;
        auto used = [&](const std::string& n) {
            for (const Kid& o : kids)
                if (o.name == n) return true;
            for (const UserPreset& o : userPresets)
                if (o.name == n) return true;
            return false;
        };
        for (int t = 0; t < 12; ++t) {
            c.name = genes::childName(names, genRng);
            if (!used(c.name)) break;
        }
        for (int t = 2; used(c.name); ++t)
            c.name = c.name.substr(0, c.name.find_last_not_of("0123456789 ") + 1) + " " + std::to_string(t);
        kids.push_back(c);
    }
    if (kids.empty()) {
        flash("nothing usable - try other parents");
        return;
    }
    gens.push_back(kids);
    if (gens.size() > 32) gens.erase(gens.begin());
    gen = (int)gens.size() - 1;
    kidSel = -1;
    hearKid(0);
}

void ComplexUI::hearKid(int k)
{
    if (gen < 0 || k < 0 || k >= (int)gens[(size_t)gen].size()) return;
    const OnA a(this);
    const Kid& c = gens[(size_t)gen][(size_t)k];
    const std::vector<float> before(vals, vals + kParamCount);
    for (uint32_t i = 0; i < kParamCount; ++i)
        if (!P(i).output) vals[i] = c.v[i];
    // how you play stays as it is
    for (uint32_t i : {pTune, pRandClose, pBendRange, pMpe, pModCh2, pPolyVoices, pNotePrio}) vals[i] = before[i];
    vals[pMorph] = 0;
    keepLocked(before);
    kidSel = k;
    panelName = c.name;
    if (autoB) hasMorph = false;
    pushPatch();
    repaint();
}

void ComplexUI::keepKid()
{
    if (gen < 0 || kidSel < 0) {
        flash("choose a child first");
        return;
    }
    Kid& c = gens[(size_t)gen][(size_t)kidSel];
    if (c.kept) {
        flash("already kept");
        return;
    }
    UserPreset up;
    up.name = c.name;
    up.vals.assign(vals, vals + kParamCount); // as it is on the panel, with any changes you made
    if (!addUserPreset(up)) {
        flash("could not save the preset");
        return;
    }
    c.kept = true;
    preset = ownFrom() + (uint32_t)userPresets.size() - 1;
    browse = (int)preset;
    flash("kept in User: " + c.name, 2500);
}

bool ComplexUI::genClick(int g, float x)
{
    if (g < 0) return false;
    if (g < 3) {
        if (parents[g].from >= 0 && parentOf((uint32_t)parents[g].from) == g) loadPreset(parents[g].from);
    } else if (g < 13)
        dropParent(g - 10);
    else if (g < 22) {
        genDrag = g - 20;
        genSlide(x);
    } else if (g == 30)
        generate();
    else if (g < 50)
        hearKid(g - 40);
    else if (g == 50)
        keepKid();
    else if (g == 51) {
        int s = 0;
        while (s < 2 && !parents[s].name.empty()) ++s;
        if (gen < 0 || kidSel < 0)
            flash("choose a child first");
        else {
            setParent(s);
            flash("selected as " + std::to_string(s + 1));
        }
    } else if (g == 60) {
        if (gen > 0) {
            --gen;
            kidSel = -1;
        }
    } else if (g == 61) {
        if (gen + 1 < (int)gens.size()) {
            ++gen;
            kidSel = -1;
        }
    }
    repaint();
    return true;
}

void ComplexUI::genSlide(float x)
{
    const float v = std::max(0.f, std::min(1.f, (x - kInfoX - 72) / (kGenW - 72 - 34)));
    (genDrag == 0 ? genMix : genMutate) = v;
    repaint();
}

void ComplexUI::drawGenome()
{
    const Color dim = tint(Color(120, 140, 172)), txt = tint(Color(214, 224, 240)), blue = tint(Color(52, 124, 214)),
                box = tint(Color(24, 28, 38)), hot = tint(Color(40, 70, 120));
    const float x = kInfoX, w = kGenW;
    char b[48];
    auto t = [&](float px, float py, const char* s, float sz, Color c, int al = ALIGN_LEFT) {
        fontSize(sz);
        textAlign(al | ALIGN_MIDDLE);
        fillColor(c);
        text(px, py, s, nullptr);
    };
    t(x, 66, "Genome", 18, tint(Color(240, 246, 255)));
    t(x, 88, "click up to 3 presets in the list", 12, dim);
    for (int i = 0; i < 3; ++i) {
        const float y = kSlotY + i * 27;
        const bool full = !parents[i].name.empty();
        beginPath();
        roundedRect(x, y, w, 23, 4);
        fillColor(genHover == i ? hot : box);
        fill();
        strokeColor(full ? blue : tint(Color(50, 60, 80)));
        strokeWidth(1);
        stroke();
        std::snprintf(b, sizeof(b), "%d", i + 1);
        t(x + 9, y + 12, b, 12, dim);
        t(x + 26, y + 12,
          full     ? parents[i].name.c_str()
          : i == 2 ? "optional"
                   : "none selected",
          14, full ? txt : tint(Color(90, 104, 130)));
        if (full) t(x + w - 12, y + 12, "x", 12, genHover == 10 + i ? txt : dim, ALIGN_CENTER);
    }
    const char* const sl[2] = {"2 and 3", "mutate"};
    const float sv[2] = {genMix, genMutate};
    for (int i = 0; i < 2; ++i) {
        const float y = kSlideY + i * 22, sx = x + 72, sw = w - 72 - 34;
        t(x, y, sl[i], 12, dim);
        beginPath();
        roundedRect(sx, y - 2, sw, 4, 2);
        fillColor(tint(Color(44, 52, 68)));
        fill();
        beginPath();
        roundedRect(sx, y - 2, std::max(1.f, sw * sv[i]), 4, 2);
        fillColor(blue);
        fill();
        beginPath();
        circle(sx + sw * sv[i], y, 6);
        fillColor(txt);
        fill();
        std::snprintf(b, sizeof(b), "%d%%", (int)std::lround(sv[i] * 100));
        t(x + w, y, b, 12, dim, ALIGN_RIGHT);
    }
    beginPath();
    roundedRect(x, kGenBtnY, w, 28, 4);
    fillColor(genHover == 30 ? tint(Color(80, 150, 240)) : blue);
    fill();
    t(x + w * 0.5f, kGenBtnY + 14, "generate", 14, onAccent(), ALIGN_CENTER);
    if (gen >= 0) {
        std::snprintf(b, sizeof(b), "generation %d of %d", gen + 1, (int)gens.size());
        t(x, kKidY - 13, b, 12, dim);
        t(x + w - 32, kKidY - 13, "<", 14, gen > 0 ? txt : tint(Color(60, 70, 90)), ALIGN_CENTER);
        t(x + w - 8, kKidY - 13, ">", 14, gen + 1 < (int)gens.size() ? txt : tint(Color(60, 70, 90)), ALIGN_CENTER);
        const std::vector<Kid>& kids = gens[(size_t)gen];
        for (int k = 0; k < (int)kids.size(); ++k) {
            const float y = kKidY + k * kKidH;
            const bool sel = k == kidSel && panelName == kids[(size_t)k].name;
            if (sel || genHover == 40 + k) {
                beginPath();
                roundedRect(x - 6, y, w + 6, kKidH - 2, 3);
                fillColor(sel ? blue : tint(Color(30, 36, 50)));
                fill();
            }
            t(x, y + 11, kids[(size_t)k].name.c_str(), 14, sel ? onAccent() : txt);
            if (kids[(size_t)k].kept)
                t(x + w - 8, y + 11, "kept", 12, sel ? onAccent() : tint(Color(120, 200, 140)), ALIGN_RIGHT);
        }
        for (int i = 0; i < 2; ++i) {
            const float bw = (w - 10) * 0.5f, bx = x + i * (bw + 10);
            const bool en = kidSel >= 0;
            beginPath();
            roundedRect(bx, kKeepY, bw, 24, 4);
            fillColor(genHover == 50 + i && en ? hot : box);
            fill();
            strokeColor(en ? blue : tint(Color(50, 56, 70)));
            strokeWidth(1);
            stroke();
            t(bx + bw * 0.5f, kKeepY + 12, i ? "breed from this" : "keep", 12, en ? txt : tint(Color(90, 98, 115)),
              ALIGN_CENTER);
        }
    } else if (parentCount() == 0)
        t(x, kKidY + 4, "none selected = parents picked at random", 12, dim);
}

END_NAMESPACE_DISTRHO
