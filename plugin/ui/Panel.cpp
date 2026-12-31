// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Setting the panel up, keeping it in step with the host, and changing a setting.
#include "Panel.h"

START_NAMESPACE_DISTRHO

ComplexUI::ComplexUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT, true)
{
    // the window may go down to half the size it opens at (without this it can only grow)
    setGeometryConstraints(DISTRHO_UI_DEFAULT_WIDTH / 2, DISTRHO_UI_DEFAULT_HEIGHT / 2, true, true, false);
    for (uint32_t i = 0; i < kParamCount; ++i) vals[i] = initValue(i);
    loadUserPresets();
    loadFavs();
    loadTags();
    loadSkin();
    if (const char* s = complexSound(getPluginInstancePointer()); s && *s) readSound(s);
}

std::string ComplexUI::soundText() const
{
    return std::string(preset < ownFrom() ? "f:" : "u:") + presetName(preset) + "\n" + panelName;
}
void ComplexUI::readSound(const std::string& text)
{
    const size_t end = std::min(text.find('\n'), text.size());
    if (end < 2) return;
    const std::string name = text.substr(2, end - 2);
    const bool own = text[0] == 'u';
    bool found = false;
    for (uint32_t i = own ? ownFrom() : 0; !found && i < (own ? presetTotal() : ownFrom()); ++i)
        if (name == presetName(i)) preset = i, found = true;
    panelName = end < text.size() ? text.substr(end + 1) : "";
    if (!found) { // renamed or deleted since; the sound is still here
        preset = 0;
        if (panelName.empty()) panelName = name;
    }
    browse = (int)preset;
    soundSent = text;
    soundWait = -1;
    repaint();
}
bool ComplexUI::isPreset(uint32_t at) const
{
    float v[kParamCount];
    presetValues(at, v);
    for (uint32_t i = 0; i < kParamCount; ++i) {
        if (P(i).output || i == pMorph || i == pRandClose || i == pKeepFx) continue;
        if (std::fabs(v[i] - (sideB ? aVals[i] : vals[i])) > 0.0005f * (P(i).max - P(i).min)) return false;
    }
    return true;
}
void ComplexUI::findSound() // a song from before the name was kept
{
    for (uint32_t i = 0; i < presetTotal(); ++i)
        if (isPreset(i)) {
            preset = i;
            browse = (int)i;
            repaint();
            return;
        }
    panelName = "untitled";
    repaint();
}
void ComplexUI::keepSound()
{
    if (soundWait >= 0) {
        if (++soundWait < 12) return; // its settings are still on their way
        if (preset == 0 && panelName.empty()) findSound();
        soundWait = -1;
    }
    const std::string now = soundText();
    if (now == soundSent) return;
    soundSent = now;
    setState("sound", now.c_str());
}

void ComplexUI::parameterChanged(uint32_t index, float value)
{
    if (index >= kParamCount) return;
    if (P(index).output && std::fabs(vals[index] - value) < 0.004f) return;
    if (sideB && index == pKeepFx) { // this moves the effects from one side to the other
        const OnA work(this);
        vals[index] = value;
        return;
    }
    if (sideB) {
        aVals[index] = value;
        if (!isShared(index)) return;
    }
    vals[index] = value;
    if (index == pMorph) updateSide();
    repaint();
}

void ComplexUI::goSide(bool b)
{
    if (b == sideB) return;
    if (armMode == kArmSuspend) disarm(true);
    if (b) {
        std::copy(vals, vals + kParamCount, aVals);
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!isShared(i)) vals[i] = morphVals[i];
    } else {
        saveB();
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!isShared(i)) vals[i] = aVals[i];
    }
    sideB = b;
    repaint();
}

void ComplexUI::updateSide()
{
    if (!onA) goSide(hasMorph && vals[pMorph] >= 0.5f);
}

void ComplexUI::saveB()
{
    if (!bChanged) return;
    bChanged = false;
    sendMorph(morphName);
}

void ComplexUI::uiIdle()
{
    // a song saved when the steps were a shape of the lfo; a moment later, when all its settings have arrived
    oldSteps = (vals[pXShape] > 0.5f || vals[pStOn] < 0.5f) && !drag ? oldSteps + 1 : 0;
    if (oldSteps > 8) {
        runSteps(vals);
        pushPatch();
    }
    if (hasMorph && runSteps(morphVals)) sendMorph(morphName, autoB);
    keepSound();
    if (!drag) saveB();
    shareKeyboard();
    findMidi();
    listen();
    if (!message.empty() && std::chrono::steady_clock::now() > messageUntil) {
        message.clear();
        repaint();
    }
    if (tapOn && !tapHeld && std::chrono::steady_clock::now() > tapUntil) {
        tapOn = false;
        repaint();
    }
    if (!readName.empty() && std::chrono::steady_clock::now() > readUntil) {
        readName.clear();
        repaint();
    }
    if ((armMode == kArmUncert || armMode == kArmAssign) && !drag &&
        std::chrono::steady_clock::now() - armUsed > std::chrono::seconds(6)) {
        const bool unc = armMode == kArmUncert;
        disarm(true);
        flash(unc ? "uncertainty off" : "assign off");
    }
    if (tipNow.title && !tipShown && !drag &&
        std::chrono::steady_clock::now() - tipSince > std::chrono::milliseconds(1100)) {
        tipShown = true;
        repaint();
    }
    // sync check: does the engine hold what the panel shows? (counts only differences that last over a second)
    if (const cx::Engine* eng = complexEngine(getPluginInstancePointer())) {
        { // the lights: read here, not through the host, which may pass output values on late or not at all
            float moved = std::fabs(eng->mGate - gateNow);
            for (uint32_t a = 0; a < kMatRows; ++a) moved = std::max(moved, std::fabs(eng->mSrc[a] - srcNow[a]));
            vals[pOutCyc] = eng->mCyc;
            vals[pOutEnv] = eng->mEnv;
            vals[pOutXlfo] = eng->mXlfo;
            vals[pOutLpg] = eng->mLpg;
            if (moved > 0.012f) {
                std::copy(eng->mSrc, eng->mSrc + kMatRows, srcNow);
                gateNow = eng->mGate;
                repaint();
            }
        }
        const float* ev = eng->base;
        int diff = 0;
        uint32_t first = kParamCount;
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!P(i).output && std::fabs(ev[i] - sideA()[i]) > 1e-4f) {
                if (!diff) first = i;
                ++diff;
            }
        const auto now = std::chrono::steady_clock::now();
        if (!diff) {
            syncSince = now;
            if (syncDiff) {
                syncDiff = 0;
                repaint();
            }
        } else if (now - syncSince > std::chrono::milliseconds(1000) && (diff != syncDiff || first != syncFirst)) {
            syncDiff = diff;
            syncFirst = first;
            repaint();
        }
        if (!syncKnown) {
            syncKnown = true;
            repaint();
        }
    }
    if (heldBtn && !heldFired && std::chrono::steady_clock::now() - heldSince > std::chrono::milliseconds(450)) {
        heldFired = true;
        if (!mouseReallyDown()) {
            heldBtn = nullptr;
            return;
        } // the host swallowed the release: it was a click, keep the step
        for (const auto& u : heldUndo) setMany({{u.first, u.second}}); // a hold: take back the step made on the press
        heldUndo.clear();
        if (heldBtn->t == CycleBtn) {
            voicePage = true;
            assignPage = false;
            repaint();
            return;
        }
        if (heldBtn->val == kCbFreq || heldBtn->val == kCbTrigger) {
            comboPress(heldBtn->val, true);
            repaint();
            return;
        } // (hold) fm / (hold) key vel sens
        assignPage = true;
        voicePage = false;
        assignDst = comboDest(heldBtn->val);
        // start on the source already routed here, else the cycler
        assignSrc = 0;
        for (uint32_t a = 0; a < kMatSrc; ++a)
            if (std::fabs(vals[matParam(a, (uint32_t)assignDst)]) > 0.001f) {
                assignSrc = (int)a;
                break;
            }
        repaint();
    }
    // the scope and the activity lights move: about 30 frames a second while there is sound or a control is held,
    // half that when silent
    if (++scopeTick % (meterDb > -70.f || drag ? 2 : 4) == 0) repaint();
    if (armMode != kArmNone || naming) repaint(); // blinking LEDs / cursor
}

float ComplexUI::evScale() const
{
    const Window& w = getWindow();
    return std::max(0.05f, std::min((float)w.getWidth() / W, (float)w.getHeight() / kWinH));
}

void ComplexUI::edit(uint32_t p, bool started)
{
    if (armMode != kArmSuspend && (!sideB || isShared(p))) editParameter(p, started); // the host only knows a
}

void ComplexUI::setParam(uint32_t p, float v)
{
    if (p == pKeepFx && sideB) {
        const OnA work(this);
        setParam(p, v);
        return;
    }
    const ParamInfo& i = P(p);
    v = std::fmax(i.min, std::fmin(i.max, v));
    if (i.kind != kCont) v = std::round(v);
    if (v == vals[p]) return;
    vals[p] = v;
    if (sideB && isShared(p)) aVals[p] = v;
    if (sideB && !isShared(p)) { // heard at once; written to the session when the mouse is let go
        morphVals[p] = v;
        autoB = false;
        bChanged = true;
        if (cx::Engine* eng = const_cast<cx::Engine*>(complexEngine(getPluginInstancePointer()))) eng->target[p] = v;
#ifdef COMPLEX_LINT
        std::printf("SETB %s %.3f\n", P(p).symbol, v);
        std::fflush(stdout);
#endif
        repaint();
        return;
    }
    if (v != 0.f && isMatParam(p) && matDstOf(p) == (int)kDstMorph) ensureMorph(); // something to morph to
    if (armMode == kArmSuspend)
        dirty[p] = true; // held back until suspend is released
    else
        setParameterValue(p, v);
    if (p == pMorph) updateSide();
#ifdef COMPLEX_LINT
    std::printf("SET %s %.3f\n", P(p).symbol, v);
    std::fflush(stdout);
#endif
    repaint();
}

END_NAMESPACE_DISTRHO
