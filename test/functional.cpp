// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Functional tests: each feature must measurably change the sound / behave as specified
#include "../plugin/Dsp.h"
#include <cstdio>
#include <string>
#include <ctime>
static const int SR = 48000;
static int fails = 0, passes = 0;
static void check(bool ok, const char* name, const char* detail) { printf("%s  %-44s %s\n", ok ? "PASS" : "FAIL", name, detail); ok ? ++passes : ++fails; }

struct Rig {
    cx::Engine e;
    Rig() { e.setSampleRate(SR); applyPreset(0, [&](uint32_t i, float v) { e.p[i] = v; e.sm[i] = v; }); } // Init
    void set(uint32_t p, float v) { e.p[p] = v; e.sm[p] = v; }
    std::vector<float> run(float sec, const float* in = nullptr) {
        const int n = (int)(sec * SR); std::vector<float> L(n), R(n);
        for (int t = 0; t < n; t += 64) { const int m = std::min(64, n - t); e.render(in ? in + t : nullptr, in ? in + t : nullptr, &L[t], &R[t], m); }
        return L;
    }
};
static float rms(const std::vector<float>& x, size_t a = 0, size_t b = 0) { if (!b) b = x.size(); double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return (float)std::sqrt(s / std::max<size_t>(1, b - a)); }
static float zcRate(const std::vector<float>& x, size_t a, size_t b) { int z = 0; for (size_t i = a + 1; i < b; ++i) if ((x[i - 1] < 0) != (x[i] < 0)) ++z; return z * 0.5f * SR / (float)(b - a); }
// spread of a per-window measure over time
template <class F> static float spread(const std::vector<float>& x, int win, F f) { float mn = 1e9, mx = -1e9; for (size_t w = SR / 10; w + win <= x.size(); w += win) { float v = f(w, w + win); mn = std::min(mn, v); mx = std::max(mx, v); } return mx - mn; }
static int onsets(const std::vector<float>& x) { int win = SR / 200, n = 0; float prev = 0; bool armed = true; for (size_t w = 0; w + win <= x.size(); w += win) { float r = rms(x, w, w + win); if (armed && r > 0.02f && r > prev * 1.8f + 0.008f) { ++n; armed = false; } if (r < prev * 0.8f) armed = true; prev = r; } return n; }
static float hf(const std::vector<float>& x, size_t a, size_t b) { double d = 0, e = 0; for (size_t i = a + 1; i < b; ++i) { d += (x[i] - x[i - 1]) * (x[i] - x[i - 1]); e += x[i] * x[i]; } return (float)(d / (e + 1e-12)); }
static float bright(const std::vector<float>& x, size_t a, size_t b) { double d = 0, s = 0; for (size_t i = a + 1; i < b; ++i) { d += std::fabs(x[i] - x[i - 1]); s += std::fabs(x[i]); } return (float)(d / (s + 1e-9)); }
char buf[160];

int main() {
    // ---- Init
    { Rig r; r.e.noteOn(69, 100); auto x = r.run(0.6f); float hz = zcRate(x, SR / 4, SR / 2);
      snprintf(buf, sizeof buf, "A4 -> %.1f Hz, level %.2f", hz, rms(x, SR / 4, SR / 2)); check(std::fabs(hz - 440) < 6 && rms(x, SR / 4, SR / 2) > 0.05f, "Init plays a clean sine at the key pitch", buf);
      r.e.noteOff(69); auto y = r.run(1.5f); check(rms(y, y.size() - SR / 4, y.size()) < 0.003f, "Init gate closes after note off", ""); }

    // ---- Cycler
    { Rig r; r.set(pCTimbre, 0.3f); r.e.noteOn(48, 100); auto a = r.run(2.5f);
      Rig c; c.set(pCTimbre, 0.3f); c.set(pCTimbreCyc, 1); c.set(pCycHeight, 0.8f); c.set(pCycSpeed, 0.6f); c.e.noteOn(48, 100); auto b = c.run(2.5f);
      auto f = [&](const std::vector<float>& x) { return spread(x, SR / 20, [&](size_t p, size_t q) { return bright(x, p, q); }); };
      snprintf(buf, sizeof buf, "brightness swing off %.3f / on %.3f", f(a), f(b)); check(f(b) > f(a) * 3 + 0.02f, "Cycler -> timbre moves the folder", buf); }
    { Rig r; r.set(pGateKey, 0); r.set(pGateCyc, 1); r.set(pGateShape, 0.3f); r.set(pEnvWidth, 0.5f); r.set(pCycSpeed, 0.6f); // 0.25 s period
      int n = 0; int prevStage = 0; for (int k = 0; k < SR * 3 / 32; ++k) { float L[32], R[32]; r.e.render(nullptr, nullptr, L, R, 32); const int st = (int)r.e.env.stage; if (st == 1 && prevStage != 1) ++n; prevStage = st; }
      snprintf(buf, sizeof buf, "%d gate triggers in 3 s at %.2f s/cycle (expect 12)", n, cyclerPeriod(0.6f));
      check(n >= 9 && n <= 14, "Cycler triggers the gate at its speed", buf); }
    { for (float v : {1.0f, 0.8f, 0.6f, 0.4f, 0.2f}) { snprintf(buf, sizeof buf, "speed %.1f -> %.3f s", v, cyclerPeriod(v)); }
      check(std::fabs(cyclerPeriod(1.0f) - 0.01f) < 1e-4f && std::fabs(cyclerPeriod(0.2f) - 6.25f) < 0.01f, "Speed scale .01 .05 .25 1.25 6.25 ", "top .01 s, 4th mark 6.25 s"); }
    { Rig r; r.set(pCycSpeed, 0.0f); r.set(pCycShape, 1.0f / 7.0f); r.set(pCycPoint, 0.5f); r.e.noteOn(60, 100); r.run(0.2f); bool mid = r.e.cyc.running;
      r.run(1.2f); bool done = !r.e.cyc.running; r.e.noteOn(62, 100); r.run(0.05f); bool again = r.e.cyc.running;
      check(mid && done && again, "Key trig: one cycle per note, then holds", mid && done && again ? "runs, stops, retriggers" : "wrong"); }
    { Rig r; r.set(pCycSpeed, 0.75f); r.set(pUncSpeed, 0.8f); r.e.noteOn(60, 100); std::vector<int> wraps; int t = 0;
      for (int k = 0; k < SR * 3 / 64; ++k) { float L[64], R[64]; r.e.render(nullptr, nullptr, L, R, 64); t += 64; if (r.e.cyc.wrapped || r.e.cyc.phase < 0.02f) {} }
      // measure periods directly
      cx::Cycler c; float u[4] = {0.8f, 0, 0, 0}; std::vector<float> per; float acc = 0; for (int i = 0; i < SR * 4; ++i) { c.tick(1.0f / SR, 0.75f, 0.857f, 0, 0, 1, u); acc += 1.0f / SR; if (c.wrapped) { per.push_back(acc); acc = 0; } }
      float mn = 1e9, mx = 0; for (float p : per) { mn = std::min(mn, p); mx = std::max(mx, p); }
      snprintf(buf, sizeof buf, "cycle lengths %.3f .. %.3f s", mn, mx); check(per.size() > 10 && mx > mn * 1.5f, "Uncertainty (speed) varies cycle length", buf); (void)t; }
    { float hi1 = 0, hi2 = 0, pk1 = 0, pk2 = 0;
      for (int i = 0; i < 1000; ++i) { const float p = i / 1000.0f; hi1 += cx::Cycler::evalAt(6.0f / 7.0f, p, 0.5f) > 0; hi2 += cx::Cycler::evalAt(6.0f / 7.0f, p, 0.2f) > 0; }
      float lo1 = -9, lo2 = -9; for (int i = 0; i < 1000; ++i) { const float p = i / 1000.0f, a = cx::Cycler::evalAt(4.0f / 7.0f, p, 0.5f), b2 = cx::Cycler::evalAt(4.0f / 7.0f, p, 0.8f); if (a > lo1) { lo1 = a; pk1 = p; } if (b2 > lo2) { lo2 = b2; pk2 = p; } }
      snprintf(buf, sizeof buf, "square duty %.0f%% -> %.0f%%, triangle point %.2f -> %.2f", hi1 / 10, hi2 / 10, pk1, pk2);
      check(hi2 < hi1 * 0.6f && pk2 > pk1 + 0.2f, "Cycler width moves each shape's point", buf); }
    { Rig a; a.set(pCPitchCyc, 1); a.set(pCycHeight, 0.1f); a.set(pCycSpeed, 0.4f); a.e.noteOn(60, 100); auto x = a.run(3.0f);
      Rig b; b.set(pCPitchCyc, 1); b.set(pCycHeight, 0.9f); b.set(pCycSpeed, 0.4f); b.e.noteOn(60, 100); auto y = b.run(3.0f);
      auto f = [&](const std::vector<float>& s) { return spread(s, SR / 10, [&](size_t p, size_t q) { return zcRate(s, p, q); }); };
      snprintf(buf, sizeof buf, "pitch swing %.0f Hz vs %.0f Hz", f(x), f(y)); check(f(y) > f(x) * 3, "Cycler height sets depth", buf); }
    { const char* names[8] = {"burst", "square", "pulse", "tri", "rise", "fall", "gate", "trigger"}; bool ok = true; std::string d;
      for (int k = 0; k < 8; ++k) { float lo = 1, hi = -1; for (int i = 0; i < 200; ++i) { float v = cx::Cycler::shapeAt(k, i / 200.f); lo = std::min(lo, v); hi = std::max(hi, v); } ok &= (hi - lo) > 1.5f; d += names[k]; d += k < 7 ? " " : ""; }
      check(ok, "All 8 cycle shapes swing full range", d.c_str()); }

    // ---- gate
    { Rig r; r.set(pGateShape, 0.9f); r.e.noteOn(60, 100); r.e.pressure(0); auto a = r.run(0.3f); r.e.pressure(127); auto b = r.run(0.3f);
      snprintf(buf, sizeof buf, "level %.3f at no pressure, %.3f full", rms(a, SR / 10, a.size()), rms(b, SR / 10, b.size())); check(rms(b, SR / 10, b.size()) > rms(a, SR / 10, a.size()) * 5 + 0.02f, "Gate 'press' zone follows pressure", buf); }
    { Rig r; r.set(pGateShape, 1.0f); r.set(pGateKey, 0); r.set(pCycSpeed, 0.45f); r.set(pCycShape, 3.0f / 7.0f + 0.0f); auto x = r.run(3.0f);
      float sp = spread(x, SR / 20, [&](size_t p, size_t q) { return rms(x, p, q); }); snprintf(buf, sizeof buf, "level swing %.3f", sp); check(sp > 0.08f, "Gate 'cycle' zone: cycler sets the level", buf); }
    { bool ok = true; std::string d; for (int k = 0; k < 9; ++k) { Rig r; r.set(pGateShape, k * 0.1f); r.e.noteOn(60, 100); auto a = r.run(0.6f); r.e.noteOff(60); auto b = r.run(2.0f);
        float held = rms(a, SR / 2, (size_t)(0.6f * SR)); bool sus = held > 0.03f; char t[16]; snprintf(t, sizeof t, "%d:%s ", k, sus ? "S" : "-"); d += t; ok &= (k >= 3) == sus; ok &= rms(b, b.size() - SR / 4, b.size()) < 0.003f; }
      check(ok, "Gate shapes: steps and up hold while the key is down ", d.c_str()); }
    { for (int lm = 0; lm < 3; ++lm) { Rig r; r.set(pLpgMode, (float)lm); r.e.noteOn(60, 100); auto x = r.run(0.5f); snprintf(buf, sizeof buf, "%s level %.3f", kLpgNames[lm], rms(x, SR / 4, SR / 2)); check(rms(x, SR / 4, SR / 2) > 0.03f, "LPG mode plays", buf); } }

    // ---- oscillators
    { Rig a; a.set(pModDepth, 0.5f); a.set(pModFM, 1); a.e.noteOn(60, 100); auto x = a.run(0.5f); Rig b; b.e.noteOn(60, 100); auto y = b.run(0.5f);
      snprintf(buf, sizeof buf, "high-freq energy x%.1f vs plain", hf(x, SR / 4, SR / 2) / hf(y, SR / 4, SR / 2)); check(hf(x, SR / 4, SR / 2) > hf(y, SR / 4, SR / 2) * 1.5f, "FM adds harmonics", buf); }
    { Rig a; a.set(pModDepth, 0.9f); a.set(pModFM, 0); a.set(pModAM, 1); a.set(pModRange, 0); a.set(pModFreq, 0.5f); a.e.noteOn(60, 100); auto x = a.run(2.0f);
      float sp = spread(x, SR / 40, [&](size_t p, size_t q) { return rms(x, p, q); }) / rms(x, 0, x.size()); snprintf(buf, sizeof buf, "tremolo depth %.3f", sp); check(sp > 0.4f, "AM (low range) gives tremolo", buf); }
    { for (int t = 0; t < 3; ++t) { Rig a; a.set(pCShapeTgt, (float)t); a.set(pCShape, 1.0f); a.e.noteOn(48, 100); auto x = a.run(0.4f); Rig b; b.e.noteOn(48, 100); auto y = b.run(0.4f);
        const float hx = hf(x, SR / 5, (size_t)(0.4f * SR)), hy = hf(y, SR / 5, (size_t)(0.4f * SR));
        snprintf(buf, sizeof buf, "%s: high-freq energy x%.1f vs sine", kShapeTgtNames[t], hx / hy);
        check(hx > hy * 2.0f, "Waveshape morph", buf); } }
    { Rig a; a.set(pCTimbre, 0.8f); a.e.noteOn(48, 100); auto x = a.run(0.4f); Rig b; b.e.noteOn(48, 100); auto y = b.run(0.4f);
      snprintf(buf, sizeof buf, "%.3f vs %.3f", bright(x, SR / 5, (size_t)(0.4f * SR)), bright(y, SR / 5, (size_t)(0.4f * SR))); check(bright(x, SR / 5, (size_t)(0.4f * SR)) > bright(y, SR / 5, (size_t)(0.4f * SR)) * 2, "Timbre folds the wave", buf); }
    { Rig a; a.set(pQuantize, 1); a.set(pScale, 1); a.set(pCPitch, 0.5f + 0.7f / 48.0f); a.e.noteOn(61, 100); auto x = a.run(0.6f); float hz = zcRate(x, SR / 4, (size_t)(0.6f * SR));
      snprintf(buf, sizeof buf, "C#4 +0.7 st in C major -> %.1f Hz (D4 = 293.7)", hz); check(std::fabs(hz - 293.7f) < 4, "Pitch quantize to scale", buf); }
    { Rig a; a.set(pTuning, 1); a.e.noteOn(64, 100); auto x = a.run(0.6f); float hz = zcRate(x, SR / 4, (size_t)(0.6f * SR));
      snprintf(buf, sizeof buf, "E4 just = %.1f Hz (12-tet 329.6, just 327.0)", hz); check(std::fabs(hz - 327.0f) < 2.5f, "Just intonation tuning", buf); }
    { Rig a; a.set(pGlide, 0.5f); a.e.noteOn(48, 100); a.run(0.5f); a.e.noteOn(72, 100); auto x = a.run(0.06f); float hz = zcRate(x, 0, x.size());
      snprintf(buf, sizeof buf, "60 ms after a 2-octave jump: %.0f Hz (target 523)", hz); check(hz < 450 && hz > 140, "Glide slews pitch", buf); }
    { Rig a; a.set(pModCh2, 1); a.set(pModRange, 1); a.set(pBlend, 0.0f); a.set(pLevelOffset, 1); a.e.noteOn(57, 100, 1); auto x = a.run(0.5f); float hz = zcRate(x, SR / 4, SR / 2);
      snprintf(buf, sizeof buf, "mod osc on its own, ch2 A3 -> %.1f Hz (220)", hz); check(std::fabs(hz - 220) < 8, "Ch2 notes set the mod osc pitch", buf); }
    { Rig a; a.set(pModQuantize, 1); a.set(pModRange, 1); a.set(pScale, 1); a.set(pModFreq, 0.40f); a.set(pBlend, 0); a.set(pLevelOffset, 1); a.set(pModWave, 2); auto x = a.run(0.5f); float hz = zcRate(x, SR / 4, SR / 2);
      snprintf(buf, sizeof buf, "173.5 Hz slider -> %.1f Hz (F3 174.6)", hz); check(std::fabs(hz - 174.6f) < 4, "Mod freq quantize (black dot)", buf); }
    { Rig a; a.set(pModXFm, 0.6f); a.set(pModDepth, 0.4f); a.e.noteOn(60, 100); auto x = a.run(0.4f); Rig b; b.set(pModDepth, 0.4f); b.e.noteOn(60, 100); auto y = b.run(0.4f);
      check(std::fabs(rms(x, SR / 5, (size_t)(0.4f * SR)) - rms(y, SR / 5, (size_t)(0.4f * SR))) > 0.002f || bright(x, SR / 5, (size_t)(0.4f * SR)) != bright(y, SR / 5, (size_t)(0.4f * SR)), "Cross FM changes the sound", ""); }

    // ---- blend sources
    { Rig a; a.set(pBlend, 0); a.set(pBlendSrc, 2); a.e.noteOn(60, 100); auto x = a.run(0.4f); snprintf(buf, sizeof buf, "noise level %.3f", rms(x, SR / 5, (size_t)(0.4f * SR))); check(rms(x, SR / 5, (size_t)(0.4f * SR)) > 0.03f, "Blend source: noise", buf); }
    { std::vector<float> in(SR); for (int i = 0; i < SR; ++i) in[i] = 0.4f * std::sin(i * 0.07f);
      Rig a; a.set(pBlend, 0); a.set(pBlendSrc, 1); a.e.noteOn(60, 100); auto x = a.run(0.5f, in.data()); a.e.noteOff(60); auto y = a.run(0.5f, in.data() + SR / 2);
      snprintf(buf, sizeof buf, "aux %.3f while gated, %.4f after release", rms(x, SR / 5, SR / 2), rms(y, SR / 3, SR / 2)); check(rms(x, SR / 5, SR / 2) > 0.03f && rms(y, SR / 3, SR / 2) < 0.01f, "Blend source: aux through the gate", buf); }

    // ---- modulation: XLFO + matrix (every source reaches a destination)
    { Rig a; a.set(matParam(1, 2), 0.3f); a.set(pXlfoRate, 1.0f); a.e.noteOn(60, 100); auto x = a.run(1.0f);
      float sp = spread(x, SR / 20, [&](size_t p, size_t q) { return zcRate(x, p, q); }); snprintf(buf, sizeof buf, "pitch swing %.0f Hz", sp); check(sp > 30, "XLFO assigned to pitch", buf); }
    { bool ok = true; std::string d;
      for (uint32_t src = 0; src < kMatSrc; ++src) {
        Rig a; a.set(matParam(src, 3), 1.0f); a.set(pCycSpeed, 0.5f); a.set(pChaosRate, 0.8f); a.e.controlChange(1, 127); a.e.controlChange(2, 127); a.e.pressure(127); a.e.noteOn(48, 110); auto x = a.run(1.0f);
        Rig b; b.e.noteOn(48, 110); auto y = b.run(1.0f);
        const float dx = bright(x, SR / 4, SR), dy = bright(y, SR / 4, SR); const bool moved = std::fabs(dx - dy) > 0.02f; ok &= moved;
        char t[32]; snprintf(t, sizeof t, "%s%s ", kMatSrcNames[src], moved ? "" : "(X)"); d += t; }
      check(ok, "Matrix: all 9 sources reach timbre", d.c_str()); }

    // ---- FX
    { bool ok = true; std::string d; for (int f = 0; f < kFxCount; ++f) { Rig a; a.set(pFxType, (float)f); a.set(pFxMix, 0.7f); a.set(pFxSize, 0.6f); a.e.noteOn(60, 100); a.run(0.3f); a.e.noteOff(60);
        const int n = SR; std::vector<float> L(n), R(n); for (int t = 0; t < n; t += 64) a.e.render(nullptr, nullptr, &L[t], &R[t], 64);
        bool fin = true; double dl = 0; for (int i = 0; i < n; ++i) { fin &= std::isfinite(L[i]) && std::isfinite(R[i]); dl += std::fabs(L[i] - R[i]); }
        const bool tail = rms(L, 0, SR / 3) > 0.002f || f == 9 || f == 11 || f == 12; // reverbs/delays leave a tail
        ok &= fin; if (!tail) ok = false; char t[24]; snprintf(t, sizeof t, "%d%s ", f + 1, fin && tail ? "" : "(X)"); d += t; }
      check(ok, "All 16 FX run clean", d.c_str()); }

    // ---- voice modes
    auto peakAt = [&](const std::vector<float>& x, size_t a, size_t b, float hz) { // Goertzel magnitude at hz
        const float w = 2 * 3.14159265f * hz / SR; float s1 = 0, s2 = 0; for (size_t i = a; i < b; ++i) { float s0 = x[i] + 2 * std::cos(w) * s1 - s2; s2 = s1; s1 = s0; }
        return std::sqrt(s1 * s1 + s2 * s2 - 2 * std::cos(w) * s1 * s2) / (b - a); };
    { Rig a; a.set(pVoiceMode, kVmPoly); a.e.noteOn(60, 100); a.e.noteOn(64, 100); a.e.noteOn(67, 100); auto x = a.run(0.6f);
      const float c = peakAt(x, SR / 4, (size_t)(0.6f * SR), 261.6f), e = peakAt(x, SR / 4, (size_t)(0.6f * SR), 329.6f), g = peakAt(x, SR / 4, (size_t)(0.6f * SR), 392.0f), off = peakAt(x, SR / 4, (size_t)(0.6f * SR), 300.0f);
      snprintf(buf, sizeof buf, "C %.3f  E %.3f  G %.3f  (between notes %.3f)", c, e, g, off); check(c > off * 5 && e > off * 5 && g > off * 5, "Poly plays a chord", buf); }
    { Rig a; a.set(pVoiceMode, kVmMono); a.e.noteOn(60, 100); a.e.noteOn(64, 100); a.e.noteOn(67, 100); auto x = a.run(0.6f);
      const float c = peakAt(x, SR / 4, (size_t)(0.6f * SR), 261.6f), g = peakAt(x, SR / 4, (size_t)(0.6f * SR), 392.0f);
      snprintf(buf, sizeof buf, "only the last note: G %.3f, C %.3f", g, c); check(g > c * 10, "Mono plays one note (last)", buf); }
    { Rig a; a.set(pVoiceMode, kVmPoly); for (int k = 0; k < 10; ++k) a.e.noteOn(48 + k * 2, 100); auto x = a.run(0.3f); int busy = 0; for (auto& v : a.e.voices) busy += v.busy();
      bool fin = true; for (float f : x) fin &= std::isfinite(f); snprintf(buf, sizeof buf, "10 keys -> %d voices sounding, newest kept", busy);
      check(busy == 8 && fin && a.e.voices[a.e.lead].note == 66, "Poly steals the oldest after 8 voices", buf); }
    { Rig a; a.set(pVoiceMode, kVmPoly); a.e.noteOn(60, 100); a.e.noteOn(64, 100); a.run(0.3f); a.e.noteOff(60); auto x = a.run(1.2f);
      const float c = peakAt(x, (size_t)(0.9f * SR), (size_t)(1.2f * SR), 261.6f), e = peakAt(x, (size_t)(0.9f * SR), (size_t)(1.2f * SR), 329.6f);
      snprintf(buf, sizeof buf, "released C %.4f, held E %.3f", c, e); check(e > c * 20, "Poly releases only the lifted key", buf); }
    { Rig a; a.set(pVoiceMode, kVmLegato); a.set(pGateShape, 0.3f); a.e.noteOn(60, 100); a.run(0.6f); int trig0 = (int)a.e.env.stage; a.e.noteOn(64, 100); int trig1 = (int)a.e.env.stage;
      Rig b; b.set(pVoiceMode, kVmMono); b.set(pGateShape, 0.3f); b.e.noteOn(60, 100); b.run(0.6f); b.e.noteOn(64, 100); int trigM = (int)b.e.env.stage;
      snprintf(buf, sizeof buf, "env stage after 2nd key: legato %d (no attack), mono %d (attack)", trig1, trigM); check(trig1 != (int)cx::Envelope::Attack && trigM == (int)cx::Envelope::Attack, "Legato does not retrigger", buf); (void)trig0; }
    { Rig a; a.set(pVoiceMode, kVmUnison); a.e.noteOn(57, 100); auto x = a.run(2.0f); Rig b; b.e.noteOn(57, 100); auto y = b.run(2.0f);
      auto sw = [&](const std::vector<float>& z) { return spread(z, SR / 20, [&](size_t p, size_t q) { return rms(z, p, q); }); };
      snprintf(buf, sizeof buf, "beating (level swing) unison %.3f vs mono %.3f", sw(x), sw(y)); check(sw(x) > sw(y) * 3 + 0.01f, "Unison stacks detuned voices", buf); }
    { Rig a; a.set(pVoiceMode, kVmPoly); a.set(pModDepth, 0.4f); a.set(pCTimbre, 0.4f); for (int k = 0; k < 8; ++k) a.e.noteOn(48 + k * 3, 100);
      std::vector<float> L(SR * 10), R(SR * 10); auto t0 = clock(); for (int t = 0; t < SR * 10; t += 256) a.e.render(nullptr, nullptr, &L[t], &R[t], 256);
      const double cpu = double(clock() - t0) / CLOCKS_PER_SEC / 10.0 * 100.0; snprintf(buf, sizeof buf, "8 voices: %.1f%% of one core", cpu); check(cpu < 40, "Poly CPU load", buf); }

    // ---- presets
    { int quiet = 0; for (uint32_t i = 0; i < kPresetCount; ++i) { Rig a; applyPreset(i, [&](uint32_t k, float v) { a.e.p[k] = v; a.e.sm[k] = v; }); a.e.noteOn(55, 100); a.e.pressure(100); auto x = a.run(1.5f);
        if (rms(x) < 0.004f) { ++quiet; printf("      quiet preset: %s\n", kPresets[i].name); } }
      snprintf(buf, sizeof buf, "%u presets, %d unexpectedly quiet", kPresetCount, quiet); check(quiet == 0, "Every factory preset sounds", buf); }
    check(std::string(kPresets[0].name) == "Init", "Init is preset 1", kPresets[0].name);
    { // scramble every setting (including retired hidden ones a host may refuse to change), then load Init: must sound exactly like a fresh Init
      Rig fresh; fresh.e.noteOn(57, 100); auto ref = fresh.run(1.0f);
      Rig r; uint32_t seed = 12345; auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };
      for (uint32_t i = 0; i < kParamCount; ++i) if (!P(i).output) r.set(i, P(i).min + rnd() * (P(i).max - P(i).min));
      r.run(0.5f);
      applyPreset(0, [&](uint32_t i, float v) { if (i == pXlfoDest || i == pXlfoAmt || i == pCycUncert || i == pCycDepth || i == pCycSuspend) return; r.e.p[i] = v; }); // host refuses the hidden ones
      r.e.allOff(); r.run(3.0f); r.e.reset(); r.e.cyc = cx::Cycler(); r.e.xlfoPhase = 0; r.e.noteOn(57, 100); auto got = r.run(1.0f);
      const size_t a0 = SR / 2, a1 = got.size();
      const float lv = rms(got, a0, a1) / rms(ref, a0, a1), pz = zcRate(got, a0, a1) / zcRate(ref, a0, a1), br = hf(got, a0, a1) / hf(ref, a0, a1);
      const float mv = spread(got, SR / 20, [&](size_t p, size_t q) { return rms(got, p, q); });
      snprintf(buf, sizeof buf, "level x%.3f pitch x%.3f brightness x%.3f movement %.4f", lv, pz, br, mv);
      check(std::fabs(lv - 1) < 0.02f && std::fabs(pz - 1) < 0.01f && std::fabs(br - 1) < 0.03f && mv < 0.01f, "Init fully resets after any settings", buf); }
    { bool same = true; applyPreset(0, [&](uint32_t i, float v) { if (v != initValue(i)) same = false; }); check(same, "Init = the plugin's start-up state", same ? "identical" : "differs"); }

    printf("\n%d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
