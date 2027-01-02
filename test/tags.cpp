// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The tags of the factory presets. Plays them all and checks that plugin/presets/TagTable.h is up to date; with "gen"
// it prints that file. The kind of each sound is given here; the rest is read and measured by presets/Tags.h.
#include "../plugin/presets/Tags.h"
#include "../plugin/presets/TagTable.h"
#include <cstdio>
#include <cstring>
#include <thread>
using namespace tags;
static uint64_t kinds(const char* letters)
{
    static const char all[] = "blkcapdorgtx"; // in the order of the tags: bass lead keys pluck arp pad drums ...
    static_assert(sizeof(all) - 1 == kFx + 1, "a letter for every kind");
    uint64_t t = 0;
    for (; *letters; ++letters) t |= bit((int)(std::strchr(all, *letters) - all));
    return t;
}
// the folders that are a kind already
static const char* folderKind(const char* folder)
{
    static const char* const f[][2] = {{"Init", "l"},   {"Bass", "b"},        {"Lead", "l"},    {"Pluck", "c"},
                                       {"Arp", "a"},    {"Pad & Drone", "p"}, {"Drums", "d"},   {"Perc", "o"},
                                       {"Rhythm", "r"}, {"Generative", "g"},  {"Texture", "t"}, {"FX", "x"},
                                       {"Acid", "ba"}};
    for (const auto& k : f)
        if (std::strcmp(k[0], folder) == 0) return k[1];
    return "";
}
// the packs in their order, and a few that are more than their folder says
struct Kind {
    const char *name, *kinds;
};
static const Kind kKinds[] = {
    {"Organ Pipes", "kp"},
    {"Harpsi Fold", "kc"},
    {"Tape Piano", "kc"},
    {"Music Box", "kc"},
    {"Glass Pluck", "kc"},
    {"String Machine", "pk"},
    {"Fuzz Chords", "ck"},
    {"Rolling Bass", "rb"},
    {"Minor Acid", "rb"},
    {"Phrygian Acid", "rb"},
    {"Pulse Bass", "rb"},
    {"Dotted Bass", "rb"},
    {"Octave Bass", "rb"},
    {"Tresillo Pluck", "rc"},
    {"Kalimba Loop", "rc"},
    {"Marimba Seven", "rc"},
    {"Two Step Kit", "rd"},
    {"Broken Kit", "rd"},
    {"Half Time Kit", "rd"},
    {"Four Floor Kit", "rd"},
    {"Electro Kit", "rd"},
    {"Triplet Trap Kit", "rd"},
    {"Crushed Kit", "rd"},
    {"Kick Roller", "rd"},
    {"Shuffle Hats", "rd"},
    {"Hat Engine", "rd"},
    {"Bongo Circle", "ro"},
    {"Just Arpeggio", "ga"},
    {"Fifth Climber", "ga"},
    {"Fuzz Kick", "od"},
    {"Bit Hat", "od"},
    {"Noise Clap", "od"},
    {"Rubber Acid", "ab"},
    {"Basement", "ab"},
    {"Rubber Bass", "b"},
    // West Coast
    {"LPG Bongos", "o"},
    {"Wood Block", "o"},
    {"Vactrol Pluck", "c"},
    {"Bent Metal Bell", "co"},
    {"Low Gong", "o"},
    {"Water Drops", "gt"},
    {"Folded Kalimba", "c"},
    {"West Pluck Bass", "bc"},
    {"Timbre Bass", "b"},
    {"Slow Fold Lead", "l"},
    {"West Coast Flute", "l"},
    {"FM Brass Swell", "l"},
    {"Krell Drift", "g"},
    {"Random Voltages", "g"},
    {"Fifths Machine", "ga"},
    {"Pulser Bursts", "gr"},
    {"Electric Birds", "tx"},
    {"Cricket Field", "tg"},
    {"Ocean Noise", "t"},
    {"Complex Drone", "p"},
    {"Two Oscillators", "p"},
    {"Harmonic Sweep", "p"},
    {"Ring Voice", "l"},
    {"Overgrown Garden", "g"},
    // Wet: effects on
    {"Rain on Chrome", "p"},
    {"Wide Awake City", "p"},
    {"Cathedral Fog", "p"},
    {"Frozen Harbour", "p"},
    {"Dust Choir", "pt"},
    {"Slow Comet", "p"},
    {"Melting Organ", "kp"},
    {"Vintage Stage", "k"},
    {"Under the Ice", "pt"},
    {"Engine Prayer", "pt"},
    {"Black Water", "pt"},
    {"Rolling Mist", "c"},
    {"Glass Rain", "c"},
    {"Rooftop Echo", "c"},
    {"Kalimba in a Well", "c"},
    {"Rusted Gate", "b"},
    {"Tunnel Lights", "a"},
    {"Concrete Floor", "dr"},
    {"Wet Basement", "dr"},
    {"Chopped Machine", "dr"},
    {"Rubber Space", "ba"},
    {"Chewed Cassette", "b"},
    {"Dub Siren", "lx"},
    {"Satellite Garden", "gt"},
    {"Backwards Garden", "gt"},
    {"Robot in the Rain", "xt"},
    {"Broken Orbit", "a"},
};

int main(int argc, char** argv)
{
    int bad = 0;
    std::vector<uint64_t> t(kPresetCount);
    for (const Kind& k : kKinds) {
        bool found = false;
        for (uint32_t i = 0; i < kPresetCount; ++i) found |= std::strcmp(kPresets[i].name, k.name) == 0;
        if (!found) std::fprintf(stderr, "no preset called %s\n", k.name), ++bad;
    }
    for (uint32_t i = 0; i < kPresetCount; ++i) {
        const char* what = folderKind(kPresets[i].category);
        for (const Kind& k : kKinds)
            if (std::strcmp(kPresets[i].name, k.name) == 0) what = k.kinds;
        t[i] = kinds(what);
        if (!t[i]) std::fprintf(stderr, "%s has no kind\n", kPresets[i].name), ++bad;
    }
    const auto listen = [&](uint32_t from) {
        for (uint32_t i = from; i < kPresetCount; i += 2) {
            std::vector<float> v(kParamCount);
            for (uint32_t k = 0; k < kParamCount; ++k) v[k] = P(k).def;
            applyPreset(i, [&](uint32_t k, float x) { v[k] = x; });
            runSteps(v.data());
            playedByKeys(v.data());
            t[i] |= tagsOf(v.data());
        }
    };
    std::thread other(listen, 1);
    listen(0);
    other.join();
    if (argc > 1) {
        std::printf("// SPDX-License-Identifier: MPL-2.0\n// Copyright (C) 2026 Sonomika\n// The tags of the factory "
                    "presets, in "
                    "their order: a bit for each tag of Tags.h. Made by test/tags.cpp gen.\n#pragma once\n#include "
                    "<cstdint>\n\n// clang-format off\nstatic const uint64_t kPresetTags[] = {");
        for (uint32_t i = 0; i < kPresetCount; ++i)
            std::printf("%s0x%llx,", i % 6 ? " " : "\n    ", (unsigned long long)t[i]);
        std::printf("};\n// clang-format on\n");
        return bad;
    }
    const size_t have = sizeof(kPresetTags) / sizeof(kPresetTags[0]);
    for (uint32_t i = 0; i < kPresetCount; ++i) {
        // what is played may differ by a hair between machines, so what is measured only has to agree nearly everywhere
        const uint64_t was = i < have ? kPresetTags[i] : 0, sure = ~groupMask(2);
        if ((was & sure) != (t[i] & sure)) std::printf("FAIL  %s: its tags are old\n", kPresets[i].name), ++bad;
    }
    for (int k = 0; k < kCount; ++k) {
        int n = 0;
        for (uint64_t x : t) n += x >> k & 1;
        std::printf("%s %d, ", kNames[k], n);
        if (!n) ++bad;
    }
    std::puts(bad ? "\nFAIL: run test/tags.cpp with gen" : "\nPASS all");
    return bad;
}
