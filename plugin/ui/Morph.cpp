// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Preset morph: a is the panel, b is a second sound.
#include "Panel.h"

START_NAMESPACE_DISTRHO

void ComplexUI::stateChanged(const char* key, const char* value)
{
    if (std::strcmp(key, "locks") == 0) {
        const std::string t = std::string(",") + (value ? value : "") + ",";
        for (uint32_t i = 0; i < kParamCount; ++i)
            locked[i] = t.find(std::string(",") + P(i).symbol + ",") != std::string::npos;
        repaint();
        return;
    }
    if (std::strcmp(key, "sound") == 0) {
        if (value && *value) readSound(value);
        return;
    }
    if (std::strcmp(key, "morph") != 0) return;
    const OnA work(this);
    bChanged = false;
    const std::string t = value ? value : "";
    const size_t bar = t.find('|');
    hasMorph = bar != std::string::npos;
    if (hasMorph) {
        morphName = t.substr(0, bar);
        for (uint32_t i = 0; i < kParamCount; ++i) morphVals[i] = P(i).def;
        parsePatchText(t.c_str() + bar + 1, [this](uint32_t i, float v) { morphVals[i] = v; });
    }
    repaint();
}

void ComplexUI::sendMorph(const std::string& name, bool automatic)
{
    hasMorph = true;
    autoB = automatic;
    morphName = name;
    setState("morph", (name + "|" + patchText(morphVals)).c_str());
    repaint();
}

void ComplexUI::presetValues(uint32_t idx, float* out) const
{
    for (uint32_t i = 0; i < kParamCount; ++i) out[i] = P(i).def;
    if (idx < ownFrom()) {
        const bool ok = idx && readPack(packs[idx - 1]);
        const std::vector<float> v = ok ? packs[idx - 1].vals : builtIn(0);
        std::copy(v.begin(), v.end(), out);
    } else {
        const UserPreset& u = userPresets[idx - ownFrom()];
        for (uint32_t i = 0; i < kParamCount && i < u.vals.size(); ++i)
            if (!P(i).output) out[i] = u.vals[i];
    }
    runSteps(out);
    out[pMorph] = 0;
}

void ComplexUI::ensureMorph()
{
    const OnA work(this);
    if (hasMorph) return;
    const uint32_t i = (preset + 1) % presetTotal();
    presetValues(i, morphVals);
    sendMorph(presetName(i), true);
}

void ComplexUI::bakeMorph()
{
    const OnA work(this);
    if (!morphing()) return;
    float out[kParamCount];
    morphParams(vals, morphVals, vals[pMorph], out);
    std::copy(out, out + kParamCount, vals);
    vals[pMorph] = 0;
    pushPatch();
}

std::string ComplexUI::bName() const
{
    return hasMorph && !autoB ? morphName : std::string(presetName((preset + 1) % presetTotal()));
}

void ComplexUI::pinB()
{
    const OnA work(this);
    if (hasMorph && !autoB) return;
    const uint32_t i = (preset + 1) % presetTotal();
    presetValues(i, morphVals);
    sendMorph(presetName(i));
}

template <class Fn> void ComplexUI::changeA(Fn change)
{
    const OnA work(this);
    pinB();
    const float m = vals[pMorph];
    change();
    if (m > 0.f) {
        vals[pMorph] = m;
        pushPatch();
    }
}

void ComplexUI::pickPreset(int i) // the morph stays where it is
{
    if (morphing())
        changeA([&] { loadPreset(i); });
    else
        loadPreset(i);
}

void ComplexUI::morphStep(bool b, int dir)
{
    const OnA work(this);
    if (!b) return changeA([&] { loadPreset((int)preset + dir); });
    int at = (int)preset + (hasMorph && !autoB ? 0 : 1);
    if (hasMorph && !autoB)
        for (uint32_t i = 0; i < presetTotal(); ++i)
            if (morphName == presetName(i)) at = (int)i;
    const int n = (int)presetTotal();
    const uint32_t i = (uint32_t)(((at + dir) % n + n) % n);
    presetValues(i, morphVals);
    sendMorph(presetName(i));
}

void ComplexUI::randomB(bool fromPresets)
{
    const OnA work(this);
    std::mt19937 g((uint32_t)std::chrono::steady_clock::now().time_since_epoch().count());
    if (fromPresets) {
        const uint32_t i = 1 + g() % (presetTotal() - 1);
        presetValues(i, morphVals);
        sendMorph(presetName(i));
        return;
    }
    // a brand new sound, by the rules of the rand button; locked controls stay as they are on the panel
    std::uniform_real_distribution<float> u(0.f, 1.f);
    for (int roll = 0; roll < 8; ++roll) {
        std::copy(vals, vals + kParamCount, morphVals);
        randomizePatch([&] { return u(g); }, [this](uint32_t i, float v) { morphVals[i] = v; });
        runSteps(morphVals);
        stayNear(vals, morphVals, vals[pRandClose], [&] { return u(g); });
        if (lfoByHand()) keepLfo(vals, morphVals);
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (locked[i]) morphVals[i] = vals[i];
        morphVals[pMorph] = 0;
        if (loudness::level(morphVals)) break; // as loud as the presets, and something to hear
    }
    if (locked[pVolume]) morphVals[pVolume] = vals[pVolume];
    sendMorph("random sound");
}

std::string& ComplexUI::clip()
{
    static std::string text;
    return text;
}

void ComplexUI::copySide(bool b)
{
    const OnA work(this);
    float v[kParamCount];
    if (!b)
        std::copy(vals, vals + kParamCount, v);
    else if (hasMorph && !autoB)
        std::copy(morphVals, morphVals + kParamCount, v);
    else
        presetValues((preset + 1) % presetTotal(), v);
    const std::string name = b ? bName() : aName();
    clip() = name + "|" + patchText(v);
    flash("copied " + name);
}

void ComplexUI::pasteSide(bool b)
{
    const size_t bar = clip().find('|');
    if (bar == std::string::npos) {
        flash("nothing copied yet");
        return;
    }
    const OnA work(this);
    const std::string name = clip().substr(0, bar);
    float v[kParamCount];
    for (uint32_t i = 0; i < kParamCount; ++i) v[i] = P(i).def;
    parsePatchText(clip().c_str() + bar + 1, [&](uint32_t i, float x) { v[i] = x; });
    if (b) {
        std::copy(v, v + kParamCount, morphVals);
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (locked[i]) morphVals[i] = vals[i];
        morphVals[pMorph] = 0;
        sendMorph(name);
    } else
        changeA([&] {
            for (uint32_t i = 0; i < kParamCount; ++i)
                if (!P(i).output && !locked[i] && (!isShared(i) || isFxParam(i))) vals[i] = v[i]; // not how you play
            panelName = name;
            pushPatch();
        });
    flash("pasted " + name);
}

void ComplexUI::morphAction(int k)
{
    const OnA work(this);
    if (armMode == kArmSuspend) disarm(false);
    const auto newA = [this] {
        changeA([this] { randomise(); });
        panelName = "random sound";
    };
    switch (k) {
    case kMorphPickA: openBrowser(std::max(1u, folderOf(preset)), false); break;
    case kMorphPickB: openBrowser(std::max(1u, folderOf(preset)), true); break;
    case kMorphPresetA: {
        std::mt19937 g((uint32_t)std::chrono::steady_clock::now().time_since_epoch().count());
        const int i = 1 + (int)(g() % (presetTotal() - 1));
        changeA([&] { loadPreset(i); });
        break;
    }
    case kMorphPresetB:
        randomB(true);
        flash("b: " + morphName);
        break;
    case kMorphSoundA:
        newA();
        flash("a: a new random sound");
        break;
    case kMorphSoundB:
        randomB(false);
        flash("b: a new random sound");
        break;
    case kMorphBoth:
        newA();
        randomB(false);
        flash("a and b: new sounds");
        break;
    case kMorphCopy:
        std::copy(vals, vals + kParamCount, morphVals);
        morphVals[pMorph] = 0;
        sendMorph(aName());
        flash("this sound is b");
        break;
    case kMorphSwap: {
        pinB();
        float a[kParamCount];
        std::copy(vals, vals + kParamCount, a);
        const float m = vals[pMorph];
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!isShared(i)) vals[i] = morphVals[i];
        vals[pMorph] = 1.f - m;
        pushPatch(); // the same sound, seen from the other side
        std::copy(a, a + kParamCount, morphVals);
        morphVals[pMorph] = 0;
        const std::string was = morphName;
        sendMorph(aName());
        panelName = was;
        flash("panel: " + was);
        break;
    }
    case kMorphKeep:
        if (morphing()) {
            bakeMorph();
            flash("blend kept");
        } else
            flash("nothing to keep");
        break;
    }
    repaint();
}

END_NAMESPACE_DISTRHO
