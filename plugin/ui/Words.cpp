// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The words of the panel. Text in lists and tips goes through say(), which swaps the names the engine uses for the
// panel's own. Preset names are left alone.
#include "Panel.h"
#include <cctype>
#include <cstring>

#define OSC_1 "osc 1"
#define OSC_2 "osc 2"
#define LOOPER "cycle"
#define LOOP "cycle"
#define SKEW "tilt"
#define DEPTH "depth"
#define CHANCE "\xC2\xB1"

START_NAMESPACE_DISTRHO

namespace {
struct Swap {
    const char *from, *to; // lower case; the case of the original is kept
};
// longer ones first, so "cycler width" is found before "cycler"
const Swap kSwaps[] = {
    {"cycler plays it", "start on cycle"},
    {"speed, cycle, width or height", "speed, shape, " SKEW " or " DEPTH},
    {"above sus, notes hold while the key is down", "the shapes marked holds last while the key is down"},
    {" a blue ring (light off) means the mod matrix sends the cycler here.", ""},
    {"uncertainty: cycle", CHANCE " shape"},
    {"uncertainty: width", CHANCE " " SKEW},
    {"uncertainty: height", CHANCE " " DEPTH},
    {"every cycler cycle", "every " LOOP},
    {"cycler's width", LOOPER "'s " SKEW},
    {"cycler's height", LOOPER "'s " DEPTH},
    {"cycle > modulation", LOOP " > amount"},
    {"cycle > timbre", LOOP " > fold"},
    {"a blue ring", "a ring"},
    {"the blue dot", "the dot"},
    {"mod depth", "mod amount"},
    {"recalled", "reloaded"},
    {"recall", "reload"},
    {"store", "save"},
    {"modulation oscillator", OSC_2},
    {"complex oscillator", OSC_1},
    {"uncertainty height", CHANCE " " DEPTH},
    {"uncertainty width", CHANCE " " SKEW},
    {"uncertainty cycle", CHANCE " shape"},
    {"control level", "envelope peak"},
    {"envelope width", "envelope length"},
    {"modulation osc", OSC_2},
    {"cycler height", LOOPER " " DEPTH},
    {"cycler width", LOOPER " " SKEW},
    {"level offset", "floor"},
    {"gate control", "envelope"},
    {"black buttons", "buttons"},
    {"black button", "button"},
    {"audio blend", "balance"},
    {"complex osc", OSC_1},
    {"mode select", "gate type"},
    {"m.osc freq", OSC_2 " freq"},
    {"m.osc mod", OSC_2 " amount"},
    {"cyc height", LOOP " " DEPTH},
    {"gate shape", "env shape"},
    {"cyc width", LOOP " " SKEW},
    {"env width", "env length"},
    {"fm (hold)", "fm"},
    {"key trig", "per note"},
    {"complex pitch", "main pitch"},
    {"complex waveshape", "main waveshape"},
    {"complex shape", "main shape"},
    {"suspend", "pause"},
    {"cyclers", LOOPER "s"},
    {"cycler", LOOPER},
    {"timbre", "fold"},
    {"cycles", LOOP "s"},
    {"cycle", LOOP},
    {"c.osc", "main"},
    {"m.osc", "mod"},
    {"xlfo", "lfo"},
    {"cmbo", "both"},
    {"combo", "both"},
    {"a.m.", "am"},
    {"f.m.", "fm"},
    {"cyc", LOOP},
    {"src", "other"},
};
bool letter(char c)
{
    return std::isalnum((unsigned char)c) != 0;
}

bool isUpper(char c)
{
    return std::isupper((unsigned char)c) != 0;
}
} // namespace

const char* ComplexUI::say(const char* s) const
{
    if (verbatim || !s) return s;
    const auto known = said.find(s);
    if (known != said.end()) return known->second.c_str();
    if (said.size() > 4000) said.clear(); // numbers and names add up over a long session

    // these mean something else inside a sentence, so only when they stand alone
    // the preset page says what the panel says
    static const char* const alone[][2] = {{"gate", "filter"},
                                           {"voice drive", "drive"},
                                           {"movement", "modulation"},
                                           {"fx", "effects"},
                                           {"lpg", "filter"},
                                           {"vca", "volume"},
                                           {"complex + mod osc", "osc 1 + osc 2"},
                                           {"complex + noise", "osc 1 + noise"}};
    for (const auto& w : alone)
        if (!std::strcmp(s, w[0])) return w[1];
    if (!std::strcmp(s, "blend")) return "balance";
    if (!std::strcmp(s, "Modulation")) return "Amount";

    const std::string in = s;
    std::string out;
    for (size_t i = 0; i < in.size();) {
        const Swap* hit = nullptr;
        size_t len = 0;
        if (i == 0 || !letter(in[i - 1]))
            for (const Swap& w : kSwaps) {
                len = std::strlen(w.from);
                if (i + len > in.size() || (i + len < in.size() && letter(in[i + len]) && letter(w.from[len - 1])))
                    continue;
                bool same = true;
                for (size_t k = 0; k < len && same; ++k) same = std::tolower((unsigned char)in[i + k]) == w.from[k];
                if (same) {
                    hit = &w;
                    break;
                }
            }
        if (!hit) {
            out += in[i++];
            continue;
        }
        const std::string was = in.substr(i, len);
        const bool caps = isUpper(was[0]) && isUpper(was[1]);
        const size_t gap = was.find(' ');
        const bool title = isUpper(was[0]) && (gap == std::string::npos || isUpper(was[gap + 1]));
        bool start = true;
        for (const char* t = hit->to; *t; ++t) {
            const bool up = caps || (start && (title || (t == hit->to && isUpper(was[0]))));
            out += up ? (char)std::toupper((unsigned char)*t) : *t;
            start = *t == ' ';
        }
        i += len;
    }
    return said.emplace(in, out).first->second.c_str();
}

END_NAMESPACE_DISTRHO
