// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Everything one voice owns: its oscillators, envelope, low pass gate and drive.
// The cycler, xlfo, chaos and effects are shared by all voices.
#pragma once

#include "Envelope.h"
#include "Filters.h"
#include "LowPassGate.h"
#include "DriveLanes.h"

namespace cx {

struct Voice {
    float subPhase = 0;
    float cPhase = 0, mPhase = 0, cPrevPM = 0, cLast = 0;
    double curNote = 60; /* double: a slow glide has to creep all the way to the note */
    float targetNote = 60, velocity = 1, randVal = 0, detune = 0;
    int slot = 0;       // variation slot (round robin)
    float pan = 0;      // -1 .. 1 before the spread knob
    float panNow = 0;   // on its way there, so a note that starts over the last one's tail does not click
    int startDelay = 0; // strum: samples until the envelope starts
    float drift = 0, driftTarget = 0;
    int driftCount = 0;
    int note = -1; // MIDI note it is playing (-1 = never used)
    int ch = 0;    // MIDI channel it was played on (MPE: each note has its own)
    float press = 0, bendSemi = 0,
          slide = -1;                    // per-note pressure, MPE pitch bend (semitones), MPE slide (CC74, -1 = none)
    float stepDepth = 0, stepTimbre = 0; // modulation and timbre in steps, each step rounded off against clicks
    float keySm = 0;                     // how far the key is from middle C (1 = three octaves up), without a step
    float randSm = 0;                    // the random value after slew
    float stepLev = 1, stepTgt = 1;
    bool stepNew = false; // how hard the xlfo's current step hits
    bool held = false;    // key still down
    uint32_t age = 0;     // allocation order, for stealing
    Envelope env;
    LowPassGate lpg;
    HalfBandDown down, foldDown; // the second one for the fold that goes beside the filter
    Biquad noiseLp;
    DriveLanes vdrive, early; // after the low pass gate, and before it
    // the right side, while an oscillator is off the middle: all that its sound goes through once more
    struct Right {
        bool on = false;
        LowPassGate lpg;
        HalfBandDown down, foldDown;
        DriveLanes vdrive, early;
    } right;
    float panAt[2] = {0.5f, 0.5f};
    void split() // goes on from where the other side is
    {
        right.lpg = lpg;
        right.down = down;
        right.foldDown = foldDown;
        right.vdrive = vdrive;
        right.early = early;
        right.on = true;
    }
    // the mod osc in sync: its own phase, how long ago (in samples, -1 = not now) the other one began, the sample held
    // back
    float sPhase = 0, syncAgo = -1, syncHeld = 0, syncW = 0;
    Adsr more[2]; // envelopes 2 and 3
    void startMore()
    {
        for (Adsr& a : more) a.trigger();
    }
    void endMore()
    {
        for (Adsr& a : more) a.release();
    }
    void start() // every envelope of the voice
    {
        env.trigger();
        startMore();
    }
    void end()
    {
        env.release();
        endMore();
    }
    bool busy() const { return startDelay > 0 || env.stage != Envelope::Idle || lpg.level() > 1e-4f; }
};

} // namespace cx
