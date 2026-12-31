// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
#include "DistrhoPlugin.hpp"
#include "extra/ScopedDenormalDisable.hpp"
#include "Dsp.h"
#include "presets/Files.h"
#include "params/Names.h"
#include "presets/LinkFile.h"

bool complexSongDefault(uint32_t i, float& value)
{
    value = P(i).def;
    return i == pGateAttack || i == pFilterBase || i == pEnvDown || i == pModPitchStep;
}

START_NAMESPACE_DISTRHO

static ParameterEnumerationValue* makeEnum(const char* const* names, int n)
{
    auto* v = new ParameterEnumerationValue[n];
    for (int i = 0; i < n; ++i) {
        v[i].value = (float)i;
        v[i].label = names[i];
    }
    return v;
}

class ComplexPlugin : public Plugin {
public:
    ComplexPlugin() : Plugin(kParamCount, 0, 4)
    {
        engine.setSampleRate((float)getSampleRate());
        readLinks(engine.links); // the hardware knobs are the same in every song
    }

protected:
    const char* getLabel() const override { return DISTRHO_PLUGIN_NAME; }
    const char* getDescription() const override
    {
        return "Complex-oscillator west coast mono synth: cycler, low pass gate, wavefolder.";
    }
    const char* getMaker() const override { return "Sonomika"; }
    const char* getHomePage() const override { return "https://sonomika.app"; }
    const char* getLicense() const override { return "MPL-2.0"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }

    void initParameter(uint32_t index, Parameter& p) override
    {
        const ParamInfo& info = P(index);
        p.name = plainName(index).c_str();
        p.symbol = info.symbol;
        p.ranges.min = info.min;
        p.ranges.max = info.max;
        p.ranges.def = initValue(index);
        p.hints = info.output ? kParameterIsOutput : kParameterIsAutomatable;
        if (index == pCycUncert || index == pCycDepth || index == pCycSuspend || index == pXlfoAmt ||
            index == pXlfoDest || index == pGatePress || index == pCycWidth || isRetiredVoiceParam(index))
            p.hints = 0x0; // retired, kept for old sessions
        if (info.kind == kBool) p.hints |= kParameterIsBoolean | kParameterIsInteger;
        if (info.kind == kEnum) {
            p.hints |= kParameterIsInteger;
            const char* const* names = nullptr;
            int n = 0;
            switch (index) {
            case pXlfoDest:
                names = kXlfoDestNames;
                n = 8;
                break;
            case pModWave:
                names = kModWaveNames;
                n = 3;
                break;
            case pModRange:
                names = kModRangeNames;
                n = 3;
                break;
            case pCShapeTgt:
                names = kShapeTgtNames;
                n = 3;
                break;
            case pBlendSrc:
                names = kBlendSrcNames;
                n = 3;
                break;
            case pChaosType:
                names = kChaosNames;
                n = 3;
                break;
            case pSubOct:
                names = kSubOctNames;
                n = 3;
                break;
            case pVDriveType:
                names = kVDriveNames;
                n = kVDriveCount;
                break;
            case pXShape:
                names = kXShapeNames;
                n = 2;
                break;
            case pStAdv:
                names = kStAdvNames;
                n = 2;
                break;
            case pModPitchStep:
            case pPitchStep:
                names = kStepNames;
                n = kStepCount;
                break;
            case pScale:
                names = kScaleNames;
                n = kScaleCount;
                break;
            case pScaleRoot:
                names = kNoteNames;
                n = 12;
                break;
            case pTuning:
                names = kTuningNames;
                n = 4;
                break;
            case pVoiceMode:
                names = kVoiceModeNames;
                n = 4;
                break;
            case pLpgMode:
                names = kLpgNames;
                n = 3;
                break;
            case pFxType:
            case pFx2Type:
                names = kFxNames;
                n = kFxCount;
                break;
            }
            if (names) {
                p.enumValues.count = n;
                p.enumValues.restrictedMode = true;
                p.enumValues.values = makeEnum(names, n);
            }
        }
    }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override
    {
        if (input) {
            port.hints = kAudioPortIsSidechain;
            port.name = index == 0 ? "Aux In L" : "Aux In R";
            port.symbol = index == 0 ? "aux_l" : "aux_r";
            port.groupId = kPortGroupStereo;
            return;
        }
        Plugin::initAudioPort(input, index, port);
    }

    // "patch" state: the panel sends every value of a preset in one message, straight to the engine, so a preset
    // always loads completely even if the host drops or merges some of the separate parameter changes.
    // getState returns nothing, so a saved session never replays an old patch over the saved parameters.
    // "morph" state: preset B as "name|values"; this one is saved with the session.
    void initState(uint32_t index, State& state) override
    {
        state.defaultValue = "";
        if (index == 0) {
            state.key = "patch";
            state.hints = kStateIsOnlyForDSP;
        } else if (index == 3) {
            state.key = "sound"; // which preset the panel was showing
            state.hints = 0x0;
        } else if (index == 1) {
            state.key = "morph";
            state.hints = 0x0;
        } else {
            state.key = "locks";
            state.hints = 0x0;
        } // controls that keep their value when the preset changes (used by the panel)
    }
    void setState(const char* key, const char* value) override
    {
        if (std::strcmp(key, "locks") == 0) {
            lockText = value ? value : "";
            return;
        }
        if (std::strcmp(key, "sound") == 0) {
            soundText = value ? value : "";
            return;
        }
        if (std::strcmp(key, "morph") == 0) {
            morphText = value ? value : "";
            engine.hasTarget = false;
            if (const char* bar = std::strchr(morphText.buffer(), '|')) {
                for (uint32_t i = 0; i < kParamCount; ++i) engine.target[i] = P(i).def;
                parsePatchText(bar + 1, [this](uint32_t i, float v) { engine.target[i] = v; });
                engine.hasTarget = true;
            }
            return;
        }
        if (std::strcmp(key, "patch") != 0 || !value || !*value) return;
        parsePatchText(value, [this](uint32_t i, float v) { engine.base[i] = v; });
    }
    String morphText, lockText, soundText;
    String getState(const char* key) const override
    {
        return std::strcmp(key, "morph") == 0   ? morphText
               : std::strcmp(key, "locks") == 0 ? lockText
               : std::strcmp(key, "sound") == 0 ? soundText
                                                : String();
    }

    float getParameterValue(uint32_t index) const override
    {
        switch (index) {
        case pOutCyc: return engine.mCyc;
        case pOutEnv: return engine.mEnv;
        case pOutXlfo: return engine.mXlfo;
        case pOutLpg: return engine.mLpg;
        }
        return engine.base[index];
    }

public:
    const cx::Engine* engineRef() const { return &engine; }
    const char* sound() const { return soundText.buffer(); }

protected:
    void setParameterValue(uint32_t index, float value) override
    {
        if (P(index).output || cx::Engine::isBroken(value)) return;
        engine.base[index] = value;
    }

    void activate() override
    {
        engine.setSampleRate((float)getSampleRate());
        engine.reset();
    }
    void sampleRateChanged(double sr) override { engine.setSampleRate((float)sr); }

    void run(const float** inputs, float** outputs, uint32_t frames, const MidiEvent* ev, uint32_t evCount) override
    {
        const ScopedDenormalDisable
            quickFades; // numbers too small to hear count as zero, or fading tails would load the processor
        {               // host tempo and song position for tempo sync (beats = quarter notes)
            const TimePosition& t = getTimePosition();
            double bpm = 120.0, beat = 0.0;
            if (t.bbt.valid) {
                bpm = t.bbt.beatsPerMinute; // VST3 hosts give quarter notes per minute
                const double tpb = t.bbt.ticksPerBeat > 0 ? t.bbt.ticksPerBeat : 1920.0;
                const double q = t.bbt.beatType > 0 ? 4.0 / t.bbt.beatType : 1.0; // a beat in quarters
                beat = ((t.bbt.bar - 1) * (double)t.bbt.beatsPerBar + (t.bbt.beat - 1) + t.bbt.tick / tpb) * q;
            } else if (t.playing)
                beat = t.frame / getSampleRate() * bpm / 60.0;
            engine.setTransport(t.playing, bpm, beat);
        }
        engine.applyMorph();
        uint32_t pos = 0, e = 0;
        while (pos < frames) {
            while (e < evCount && ev[e].frame <= pos) handle(ev[e++]);
            uint32_t next = frames;
            if (e < evCount) next = std::min<uint32_t>(frames, std::max<uint32_t>(ev[e].frame, pos + 1));
            next = std::min(next, pos + 64);
            engine.render(inputs[0] + pos, inputs[1] + pos, outputs[0] + pos, outputs[1] + pos, next - pos);
            pos = next;
        }
        while (e < evCount) handle(ev[e++]);
    }

private:
    void handle(const MidiEvent& m)
    {
        if (m.size > 3) return;
        const uint8_t st = m.data[0] & 0xF0, ch = m.data[0] & 0x0F, d1 = m.data[1], d2 = m.data[2];
        switch (st) {
        case 0x90:
            if (d2)
                engine.noteOn(d1, d2, ch);
            else
                engine.noteOff(d1, ch);
            break;
        case 0x80: engine.noteOff(d1, ch); break;
        case 0xB0: engine.channelCC(ch, d1, d2); break;
        case 0xE0: engine.channelBend(ch, d1 | (d2 << 7)); break;
        case 0xD0: engine.channelPressure(ch, d1); break;
        case 0xA0: engine.polyPressure(d1, d2); break; // poly aftertouch: just that note
        }
    }

    cx::Engine engine;
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComplexPlugin)
};

Plugin* createPlugin()
{
    return new ComplexPlugin();
}
// the panel reads the engine directly (one object): values for the sync check, scope samples for the display
const char* complexSound(void* plugin)
{
    return plugin ? static_cast<ComplexPlugin*>(plugin)->sound() : "";
}
const cx::Engine* complexEngine(void* plugin)
{
    return plugin ? static_cast<ComplexPlugin*>(plugin)->engineRef() : nullptr;
}

END_NAMESPACE_DISTRHO
