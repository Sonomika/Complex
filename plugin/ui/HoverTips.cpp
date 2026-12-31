// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The help that appears when the pointer rests on a control.
#include "Panel.h"
#include <cctype>

START_NAMESPACE_DISTRHO

Tip ComplexUI::tipAt(float x, float y) const
{
    if (menuOpen || naming) return {nullptr, nullptr};
    if (inLcd(x, y))
        return {"Program display", "Shows the preset, and the value of any control you move. Click it to open the "
                                   "preset folders. Right-click any control to lock it, so it keeps its value when "
                                   "the preset changes; right-click here for init, unlock all and the skins."};
    for (int i = 0; i < 4; ++i)
        if (x > actX[i] - 9 && x < actX[i] + actW[i] && std::fabs(y - actY) < 9) { // the light or its word
            static const Tip t[4] = {{"Cycler light", "Shows the cycler moving."},
                                     {"Envelope light", "Lights while a note's envelope is open."},
                                     {"XLFO light", "Shows the slow XLFO moving."},
                                     {"Low pass gate light", "Shows how far the gate is open: what you hear."}};
            return t[i];
        }
    if (std::fabs(x - 285) < 9 && std::fabs(y - 117) < 9)
        return {"Suspend light", "Blinks while suspend holds your changes back."};
    if (std::fabs(x - 410) < 9 && std::fabs(y - 117) < 9)
        return {"XLFO light", "Shows the XLFO moving; blinks while assign is on."};
    const Ctl* c = hit(x, y);
    if (!c) return {nullptr, nullptr};
    switch (c->t) {
    case PresetBtn: {
        static const Tip t[7] = {
            {"esc", "Backs out: ends naming, closes menus, cancels suspend."},
            {"recall", "Reloads the current preset, throwing away changes."},
            {"store", "Saves the sound as a user preset (shift-click for a new one), then type a name."},
            {"", ""},
            {"rand",
             "Makes a random patch. An LFO you assigned yourself keeps its targets and speed; so do locked controls."},
            {"prev", "Loads the previous preset."},
            {"next", "Loads the next preset: all the factory ones, then yours."}};
        return t[c->val];
    }
    case ModeBtn:
        if (c->val == kArmSuspend)
            return {"Suspend", "Click, then move controls: nothing changes until you click again, so you can set "
                               "up a jump. The Esc key throws the changes away."};
        if (c->val == kArmAssign)
            return {"Assign", "Click, then move a control to send the XLFO to it. Move up or down for the amount. "
                              "Ends when you touch anything else."};
        return {"Uncertainty / cycler assign",
                "Click, then move speed, cycle, width or height to randomise them each cycle, or move another "
                "control (frequency, pitch, timbre, level...) to send the cycler to it. Up = positive, down = "
                "negative. Ends after 6 s or when you touch a control it can't use."};
    case KeyTrigLed:
        return {"Key trig",
                "Lit = key trig: the cycler runs one cycle per note. Pull speed to the bottom to turn it on."};
    case ComboBtn: {
        static const Tip t[6] = {
            {"Modulation type", "Steps through f.m., a.m., both and off."},
            {"Frequency range",
             "Steps through low, high and track (both lit), then the same three with cycle. Hold: fm on or off."},
            {"Modulation from",
             "Steps through off, cc2, pressure and cycle as the source that adds modulation. Hold: its assignment "
             "page (pick a source with < >, drag on the screen for the amount)."},
            {"Pitch from", "Steps through key, key + cycle, cycle and off. Hold: its assignment page (pick a "
                           "source with < >, drag on the screen for the amount)."},
            {"Timbre from", "Steps through off, cc1, pressure and cycle as the source that adds folding. Hold: its "
                            "assignment page (pick a source with < >, drag on the screen for the amount)."},
            {"Trigger", "Steps through key, cycle and key + cycle."}};
        return t[c->val];
    }
    case OptIcon: {
        static const Tip t[kMenuCount] = {
            {"", ""},
            {"Mod matrix", "Sends any source to any control. Drag a cell up or down to set the amount."},
            {"Pitch options", "Quantize scale, root note and tuning."},
            {"Cycler options", "Second shape and mix, tempo sync, restart on every note."},
            {"Mod osc options", "FM from the complex oscillator, frequency quantize, MIDI channel 2."},
            {"Gate options", "Low pass gate resonance and vactrol speed."},
            {"FX options", "Decay, pre-delay, tone, modulation and more for both effects, freeze, and tempo sync. "
                           "Each effect shows the settings it uses."},
            {"XLFO, chaos and random options", "XLFO tempo sync, chaos type and rate, random slew."},
            {"Voice options", "Pitch bend range, MPE, unison voices and detune."},
            {"Morph options", "Pick or randomise the two sounds, swap them, or keep the blend as your sound."},
            {"Sub osc", "A steady low oscillator under the sound: level, octave and tone."},
            {"Voice drive options", "Six kinds of distortion, tone and mix."}};
        return t[c->val];
    }
    case Act:
        if (menu != kMenuMorph) return {nullptr, nullptr};
        switch (c->val) {
        case kMorphPickA:
        case kMorphPickB:
            return {
                c->val == kMorphPickA ? "Sound a" : "Sound b",
                "Click the name to pick from the preset browser, or step through them with the arrows or the wheel."};
        case kMorphPresetA:
        case kMorphPresetB: return {"Random preset", "Picks one of the presets for this side. The other side stays."};
        case kMorphSoundA:
        case kMorphSoundB:
            return {"Random sound",
                    "Makes a brand new sound for this side. The other side and the morph knob stay, and "
                    "so do locked controls."};
        case kMorphBoth:
            return {"Random both", "Two brand new sounds at once. Turn the morph knob to go between them."};
        case kMorphSwap: return {"Swap", "Trades a and b. What you hear stays the same."};
        case kMorphCopy:
            return {"Copy a to b", "Puts the sound on the panel on both sides: change a, then morph back."};
        default: return {"Keep blend", "Makes what you hear now the sound on the panel."};
        }
    case OptClose: return {"Close", "Closes this menu and brings the logo back."};
    case MatCell: {
        static char title[64];
        std::snprintf(title, sizeof(title), "%s > %s", kMatSrcNames[matSrcOf(c->p)], dstName(matDstOf(c->p)).c_str());
        if (matSrcOf(c->p) == (int)kMatPaged)
            return {title, "Keytrack: up = more on higher keys and less on lower ones, down = the other way round. "
                           "Middle C is where nothing changes. Double-click clears."};
        return {title, "Drag up for positive, down for negative. Double-click clears. Shift = fine."};
    }
    default: break;
    }
    if (const int n = fxAdvIndex(c->p);
        n >= 0 && n < 7 && fxEcho((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]) >= 0)
        return echoTip(n);
    if (const int n = fxAdvIndex(c->p); n >= 0 && fxMotion((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]) >= 0) {
        const int k = fxMotion((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]);
        if (n == 0) return {"Depth", "How far it moves."};
        if (n == 1)
            return {"Shape",
                    "The movement in one cycle: sine, triangle, falling, rising, square, short, pluck or random."};
        if (n == 2 && k == 2) return {"Cutoff", "Where the filter starts. The movement opens it from here."};
        if (n == 3) return {"Smooth", "Rounds off the corners of the shape."};
        if (n == 4 && k == 2) return {"Resonance", "How sharply the filter rings."};
        if (n == 5 && k == 6) return {"Repeats", "How many times each piece is heard before the next one is caught."};
        if (n == 5)
            return {"Pattern",
                    "How many of every eight cycles take part, spread out evenly. All the way up = every one."};
        if (n == 6) {
            static const Tip own[10] = {{"", ""},
                                        {"", ""},
                                        {"Filter type", "Low pass, band pass, high pass or notch."},
                                        {"Noise colour", "From a dark rumble to a bright hiss."},
                                        {"Kind of drive", "Which of the six distortions."},
                                        {"Interval", "How far the pitch moves."},
                                        {"Pitch step", "Each repeat goes up or down by this much. Middle = none."},
                                        {"", ""},
                                        {"Speed", "How slowly each piece plays."},
                                        {"", ""}};
            return own[k];
        }
    }
    if (const int n = fxAdvIndex(c->p); n >= 0 && fxFilter((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]) >= 0) {
        if (n == 0) return {"Resonance", "How sharply the filter rings."};
        if (n == 1) return {"Drive", "How hard the sound is pushed into the filter."};
        if (n == 3) return {"Stereo", "Moves the cutoffs of left and right apart."};
        if (n == 2) return {"Slope", "Single, or the same filter twice: it cuts twice as steeply."};
    }
    if (const int n = fxAdvIndex(c->p); n >= 0 && fxDirt((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]) >= 0) {
        if (n == 0)
            return {"Input gain",
                    "How hot the sound goes in. Up = more of it is distorted, down = only the loud parts."};
        if (n == 1)
            return {"Gain stages", "One, two or three of the same distortion in a row, like amps feeding each other."};
        if (n == 5) return {"Output gain", "The level that comes out."};
    }
    if (const int n = fxAdvIndex(c->p); n >= 0 && fxGrain((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType]) >= 0) {
        static const Tip t[8] = {
            {"Repeats", "How long the pieces keep coming back."},
            {"Activity", "How much goes on: more pieces, more layers, more surprises."},
            {"Filter", "Open in the middle. Left takes the top away, right takes the bottom away."},
            {"Wobble", "Slow drift in the pitch of all the pieces."},
            {"Resonance", "How sharply the filter rings at its edge."},
            {"Shape", "How each piece fades: square, swell, pluck or soft. Past the middle they play backwards."},
            {"Version", "Four versions of this effect, with other speeds, pitches or rhythms."},
            {"Hold", "Freezes what was just played, and the effect goes on playing with it."}};
        return t[n];
    }
    return paramTip(c->p);
}

void ComplexUI::hoverAt(float x, float y)
{
    const Tip t = tipAt(x, y);
    const bool same = t.title && tipNow.title && std::strcmp(t.title, tipNow.title) == 0 && t.text == tipNow.text;
    tipX = x;
    tipY = y;
    if (same) {
        if (tipShown) repaint();
        return;
    }
    const bool was = tipShown;
    tipNow = t;
    tipShown = false;
    tipSince = std::chrono::steady_clock::now();
    if (was) repaint();
}

void ComplexUI::hideTip()
{
    if (tipShown) repaint();
    tipShown = false;
    tipNow = {nullptr, nullptr};
}

void ComplexUI::drawTip()
{
    if (!tipShown || !tipNow.title) return;
    const float w = 250;
    save();
    fontFaceId(fBold);
    fontSize(12);
    float b[4];
    std::string title = say(tipNow.title); // a heading: with a capital, and FM and the like all in capitals
    for (const char* all : {"fm", "am", "mpe", "lfo", "cc"})
        if (title == all)
            for (char& c : title) c = (char)std::toupper((unsigned char)c);
    for (char& c : title)
        if (std::isalpha((unsigned char)c)) {
            c = (char)std::toupper((unsigned char)c);
            break;
        }
    const char* help = say(tipNow.text);
    textLineHeight(1.25f); // before measuring, or the box comes out too short
    textBoxBounds(0, 0, w - 20, help, nullptr, b);
    const float h = 34 + (b[3] - b[1]);
    float x = tipX + 16, y = tipY + 20;
    if (x + w > W - 24) x = tipX - w - 10;
    if (y + h > H - 6) y = tipY - h - 10;
    if (dropOpen) { // beside the list, not on it
        float lx, ly;
        dropPlace(*dropOpen, lx, ly);
        x = lx - w - 8;
        if (x < 4) x = lx + dropColW(*dropOpen) * dropCols(*dropOpen) + 8;
    }
    beginPath();
    roundedRect(x + 2, y + 3, w, h, 5);
    fillColor(tint(Color(0, 0, 0, 0.25f)));
    fill();
    beginPath();
    roundedRect(x, y, w, h, 5);
    fillColor(tint(Color(16, 16, 22, 0.96f)));
    fill();
    beginPath();
    roundedRect(x, y, w, h, 5);
    strokeColor(tint(Color(52, 124, 214)));
    strokeWidth(1);
    stroke();
    fontSize(14);
    fillColor(tint(Color(150, 205, 255)));
    textAlign(ALIGN_LEFT | ALIGN_TOP);
    text(x + 10, y + 8, title.c_str(), nullptr);
    fontSize(12);
    fillColor(tint(Color(225, 232, 245)));
    textLineHeight(1.25f);
    textBox(x + 10, y + 26, w - 20, help, nullptr);
    restore();
}

END_NAMESPACE_DISTRHO
