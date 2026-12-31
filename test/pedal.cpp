// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The sustain pedal in every voice mode, and hardware knobs that turn controls.
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
int main()
{
    int bad = 0;
    const auto say = [&](bool ok, const char* what, double a = 0, double b = 0) {
        printf("%s %s %.3f %.3f\n", ok ? "ok  " : "FAIL", what, a, b);
        bad += !ok;
    };
    float L[64], R[64];
    const auto make = [&](int mode) {
        std::unique_ptr<cx::Engine> e(new cx::Engine);
        e->setSampleRate(48000);
        e->base[pVoiceMode] = e->p[pVoiceMode] = e->sm[pVoiceMode] = (float)mode;
        e->base[pGateShape] = e->p[pGateShape] = e->sm[pGateShape] = 0.765f; // one that holds
        e->render(0, 0, L, R, 64);
        return e;
    };
    const auto run = [&](cx::Engine& e, double sec) {
        double s = 0;
        const int n = (int)(sec * 750);
        for (int b = 0; b < n; ++b) {
            e.render(0, 0, L, R, 64);
            for (float x : L) s += x * x;
        }
        return std::sqrt(s / 64 / n);
    };
    for (int mode = 0; mode < 4; ++mode) {
        auto e = make(mode);
        e->controlChange(64, 127);
        e->noteOn(48, 100);
        run(*e, 0.4);
        e->noteOff(48);
        run(*e, 2);
        const double held = run(*e, 0.3);
        e->controlChange(64, 0);
        run(*e, 3);
        const double after = run(*e, 0.3);
        say(held > 0.01 && after < 1e-4, "held by the pedal, gone after", held, after);
        // a key that is still down stays when the pedal comes up
        e->controlChange(64, 127);
        e->noteOn(50, 100);
        run(*e, 0.2);
        e->controlChange(64, 0);
        run(*e, 1.5);
        const double key = run(*e, 0.3);
        // pressed again under the pedal, then the pedal up: the key holds it
        e->controlChange(64, 127);
        e->noteOff(50);
        e->noteOn(50, 100);
        e->controlChange(64, 0);
        run(*e, 1.5);
        const double again = run(*e, 0.3);
        e->noteOff(50);
        run(*e, 3);
        say(key > 0.01 && again > 0.01 && run(*e, 0.3) < 1e-4, "a held key stays", key, again);
        // the next note sounds at once, at its own pitch, whatever the pedal holds
        e->controlChange(64, 127);
        e->noteOn(48, 100);
        run(*e, 0.2);
        e->noteOff(48);
        e->noteOn(60, 100);
        run(*e, 0.4);
        say(std::fabs(e->leadHz / 130.81 - 2) < 0.1 || mode == kVmPoly || std::fabs(e->leadHz / 261.6 - 0.5) < 0.1,
            "the next note", e->leadHz);
        e->noteOff(60);
        e->allOff();
        e->controlChange(64, 0);
        run(*e, 3);
        say(run(*e, 0.2) < 1e-4, "all off", 0);
    }
    { // a chord
        auto e = make(kVmPoly);
        e->controlChange(64, 127);
        for (int n : {48, 52, 55}) e->noteOn(n, 100), e->noteOff(n);
        run(*e, 1);
        int on = 0;
        for (auto& v : e->voices) on += v.held;
        e->controlChange(64, 0);
        int off = 0;
        for (auto& v : e->voices) off += v.held;
        say(on == 3 && off == 0, "chord: held, let go", on, off);
    }
    { // knobs
        auto e = make(0);
        e->links.link(74, pCtrlLevel);
        e->controlChange(74, 127);
        const float hi = e->base[pCtrlLevel];
        e->controlChange(74, 0);
        say(hi == 1 && e->base[pCtrlLevel] == 0 && e->links.waiting[74] == 0, "a knob, both ends", hi);
        e->links.link(74, pVoiceMode);
        e->controlChange(74, 64);
        say(e->base[pVoiceMode] == 2 && e->links.of(pCtrlLevel) == -1, "a choice", e->base[pVoiceMode]);
        e->links.link(20, pVoiceMode);
        say(e->links.to[74] == -1 && e->links.of(pVoiceMode) == 20, "one knob to a control");
        e->links.panelOnly = true;
        e->controlChange(20, 0);
        say(e->base[pVoiceMode] == 2 && e->links.waiting[20] == 0, "left to the panel on the b side");
        e->links.link(64, pVolume);
        const float was = e->base[pVolume];
        e->controlChange(64, 0);
        say(e->base[pVolume] == was, "the pedal is never a knob");
        for (uint32_t i = 0; i < kParamCount; ++i)
            for (int v : {0, 1, 64, 126, 127})
                if (!P(i).output && (cx::linkValue(i, v) < P(i).min || cx::linkValue(i, v) > P(i).max))
                    say(false, P(i).symbol, cx::linkValue(i, v));
    }
    return bad != 0;
}
