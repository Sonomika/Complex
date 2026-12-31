// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The computer keyboard: typing names and searches, and passing notes on to the host.
#include "Panel.h"
#include "WindowsCalls.h"
#include "Application.hpp"
#include "DistrhoStandaloneUtils.hpp"

START_NAMESPACE_DISTRHO

void ComplexUI::shareKeyboard()
{
#ifdef _WIN32
    void* const own = (void*)getWindow().getNativeWindowHandle();
    if (!own) return;
    const bool have = GetFocus() == own, want = wantKeys();
    if (want && !have && !wantedKeys)
        SetFocus(own); // once, when typing starts
    else if (!want && have) {
        if (void* const parent = GetParent(own)) SetFocus(parent);
    }
    wantedKeys = want;
#endif
}

bool ComplexUI::repeatedChar(uint ch)
{
    const auto now = std::chrono::steady_clock::now();
    const bool r = ch == lastChar && now - lastCharAt < std::chrono::milliseconds(12);
    lastChar = ch;
    lastCharAt = now;
    return r;
}

bool ComplexUI::mouseReallyDown()
{
#ifdef _WIN32
    return (GetAsyncKeyState(GetSystemMetrics(23 /*SM_SWAPBUTTON*/) ? 2 /*VK_RBUTTON*/ : 1 /*VK_LBUTTON*/) & 0x8000) !=
           0;
#else
    return true;
#endif
}

// ------------------------------------------------------------ the standalone
bool ComplexUI::standalone() const
{
    return getApp().isStandalone();
}

// every MIDI keyboard plays, also one that is plugged in later when there was none
void ComplexUI::findMidi()
{
    if (standalone() && !getWindow().isIgnoringKeyRepeat())
        getWindow().setIgnoringKeyRepeat(true); // one press, one note
    if (!standalone() || !isUsingNativeAudio() || !supportsMIDI() || isMIDIEnabled()) return;
    const auto now = std::chrono::steady_clock::now();
    if (now - lookedForMidi < std::chrono::seconds(3)) return;
    lookedForMidi = now;
    requestMIDI();
}

// a w s e d ... are the keys of a piano, z and x change the octave. In a host the host does this
bool ComplexUI::playKey(const KeyboardEvent& ev)
{
    if (!standalone() || ev.mod & (kModifierControl | kModifierAlt | kModifierSuper)) return false;
    const uint key = ev.key >= 'A' && ev.key <= 'Z' ? ev.key + 32 : ev.key;
    const auto down = keysDown.find(key);
    if (!ev.press) {
        if (down == keysDown.end()) return false;
        sendNote(0, down->second, 0);
        keysDown.erase(down);
        return true;
    }
    if (down != keysDown.end()) return true; // the computer repeats a held key
    if (key == 'z' || key == 'x') {
        keyOctave = std::max(0, std::min(8, keyOctave + (key == 'x' ? 1 : -1)));
        flash("octave " + std::to_string(keyOctave - 2));
        return true;
    }
    static const char keys[] = "awsedftgyhujkolp;";
    const char* const at = key > 0 && key < 128 ? std::strchr(keys, (int)key) : nullptr;
    if (at == nullptr) return false;
    const uint8_t note = (uint8_t)std::min(127, keyOctave * 12 + (int)(at - keys));
    keysDown[key] = note;
    sendNote(0, note, 100);
    return true;
}

void ComplexUI::letKeysGo()
{
    for (const auto& k : keysDown) sendNote(0, k.second, 0);
    keysDown.clear();
}

void ComplexUI::uiFocus(bool focus, CrossingMode)
{
    if (!focus) letKeysGo(); // the window that gets the keys now also gets their release
}

bool ComplexUI::onKeyboard(const KeyboardEvent& ev)
{
    if (!naming && ev.press) {
        if (ev.key == kKeyEscape && menuOpen && searchFocus) {
            searchFocus = false;
            query.clear();
            menuScroll = 0;
            repaint();
            return true;
        }
        if (ev.key == kKeyEscape && (menuOpen || bigMat || ctxOpen || dropOpen || menu != kMenuNone)) {
            if (menuOpen && !query.empty()) {
                query.clear();
                menuScroll = 0;
                repaint();
            } else
                escape();
            return true;
        }
        if (menuOpen) {
            switch (ev.key) {
            case kKeyUp: stepInList(-1); return true;
            case kKeyDown: stepInList(1); return true;
            case kKeyLeft: stepInList(-kListRows); return true;
            case kKeyRight: stepInList(kListRows); return true;
            case kKeyEnter:
                if (searchFocus) {
                    searchFocus = false;
                    repaint();
                    return true;
                }
                break; // found it: play it
            case kKeyBackspace:
                if (searchFocus) {
                    if (!query.empty()) {
                        query.pop_back();
                        menuScroll = 0;
                        repaint();
                    }
                    return true;
                }
                break;
            }
            if (!searchFocus) return playKey(ev);
            return true; // letters arrive through onCharacterInput; when not searching they are the host's,
                         // to play notes
        }
    }
    if (!naming) return playKey(ev);
    if (!ev.press) return playKey(ev);
    if (ev.key == kKeyEnter)
        finishNaming();
    else if (ev.key == kKeyEscape)
        escape();
    else if (ev.key == kKeyBackspace || ev.key == kKeyDelete) {
        if (!nameBuf.empty()) nameBuf.pop_back();
    } else
        return true; // printable keys arrive through onCharacterInput (with shift applied)
    repaint();
    return true;
}

bool ComplexUI::onCharacterInput(const CharacterInputEvent& ev)
{
    if (menuOpen && !naming) { // search
        if (!searchFocus) return false;
        if (repeatedChar(ev.character)) return true;
        if (ev.character >= 32 && ev.character < 127 && query.size() < 24 && !(query.empty() && ev.character == 32)) {
            query += (char)ev.character;
            menuScroll = 0;
            menuHover = ~0u;
            repaint();
        }
        return true;
    }
    if (!naming) return false;
    const uint ch = ev.character;
    if (repeatedChar(ch)) return true;
    if (ch >= 32 && ch < 127 && ch != '|' && ch != ',' && nameBuf.size() < 24) {
        if (!typedName) {
            nameBuf.clear();
            typedName = true;
        } // first key replaces the default name
        nameBuf += (char)ch;
    }
    repaint();
    return true;
}

END_NAMESPACE_DISTRHO
