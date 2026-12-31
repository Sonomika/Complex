// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The synth: takes notes and settings, gives audio. It knows nothing about the plugin format or the panel,
// so the tests can run it on its own.
#pragma once

#include "../Params.h"
#include "Chaos.h"
#include "Cycler.h"
#include "Effects.h"
#include "Filters.h"
#include "Links.h"
#include "Math.h"
#include "Voice.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cx {

struct Engine {
    float sr = 48000, p[kParamCount];
    // preset morph: base = what the panel and host set, target = preset B; p (what the engine plays) is the blend
    float base[kParamCount], target[kParamCount];
    bool hasTarget = false;
    void setAdv(FxAdv& a, uint32_t b) const // eight parameters in a row from b (see Params.h)
    {
        a.decay = sm[b];
        a.pre = sm[b + 1];
        a.tone = sm[b + 2];
        a.mod = sm[b + 3];
        a.low = sm[b + 4];
        a.p1 = sm[b + 5];
        a.p2 = sm[b + 6];
        a.freeze = p[b + 7] > 0.5f;
    }
    bool routed(uint32_t dst) const
    {
        for (uint32_t a = 0; a < kMatRows; ++a)
            if (base[matParam(a, dst)] != 0.0f) return true;
        return false;
    }
    bool morphRouted() const { return routed(kDstMorph); }
    void applyMorph()
    {
        const float mm = hasTarget && morphRouted()
                             ? std::max(0.0f, std::min(1.0f, base[pMorph] + gLast[kDstMorph] * 0.5f))
                             : base[pMorph];
        morphing = hasTarget && (mm > 0.0005f || base[pMorph] > 0.0005f);
        if (morphing)
            morphParams(base, target, mm, p, base[pMorph]);
        else
            std::copy(base, base + kParamCount, p);
        const float t = std::max(0.0f, std::min(1.0f, (mm - 0.2f) / 0.6f));
        side = morphing ? t * t * (3 - 2 * t) : 0.0f;
    }
    // What a dial can do, a switch can't: go from one value to the other. So for the switches that make the sound, both
    // sides are played and blended, from 0.2 to 0.8 of the morph. side: 0 = only a, 1 = only b
    bool morphing = false;
    float side = 0, sideNow = 0;
    int choice(uint32_t i, bool b) const { return (int)((!morphing ? p[i] : b ? target[i] : base[i]) + 1e-4f); }
    float sm[kParamCount];                  // smoothed continuous params
    DriveLanes lastDrive[2];                // left and right, after the effects
    float driveAt[3] = {0, 1, 0};           // how much of the drive is at each of its places, faded
    float fxOn[2] = {1, 1}, fxOnK = 0.005f; // the two effects' on / off, faded
    float keyNow = 0;                       // the newest key as a modulation source, for the shared controls
    // keytracking: 0 at middle C, 1 three octaves up, -1 three octaves down
    static float keyOf(const Voice& v) { return clampf((v.targetNote - v.detune - 60.0f) / 36.0f, -1.5f, 1.5f); }
    bool fxSwapped = false;                // FX 2 comes first
    bool xlfoHit = false, xlfoDone = true; // the xlfo as an envelope: it starts now; it is over
    float volNow = 0;                      // how far another envelope than the first makes the volume, faded
    int volEnv = 0;                        // which: 0 = the second, 1 = the third, 2 = none: as long as the key is held
    float opensAt = -1, opens = 0.0025f;   // the attack of the gate, and what that is in seconds
    float freeNow = 0;                     // how far the filter goes its own way, faded
    float fxDip = 1, fxDipStep = 0.005f;
    bool smooth[kParamCount];
    // exactly clean up to -3 dB, then rounds off so it never passes 0 dB
    static float softCeiling(float x)
    {
        const float k = 0.7079f, a = std::fabs(x);
        if (a <= k) return x;
        return std::copysign(k + (1.0f - k) * ftanh((a - k) / (1.0f - k)), x);
    }
    mutable float outPeak = 0; // loudest sample since the panel last looked, before the output ceiling (1 = 0 dB)
    Voice voices[kMaxVoices];
    float bend = 0, cc1 = 0, cc2 = 0, press = 0;
    // host transport for tempo sync
    double bpm = 120.0, beat = 0.0;
    bool playing = false, wasPlaying = false;
    void setTransport(bool isPlaying, double tempo, double beatPos)
    {
        if (tempo > 1.0) bpm = tempo;
        if (isPlaying && !playing) stepRun = false; // per-note steps start over with the song
        playing = isPlaying;
        if (playing) beat = beatPos;
    }
    bool mpe() const { return p[pMpe] > 0.5f; }
    // per-note expression from MIDI
    void polyPressure(int note, int v)
    {
        for (Voice& vo : voices)
            if (vo.note == note && vo.held) vo.press = v / 127.0f;
    }
    void channelPressure(int ch, int v)
    {
        if (mpe() && ch != 0) {
            for (Voice& vo : voices)
                if (vo.ch == ch && vo.held) vo.press = v / 127.0f;
        } else
            press = v / 127.0f;
    }
    void channelBend(int ch, int v14)
    {
        if (mpe() && ch != 0) {
            const float b = (v14 - 8192) / 8192.0f * 48.0f;
            for (Voice& vo : voices)
                if (vo.ch == ch) vo.bendSemi = b;
        } else
            pitchBend(v14);
    }
    void channelCC(int ch, int cc, int val)
    {
        if (mpe() && ch != 0 && cc == 74) {
            for (Voice& vo : voices)
                if (vo.ch == ch && vo.held) vo.slide = val / 127.0f;
            return;
        }
        controlChange(cc, val);
    }
    Links links; // hardware knobs
    bool pedalDown = false;
    uint16_t pedalled[128] = {}; // let go, but the pedal holds them: a bit for each channel
    int heldNotes[128];
    int heldCount = 0; // key stack for mono / legato / unison
    int modNotes[128];
    int modCount = 0;
    uint32_t ageCounter = 1;
    int lastNote = -1;                        // none yet: the first note has nothing to slide from
    int chordNow[16] = {}, chordWas[16] = {}; // poly: the notes that came together, and those before them
    int chordNowCount = 0, chordWasCount = 0;
    int lead = 0, lastMode = 0, lastUnison = kUnisonVoices;
    uint32_t rr = 0;           // round robin counter
    int noteCh = 0, offCh = 0; // channel of the note being started / released (MPE)
    uint64_t clock = 0, lastOnClock = 0;
    int chordIndex = 0;
    bool anyOn = false;
    Cycler cyc;
    FxUnit fx, fx2;
    Rng noise;
    Chaos chaos;
    float xlShapeWas = -1, xlGap = 0; // when the xlfo changes its wave: from where it was
    float xlSoft = 0, xlfoPhase = 0, cycGateTimer = 0;
    // the xlfo as steps: where it is, the step it came from (for smooth), and the note events waiting for it
    int stepIdx = 0, stepFrom = 0;
    // What the steps have become: a step that comes by may get another pitch, and with more of it another level. It is
    // as written again when its slider moves, and all are when the dial is at the bottom.
    struct Rewritten {
        bool on = false;
        float pitch = 0, level = 0, fromPitch = 0, fromLevel = 0;
    } rewritten[8];
    float stepPitch(int k) const { return rewritten[k].on ? rewritten[k].pitch : sm[pStep1 + k]; }
    float stepLevel(int k) const { return rewritten[k].on ? rewritten[k].level : p[pStLev1 + k]; }
    int levelIdx = 0;
    long long levelAt = 0;
    float levelPhase = 0; // the levels, when they have a length or a speed of their own
    void rewriteLevel(int k, float corrupt)
    {
        Rewritten& w = rewritten[k];
        if (noise.uni() >= corrupt * corrupt || noise.uni() >= 2 * corrupt - 1) return;
        if (!w.on) w.pitch = p[pStep1 + k];
        w.on = true;
        w.fromPitch = p[pStep1 + k];
        w.fromLevel = p[pStLev1 + k];
        w.level = noise.uni() < 0.3f ? 0.0f : 0.35f + 0.65f * noise.uni();
    }
    void rewrite(int k, int len, float corrupt, bool both)
    {
        Rewritten& w = rewritten[k];
        if (noise.uni() >= corrupt * corrupt) return;
        // the new pitch stays among those of the pattern, a little to each side
        float lo = 1, hi = -1;
        for (int i = 0; i < len; ++i) lo = std::min(lo, p[pStep1 + i]), hi = std::max(hi, p[pStep1 + i]);
        const float room = 0.08f + 0.15f * (hi - lo);
        if (!w.on) w.level = p[pStLev1 + k];
        w.on = true;
        w.fromPitch = p[pStep1 + k];
        w.fromLevel = p[pStLev1 + k];
        w.pitch = clampf(lo - room + (hi - lo + 2 * room) * noise.uni(), -1, 1);
        if (both && noise.uni() < 2 * corrupt - 1) // past the middle the rhythm goes too: a rest, or a hit
            w.level = noise.uni() < 0.3f ? 0.0f : 0.35f + 0.65f * noise.uni();
    }
    float levelOut = 0;
    float besideAt = 0, beside = 0; // 1: the fold goes beside the filter
    float stepPhase = 0, stepOut = 0, stepSemi = 0, stepGate = 0;
    bool stepNote = false, stepFirst = false, stepRun = false;
    Biquad dcL, dcR;
    // compatibility handles (tests, meters): the first voice
    Envelope& env = voices[0].env;
    LowPassGate& lpg = voices[0].lpg;
    float& velocity = voices[0].velocity;
    // meters
    float gLast[kMatEvery] =
        {}; // shared modulation from the sample before (the xlfo speed and cycler height feed the matrix itself)
    float mMd[kMatEvery] =
        {}; // what the matrix is adding to each destination right now (for the moving dots on the panel)
    float mCyc = 0, mEnv = 0, mXlfo = 0, mLpg = 0;
    float mSrc[kMatRows] = {}, mGate = 0; // every modulation source right now as a brightness 0 .. 1, and what opens
                                          // the gate (for the slider lights)
    // display: the last 4096 output samples (mono) and the frequency of the most recent voice
    static constexpr uint32_t kScopeLen = 4096;
    float scope[kScopeLen] = {};
    uint32_t scopePos = 0;
    float leadHz = 0;

    Engine()
    {
        for (uint32_t i = 0; i < kParamCount; ++i) {
            p[i] = sm[i] = base[i] = target[i] = initValue(i);
            smooth[i] = P(i).kind == kCont && !P(i).output;
        }
        voices[0].note = 60;
        // free-running oscillators: each voice starts at its own point in the wave, so stacked voices don't add up in
        // phase
        for (int i = 1; i < kMaxVoices; ++i) {
            voices[i].cPhase = frac(0.37f * i);
            voices[i].mPhase = frac(0.61f * i);
        }
    }
    Engine(const Engine&) = delete;
    void setSampleRate(float rate)
    {
        sr = rate;
        fx.init(rate);
        fx2.init(rate);
        fxOnK = 1.0f - std::exp(-1.0f / (0.004f * rate));
        fxDipStep = 1.0f / (0.005f * rate);
        const float os = sr * 2.0f;
        uint32_t tapeNo = 1;
        for (Voice& v : voices) {
            v.early.start(tapeNo, sr); // the same piece of tape
            v.vdrive.start(tapeNo++, sr);
            v.noiseLp.lowpass(9000.0f, os, 0.707f);
        }
        for (DriveLanes& d : lastDrive) d.start(tapeNo, sr); // alike, so the middle stays in the middle
        dcL.highpass(12.0f, sr, 0.707f);
        dcR.highpass(12.0f, sr, 0.707f);
    }
    void reset()
    {
        heldCount = modCount = 0;
        fx.clear();
        fx2.clear();
        cyc.reset();
        for (Voice& v : voices) {
            v.env = Envelope();
            v.lpg = LowPassGate();
            v.down.reset();
            v.foldDown.reset();
            v.right.on = false;
            v.held = false;
        }
        dcL.reset();
        dcR.reset();
    }

    // A sample no working synth makes: not a number, infinite, or 36 dB too loud. Looks at the bits, because the plugin
    // is built with -ffast-math, which lets the compiler assume that std::isfinite is always true.
    static bool isBroken(float x)
    {
        uint32_t bits;
        std::memcpy(&bits, &x, sizeof(bits));
        return (bits & 0x7fffffffu) > 0x42800000u; // the size of the number 64.0f
    }
    // Start over from a clean state after a broken sample, so one bad number can't silence the synth or blast the
    // speakers.
    void recover()
    {
        ++recoveries;
        for (uint32_t i = 0; i < kParamCount; ++i) sm[i] = p[i] = base[i] = isBroken(base[i]) ? P(i).def : base[i];
        for (Voice& v : voices) v = Voice();
        voices[0].note = 60;
        setSampleRate(sr); // sets the voices' filters up again and empties the effects
        reset();
        chaos = Chaos();
        cyc = Cycler();
        xlfoPhase = cycGateTimer = stepPhase = stepOut = stepSemi = stepGate = 0;
        bend = cc1 = cc2 = press = 0;
        pedalDown = false;
        std::fill(gLast, gLast + kMatEvery, 0.0f);
        std::fill(mMd, mMd + kMatEvery, 0.0f);
        fxOn[0] = fxOn[1] = 1;
        fxSwapped = p[pFxOrder] > 0.5f;
        fxDip = 1;
    }
    int recoveries = 0;

    int mode() const { return lastMode; }
    int wantedUnison() const { return std::max(2, std::min(kMaxVoices, (int)std::lround(p[pVUnison]))); }
    // a morph that passes from one voice mode to another waits until nothing sounds, or for the next first key
    bool modeWaits(bool firstKey) const
    {
        if (!morphing || firstKey ||
            (choice(pVoiceMode, false) == choice(pVoiceMode, true) &&
             choice(pVUnison, false) == choice(pVUnison, true)))
            return false;
        for (const Voice& v : voices)
            if (v.held || v.busy()) return true;
        return false;
    }
    // switching voice mode while notes ring: release them all so nothing can hang (checked on every note event and
    // block)
    void syncMode(bool firstKey = false)
    {
        const int m = (int)p[pVoiceMode], u = wantedUnison();
        if (m == lastMode && (m != kVmUnison || u == lastUnison)) {
            lastUnison = u;
            return;
        }
        if (modeWaits(firstKey)) return;
        for (Voice& v : voices) {
            if (v.held || v.busy()) {
                v.held = false;
                v.startDelay = 0;
                v.end();
            }
        }
        heldCount = 0;
        lastMode = m;
        lastUnison = u;
    }
    int unisonCount() const { return lastUnison; }
    int polyLimit() const { return std::max(2, std::min(kMaxVoices, (int)std::lround(p[pPolyVoices]))); }
    // which held key plays when there is one note at a time: the last, the lowest or the highest
    bool winsOver(int a, int b) const
    {
        const int prio = (int)std::lround(p[pNotePrio]);
        return prio == 0 || a == b || (prio == 1 ? a < b : a > b);
    }
    int chosenNote() const
    {
        int best = heldNotes[heldCount - 1];
        for (int i = 0; i < heldCount; ++i)
            if ((int)std::lround(p[pNotePrio]) != 0 && winsOver(heldNotes[i], best)) best = heldNotes[i];
        return best;
    }
    int variations() const { return 8; } // every voice its own character (v1.11: no variation count)
    int voiceCount() const
    {
        const int m = mode();
        return m == kVmPoly ? kMaxVoices : (m == kVmUnison ? unisonCount() : 1);
    }
    // fixed character of each variation slot (slot 0 is the plain voice): pitch, timbre, envelope, filter, pan
    static float slotVal(int dim, int slot)
    {
        static const float t[5][8] = {{0, 0.71f, -0.58f, 0.33f, -0.92f, 0.49f, -0.21f, 0.97f},  // pitch
                                      {0, -0.63f, 0.86f, -0.31f, 0.44f, -0.95f, 0.18f, 0.69f},  // timbre
                                      {0, 0.52f, -0.77f, 0.94f, -0.36f, 0.12f, -0.88f, 0.61f},  // envelope
                                      {0, -0.81f, 0.39f, 0.66f, -0.47f, 0.93f, -0.15f, -0.72f}, // filter
                                      {0, -0.8f, 0.8f, -0.4f, 0.4f, -1.0f, 1.0f, -0.2f}};       // pan
        return t[dim][slot & 7];
    }
    // variation dial k's character for each slot (decorrelated from the fixed variations above)
    static float dialSlotVal(int k, int slot)
    {
        static const float t[8][8] = {{0, 0.83f, -0.67f, 0.41f, -0.95f, 0.22f, -0.38f, 0.74f},
                                      {0, -0.72f, 0.55f, 0.96f, -0.28f, -0.87f, 0.63f, 0.11f},
                                      {0, 0.37f, 0.91f, -0.79f, 0.58f, -0.16f, -0.99f, 0.46f},
                                      {0, -0.51f, -0.24f, 0.68f, 0.89f, -0.73f, 0.31f, -0.92f},
                                      {0, 0.93f, -0.41f, -0.62f, 0.17f, 0.78f, -0.85f, 0.35f},
                                      {0, -0.27f, 0.76f, -0.94f, -0.53f, 0.61f, 0.08f, 0.99f},
                                      {0, 0.64f, -0.89f, 0.26f, 0.97f, -0.44f, 0.71f, -0.19f},
                                      {0, -0.86f, 0.13f, 0.52f, -0.71f, 0.94f, -0.33f, 0.57f}};
        return t[k & 7][slot & 7];
    }

    // ------------------------------------------------ MIDI
    bool slid = false;    // the last note overlapped the one before
    bool slideNow = true; // does the note being started glide from the one before?
    static void removeNote(int* list, int& count, int note)
    {
        for (int i = 0; i < count; ++i)
            if (list[i] == note) {
                std::memmove(list + i, list + i + 1, (count - i - 1) * sizeof(int));
                --count;
                return;
            }
    }
    // where a note slides from: one voice, the note before; poly, the note of the last chord in the same place
    int slideFrom(int note) const
    {
        if (mode() == kVmPoly)
            return chordWasCount ? chordWas[chordIndex < chordWasCount ? chordIndex : chordWasCount - 1] : note;
        return lastNote < 0 ? note : lastNote;
    }
    void rememberChord(int note)
    {
        if (chordIndex == 0) {
            std::copy(chordNow, chordNow + chordNowCount, chordWas);
            chordWasCount = chordNowCount;
            chordNowCount = 0;
        }
        if (chordNowCount < 16) chordNow[chordNowCount++] = note;
    }
    void startVoice(Voice& v, int note, int vel, bool retrigger, float det, int slot = 0, float pan = 0, int delay = 0)
    {
        if (retrigger) {
            v.slot = slot;
            v.pan = pan;
            if (!v.busy()) {
                v.panNow = pan;
                if (mode() != kVmUnison) v.cPhase = v.mPhase = v.subPhase = v.cPrevPM = 0; // every hit starts the same
            }
        }
        v.targetNote = (float)note + det;
        const bool jump = (p[pGlide] < 0.01f && !routed(21)) || !slideNow;
        if (jump || !v.busy()) v.curNote = (jump ? v.targetNote : (float)slideFrom(note) + det);
        v.stepNew = true;
        if (!v.busy()) v.keySm = clampf(((float)note - 60.0f) / 36.0f, -1.5f, 1.5f);
        v.note = note;
        v.held = true;
        v.age = ageCounter++;
        v.detune = det;
        v.ch = noteCh;
        v.velocity = vel / 127.0f;
        v.randVal = noise.bi();
        v.press = 0;
        v.slide = -1;
        if (retrigger) v.bendSemi = 0;
        if (retrigger && p[pGateKey] > 0.5f) {
            if (delay > 0)
                v.startDelay = delay;
            else {
                v.startDelay = 0;
                v.start();
            }
        } else if (retrigger)
            v.startMore();
    }
    void noteOn(int note, int vel, int channel = 0)
    {
        if (channel == 1 && p[pModCh2] > 0.5f && !mpe()) {
            removeNote(modNotes, modCount, note);
            if (modCount < 128) modNotes[modCount++] = note;
            return;
        }
        pedalled[note & 127] &= (uint16_t) ~(1 << (channel & 15)); // held by the key again
        if (pedalDown && mode() != kVmPoly) dropPedalled();
        const bool firstKey = !anyKeyDown();
        syncMode(firstKey);
        noteCh = channel;
        const int m = mode(), nvar = variations();
        if (m != kVmPoly && heldCount > 0 && !winsOver(note, chosenNote())) { // a held key goes first: this one waits
            removeNote(heldNotes, heldCount, note);
            if (heldCount < 128) heldNotes[heldCount++] = note;
            return;
        }
        // strum: notes that arrive together (a chord) start one after another
        const int strumStep = 0; // strum retired in v1.11
        chordIndex = (anyOn && clock - lastOnClock < (uint64_t)(0.03f * sr)) ? chordIndex + 1 : 0;
        lastOnClock = clock;
        anyOn = true;
        rememberChord(note);
        if (chordIndex == 0) stepNote = true; // a chord counts as one note
        if (firstKey) stepFirst = true;
        slideNow = m == kVmPoly || p[pGlideAll] > 0.5f || heldCount > 0; // one voice: only overlapping notes slide
        slid = m != kVmPoly && heldCount > 0;
        if (m == kVmPoly) {
            const int limit = polyLimit();
            int pick = -1;
            for (int i = 0; i < kMaxVoices; ++i)
                if (voices[i].note == note && voices[i].busy()) {
                    pick = i;
                    break;
                } // same key again
            if (pick < 0)
                for (int i = 0; i < limit; ++i)
                    if (!voices[i].busy()) {
                        pick = i;
                        break;
                    } // free voice
            if (pick < 0) {
                uint32_t best = ~0u;
                for (int i = 0; i < limit; ++i)
                    if (!voices[i].held && voices[i].age < best) {
                        best = voices[i].age;
                        pick = i;
                    }
            } // oldest released
            if (pick < 0) {
                uint32_t best = ~0u;
                for (int i = 0; i < limit; ++i)
                    if (voices[i].age < best) {
                        best = voices[i].age;
                        pick = i;
                    }
            } // steal oldest
            const int sl = (int)(rr++ % (uint32_t)nvar);
            startVoice(voices[pick], note, vel, true, 0.0f, sl, slotVal(4, sl), chordIndex * strumStep);
            lead = pick;
        } else {
            const bool first = heldCount == 0;
            removeNote(heldNotes, heldCount, note);
            if (heldCount < 128) heldNotes[heldCount++] = note;
            const bool retrig = (m != kVmLegato) || first;
            if (m == kVmUnison) {
                // voices spread evenly across the detune range (4 voices at the default = the earlier fixed spread)
                const int n = unisonCount();
                const float maxDet = 0.5f * p[pVDetune] * p[pVDetune]; // up to +-50 cents
                const uint32_t base = retrig ? rr++ : rr;
                for (int i = 0; i < n; ++i) {
                    const float pos = n > 1 ? 2.0f * i / (n - 1) - 1.0f : 0.0f;
                    startVoice(voices[i], note, vel, retrig, pos * maxDet, (int)((i + base) % (uint32_t)nvar), pos,
                               i * strumStep / 3);
                }
            } else { // mono / legato: each new note steps to the next variation (round robin)
                const int sl = retrig ? (int)(rr++ % (uint32_t)nvar) : voices[0].slot;
                startVoice(voices[0], note, vel, retrig, 0.0f, sl, slotVal(4, sl), 0);
            }
            lead = 0;
        }
        lastNote = note;
        if (p[pCycSpeed] < kKeyTrigZone)
            cyc.trigger(); // key trig: one cycle per note
        else if (p[pCycKeyTrig] > 0.5f || p[pCycOnce] > 0.5f)
            cyc.reset();
        xlfoHit = true;
    }
    bool anyKeyDown() const
    {
        if (heldCount > 0) return true;
        for (const Voice& v : voices)
            if (v.held) return true;
        return false;
    }
    void noteOff(int note, int channel = 0)
    {
        // ch2 note-offs go to the mod osc only if that note is one it is playing (the switch may have changed since
        // note-on)
        if (channel == 1 && p[pModCh2] > 0.5f && !mpe()) {
            for (int i = 0; i < modCount; ++i)
                if (modNotes[i] == note) {
                    removeNote(modNotes, modCount, note);
                    return;
                }
        }
        if (pedalDown) {
            pedalled[note & 127] |= (uint16_t)(1 << (channel & 15));
            return;
        }
        offCh = channel;
        noteOffMain(note);
        if (!anyKeyDown()) press = 0.0f; // aftertouch can't stay stuck after the last key is lifted
    }
    void noteOffMain(int note)
    {
        syncMode();
        const int m = mode();
        if (m == kVmPoly) {
            for (Voice& v : voices)
                if (v.note == note && v.held && (!mpe() || v.ch == offCh)) {
                    v.held = false;
                    v.startDelay = 0;
                    p[pGateKey] > 0.5f ? v.end() : v.endMore();
                }
            return;
        }
        removeNote(heldNotes, heldCount, note);
        const int n = m == kVmUnison ? unisonCount() : 1;
        // the old note ends at the very moment the new one starts: they only touch, so it is a new note, and it only
        // slides if every note does
        if (slideNow && slid && clock == lastOnClock && heldCount == 1 && heldNotes[0] == lastNote &&
            note != lastNote) {
            for (int i = 0; i < n; ++i) {
                if (p[pGlideAll] < 0.5f) voices[i].curNote = voices[i].targetNote;
                p[pGateKey] > 0.5f ? voices[i].start() : voices[i].startMore();
            }
            slid = false;
        }
        if (heldCount > 0) {
            const int back = chosenNote();
            for (int i = 0; i < n; ++i) {
                voices[i].targetNote = (float)back + voices[i].detune;
                voices[i].note = back;
            }
            lastNote = back;
        } else {
            for (int i = 0; i < n; ++i) {
                voices[i].held = false;
                voices[i].startDelay = 0;
                p[pGateKey] > 0.5f ? voices[i].end() : voices[i].endMore();
            }
        }
    }
    void allOff()
    {
        heldCount = modCount = 0;
        press = 0.0f;
        for (uint16_t& n : pedalled) n = 0;
        for (Voice& v : voices) {
            v.held = false;
            v.startDelay = 0;
            v.end();
        }
    }
    // the pedal: keys let go while it is down sound on until it comes up
    void pedal(bool down)
    {
        pedalDown = down;
        if (down) return;
        for (int n = 0; n < 128; ++n)
            for (int ch = 0; pedalled[n] && ch < 16; ++ch)
                if (pedalled[n] >> ch & 1) {
                    pedalled[n] &= (uint16_t) ~(1 << ch);
                    offCh = ch;
                    noteOffMain(n);
                }
        if (!anyKeyDown()) press = 0.0f;
    }
    void dropPedalled() // one voice: a new key takes over from what only the pedal was holding
    {
        for (int n = 0; n < 128; ++n)
            if (pedalled[n]) {
                pedalled[n] = 0;
                removeNote(heldNotes, heldCount, n);
            }
    }
    void controlChange(int cc, int val)
    {
        uint32_t to;
        float v;
        if (links.moved(cc, val, to, v)) base[to] = v;
        if (cc == 64) pedal(val >= 64);
        if (cc == 1)
            cc1 = val / 127.0f;
        else if (cc == 2)
            cc2 = val / 127.0f;
        else if (cc == 123 || cc == 120)
            allOff();
    }
    void pitchBend(int v14) { bend = (v14 - 8192) / 8192.0f; }
    void pressure(int v) { press = v / 127.0f; }

    // ------------------------------------------------ pitch: scale quantize + tuning
    float tunePitch(float note) const { return tunePitchQ(note, p[pQuantize] > 0.5f); }
    // the played note plus the pitch slider and whatever moves it: with steps on the distance snaps first; with the
    // scale lock on the result then goes to the nearest note of the scale
    float keyPitch(float played, float off, int step) const
    {
        return tunePitch(played + (step ? stepSnap(step, off) : off));
    }
    float tunePitchQ(float note, bool q) const
    {
        const int tuning = (int)p[pTuning], root = (int)p[pScaleRoot];
        if (tuning == 3) return q ? std::round(note * 2.0f) * 0.5f : note; // 24-tet: quarter tones
        if (q) {
            const uint16_t mask = kScaleMasks[(int)p[pScale] % kScaleCount];
            const float base = std::round(note);
            float best = base, bestD = 1e9f;
            for (int k = -12; k <= 12; ++k) { // wide enough for octaves-only
                const int n = (int)base + k;
                const int pc = ((n - root) % 12 + 12) % 12;
                if (mask & (1 << pc)) {
                    const float d = std::fabs((float)n - note);
                    if (d < bestD) {
                        bestD = d;
                        best = (float)n;
                    }
                }
            }
            note = best;
        }
        if (tuning == 1 || tuning == 2) {
            static const float just[12] = {0,       11.73f, 3.91f,  15.64f,  -13.69f, -1.96f,
                                           -17.49f, 1.96f,  13.69f, -15.64f, 17.49f,  -11.73f};
            static const float pyth[12] = {0,       -9.78f, 3.91f,  -5.87f, 7.82f,  -1.96f,
                                           -11.73f, 1.96f,  -7.82f, 5.87f,  -3.91f, 9.78f};
            const int n = (int)std::round(note);
            const int pc = ((n - root) % 12 + 12) % 12;
            note += (tuning == 1 ? just[pc] : pyth[pc]) * 0.01f;
        }
        return note;
    }

    // ------------------------------------------------ audio
    static float harmonicRatio(float r)
    {
        static const float ratios[] = {1.f / 8, 1.f / 6, 1.f / 5, 1.f / 4, 1.f / 3, 1.f / 2, 2.f / 3,
                                       3.f / 4, 1.f,     4.f / 3, 3.f / 2, 2.f,     5.f / 2, 3.f,
                                       4.f,     5.f,     6.f,     7.f,     8.f};
        float best = 1, bd = 1e9f;
        for (float c : ratios) {
            const float d = std::fabs(std::log2(r / c));
            if (d < bd) {
                bd = d;
                best = c;
            }
        }
        return best;
    }
    // the wave of the xlfo, -1 .. 1: a triangle, at the middle of the dial a saw, at its end a square
    static float lfoWave(float ph, float shape)
    {
        if (shape < 0.0005f) return ph < 0.5f ? 4 * ph - 1 : 3 - 4 * ph;
        const float w = 0.5f + std::min(0.5f, shape) * 0.998f, square = std::max(0.0f, 2 * shape - 1);
        const float v = ph < w ? 2 * ph / w - 1 : 1 - 2 * (ph - w) / (1 - w);
        return v + ((ph < 0.5f ? -1.0f : 1.0f) - v) * square;
    }
    // The same three waves, bent. The square gets thinner, the triangle leans over until it is a saw, and the saw grows
    // a second one half a cycle later, until it is an octave up. The average stays zero, so the fm stays in tune.
    static float modOsc(float ph, float dt, int wave, float bend)
    {
        if (bend < 0.0005f) return modOsc(ph, dt, wave);
        if (wave == 0) return modOsc(ph, dt, 0) + bend * modOsc(frac(ph + 0.5f), dt, 0);
        if (wave == 1) {
            const float w = std::max(0.5f - 0.45f * bend, std::min(0.5f, 2.0f * dt)); // how long it is up
            float s = (ph < w ? 1.0f : -1.0f) + polyBlep(ph, dt) - polyBlep(frac(ph + 1.0f - w), dt);
            return (s + 1.0f - 2.0f * w) / std::sqrt(2.0f - 2.0f * w);
        }
        const float w = std::min(0.5f + 0.48f * bend, std::max(0.5f, 1.0f - 2.0f * dt)); // where the top is
        const float corner = 2.0f / w + 2.0f / (1.0f - w);
        return (ph < w ? 2.0f * ph / w - 1.0f : 1.0f - 2.0f * (ph - w) / (1.0f - w)) +
               corner * dt * (polyBlamp(ph, dt) - polyBlamp(frac(ph + 1.0f - w), dt));
    }
    // The mod osc in sync. The jump where it starts over lies between two samples, so both are corrected for it, and
    // that takes one sample of delay.
    template <class Mix> static float syncedOsc(Voice& v, float mdt, float mw, float bend, const Mix& mix)
    {
        const float held = v.syncHeld;
        if (v.syncAgo < 0) {
            v.sPhase = frac(v.sPhase + mdt);
            const float ph = v.sPhase;
            // (its own jump is rounded off only once it has been running for a sample)
            v.syncHeld = mix([&](int wave) { return modOsc(ph, mw, wave, bend); });
            return held;
        }
        const float ago = v.syncAgo, end = frac(v.sPhase + mdt * (1.0f - ago)), start = mdt * ago;
        v.syncAgo = -1;
        const auto plain = [&](float ph) { return mix([&](int wave) { return modOsc(ph, 1e-5f, wave, bend); }); };
        const float jump = plain(1e-4f) - plain(clampf(end, 1e-4f, 1 - 1e-4f));
        v.sPhase = start;
        v.syncHeld = plain(std::max(start, 1e-4f)) - jump * 0.5f * (1 - ago) * (1 - ago);
        return held + jump * 0.5f * ago * ago;
    }
    static float modOsc(float ph, float dt, int wave)
    {
        switch (wave) {
        case 0: return (2.0f * ph - 1.0f) - polyBlep(ph, dt);
        case 1: {
            float s = ph < 0.5f ? 1.0f : -1.0f;
            s += polyBlep(ph, dt);
            s -= polyBlep(frac(ph + 0.5f), dt);
            return s;
        }
        default:
            return (ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph) +
                   8.0f * dt * (polyBlamp(ph, dt) - polyBlamp(frac(ph + 0.5f), dt));
        }
    }

    void render(const float* inL, const float* inR, float* outL, float* outR, uint32_t n)
    {
        if (!hasTarget || !morphRouted()) {
            renderBlock(inL, inR, outL, outR, n);
            return;
        }
        for (uint32_t i = 0; i < n; i += 32) { // the matrix is moving the morph: blend again every 32 samples
            applyMorph();
            const uint32_t k = std::min(32u, n - i);
            renderBlock(inL ? inL + i : nullptr, inR ? inR + i : nullptr, outL + i, outR + i, k);
        }
    }
    void renderBlock(const float* inL, const float* inR, float* outL, float* outR, uint32_t n)
    {
        const float dt = 1.0f / sr, os = sr * 2.0f, odt = 1.0f / os;
        const float kSm = onePoleK(0.012f, sr), panK = onePoleK(0.002f, sr);
        const bool gateKey = p[pGateKey] > 0.5f, gateCyc = p[pGateCyc] > 0.5f,
                   gatePress =
                       false; // retired switch: aftertouch on top of the envelope is the matrix route pressure > gate
        const int xDest = 0;  // retired one-destination XLFO setting: ignored (XLFO is routed with assign / the matrix)
        const int waveA = choice(pModWave, false), waveB = choice(pModWave, true), rangeA = choice(pModRange, false),
                  rangeB = choice(pModRange, true), tgtA = choice(pCShapeTgt, false), tgtB = choice(pCShapeTgt, true);
        const bool quantA = choice(pModQuantize, false) > 0, quantB = choice(pModQuantize, true) > 0,
                   keyA = choice(pCPitchKey, false) > 0, keyB = choice(pCPitchKey, true) > 0;
        const int fxType = (int)p[pFxType], chaosType = (int)p[pChaosType];
        const int srcA = choice(pBlendSrc, false), srcB = choice(pBlendSrc, true);
        const LowPassGate::Setup gateA = {choice(pLpgMode, false), choice(pFilterKind, false)},
                                 gateB = {choice(pLpgMode, true), choice(pFilterKind, true)};
        const int driveA = choice(pVDriveType, false), driveB = choice(pVDriveType, true);
        // (as an lfo it runs free: it would never get past its first moment)
        const float syncA = choice(pModSync, false) && rangeA ? 1.0f : 0.0f,
                    syncB = choice(pModSync, true) && rangeB ? 1.0f : 0.0f, syncK = onePoleK(0.003f, os);
        if (!morphing) sideNow = 0;
        // what the cycler adds by a switch: in a morph from off to on it fades in
        const auto link = [this](uint32_t i, float x) {
            if (!morphing || base[i] == target[i]) return p[i] > 0.5f ? x : 0.0f;
            return x * (target[i] > 0.5f ? sideNow : 1.0f - sideNow);
        };
        // the two sides of a morph, blended; and the same for frequencies, which glide
        const auto mix2 = [this](const auto& f, auto a, auto b) {
            if (a == b || sideNow <= 0) return f(a);
            if (sideNow >= 1) return f(b);
            return lerpf(f(a), f(b), sideNow);
        };
        const auto mixHz = [this](const auto& f, auto a, auto b) {
            if (a == b || sideNow <= 0) return f(a);
            if (sideNow >= 1) return f(b);
            const float x = std::max(0.01f, f(a)), y = std::max(0.01f, f(b));
            return x * fexp2(sideNow * std::log2(y / x));
        };
        const float depthSteps = p[pDepthSteps], timbreSteps = p[pTimbreSteps], stepRound = onePoleK(0.0012f, sr);
        cyc.whole = p[pCycShapeQ] > 0.5f;
        const float amA = (float)choice(pModAM, false), amB = (float)choice(pModAM, true),
                    fmA = (float)choice(pModFM, false), fmB = (float)choice(pModFM, true);
        const float glideK = p[pGlide] < 0.01f ? 1.0f : onePoleK(0.002f + 1.5f * p[pGlide] * p[pGlide], sr);
        syncMode();
        const int m = mode(), nv = voiceCount();
        const float voiceGain = m == kVmPoly ? 0.55f : (m == kVmUnison ? 0.5f * std::sqrt(4.0f / (float)nv) : 1.0f);
        const float driftK = onePoleK(0.8f, sr);
        const float slewK = p[pRandSlew] < 0.001f ? 1.0f : onePoleK(0.003f + 1.5f * p[pRandSlew] * p[pRandSlew], sr);
        // tempo-synced delay times (both FX columns); what moves the size steps through the divisions
        const bool fxSync = p[pFxSync] > 0.5f;
        const auto synced = [&](float size) {
            return (float)std::min(2.0, kSyncBeats[delaySyncIndex(size)] * 60.0 / bpm) * sr;
        };
        fx.syncT = fxSync ? synced(p[pFxSize]) : 0.0f;
        fx2.syncT = fxSync ? synced(p[pFx2Size]) : 0.0f;
        const int dialCount = 0; // variation dials retired in v1.11
        const bool cycOnce = p[pCycOnce] > 0.5f, cycUni = cycOnce || p[pCycUni] > 0.5f;
        cyc.once = cycOnce;
        const bool ownSteps = p[pStOn] > 0.5f, xSteps = ownSteps || p[pXShape] > 0.5f,
                   xSync = p[ownSteps ? pStSync : pXlfoSync] > 0.5f, stepByNote = p[pStAdv] > 0.5f,
                   stepTrig = p[pStTrig] > 0.5f;
        const int stepLen = std::max(1, std::min(8, (int)std::lround(p[pStLen])));
        const float xlGapK = onePoleK(0.012f, sr), stepK = onePoleK(0.0006f, sr), keyK = onePoleK(0.004f, sr);

        bool anyMore = false, corruptMoves = false;
        for (uint32_t i = pMatMore; i <= pMatMoreLast; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f) {
                anyMore = true;
                corruptMoves |= matDstOf(i) == (int)kDstCorrupt;
            }
        for (uint32_t i = pMatAmount; i <= pMatAmountLast; ++i) anyMore |= p[i] != 0.0f || sm[i] != 0.0f;
        for (uint32_t d = kDstMore; d < kMatEvery; ++d)
            if (const uint32_t i = matParam(kSrcLevels, d); p[i] != 0.0f || sm[i] != 0.0f) {
                anyMore = true;
                corruptMoves |= d == kDstCorrupt;
            }
        if (!anyMore) gLast[kDstCorrupt] = 0;
        for (int k = 0; k < 8; ++k) {
            Rewritten& w = rewritten[k];
            if (w.on && ((p[pStCorrupt] <= 0.005f && !corruptMoves) || w.fromPitch != p[pStep1 + k] ||
                         w.fromLevel != p[pStLev1 + k]))
                w.on = false;
        }
        const float besideA = (float)choice(pParallel, false), besideB = (float)choice(pParallel, true),
                    besideStep = 1.0f / (0.02f * sr);
        bool anyMat = false;
        for (uint32_t i = pMatBase; i < pModQuantize; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f) {
                anyMat = true;
                break;
            }
        const int step = (int)p[pPitchStep] % kStepCount;
        const int modStep = (int)p[pModPitchStep] % kStepCount;
        const float home = 60.0f + p[pScaleRoot]; // keyboard off: the steps count from the root
        bool anyMat2 = false, fx2Mod = false;     // the second page of destinations
        for (uint32_t i = pMat2Base; i <= pMat2Last; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f) {
                anyMat2 = true;
                if (matDstOf(i) == 16) fx2Mod = true;
            }
        bool keyLate = false; // the key as a source has one block for all its destinations
        for (uint32_t i = pMatKey; i <= pMatKeyLast; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f || base[i] != 0.0f) {
                const int d = matDstOf(i);
                anyMat |= d < 10;
                anyMat2 |= d >= 10 && d < 20;
                keyLate |= d >= 20;
                fx2Mod |= d == 16;
            }
        bool anyMat3 = false, glideMod = false, detMod = false; // pages three and four
        for (uint32_t i = pMat3Base; i <= pMat3Last; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f || base[i] != 0.0f) {
                anyMat3 = true;
                const int d = matDstOf(i);
                glideMod |= d == 21;
                detMod |= d == 24;
            }
        bool anyStMat = false; // the steps have one block too
        for (uint32_t i = pMatSteps; i <= pMatStepsLast; ++i)
            if (p[i] != 0.0f || sm[i] != 0.0f || base[i] != 0.0f) {
                const int d = matDstOf(i);
                anyMat |= d < 10;
                anyMat2 |= d >= 10 && d < 20;
                anyMat3 |= d >= 20 && d < 40;
                anyStMat |= d >= 40;
                fx2Mod |= d == 16;
                glideMod |= d == 21;
                detMod |= d == 24;
            }
        for (uint32_t i = pMatEnvs; i <= pMatEnvsLast; ++i) // and so have envelopes 2 and 3
            if (p[i] != 0.0f || sm[i] != 0.0f || base[i] != 0.0f) {
                const int d = matDstOf(i);
                anyMat |= d < 10;
                anyMat2 |= d >= 10 && d < 20;
                anyMat3 |= d >= 20 && d < 40;
                anyStMat |= d >= 40;
                fx2Mod |= d == 16;
                glideMod |= d == 21;
                detMod |= d == 24;
            }
        bool levelsPan = false;
        for (uint32_t d = 0; d < kDstMore; ++d) // and the levels of the steps
            if (const uint32_t i = matParam(kSrcLevels, d); p[i] != 0.0f || sm[i] != 0.0f || base[i] != 0.0f) {
                anyMat |= d < 10;
                anyMat2 |= d >= 10 && d < 20;
                anyMat3 |= d >= 20 && d < 40;
                anyStMat |= d >= 40 && d < kDstPan;
                levelsPan |= d >= kDstPan;
                fx2Mod |= d == 16;
                glideMod |= d == 21;
                detMod |= d == 24;
            }
        Adsr::Rates moreRates[2];
        moreRates[0].set(p + pEnv2A, sr);
        moreRates[1].set(p + pEnv3A, sr);
        if (!anyMat2)
            for (uint32_t d = kMatDst; d < 20; ++d) gLast[d] = 0;
        if (keyLate) {
            anyMat3 = true;
            glideMod |= p[matParam(9, 21)] != 0.0f;
            detMod |= p[matParam(9, 24)] != 0.0f;
        }
        if (!anyMat3)
            for (uint32_t d = 20; d < kMatOld; ++d) gLast[d] = 0;
        bool anyFxMat = anyStMat; // the last eight: more settings of the two effects
        for (uint32_t i = pMatFx; i <= pMatFxLast; ++i) anyFxMat |= p[i] != 0.0f || sm[i] != 0.0f;
        bool anyShapeMat = anyStMat;
        for (uint32_t i = pMatStRate; i <= pMatStRateLast; ++i) anyShapeMat |= p[i] != 0.0f || sm[i] != 0.0f;
        for (uint32_t i = pMatXlShape; i <= pMatXlShapeLast; ++i) anyShapeMat |= p[i] != 0.0f || sm[i] != 0.0f;
        for (uint32_t i = pMatShape; i <= pMatShapeLast; ++i) anyShapeMat |= p[i] != 0.0f || sm[i] != 0.0f;

        bool anyPanMat = levelsPan;
        for (uint32_t i = pMatPan; i <= pMatPanLast; ++i) anyPanMat |= p[i] != 0.0f || sm[i] != 0.0f;

        // only the settings still gliding to a new value need smoothing
        uint32_t movingIdx[kParamCount], moving = 0;
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (smooth[i]) {
                if (std::fabs(p[i] - sm[i]) > 1e-6f)
                    movingIdx[moving++] = i;
                else
                    sm[i] = p[i];
            }

        for (uint32_t s = 0; s < n; ++s) {
            for (uint32_t k = 0; k < moving; ++k) {
                const uint32_t i = movingIdx[k];
                sm[i] += (p[i] - sm[i]) * kSm;
            }
            ++clock;
            if (playing) beat += bpm / 60.0 * dt;
            if (sideNow != side) {
                sideNow += (side - sideNow) * kSm;
                if (std::fabs(side - sideNow) < 1e-4f) sideNow = side;
            }

            const uint32_t places[3] = {pDriveBefore, pDriveAfter, pDriveLast};
            for (int k = 0; k < 3; ++k) {
                const float to = link(places[k], 1);
                if (driveAt[k] == to) continue;
                driveAt[k] += (to - driveAt[k]) * fxOnK;
                if (std::fabs(to - driveAt[k]) < 1e-3f) driveAt[k] = to;
            }

            // ---------------- shared modulators
            const float ch = chaos.tick(chaosType, clampf(sm[pChaosRate] + gLast[38] * 0.5f, 0, 1), dt);
            const float xlRate = clampf(sm[pXlfoRate] + gLast[14] * 0.5f, 0, 1),
                        cycH = clampf(sm[pCycHeight] + gLast[12] * 0.5f, 0, 1);
            const bool xlHold = p[pXlfoPause] > 0.5f, xlKey = p[pXlfoKey] > 0.5f;
            const float xlDt = xlHold ? 0.0f : dt;
            const bool xlOnce = p[pXlfoOnce] > 0.5f && (ownSteps || !xSteps);
            const bool xlSong =
                playing && !xlHold && !xlKey && !xlOnce; // one that restarts with the notes can't follow the song
            if (xlKey && !xlHold && stepNote) {
                xlfoPhase = 0;
                if (!ownSteps) {
                    stepPhase = 0;
                    if (p[pStAdv] < 0.5f) stepIdx = stepFrom = 0;
                }
            }
            // the clock of the steps: their own, or the one of the xlfo
            const float stRate = ownSteps ? clampf(sm[pStRate] + gLast[kDstStepRate] * 0.5f, 0, 1) : xlRate;
            const bool stHold = ownSteps ? p[pStPause] > 0.5f : xlHold, stKey = ownSteps ? p[pStKey] > 0.5f : xlKey,
                       stSong = playing && !stHold && !stKey;
            const float stDt = stHold ? 0.0f : dt;
            if (ownSteps && stKey && !stHold && stepNote) {
                stepPhase = levelPhase = 0;
                if (p[pStAdv] < 0.5f) stepIdx = stepFrom = levelIdx = 0;
            }
            if (p[pXlfoSync] > 0.5f) { // tempo sync: a division of the beat, locked to the song position while playing
                const double beats = kSyncBeats[syncIndex(xlRate)];
                if (xlSong)
                    xlfoPhase = (float)(beat / beats - std::floor(beat / beats));
                else
                    xlfoPhase += (float)(xlDt * bpm / 60.0 / beats);
            } else
                xlfoPhase +=
                    xlDt / ((xlOnce ? 0.02f : 0.2f) * fpow(50.0f, 1.0f - xlRate)); // .2 s .. 10 s; once: 20 ms .. 1 s
            if (xlOnce) {
                if (xlfoHit) xlfoPhase = 0, xlfoDone = false;
                if (xlfoPhase >= 1) xlfoDone = true;
                if (xlfoDone) xlfoPhase = 0.9999f;
            }
            xlfoHit = false;
            if (xlfoPhase >= 1) xlfoPhase -= ffloor(xlfoPhase);
            const float xlShape = clampf(sm[pXlfoShape] + gLast[kDstXlShape] * 0.5f, 0, 1);
            float xl = !xlOnce    ? lfoWave(xlfoPhase, xlShape) // once: up and down, a fall, or a gate, from 0 to 1
                       : xlfoDone ? 0.0f
                                  : 0.5f + 0.5f * lfoWave(1 - xlfoPhase, xlShape);
            if (xlShapeWas >= 0 && std::fabs(xlShape - xlShapeWas) > 0.3f)
                xlGap = xlSoft - xl; // another wave: it takes over smoothly
            xlShapeWas = xlShape;
            if (xlGap != 0) {
                xl += xlGap;
                xlGap = std::fabs(xlGap) < 1e-4f ? 0.0f : xlGap * (1 - xlGapK);
            }
            if (xlShape > 0.0005f || xlOnce)
                xl = xlSoft += (xl - xlSoft) * stepK; // a millisecond for its edges, so nothing clicks
            else
                xlSoft = xl;
            float hits = 0; // how hard this step hits
            float st = 0;   // the steps, when they are a source of their own
            const uint32_t stSrc = ownSteps ? kSrcSteps : 1;
            float xlPitch = 0; // steps to pitch land on whole semitones
            if (xSteps) {
                const bool song = xSync && stSong && !stepByNote;
                const float stepT = xSync ? (float)(kSyncBeats[syncIndex(stRate)] * 60.0 / bpm)
                                          : 0.025f * fpow(50.0f, 1.0f - stRate); // free: 25 ms .. 1.25 s a step
                int next = stepIdx;
                bool moved = false;
                const bool wasRun = stepRun, start = stepTrig && stepFirst;
                const int lvLen = (int)std::lround(p[pLvLen]);
                const float lvRate = kLvRate[std::max(0, std::min(kLvRates - 1, (int)std::lround(p[pLvRate])))];
                const bool apart = ownSteps && (lvLen > 0 || lvRate != 1.0f);
                if (song) {
                    const double pos = beat / kSyncBeats[syncIndex(stRate)], fl = std::floor(pos);
                    next = (int)(((long long)fl % stepLen + stepLen) % stepLen);
                    stepPhase = (float)(pos - fl);
                    moved = next != stepIdx;
                } else if (stepByNote) {
                    stepPhase = std::min(1.0f, stepPhase + dt / stepT);
                    if (stepNote) {
                        next = stepRun ? (stepIdx + 1) % stepLen : 0;
                        stepRun = moved = true;
                        stepPhase = 0;
                    }
                } // the first note is step 1
                else if (stepTrig && stepFirst) {
                    stepIdx = stepFrom = next = 0;
                    stepPhase = 0;
                    stepGate = 0.5f * stepT;
                } // a held note plays the pattern from step 1
                else {
                    stepPhase += stDt / stepT;
                    if (stepPhase >= 1) {
                        stepPhase -= ffloor(stepPhase);
                        next = (stepIdx + 1) % stepLen;
                        moved = true;
                    }
                }
                if (stepIdx >= stepLen) next = stepIdx = 0;
                const float corrupt = clampf(sm[pStCorrupt] + gLast[kDstCorrupt] * 0.5f, 0, 1);
                if (moved) {
                    stepFrom = stepIdx;
                    stepIdx = next;
                    if (corrupt > 0.005f) rewrite(stepIdx, stepLen, corrupt, !apart);
                }
                bool hit = moved; // a level that comes by plays the note; the pitch goes at its own pace
                float hitT = stepT;
                if (apart) {
                    const int n = lvLen > 0 ? std::min(8, lvLen) : stepLen;
                    hitT = stepT / lvRate;
                    if (song) {
                        const double pos = beat / kSyncBeats[syncIndex(stRate)] * lvRate, fl = std::floor(pos + 1e-6);
                        hit = (long long)fl != levelAt;
                        levelAt = (long long)fl;
                        levelIdx = (int)((levelAt % n + n) % n);
                        levelPhase = (float)(pos - fl);
                    } else if (stepByNote) {
                        if (moved) levelIdx = wasRun ? (levelIdx + 1) % n : 0;
                    } else if (start) {
                        levelIdx = 0;
                        levelPhase = 0;
                        hit = false;
                        stepGate = 0.5f * hitT;
                    } else {
                        levelPhase += stDt / hitT;
                        hit = levelPhase >= 1;
                        if (hit) {
                            levelPhase -= ffloor(levelPhase);
                            ++levelIdx;
                        }
                        levelIdx %= n;
                    }
                    if (hit && corrupt > 0.5f) rewriteLevel(levelIdx, corrupt);
                } else {
                    levelIdx = stepIdx;
                    levelPhase = stepPhase;
                }
                const float lev = stepLevel(levelIdx);
                if (stepTrig) {
                    if (hit && !stepByNote) {
                        stepGate = 0.5f * hitT;
                        const bool keys = heldCount > 0;
                        if (lev > 0.01f && (keys || m == kVmPoly || !gateKey)) { // the others start with the step
                            if (cycOnce) cyc.reset();
                            xlfoHit = true;
                        }
                        if (lev > 0.01f)
                            for (int i = 0; i < nv; ++i) {
                                Voice& v = voices[i]; // level 0 is a rest
                                if (m == kVmPoly ? v.held : (gateKey ? keys : true)) {
                                    v.start();
                                    v.randVal = noise.bi();
                                    v.stepTgt = lev;
                                }
                            }
                    } else if (stepNote && !stepByNote)
                        stepGate = 0.5f * hitT; // a note between steps gets half a step too
                    if (stepGate > 0) {
                        stepGate -= dt;
                        if (stepGate <= 0)
                            for (int i = 0; i < nv; ++i) voices[i].end();
                    }
                }
                if (stepNote || stepFirst)
                    for (int i = 0; i < nv; ++i)
                        if (voices[i].stepNew) {
                            voices[i].stepNew = false;
                            voices[i].stepTgt = stepTrig ? lev : 1.0f;
                        }
                const float sm0 = clampf(sm[pStSmooth] + gLast[39] * 0.5f, 0, 1),
                            f = sm0 < 0.01f ? 1.0f : std::min(1.0f, stepPhase / sm0);
                const float a0 = stepPitch(std::min(stepFrom, 7)), a1 = stepPitch(stepIdx),
                            toP = 24.0f * sm[matParam(stSrc, 2)];
                stepOut += (lerpf(a0, a1, f) - stepOut) * stepK;
                if (ownSteps) hits = levelOut += (lev - levelOut) * stepK;
                (ownSteps ? st : xl) = stepOut; // a millisecond, so nothing clicks
                if (toP != 0.0f) {
                    stepSemi += (lerpf(std::round(toP * a0), std::round(toP * a1), f) - stepSemi) * stepK;
                    xlPitch = stepSemi / 24.0f - sm[matParam(stSrc, 2)] * stepOut;
                } else
                    stepSemi = 0;
            }
            stepNote = stepFirst = false;
            if (!xSteps || !stepByNote) stepRun = false;
            const float xa = xl * sm[pXlfoAmt];
            auto xm = [&](int d) { return xDest == d ? xa : 0.0f; };

            // the cycler as the matrix hears it (asked for each time: it may restart with a note)
            auto cyMod = [&] { return (cycUni ? cyc.uni : cyc.out) * cycH * 2.0f; };
            const bool gateByKey = p[pGateKey] > 0.5f && p[pGateCyc] < 0.5f && gateZone(p[pGateShape]) == 0;
            auto matrix = [&](const Voice& v, float key,
                              float* md) { // (xlPitch: the difference between the plain value and the snapped one)
                std::fill(md, md + kMatEvery, 0.0f);
                if (!anyMat && !anyMat2 && !anyMat3 && !anyFxMat && !anyShapeMat && !anyPanMat && !anyMore) return;
                const float src[kMatRows] = {cyMod(),
                                             xl,
                                             v.env.v,
                                             ch,
                                             v.randSm,
                                             v.velocity,
                                             std::max(press, v.press),
                                             v.slide >= 0 ? v.slide : cc1,
                                             cc2,
                                             key,
                                             st,
                                             v.more[0].v,
                                             v.more[1].v,
                                             hits};
                for (uint32_t a = 0; a < kMatRows; ++a) {
                    if (src[a] == 0.0f) continue;
                    const float* row = sm + matParam(a, 0);
                    if (anyMat)
                        for (uint32_t d = 0; d < kMatDst; ++d) md[d] += row[d] * src[a];
                    if (anyMat2) {
                        const float* row2 = sm + matParam(a, 10);
                        for (uint32_t d = 0; d < kMatDst; ++d) md[kMatDst + d] += row2[d] * src[a];
                    }
                    if (anyMat3) {
                        const float* row3 = sm + matParam(a, 20);
                        md[kDstMorph] += base[matParam(a, 20)] * src[a];
                        for (uint32_t d = 1; d < 20; ++d) md[20 + d] += row3[d] * src[a];
                    } // (what moves the morph is not itself morphed)
                    if (anyShapeMat) {
                        md[kDstShape] += sm[matParam(a, kDstShape)] * src[a];
                        md[kDstStepRate] += sm[matParam(a, kDstStepRate)] * src[a];
                        md[kDstXlShape] += sm[matParam(a, kDstXlShape)] * src[a];
                    }
                    if (anyMore)
                        for (uint32_t d = kDstMore; d < kMatEvery; ++d) md[d] += sm[matParam(a, d)] * src[a];
                    if (anyPanMat)
                        for (uint32_t d = kDstPan; d < kDstPan + 2; ++d) md[d] += sm[matParam(a, d)] * src[a];
                    if (anyFxMat) {
                        const float* row4 = sm + matParam(a, kMatOld);
                        for (uint32_t d = 0; d < 8; ++d) md[kMatOld + d] += row4[d] * src[a];
                    }
                }
                md[2] += xlPitch;
            };
            float gmd[kMatEvery];
            keyNow += (keyOf(voices[lead]) - keyNow) * keyK;
            matrix(voices[lead], keyNow,
                   gmd); // shared destinations (cycler speed, fx size) follow the most recent voice

            const float unc[4] = {sm[pUncSpeed], sm[pUncCycle], sm[pUncWidth], sm[pUncHeight]};
            const float cySpeed =
                p[pCycSpeed] < kKeyTrigZone ? p[pCycSpeed] : std::max(kKeyTrigZone, sm[pCycSpeed] + gmd[7] * 0.5f);
            const float toFree = link(pFilterFree, 1);
            if (freeNow != toFree) {
                freeNow += (toFree - freeNow) * fxOnK;
                if (std::fabs(toFree - freeNow) < 1e-3f) freeNow = toFree;
            }
            const float toVol = p[pVolEnv] > 0.5f ? 1.0f : 0.0f;
            if (toVol > 0) volEnv = (int)std::lround(p[pVolEnv]) - 1;
            if (volNow != toVol) {
                volNow += (toVol - volNow) * fxOnK;
                if (std::fabs(toVol - volNow) < 1e-3f) volNow = toVol;
            }
            if (p[pCycSync] > 0.5f && cySpeed >= kKeyTrigZone) {
                const double beats = kSyncBeats[cycSyncIndex(cySpeed)];
                cyc.syncPeriod = (float)(beats * 60.0 / bpm);
                cyc.lockPhase =
                    (playing && !cycOnce && unc[0] < 0.001f) ? (float)(beat / beats - std::floor(beat / beats)) : -1.0f;
            } else {
                cyc.syncPeriod = 0;
                cyc.lockPhase = -1;
            }
            const float cy =
                cyc.tick(dt, cySpeed, clampf(sm[pCycShape] + gmd[10] * 0.5f, 0, 1),
                         clampf(sm[pCycShape2] + gmd[36] * 0.5f, 0, 1), clampf(sm[pCycMix] + gmd[37] * 0.5f, 0, 1),
                         clampf(sm[pCycPoint] + gmd[11] * 0.5f, 0, 1), unc);
            const float cy01 = cycUni ? cyc.uni : 0.5f + 0.5f * cy;
            const float cyd = (cycUni ? cyc.uni : cy) * cycH; // bipolar, for pitch / frequency (vibrato-like)
            const float cyu = cy01 * cycH * 1.6f;             // unipolar, for amounts: adds on top of the slider

            // cycler triggers the gate: in poly the held voices (or the first voice as a drone), otherwise the playing
            // voices
            if (gateCyc && cyc.wrapped) {
                bool any = false;
                const bool keysDown = (m == kVmPoly) ? false : heldCount > 0;
                for (int i = 0; i < nv; ++i) {
                    Voice& v = voices[i];
                    // key + cycle: the cycler repeats the gate only while a key is held; cycle alone: free running
                    const bool target = (m == kVmPoly) ? v.held : (gateKey ? keysDown : true);
                    if (target) {
                        v.start();
                        v.randVal = noise.bi();
                        any = true;
                    }
                }
                if (!any && m == kVmPoly && !gateKey) {
                    voices[0].start();
                    voices[0].randVal = noise.bi();
                }
                cycGateTimer = 0.5f * (cyc.syncPeriod > 0 ? cyc.syncPeriod : Cycler::periodFor(sm[pCycSpeed])) *
                               clampf(sm[pCycPoint] * 2.0f, 0.1f, 1.0f);
            }
            if (cycGateTimer > 0) {
                cycGateTimer -= dt;
                if (cycGateTimer <= 0)
                    for (int i = 0; i < nv; ++i)
                        if (!(gateKey && voices[i].held)) voices[i].end();
            }

            const float besideTo = lerpf(besideA, besideB, morphing ? sideNow : 1.0f);
            if (besideAt != besideTo) { // eases in and out
                besideAt =
                    besideTo > besideAt ? std::min(1.0f, besideAt + besideStep) : std::max(0.0f, besideAt - besideStep);
                beside = besideAt * besideAt * (3 - 2 * besideAt);
            }
            const int gz = gateZone(p[pGateShape]);
            const bool panned =
                anyPanMat || std::fabs(sm[pPanOne] - 0.5f) > 1e-3f || std::fabs(sm[pPanTwo] - 0.5f) > 1e-3f;
            if (sm[pGateAttack] != opensAt) opens = gateOpens(opensAt = sm[pGateAttack]);
            const float tuned = 24 * sm[pTune] - 12; // master tune, in semitones
            const float bendSemis = bend * p[pBendRange] + tuned;
            const float aux = inL ? (inL[s] + (inR ? inR[s] : inL[s])) * 0.5f : 0.0f;
            const bool ch2 = p[pModCh2] > 0.5f && modCount > 0;
            float pressAll = press;
            for (int i = 0; i < nv; ++i)
                if (voices[i].held) pressAll = std::max(pressAll, voices[i].press);
            const float drone = sm[pLevelOffset] + (gz == 2 ? 1.0f : 0.0f) + (gz == 1 ? pressAll : 0.0f);

            float sumL = 0, sumR = 0, maxEnv = 0, maxLpg = 0, maxGate = 0;
            for (int vi = 0; vi < nv; ++vi) {
                Voice& v = voices[vi];
                if (v.startDelay > 0 && --v.startDelay == 0) v.start(); // strummed note starts now
                for (int k = 0; k < 2; ++k) v.more[k].tick(moreRates[k]);
                if (m == kVmPoly && (v.note < 0 || (!v.busy() && drone < 0.001f))) {
                    v.env.tick(sr);
                    continue;
                } // silent voice: skip the work

                v.keySm += (keyOf(v) - v.keySm) * keyK;
                v.randSm += (v.randVal - v.randSm) * slewK; // random slew: glide between the held values
                const float vp = std::max(press, v.press),
                            vc1 = v.slide >= 0 ? v.slide : cc1; // per-note pressure / MPE slide
                float md[kMatEvery];
                matrix(v, v.keySm, md);

                // per-voice variation: fixed character of its slot, plus a slow random drift in pitch
                const float an =
                    clampf(sm[pVAnalog] + md[22] * 0.5f, 0, 1); // one knob: how far each voice is from ideal
                if (an > 0.0005f) {
                    if (--v.driftCount <= 0) {
                        v.driftCount = (int)(sr * (0.6f + 0.8f * (0.5f + 0.5f * noise.bi())));
                        v.driftTarget = noise.bi();
                    }
                    v.drift += (v.driftTarget - v.drift) * driftK;
                }
                float varPitch = an * (0.25f * slotVal(0, v.slot) + 0.12f * v.drift);
                if (detMod && m == kVmUnison) {
                    const float dl = clampf(sm[pVDetune] + md[24] * 0.5f, 0, 1);
                    varPitch += v.pan * 0.5f * dl * dl - v.detune;
                }
                if (m == kVmPoly) { // each new note a little off the last, by up to 50 cents
                    const float dl = clampf(sm[pPolyDetune] + md[24] * 0.5f, 0, 1);
                    varPitch += 0.5f * dl * dl * slotVal(0, v.slot);
                }
                const float vd = clampf(sm[pVDrive] + md[18] * 0.5f, 0, 1);
                // tape and circuit bent: the speed error bends every oscillator of the voice
                float wow = 0;
                if (vd > 0.0005f) {
                    const bool sounding = v.lpg.level() > 1e-3f;
                    if (driveAt[1] > 0)
                        wow = driveAt[1] * v.vdrive.tick(driveA, driveB, sideNow, vd, sm[pVDriveMix], sounding, sr);
                    if (v.right.on) {
                        if (driveAt[1] > 0)
                            v.right.vdrive.tick(driveA, driveB, sideNow, vd, sm[pVDriveMix], sounding, sr);
                        if (driveAt[0] > 0)
                            v.right.early.tick(driveA, driveB, sideNow, vd, sm[pVDriveMix], sounding, sr);
                    }
                    if (driveAt[0] > 0) { // two places are still one machine: its speed error counts once
                        const float w = v.early.tick(driveA, driveB, sideNow, vd, sm[pVDriveMix], sounding, sr);
                        wow = (wow + driveAt[0] * w) / std::max(1.0f, driveAt[0] + driveAt[1]);
                    }
                }
                varPitch += wow;
                const float varTimbre = an * 0.8f * 0.3f * slotVal(1, v.slot);
                const float varEnv = an * 0.8f * 0.12f * slotVal(2, v.slot);
                const float varFilter = an * 0.8f * 1.5f * slotVal(3, v.slot);
                // variation dials: each adds this voice's own offset to its target
                float dv[kDialTargets] = {};
                for (int k = 0; k < dialCount; ++k) {
                    const int tg = (int)p[pVDialTgt0 + k];
                    if (tg > 0 && tg < kDialTargets) dv[tg] += sm[pVDialAmt0 + k] * dialSlotVal(k, v.slot);
                }

                v.env.setShape(clampf(gateEnvPos(sm[pGateShape]) + dv[8] * 0.3f + md[13] * 0.5f, 0, 1),
                               clampf(sm[pEnvWidth] + md[8] * 0.5f + varEnv + dv[7] * 0.3f, 0, 1));
                const float e = v.env.tick(sr);
                const float vel =
                    1.0f - 0.75f * sm[pVelSens] * (1.0f - v.velocity); // at the top a soft key is 12 dB down
                const float pressGate = (gatePress && (v.held || heldCount > 0)) ? vp * sm[pCtrlLevel] : 0.0f;
                if (!xSteps || !stepTrig) v.stepTgt = 1.0f;
                v.stepLev += (v.stepTgt - v.stepLev) * stepK;
                const float gateSrc =
                    gz == 1 ? vp
                            : (gz == 2 ? cy01 * std::min(1.0f, 2.0f * cycH)
                                       : e * vel * v.stepLev); // cycle: the cycler opens the gate, height = how far
                // what makes the volume: the same, or another envelope
                const float volOther = volNow <= 0 ? 0 : volEnv < 2 ? v.more[volEnv].v : v.held ? 1.0f : 0.0f;
                const float volSrc = volNow > 0 ? lerpf(gateSrc, volOther * vel * v.stepLev, volNow) : gateSrc;
                maxGate = std::max(maxGate, volSrc);
                // the modulators move the level of the note (or drone): they can't open a closed gate by themselves,
                // or a sound would go on after its key. Pressure, the controllers and the envelope still can, and with
                // the gate on the cycler everything runs free
                float held6 = sm[matParam(1, 6)] * xl + (ownSteps ? sm[matParam(kSrcSteps, 6)] * st : 0.0f) +
                              sm[matParam(kSrcEnv2, 6)] * v.more[0].v + sm[matParam(kSrcEnv3, 6)] * v.more[1].v +
                              sm[matParam(kSrcLevels, 6)] * hits;
                if (gateByKey)
                    held6 += sm[matParam(0, 6)] * cyMod() + sm[matParam(3, 6)] * ch + sm[matParam(4, 6)] * v.randSm +
                             sm[matParam(5, 6)] * v.velocity + sm[matParam(9, 6)] * v.keySm;
                const float open = clampf(gateSrc + 4.0f * sm[pLevelOffset], 0, 1);
                float control = clampf(sm[pLevelOffset] + clampf(sm[pCtrlLevel] + dv[9] * 0.5f, 0, 1) * gateSrc +
                                           pressGate + (md[6] - held6 + held6 * open) * 0.6f,
                                       0, 1);

                // the filter on its own: open is where it stands, whatever moves it is all that moves it
                // With another envelope on the volume it is on its own as well, and the first may still move it
                float cut = 0;
                const float base = sm[pFilterBase] * (1.0f - freeNow), lift = std::min(1.0f, 8.0f * base),
                            apart = std::max(std::max(freeNow, volNow), lift);
                if (apart > 0) {
                    float by = gateSrc; // the first envelope, through the gate if it makes the volume too
                    if (lift > 0 && volNow < 1) {
                        const float slow = v.lpg.follow(
                            gateSrc, clampf(sm[pVactrol] + dv[11] * 0.5f + md[26] * 0.5f, 0, 1),
                            (int)p[pFilterKind] == CharacterFilter::kSnappy && (int)p[pLpgMode] != 2 ? 1.0f : 0.0f, sr,
                            opens);
                        by = lerpf(slow, gateSrc, volNow);
                    }
                    const float by1 = 1.0f - (lift > 0 ? 1.0f : volNow) * (1.0f - freeNow) * (1.0f - by),
                                down = sm[pEnvDown] * (1.0f - freeNow);
                    float reach = 0; // the amount, moved: of the envelope that moves the filter
                    if (md[kDstAmount] != 0) {
                        const bool two = sm[matParam(kSrcEnv2, 6)] != 0, three = sm[matParam(kSrcEnv3, 6)] != 0;
                        reach = md[kDstAmount] * lerpf(by1,
                                                       1.2f * (two     ? v.more[0].v
                                                               : three ? v.more[1].v
                                                                       : 0.0f),
                                                       freeNow);
                    }
                    cut = clampf((sm[pCtrlLevel] - down + dv[9] * 0.5f) * by1 + base + md[6] * 0.6f + reach, 0, 1);
                    control += (clampf(sm[pLevelOffset] + volSrc + pressGate, 0, 1) - control) * apart;
                }

                if (glideMod) {
                    const float gl = clampf(sm[pGlide] + md[21] * 0.5f, 0, 1);
                    v.curNote +=
                        (v.targetNote - v.curNote) * (gl < 0.01f ? 1.0f : onePoleK(0.002f + 1.5f * gl * gl, sr));
                } else
                    v.curNote += (v.targetNote - v.curNote) * glideK;

                // complex osc pitch
                const float pitchMod = link(pCPitchCyc, cyd * 12.0f) + xm(3) * 12.0f + md[2] * 24.0f;
                const auto mainHz = [&](bool key) {
                    if (key) {
                        const float note =
                            (step ? keyPitch((float)v.curNote - v.detune,
                                             (sm[pCPitch] - 0.5f) * 48.0f + pitchMod + dv[4] * 12.0f, step)
                                  : tunePitch((float)v.curNote - v.detune + (sm[pCPitch] - 0.5f) * 48.0f + pitchMod +
                                              dv[4] * 12.0f)) +
                            v.detune + varPitch;
                        return 440.0f * fexp2((note - 69.0f + bendSemis + v.bendSemi) / 12.0f);
                    } else {
                        const float hz =
                            33.0f * fpow(2093.0f / 33.0f, sm[pCPitch]) * fexp2((pitchMod + dv[4] * 12.0f) / 12.0f);
                        const float raw = 69.0f + 12.0f * std::log2(hz / 440.0f),
                                    note = (step ? keyPitch(home, raw - home, step) : tunePitch(raw)) + v.detune +
                                           varPitch;
                        return 440.0f * fexp2((note - 69.0f + bendSemis + v.bendSemi) / 12.0f);
                    }
                };
                float cHz = mixHz(mainHz, keyA, keyB);
                cHz = clampf(cHz, 1.0f, os * 0.24f);
                if (vi == lead) leadHz = cHz;

                // mod osc freq
                const float mf =
                    clampf(sm[pModFreq] + link(pModFreqCyc, cyd * 0.8f) + xm(1) * 0.5f + md[0] * 0.5f + dv[1] * 0.5f,
                           -0.5f, 1.5f);
                const auto modHz = [&](std::pair<int, bool> how) {
                    const int modRange = how.first;
                    float mHz;
                    if (ch2)
                        mHz = 440.0f * fexp2((tunePitch((float)modNotes[modCount - 1]) - 69.0f) / 12.0f) *
                              fexp2(modStep ? stepSnapFar(modStep, (mf - 0.5f) * 24.0f) / 12.0f : (mf - 0.5f) * 2.0f);
                    else if (modRange == 0)
                        mHz = modLowHz(mf);
                    else if (modRange == 1) {
                        mHz = 33.0f * fpow(2093.0f / 33.0f, mf);
                        if (modStep) { // counted from the root, as the other one without the keys
                            const float from = 440.0f * fexp2((home - 69.0f) / 12.0f);
                            mHz = from * fexp2(stepSnapFar(modStep, 12.0f * std::log2(mHz / from)) / 12.0f);
                        }
                    } else { // track: /8 .. x8 of complex osc
                        float ratio =
                            fexp2(modStep ? stepSnapFar(modStep, (mf - 0.5f) * 72.0f) / 12.0f : (mf - 0.5f) * 6.0f);
                        if (how.second)
                            ratio = harmonicRatio(ratio); // frequency light in track: clean harmonic ratios, no beating
                        mHz = cHz * ratio;
                    }
                    // frequency light in high range: snap the modulation oscillator to the scale (low is an LFO)
                    if (how.second && modRange == 1 && !ch2)
                        mHz =
                            440.0f *
                            fexp2((tunePitchQ(69.0f + 12.0f * std::log2(std::max(mHz, 1.0f) / 440.0f), true) - 69.0f) /
                                  12.0f);
                    if (tuned != 0.0f && (ch2 || modRange == 1)) mHz *= fexp2(tuned / 12.0f);
                    if (wow != 0.0f && (ch2 || modRange == 1)) mHz *= fexp2(wow / 12.0f); // in track it follows already
                    return mHz;
                };
                float mHz = mixHz(modHz, std::make_pair(rangeA, quantA), std::make_pair(rangeB, quantB));
                mHz = clampf(mHz, 0.01f, os * 0.24f);

                float depth = sm[pModDepth] + link(pModDepthCyc, cyu) + xm(2) * 0.5f + md[1] * 0.5f + dv[2] * 0.5f +
                              (p[pModDepthCC2] > 0.5f ? cc2 : 0.0f) + (p[pModDepthPress] > 0.5f ? vp : 0.0f);
                depth = clampf(depth, 0, 1);
                if (depthSteps > 1) depth = v.stepDepth += (evenStep(depth, depthSteps) - v.stepDepth) * stepRound;
                float timbre = sm[pCTimbre] + link(pCTimbreCyc, cyu) + xm(4) * 0.5f + md[3] * 0.5f + dv[5] * 0.5f +
                               (p[pCTimbreCC1] > 0.5f || v.slide >= 0 ? vc1 * 0.7f : 0.0f) +
                               (p[pCTimbrePress] > 0.5f ? vp * 0.7f : 0.0f) + varTimbre;
                timbre = clampf(timbre, 0, 1);
                if (timbreSteps > 1)
                    timbre = v.stepTimbre += (evenStep(timbre, timbreSteps) - v.stepTimbre) * stepRound;
                const float blend = clampf(sm[pBlend] + xm(5) * 0.5f + md[5] * 0.5f + dv[6] * 0.5f, 0, 1);
                const float shape = clampf(sm[pCShape] + md[4] * 0.5f + dv[3] * 0.5f, 0, 1);
                const float bend = clampf(sm[pModShape] + md[kDstShape] * 0.5f, 0, 1);
                const float xfmV = clampf(sm[pModXFm] + dv[12] * 0.5f + md[27] * 0.5f, 0, 1) * 3.0f;

                // nothing to hear: the gate is shut and has finished closing, so rest the oscillators
                if (control < 1e-4f && !v.busy()) {
                    maxLpg = std::max(maxLpg, v.lpg.level());
                    continue;
                }

                // 2x oversampled oscillators
                const float syncTo = lerpf(syncA, syncB, sideNow);
                const float fmW = lerpf(fmA, fmB, sideNow), amW = lerpf(amA, amB, sideNow);
                // each oscillator from left to right, equally loud everywhere; in the middle a voice needs one side
                // only
                const bool split = panned;
                float panL[2] = {1, 1}, panR[2] = {1, 1};
                if (split)
                    for (int k = 0; k < 2; ++k) {
                        const float to = clampf(sm[k ? pPanTwo : pPanOne] + md[kDstPan + k] * 0.5f, 0, 1);
                        v.panAt[k] +=
                            (to - v.panAt[k]) * (v.lpg.level() < 1e-4f ? 1.0f : panK); // (no clicks from steps)
                        const float a = v.panAt[k] * kPi * 0.5f;
                        panL[k] = fcos(a) * 1.41421356f;
                        panR[k] = fsin(a) * 1.41421356f;
                    }
                else
                    v.panAt[0] = v.panAt[1] = 0.5f;
                if (split != v.right.on) {
                    if (split)
                        v.split();
                    else
                        v.right.on = false;
                }
                const float noiseLv = clampf(sm[pNoise] + md[kDstNoise] * 0.5f, 0, 1),
                            driveTone = clampf(sm[pVDriveTone] + md[kDstTone] * 0.5f, 0, 1),
                            driveMix = clampf(sm[pVDriveMix] + md[kDstDriveMix] * 0.5f, 0, 1);
                float pair[2], pairR[2], fold[2] = {0, 0}, foldR[2] = {0, 0};
                const auto folder = [&](float w) { // timbre: west coast wavefolder
                    if (timbre <= 0.0005f) return w;
                    const float g = 1.0f + timbre * 8.0f;
                    return lerpf(w, fsin(kPi * 0.5f * g * w), std::min(1.0f, timbre * 5.0f));
                };
                for (int o = 0; o < 2; ++o) {
                    const float mdt = clampf(mHz * odt * (1.0f + xfmV * v.cLast), 0.0f, 0.45f);
                    v.mPhase += mdt;
                    if (v.mPhase >= 1) v.mPhase -= 1;
                    const float mw = std::max(1e-5f, std::min(0.5f, mdt));
                    float mo = mix2([&](int wave) { return modOsc(v.mPhase, mw, wave, bend); }, waveA, waveB);
                    if (syncTo > 0 || v.syncW > 0) {
                        v.syncW += (syncTo - v.syncW) * syncK;
                        if (std::fabs(syncTo - v.syncW) < 1e-4f) v.syncW = syncTo;
                        const float locked =
                            syncedOsc(v, mdt, mw, bend, [&](const auto& f) { return mix2(f, waveA, waveB); });
                        mo += (locked - mo) * v.syncW;
                    }

                    v.cPhase += cHz * odt;
                    if (v.cPhase >= 1) {
                        v.cPhase -= 1;
                        v.syncAgo = clampf(v.cPhase / std::max(1e-6f, cHz * odt), 0, 1);
                    }
                    const float index = depth * depth * 9.0f * fmW;
                    const float pm = frac(v.cPhase + index * mo / k2Pi);
                    float cdt = pm - v.cPrevPM;
                    if (cdt < 0) cdt += 1;
                    if (cdt > 0.5f) cdt = 1 - cdt;
                    cdt = clampf(cdt, 1e-5f, 0.5f);
                    v.cPrevPM = pm;

                    const float sine = fsin(k2Pi * pm);
                    v.cLast = sine;
                    // waveshape knob morphs the sine itself, not a crossfade
                    const auto shaped = [&](int tgt) {
                        float w;
                        if (shape < 0.001f)
                            w = sine;
                        else if (tgt == 0) { // spike: peaks narrow into a train of upward pulses on a baseline
                            const float k = 0.05f + 38.0f * shape * shape;
                            const float ee = fexp(k * (sine - 1.0f)), emin = fexp(-2.0f * k);
                            w = 2.0f * (ee - emin) / (1.0f - emin) - 1.0f;
                        } else if (tgt == 1) { // square: shoulders round off, then go hard
                            const float g = 1.0f + 30.0f * shape * shape;
                            w = ftanh(g * sine) / ftanh(g);
                            if (shape > 0.85f) {
                                const float sq =
                                    (pm < 0.5f ? 1.0f : -1.0f) + polyBlep(pm, cdt) - polyBlep(frac(pm + 0.5f), cdt);
                                w = lerpf(w, sq, (shape - 0.85f) / 0.15f);
                            }
                        } else { // saw: the sine leans over (phase distortion) into a rising ramp
                            const float dk = 0.5f + 0.47f * shape;
                            const float q = frac(pm + 0.25f);
                            const float qw = q < dk ? 0.5f * q / dk : 0.5f + 0.5f * (q - dk) / (1.0f - dk);
                            w = -fcos(k2Pi * qw);
                            if (shape > 0.85f) {
                                const float ps = frac(pm + 0.25f);
                                const float saw = (2.0f * ps - 1.0f) - polyBlep(ps, cdt);
                                w = lerpf(w, saw, (shape - 0.85f) / 0.15f);
                            }
                        }
                        return w;
                    };
                    float w = mix2(shaped, tgtA, tgtB);
                    w = beside > 0 ? lerpf(folder(w), w, beside) : folder(w);
                    if (amW > 0) w *= lerpf(1.0f, 0.5f + 0.5f * mo, depth * amW);

                    float hiss = 0; // only made where it is heard
                    if (noiseLv > 0.0005f || (srcA == 2 && sideNow < 1) || (srcB == 2 && sideNow > 0))
                        hiss = v.noiseLp.process(noise.bi()) * 1.4f;
                    // order matches the panel: m.osc, aux, noise
                    const float src =
                        mix2([&](int from) { return from == 2   ? hiss
                                                    : from == 1 ? aux
                                                                : mo * 0.8f; }, srcA, srcB);
                    if (split) {
                        const float one = w * blend, two = src * (1 - blend);
                        pair[o] = one * panL[0] + two * panL[1];
                        pairR[o] = one * panR[0] + two * panR[1];
                    } else
                        pair[o] = lerpf(src, w, blend);
                    if (noiseLv > 0.0005f) { // goes through the gate like the rest
                        const float more = hiss * noiseLv * noiseLv;
                        pair[o] += more;
                        if (split) pairR[o] += more;
                    }
                    if (beside > 0) { // everything goes to both, and each does its own
                        fold[o] = folder(pair[o]);
                        if (split) foldR[o] = folder(pairR[o]);
                    }
                }
                const float res = clampf(sm[pLpgRes] + dv[10] * 0.5f + md[25] * 0.5f, 0, 1),
                            let = clampf(sm[pVactrol] + dv[11] * 0.5f + md[26] * 0.5f, 0, 1),
                            keys = clampf(sm[pKeyTrack] + md[kDstKeyTrack] * 0.5f, 0, 1) *
                                   ((float)v.curNote - 60 + bendSemis + v.bendSemi) / 12.0f;
                // from the oscillators to the end of the voice: once, or once for each side
                const auto through = [&](const float* two, const float* folded, HalfBandDown& down,
                                         HalfBandDown& foldDown, DriveLanes& early, LowPassGate& lpg,
                                         DriveLanes& late) {
                    float acc = down.process(two[0], two[1]) * 0.8f;
                    if (vd > 0.0005f && driveAt[0] > 0) {
                        const float hot = 0.4f; // it is louder here than after the filter: driven as hard, and as loud
                        const float d = early.process(acc * hot, vd, driveTone, driveMix, sr) / hot;
                        acc = driveAt[0] == 1 ? d : lerpf(acc, d, driveAt[0]);
                    }
                    float y = lpg.tick(acc, control, gateA, gateB, sideNow, sr, res, let, varFilter, apart, cut, keys,
                                       opens) *
                              voiceGain;
                    if (beside > 0) {
                        const float other = foldDown.process(folded[0], folded[1]) * 0.8f * lpg.loud() * voiceGain;
                        y = lerpf(y, lerpf(other, y, clampf(sm[pFoldMix] + md[kDstBalance] * 0.5f, 0, 1)), beside);
                    }
                    if (vd > 0.0005f && driveAt[1] > 0) {
                        const float d = late.process(y, vd, driveTone, driveMix, sr);
                        y = driveAt[1] == 1 ? d : lerpf(y, d, driveAt[1]);
                    }
                    return y;
                };
                const float y = through(pair, fold, v.down, v.foldDown, v.early, v.lpg, v.vdrive),
                            yR = split ? through(pairR, foldR, v.right.down, v.right.foldDown, v.right.early,
                                                 v.right.lpg, v.right.vdrive)
                                       : y;
                v.panNow += (v.pan - v.panNow) * keyK;
                const float spr = clampf(sm[pVSpread] + md[23] * 0.5f, 0, 1);
                if (spr > 0.0005f) { // equal power pan, centre = unchanged level
                    const float a = (clampf(v.panNow * spr, -1, 1) + 1.0f) * kPi * 0.25f;
                    sumL += y * fcos(a) * 1.41421356f;
                    sumR += yR * fsin(a) * 1.41421356f;
                } else {
                    sumL += y;
                    sumR += yR;
                }
                const float subLv = clampf(sm[pSub] + md[19] * 0.5f, 0, 1);
                if (subLv > 0.0005f &&
                    (m != kVmUnison ||
                     vi == 0)) { // sub: the plain note, steady under fm, folding, detune and pitch modulation
                    float hz;
                    if (p[pCPitchKey] > 0.5f)
                        hz = 440.0f *
                             fexp2(((step ? keyPitch((float)v.curNote - v.detune, (sm[pCPitch] - 0.5f) * 48.0f, step)
                                          : tunePitch((float)v.curNote - v.detune + (sm[pCPitch] - 0.5f) * 48.0f)) -
                                    69.0f + bendSemis + v.bendSemi) /
                                   12.0f);
                    else
                        hz =
                            440.0f *
                            fexp2((keyPitch(step ? home : 0.0f,
                                            69.0f + 12.0f * flog2(33.0f * fpow(2093.0f / 33.0f, sm[pCPitch]) / 440.0f) -
                                                (step ? home : 0.0f),
                                            step) -
                                   69.0f + bendSemis + v.bendSemi) /
                                  12.0f);
                    if (wow != 0.0f) hz *= fexp2(wow / 12.0f);
                    hz = clampf(hz * (p[pSubOct] < 0.5f ? 1.0f : (p[pSubOct] < 1.5f ? 0.5f : 0.25f)), 5.0f, sr * 0.2f);
                    v.subPhase += hz * dt;
                    if (v.subPhase >= 1) v.subPhase -= 1;
                    float w = fsin(k2Pi * v.subPhase);
                    const float sTn = clampf(sm[pSubTone] + md[28] * 0.5f, 0, 1);
                    if (sTn > 0.001f) {
                        const float g = 1.0f + 7.0f * sTn * sTn;
                        w = lerpf(w, ftanh(g * w) / ftanh(g) * (1.0f - 0.22f * sTn), std::min(1.0f, sTn * 4.0f));
                    }
                    // opens and closes with the note but skips the low pass filter, the voice drive and the stereo
                    // spread, so the bottom stays full and centred
                    const float s1 = w * subLv * subLv * 1.2f * fpow(clampf(v.lpg.level(), 0, 1), 1.1f) *
                                     (m == kVmPoly ? voiceGain : 1.0f);
                    sumL += s1;
                    sumR += s1;
                }
                maxEnv = std::max(maxEnv, e);
                maxLpg = std::max(maxLpg, v.lpg.level());
            }

            float L, R;
            setAdv(fx.adv, pFxDecay);
            if (anyMat3) {
                fx.adv.decay = clampf(fx.adv.decay + gmd[30] * 0.5f, 0, 1);
                fx.adv.tone = clampf(fx.adv.tone + gmd[31] * 0.5f, 0, 1);
                fx.adv.mod = clampf(fx.adv.mod + gmd[32] * 0.5f, 0, 1);
            }
            const auto bend = [&](FxAdv& a, int d) { // pre, low, p1, p2
                if (!anyFxMat) return;
                a.pre = clampf(a.pre + gmd[d] * 0.5f, 0, 1);
                a.low = clampf(a.low + gmd[d + 1] * 0.5f, 0, 1);
                a.p1 = clampf(a.p1 + gmd[d + 2] * 0.5f, 0, 1);
                a.p2 = clampf(a.p2 + gmd[d + 3] * 0.5f, 0, 1);
            };
            bend(fx.adv, 40);
            for (int k = 0; k < 2;
                 ++k) { // the on / off dots: fade over a few ms, then stop working it out and forget the tail
                const float to = p[pFxOn] > 0.5f ? 1.0f : 0.0f;
                if (fxOn[k] == to) continue;
                fxOn[k] += (to - fxOn[k]) * fxOnK;
                if (std::fabs(to - fxOn[k]) < 1e-3f) {
                    fxOn[k] = to;
                    if (to == 0.0f) {
                        FxUnit& u = k ? fx2 : fx;
                        u.clear();
                        u.dcFresh = true;
                    }
                }
            }
            const float mix1 = clampf(sm[pFxMix] + gmd[15] * 0.5f, 0, 1) * fxOn[0],
                        mix2 = clampf(sm[pFx2Mix] + gmd[16] * 0.5f, 0, 1) * fxOn[1];
            // changing the order: a very short dip, and the swap happens at the bottom of it
            const bool wantSwap = p[pFxOrder] > 0.5f;
            if (wantSwap != fxSwapped) {
                fxDip -= fxDipStep;
                if (fxDip <= 0.0f) {
                    fxDip = 0;
                    fxSwapped = wantSwap;
                }
            } else if (fxDip < 1.0f)
                fxDip = std::min(1.0f, fxDip + fxDipStep);
            L = sumL;
            R = sumR;
            const auto one = [&] {
                if (fxOn[0] <= 0.0f) return;
                const float l = L * fxDip, r = R * fxDip; // what goes in dips too, so no edge is left in a delay
                if (fxSync && gmd[9] != 0.0f) fx.syncT = synced(clampf(p[pFxSize] + gmd[9] * 0.5f, 0, 1));
                fx.songBeat = beat;
                fx.songPlays = playing;
                fx.bpm = bpm;
                fx.process(l, r, L, R, fxType, mix1, clampf(sm[pFxSize] + xm(7) * 0.5f + gmd[9] * 0.5f, 0, 1));
            };
            const auto two = [&] {
                if (fxOn[1] <= 0.0f || !(sm[pFx2Mix] > 1e-4f || p[pFx2Mix] > 0.0f || fx2Mod)) return;
                setAdv(fx2.adv, pFx2Decay);
                bend(fx2.adv, 44);
                if (anyMat3) {
                    fx2.adv.decay = clampf(fx2.adv.decay + gmd[33] * 0.5f, 0, 1);
                    fx2.adv.tone = clampf(fx2.adv.tone + gmd[34] * 0.5f, 0, 1);
                    fx2.adv.mod = clampf(fx2.adv.mod + gmd[35] * 0.5f, 0, 1);
                }
                const float l = L * fxDip, r = R * fxDip; // what goes in dips too, so no edge is left in a delay
                if (fxSync && gmd[17] != 0.0f) fx2.syncT = synced(clampf(p[pFx2Size] + gmd[17] * 0.5f, 0, 1));
                fx2.songBeat = beat;
                fx2.songPlays = playing;
                fx2.bpm = bpm;
                fx2.process(l, r, L, R, (int)p[pFx2Type], mix2, clampf(sm[pFx2Size] + gmd[17] * 0.5f, 0, 1));
            };
            if (fxSwapped) {
                two();
                one();
            } else {
                one();
                two();
            }
            if (fxDip < 1.0f) {
                L *= fxDip;
                R *= fxDip;
            }
            if (driveAt[2] > 0) { // the drive at the very end: all the notes and the effects together
                const float vd = clampf(sm[pVDrive] + gmd[18] * 0.5f, 0, 1);
                if (vd > 0.0005f)
                    for (int k = 0; k < 2; ++k) {
                        float& x = k ? R : L;
                        lastDrive[k].tick(driveA, driveB, sideNow, vd, sm[pVDriveMix], true, sr);
                        x = lerpf(x,
                                  lastDrive[k].process(x, vd, clampf(sm[pVDriveTone] + gmd[kDstTone] * 0.5f, 0, 1),
                                                       clampf(sm[pVDriveMix] + gmd[kDstDriveMix] * 0.5f, 0, 1), sr),
                                  driveAt[2]);
                    }
            }
            const float vl = clampf(sm[pVolume] + gmd[29] * 0.5f, 0, 1),
                        vol = vl * vl * 1.3f; // about 6 dB of headroom over the first versions
            L = dcL.process(L) * vol;
            R = dcR.process(R) * vol;
            if (isBroken(L) || isBroken(R)) {
                recover();
                std::fill(outL + s, outL + n, 0.0f);
                std::fill(outR + s, outR + n, 0.0f);
                return;
            }
            outPeak = std::max(outPeak, std::max(std::fabs(L), std::fabs(R)));
            outL[s] = softCeiling(L);
            outR[s] = softCeiling(R);
            scope[scopePos] = 0.5f * (outL[s] + outR[s]);
            scopePos = (scopePos + 1) & (kScopeLen - 1);

            mCyc = cyd;
            mEnv = maxEnv;
            mXlfo = xl;
            mLpg = maxLpg;
            if (anyMat2) {
                gLast[12] = gmd[12];
                gLast[14] = gmd[14];
            }
            if (anyMat3) {
                gLast[kDstMorph] = gmd[kDstMorph];
                gLast[38] = gmd[38];
                gLast[39] = gmd[39];
            }
            gLast[kDstCorrupt] = gmd[kDstCorrupt];
            gLast[kDstStepRate] = gmd[kDstStepRate];
            gLast[kDstXlShape] = gmd[kDstXlShape];
            if (s + 1 == n) {
                std::copy(gmd, gmd + kMatEvery, mMd);
                mGate = maxGate;
                const Voice& v = voices[lead];
                const float now[kMatRows] = {cyc.uni * std::min(1.0f, 2.0f * cycH),
                                             0.5f + 0.5f * xl,
                                             v.env.v,
                                             0.5f + 0.5f * ch,
                                             0.5f + 0.5f * v.randSm,
                                             v.velocity,
                                             std::max(press, v.press),
                                             v.slide >= 0 ? v.slide : cc1,
                                             cc2,
                                             0.5f + 0.5f * keyNow,
                                             ownSteps ? 0.5f + 0.5f * st : 0.0f,
                                             v.more[0].v,
                                             v.more[1].v,
                                             hits};
                for (uint32_t a = 0; a < kMatRows; ++a) mSrc[a] = clampf(now[a], 0, 1);
            }
        }
    }
};

} // namespace cx
