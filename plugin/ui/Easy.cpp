// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The panel. The oscillators, the filter and playing are on top; the envelopes, what moves the sound and the effects
// below. A source is a word with a drag icon: drag it onto a dial, or make the connection in the matrix. What is behind
// the panel (presets, morph, locks, the browser, the values) is in the other files. All places here are on a page of
// 1920 x 1210.
#include "Panel.h"
#include "../params/Names.h"
#include "../presets/LinkFile.h"
#include "FontMono.h"
#include "Icons.h"
#include "Texture.h"
#include <array>
#include "Wordmark.h"

START_NAMESPACE_DISTRHO

namespace {
constexpr float kS = 1.92f; // page units in one unit of the shared panel
constexpr float px(float x)
{
    return x / kS;
}

constexpr float py(float y)
{
    return y / kS - kTopPad;
}

// Every dial stands on one of these lines: kD and kB in the upper row, kC and kE in the lower; the two rows are equally
// high. Up and down they share columns too: 110, 245, 380 | 890, 1038, 1173 | 1545, 1680, 1815
constexpr float kC = 884, kE = 1066, kFoot = 1176; // and the switches at the foot
constexpr float kR = 250, kD = 398, kB = 612, kM = 725,
                kZ = 1200; // the upper row and its dials and sliders, the lower row
constexpr float kT = kR + 34, kP = kM + 62, kHead = kM + 34;
constexpr float kT2 = 524;   // the titles of the second half of the upper row; the pictures of the envelope
constexpr float kCol = 1320; // the switches beside the dials of envelope, lfo and steps
constexpr float kBarX0 = 492, kBarStep = 117; // the steps, one to a column:
constexpr float kStepMid = 55;                // its slider
// the one screen, and the picture in it
constexpr float kLcd[4] = {480, 80, 642, 152}, kPicX = 494, kPicY = 108, kPicW = 596,
                kPicH = 120; // its top line is for words
// the bar along the top, between its lines at 4 and 62: name, presets, save to redo, three dials, the Sonomika logo
constexpr float kTopH = 64, kTopMid = 33, kSetX = 480, kSetW = 563, kTopIcons = 1066, kTopStep = 54;

// every control belongs to one of these; which are showing depends on the options that are open and the source chosen
enum Page {
    kTop = 100,
    kMorphSounds,
    kMorphOpt,
    kOsc1,
    kOsc1Opt,
    kOsc2,
    kOsc2Opt,
    kPlayMain,
    kPlayOpt,
    kEnv,
    kEnvSw,
    kEnvOpt,
    kEnv2,
    kEnv3,
    kSub,
    kSubOpt,
    kBlend,
    kBlendOpt,
    kLoop,
    kLfo,
    kLoopMain,
    kSteps,
    kStepsOne, // the sliders: one row, or the levels under it
    kStepsTwo,
    kStepsSw,
    kStepsLevel,
    kStepsOpt,
    kChaos,
    kRandom,
    kFilterMain,
    kFilterOpt,
    kDriveMain,
    kDriveOpt,
    kFx, // from here on they belong to the effects
    kFxA,
    kFxB,
    kFxOpt
};
enum Section {
    kSecOsc1,
    kSecOsc2,
    kSecMorph,
    kSecPlay,
    kSecSub,
    kSecEnv,
    kSecLoop,
    kSecMod,
    kSecFx,
    kSecFilter,
    kSecBlend,
    kSecDrive,
    kSections
};
enum Button {
    kPrevious = 100,
    kFollowing,
    kList,
    kSave,
    kReset,
    kUndo,
    kCog,
    kRedo,
    kOption = 120,
    kMatrixWord = 140,
    kPickA,
    kPickB,
    kFxTabA,
    kFxTabB,
    kEnvShape = 160,
    kLoopShape = 170,
    kLoopOn = 180,
    kPressOn,
    kRowsOn,
    kCopyA = 190,
    kPasteA,
    kCopyB,
    kPasteB
};
struct Icon {
    const float* at;
    int n;
};
#define ICON(name)                                                                                                     \
    Icon                                                                                                               \
    {                                                                                                                  \
        icons::name, (int)(sizeof(icons::name) / sizeof(float))                                                        \
    }
struct Word {
    float x, w;
    const char* name;
    int src;
};
// the sources, as numbered in the matrix
// (the first five have places of their own: their titles are the words)
const Word kWords[] = {{1006, 60, "ENV 1", 2},         {1122, 60, "ENV 2", kSrcEnv2}, {1238, 60, "ENV 3", kSrcEnv3},
                       {1006, 38, "LFO", 1},           {1092, 70, "CHAOS", 3},        {1202, 88, "RANDOM", 4},
                       {36, 62, "CYCLE", 0},           {492, 60, "STEPS", 10},        {896, 80, "velocity", 5},
                       {1019, 30, "key", 9},           {1092, 80, "pressure", 6},     {1215, 50, "wheel", 7},
                       {616, 76, "LEVELS", kSrcLevels}};
constexpr int kAbove = 6; // the first six stand in the upper rows, which the matrix leaves alone
constexpr bool isEnv(int s)
{
    return s == 2 || s == (int)kSrcEnv2 || s == (int)kSrcEnv3;
}

float lineOf(const Word& w, bool list) // where a word stands; list: in the row of the matrix
{
    return list ? kHead : isEnv(w.src) ? kT : w.src == 1 || w.src == 3 || w.src == 4 ? kT2 : kHead;
}

// while the matrix covers the places of the others, they stand in one row
const Word kMatrixWords[] = {
    {130, 42, "cycle", 0},    {232, 40, "steps", 10}, {334, 63, "velocity", 5},       {466, 29, "key", 9},
    {558, 68, "pressure", 6}, {690, 40, "wheel", 7},  {792, 44, "levels", kSrcLevels}};
const char* const kSrcWords[kMatRows] = {"cycle", "lfo",          "env 1", "chaos", "random", "velocity", "pressure",
                                         "wheel", "controller 2", "key",   "steps", "env 2",  "env 3",    "levels"};
// a row of shapes to pick from, in a bar like the ones of the menus: from one edge to the other, on the line y
constexpr float kShapeW = 30, kShapeH = 16, kShapeBar = 34, kShapeIn = 14; // (kShapeIn: free at either end)
struct ShapeRow {
    int n;
    float left, right, y;
    float at(int i) const
    {
        return left + kShapeIn + kShapeW * 0.5f + (float)i * (right - left - 2 * kShapeIn - kShapeW) / (float)(n - 1);
    }
};
constexpr float kEnv1 = 1038, kEnvStep = 135, kUpX = 1268; // the dials of the envelope, and what is under them
const ShapeRow kEnvRow = {9, 1006, 1428, 326}, kCycleRow = {8, 36, 440, 805};
// (the options icons stand in the top right corner of their section)
const float kOptX[kSections][2] = {{592, kT + 1},     {592, kT2 + 1}, {1873, 96},       {444, 96},
                                   {952, kT + 1},     {1415, kT + 1}, {428, kHead + 1}, {1415, kHead + 1},
                                   {1873, kHead + 1}, {1873, kT + 1}, {772, kT + 1},    {1873, 525}};
// settings that connect a source to a control by a fixed amount: they come with some sounds, and show in the matrix
struct Link {
    uint32_t p;
    int src, dst;
};
const Link kLinks[] = {{pModFreqCyc, 0, 0},    {pModDepthCyc, 0, 1}, {pCPitchCyc, 0, 2},    {pCTimbreCyc, 0, 3},
                       {pModDepthPress, 6, 1}, {pModDepthCC2, 8, 1}, {pCTimbrePress, 6, 3}, {pCTimbreCC1, 7, 3}};
// what the screen shows: the sound, or the picture of what you are changing
enum See {
    kSeeSound,
    kSeeOsc1,
    kSeeOsc2,
    kSeeFilter,
    kSeeEnv,
    kSeeLoop,
    kSeeLfo,
    kSeeChaos,
    kSeeRandom,
    kSeeSteps,
    kSeeEnv2,
    kSeeEnv3
};
constexpr int kSlotsShown = 14;

// The colours, in two schemes: dark and light. They are filled in before anything is drawn, so every window can have
// its own.
struct Palette {
    Color ink, dim, accent, light, well, line, back, cap, unlit,
        track;                                              // print, quiet print, titles, lamps, hollows ...
    Color slot, arc, pointer, thumb, thumbMark, on, off;    // dials, sliders and switches
    Color faint, gone, mark, cross, glow;                   // what is there but not in use
    Color stepHere, stepUsed, stepRest, edgeUsed, edgeRest; // the step bars
    Color empty, row, edge, hover, other;                   // the matrix and its menus
};
const Palette kDark = {Color(232, 232, 230),      Color(176, 176, 176),   Color(255, 255, 255),
                       Color(238, 44, 36),        Color(13, 13, 14, 0.f), Color(56, 56, 58),
                       Color(16, 16, 17),         Color(240, 240, 238),   Color(66, 30, 29),
                       Color(150, 150, 152),      Color(3, 3, 4),         Color(240, 240, 238),
                       Color(240, 240, 238),      Color(240, 240, 238),   Color(20, 20, 21),
                       Color(255, 255, 255),      Color(240, 240, 238),   Color(142, 142, 144),
                       Color(98, 98, 100),        Color(166, 166, 166),   Color(70, 70, 72),
                       Color(238, 44, 36, 0.25f), Color(128, 128, 130),   Color(62, 62, 65),
                       Color(28, 28, 30),         Color(196, 196, 198),   Color(80, 80, 82),
                       Color(13, 13, 14, 0.f),    Color(38, 38, 40),      Color(76, 76, 79),
                       Color(40, 40, 42),         Color(201, 204, 210)}; // black, white print and dials, red lamps
// and its opposite: white, black print and lines, black dials and screens
const Palette kLight = {
    Color(18, 18, 19),         Color(92, 92, 94),         Color(12, 12, 13),    Color(222, 34, 28),
    Color(255, 255, 255, 0.f), Color(24, 24, 25),         Color(243, 243, 241), Color(250, 250, 249),
    Color(196, 196, 198),      Color(150, 150, 152),      Color(14, 14, 15),    Color(250, 250, 249),
    Color(255, 255, 255),      Color(14, 14, 15),         Color(250, 250, 249), Color(255, 255, 255),
    Color(250, 250, 249),      Color(150, 150, 152),      Color(190, 190, 192), Color(166, 166, 166),
    Color(70, 70, 72),         Color(222, 34, 28, 0.25f), Color(128, 128, 130), Color(170, 170, 172),
    Color(206, 206, 207),      Color(60, 60, 62),         Color(170, 170, 172), Color(255, 255, 255, 0.f),
    Color(206, 206, 207),      Color(24, 24, 25),         Color(214, 214, 214), Color(120, 122, 130)};
Palette kNow = kDark;
Color &kInk = kNow.ink, &kDim = kNow.dim, &kYellow = kNow.accent, &kGreen = kNow.light, &kWell = kNow.well,
      &kLine = kNow.line, &kBack = kNow.back, &kCap = kNow.cap, &kUnlit = kNow.unlit, &kTrack = kNow.track;

float clamp01(float v)
{
    return std::max(0.f, std::min(1.f, v));
}

bool inside(float x, float y, float bx, float by, float w, float h)
{
    return x >= bx && x < bx + w && y >= by && y < by + h;
}
} // namespace

class EasyUI : public ComplexUI {
public:
    EasyUI()
    {
        fBold = createFontFromMemory("mono", kFontMono, kFontMonoLen, false);
        kStepX = px(kBarX0);
        kStepW = px(kBarStep);
        layout();
#ifdef COMPLEX_LINT // every setting that isn't retired must have a control somewhere
        for (uint32_t i = 0; i < kParamCount; ++i) {
            bool found = P(i).output || isMatParam(i) || isRetiredVoiceParam(i) || i == pStOn ||
                         (i >= pUncSpeed && i <= pUncHeight) || i == pCycShape2 || i == pCycMix || i == pCycUni ||
                         i == pCycShapeQ || i == pFilterFree || i == pVolEnv || std::strstr(P(i).name, "(unused)");
            for (const Ctl& c : ctls) found |= c.p == i && c.t != Act;
            for (const Link& l : kLinks) found |= l.p == i;
            if (!found) std::printf("NO CONTROL %s\n", P(i).name);
        }
        std::fflush(stdout);
#endif
    }

protected:
    // what is open
    bool opt[kSections] = {};
    bool matrixOpen = false;
    bool setup = false; // the settings page, which takes the place of the matrix
    // learning: click a control, then turn a knob
    bool learning = false;
    int learnP = -1, linkTop = 0;
    cx::Links* links() const
    {
        const cx::Engine* e = complexEngine(getPluginInstancePointer());
        return e ? &const_cast<cx::Engine*>(e)->links : nullptr;
    }
    // typing a value
    uint32_t typeP = 0;
    std::string typed;
    int tab = 1;    // which shows in the panel they share: 1 lfo, 10 steps, 3 chaos, 4 random
    int envTab = 2; // and which of the three envelopes
    static bool isTab(int s) { return s == 1 || s == 3 || s == 4 || isEnv(s); }
    bool isHere(int s) const { return s == (isEnv(s) ? envTab : tab); }
    void bring(int s) { (isEnv(s) ? envTab : tab) = s; }
    bool stepsOn() const { return vals[pStOn] > 0.5f; }
    int fxTab = 0; // whose settings the effect options show

    // a source on its way to a control: dragged, or clicked and waiting
    int carry = -1, armed = -1;
    int pick = -1; // the row of the matrix whose target is being dragged
    float carryX = 0, carryY = 0, fromX = 0, fromY = 0;
    bool carried = false;

    // the matrix
    struct Slot {
        int src = -1, dst = -1;
        float amount = 0.35f;
        uint32_t link = 0; // a fixed connection: the setting that makes it
        bool held = false; // made or changed by hand: stays at zero too
        Slot() {}
        Slot(int s, int d, float a, uint32_t l) : src(s), dst(d), amount(a), link(l) {}
        uint32_t param() const { return link ? link : matParam((uint32_t)src, (uint32_t)dst); }
        bool whole() const { return src >= 0 && dst >= 0; }
    };
    std::vector<Slot> slots;
    int slotTop = 0;
    std::string slotsOf; // the preset they were listed for
    struct Pop {
        bool open = false, dst = false, item = false; // item: what can be done with one control
        int slot = 0, hover = -1;
        uint32_t p = 0;
        float x = 0, y = 0;
    } pop;

    // drags this panel handles itself
    enum { kUpright = 3 };             // a dial drawn as a slider: Ctl::val
    static constexpr float kSide = 29; // from the slider to what moves it
    static bool upright(const Ctl& c) { return c.t == Knob && c.val == kUpright; }
    enum Own { kNone, kSlider, kLift, kTurn, kHandle, kAmount, kPad, kUnsure, kPush };
    int own = kNone, ownSlot = -1;
    uint32_t ownP = 0, ownP2 = 0;
    float padW = 650, padH = 260; // how far the mouse goes for all of a setting
    float ownX = 0, ownY = 0, ownFrom = 0, ownFrom2 = 0;
    std::chrono::steady_clock::time_point pressedAt{};
    const Ctl* pressedOn = nullptr;

    float lastEnv = 0.1f; // the shape to come back to when loop is switched off
    int loopedWith = -1;
    std::vector<std::vector<float>> past, future;
    std::vector<float> before;
    float hist[2][240] = {}; // chaos and random as they went by
    std::vector<float> envCurve;
    std::array<float, 6> envOf{};
    int envFrom = 0;                    // where it starts to fall
    float envTop = 0.1f, envEnd = 0.5f; // and in the picture: that, and the end
    std::chrono::steady_clock::time_point clipped{}, meterAt{};
    int seeing = kSeeSound;
    bool inPicture = false;
    const Ctl* over = nullptr; // the dial or slider under the mouse
    const Ctl* seen = nullptr; // the control you touched last, named on the screen for a moment
    std::chrono::steady_clock::time_point seenAt{};

    // ------------------------------------------------------------ where everything is
    void layout()
    {
        ctls.clear();
        int pg = kTop;
        const auto add = [&](CtlType t, uint32_t p, float x, float y, float a, int val = 0, const char* l = nullptr) {
            ctls.push_back({t, p, px(x), py(y), px(a), val, l, pg});
        };
        const auto dial = [&](uint32_t p, float x, float y, const char* s, float r = 40) {
            add(Knob, p, x, y, r, 0, s);
        };
        const auto light = [&](uint32_t p, int v, float x, float y, const char* s) { add(Radio, p, x, y, 0, v, s); };
        const auto sw = [&](uint32_t p, float x, float y, const char* s) { add(Led, p, x, y, 0, 0, s); };
        const auto drop = [&](uint32_t p, float x, float y, float w, int kind) {
            add(Drop, p, x + w * 0.5f, y + 18, w * 0.5f, kind);
        };
        const auto button = [&](int id, float x, float y, float w, const char* s) {
            add(Act, 0, x + w * 0.5f, y + 18, w * 0.5f, id, s);
        };

        dial(pVAnalog, 1421, kTopMid, nullptr, 21);
        dial(pTune, 1566, kTopMid, nullptr, 21);
        dial(pVolume, 1711, kTopMid, nullptr, 21);

        pg = kMorphSounds; // each section shows its front or its options, never both
        add(FaderH, pMorph, 1174, 150, 700, 0, "morph");
        add(Act, 0, 1352, 96, 18, kMorphSoundA); // a new random sound for either end
        add(Act, 0, 1824, 96, 18, kMorphSoundB);
        add(Act, 0, 1270, 96, 18, kCopyA);
        add(Act, 0, 1311, 96, 18, kPasteA);
        add(Act, 0, 1742, 96, 18, kCopyB);
        add(Act, 0, 1783, 96, 18, kPasteB);
        button(kPickA, 1162, 190, 354, nullptr);
        button(kPickB, 1532, 190, 354, nullptr);
        pg = kMorphOpt;
        button(kMorphSwap, 1162, 126, 220, "swap");
        button(kMorphKeep, 1398, 126, 220, "keep blend");
        sw(pKeepFx, 1650, 144, "keep effects");
        add(FaderH, pRandClose, 1290, 206, 584, 0, "random");
        pg = kTop;

        pg = kPlayMain; // under the logo
        static const float modeX[4] = {40, 134, 234, 320};
        for (int k = 0; k < 4; ++k) light(pVoiceMode, k, modeX[k], 97, kVoiceModeNames[k]);
        add(Num, pPolyVoices, 110, 162, 58, 0, "voices");
        add(Num, pVUnison, 110, 162, 58, 0, "voices");
        dial(pGlide, 245, 162, "glide", 32);
        dial(pPolyDetune, 380, 162, "detune", 32);
        dial(pVDetune, 380, 162, "detune", 32);
        pg = kPlayOpt;
        dial(pVSpread, 84, 162, "spread", 32);
        dial(pBendRange, 190, 162, "bend", 32);
        static const char* const prio[3] = {"last", "low", "high"};
        for (int k = 0; k < 3; ++k) light(pNotePrio, k, 262, 126 + k * 36.f, prio[k]);
        add(Led, pGlideAll, 344, 126, 0, 1, "overlap");
        sw(pMpe, 344, 162, "mpe");

        pg = kOsc1;
        for (int k = 0; k < 3; ++k) light(pCShapeTgt, k, 368 + k * 67.f, kT + 1, nullptr);
        dial(pCPitch, 110, kD, "pitch");
        dial(pCTimbre, 245, kD, "fold");
        dial(pCShape, 380, kD, "shape");
        sw(pCPitchKey, 460, kD - 36, "key track");
        sw(pCPitchCyc, 460, kD, "cycle pitch"); // the cycle has its own switch beside what it moves
        sw(pCTimbreCyc, 460, kD + 36, "cycle fold");
        pg = kOsc1Opt;
        add(Lamp, pPitchStep, 36, 344, 0, 0, "pitch steps");
        add(Num, pPitchStep, 259, 344, 61);
        add(Lamp, pTimbreSteps, 36, 394, 0, 0, "fold steps");
        add(Num, pTimbreSteps, 259, 394, 61);
        sw(pQuantize, 340, 344, "scale");
        drop(pScaleRoot, 454, 326, 146, 2);
        drop(pScale, 340, 376, 260, 2);
        add(FaderH, pPanOne, 126, 444, 186, 0, "pan");
        drop(pTuning, 454, 426, 146, 2);

        pg = kTop; // how the two oscillators meet: side by side, and one bending the other
        pg = kBlend;
        add(Knob, pBlend, 710, kD, 40, -1);
        pg = kBlendOpt; // what osc 1 is blended with
        light(pBlendSrc, 0, 660, kD - 18, "osc 2");
        light(pBlendSrc, 2, 660, kD + 18, "noise");
        pg = kTop;
        add(Knob, pModDepth, 710, kB, 40, 2, "amount");
        sw(pModDepthCyc, 699, kT2, "cycle");
        add(Led, pModFM, 652, 674, 0, 3, "fm");
        add(Led, pModAM, 730, 674, 0, 3, "am");

        pg = kOsc2;
        for (int k = 0; k < 3; ++k) light(pModWave, k, 368 + k * 67.f, kT2 + 1, nullptr);
        static const char* const range[3] = {"slow", "fast", "key track"};
        dial(pModFreq, 110, kB, "pitch");
        dial(pModShape, 245, kB, "shape");
        dial(pModXFm, 380, kB, "cross");
        for (int k = 0; k < 3; ++k) light(pModRange, k, 460, kB - 36 + k * 36.f, range[k]);
        sw(pModFreqCyc, 460, kB + 72, "cycle pitch");
        pg = kOsc2Opt;
        add(Lamp, pModPitchStep, 36, 584, 0, 0, "pitch steps");
        add(Num, pModPitchStep, 275, 584, 61);
        add(Lamp, pDepthSteps, 36, 634, 0, 0, "amount steps");
        add(Num, pDepthSteps, 275, 634, 61);
        sw(pModQuantize, 368, 584, "tuned");
        sw(pModSync, 368, 634, "sync");
        sw(pModCh2, 368, 684, "channel 2");
        add(FaderH, pPanTwo, 142, 684, 186, 0, "pan");

        pg = kTop;
        pg = kSub;
        add(Knob, pSub, 890, kD, 40, 2, "sub");
        static const char* const octave[3] = {"0", "-1", "-2"};
        for (int k = 0; k < 3; ++k) light(pSubOct, k, 822 + k * 52.f, 460, octave[k]);
        pg = kSubOpt;
        add(Knob, pSubTone, 890, kD, 40, 2, "sub tone");
        pg = kTop;
        add(Knob, pNoise, 890, kB, 40, 2, "noise");

        drop(pFilterKind, 1690, kT + 20, 196, 2);
        drop(pLpgMode, 1478, kT + 20, 196, 2);
        pg = kFilterMain;
        dial(pFilterBase, 1545, kD, "cutoff"); // one or the other: see onPage
        dial(pCtrlLevel, 1545, kD, "cutoff");
        dial(pLpgRes, 1680, kD, "resonance");
        dial(pEnvDown, 1815, kD, "amount"); // stands for whatever holds it: see amount()
        pg = kFilterOpt;
        dial(pKeyTrack, 1545, kD, "key track");
        dial(pFoldMix, 1680, kD, "balance");
        sw(pParallel, 1762, kD, "parallel");
        pg = kDriveOpt; // where the drive is, in the order the sound goes through
        sw(pDriveBefore, 1478, kB - 36, "before filter");
        sw(pDriveAfter, 1478, kB, "after filter");
        sw(pDriveLast, 1478, kB + 36, "after effects");
        pg = kDriveMain;
        dial(pVDrive, 1545, kB, "drive");
        dial(pVDriveTone, 1680, kB, "tone");
        dial(pVDriveMix, 1815, kB, "mix");
        drop(pVDriveType, 1640, 524 - 18, 205, 2);
        pg = kTop;

        pg = kEnv;
        for (int k = 0; k < kEnvShapes; ++k) add(Act, 0, kEnvRow.at(k), kEnvRow.y, 23, kEnvShape + k);
        dial(pGateShape, kEnv1, kD, "shape");
        dial(pEnvWidth, kEnv1 + kEnvStep, kD, "length");
        add(Knob, pVactrol, kUpX, kD, 40, kUpright, "release");
        pg = kEnvSw; // what starts it
        sw(pGateKey, kCol, kD - 36, "key");
        sw(pGateCyc, kCol, kD, "cycle");
        add(Act, pGateShape, kCol + 60, kD + 36, 60, kPressOn, "pressure");
        pg = kEnvOpt;
        dial(pGateAttack, kEnv1, kD, "attack");
        dial(pVelSens, kEnv1 + kEnvStep, kD, "velocity");
        add(Act, pGateShape, kCol + 60, kD, 60, kLoopOn, "follow");

        for (int e = 0; e < 2; ++e) { // the other two have the usual four stages
            pg = e ? kEnv3 : kEnv2;
            static const char* const stage[4] = {"attack", "decay", "sustain", "release"};
            for (int k = 0; k < 4; ++k) dial((e ? pEnv3A : pEnv2A) + k, kEnv1 + k * 112.f, kD, stage[k]);
        }

        pg = kLoop;
        for (int k = 0; k < 8; ++k) add(Act, 0, kCycleRow.at(k), kCycleRow.y, 24, kLoopShape + k);
        pg = kLoopMain; // its four dials
        dial(pCycSpeed, 110, kC, "speed");
        dial(pCycShape, 380, kC, "shape");
        dial(pCycPoint, 110, kE, "tilt");
        dial(pCycHeight, 380, kE, "depth");
        add(Led, pCycOnce, 70, kFoot, 0, 1, "loop"); // lit while it goes round
        sw(pCycSync, 205, kFoot, "sync");
        sw(pCycKeyTrig, 344, kFoot, "key");

        pg = kLfo;
        dial(pXlfoRate, kEnv1, kB, "speed");
        dial(pXlfoShape, kEnv1 + kEnvStep, kB, "shape");
        sw(pXlfoPause, kCol, kB - 36, "pause");
        sw(pXlfoSync, kCol, kB, "sync");
        sw(pXlfoKey, kCol, kB + 36, "key");
        add(Led, pXlfoOnce, kCol, kB + 72, 0, 1, "loop");
        pg = kStepsLevel; // the options: how hard each one plays its note
        for (int k = 0; k < 8; ++k) add(StepBar, pStLev1 + k, kBarX0 + k * kBarStep, 798, 146, 8 + k);
        pg = kStepsOne;
        for (int k = 0; k < 8; ++k) add(StepBar, pStep1 + k, kBarX0 + k * kBarStep, 798, 146, k);
        pg = kStepsTwo;
        // (each row on its own: one is drawn across by going from one to the next)
        for (int k = 0; k < 8; ++k) add(StepBar, pStep1 + k, kBarX0 + k * kBarStep, 796, 86, k);
        for (int k = 0; k < 8; ++k) add(StepBar, pStLev1 + k, kBarX0 + k * kBarStep, 928, 64, 8 + k);
        pg = kSteps;
        dial(pStCorrupt, kBarX0 + kStepMid, kE, "corrupt");
        dial(pStRate, 711, kE, "speed");
        dial(pStLen, 874, kE, "steps");
        dial(pStSmooth, kEnv1, kE, "slide");
        pg = kStepsSw;
        sw(pStTrig, kCol, kE - 36, "play");
        sw(pStSync, kCol, kE, "sync");
        sw(pStKey, kCol, kE + 36, "key");
        pg = kStepsOpt;
        dial(pLvRate, 711, kE, "speed");
        dial(pLvLen, 874, kE, "steps");
        sw(pStAdv, kCol, kE - 36, "advance");
        sw(pStPause, kCol, kE, "pause");
        add(Act, 0, kCol + 60, kE + 36, 60, kRowsOn, "levels");

        pg = kChaos;
        dial(pChaosRate, kEnv1, kB, "speed");
        for (int k = 0; k < 3; ++k) light(pChaosType, k, kCol, kB - 36 + k * 36.f, kChaosNames[k]);
        pg = kRandom;
        dial(pRandSlew, kEnv1, kB, "slide");

        pg = kFx;
        for (int u = 0; u < 2; ++u) {
            const float q = kP + u * 193.f, at = u ? kE : kC;
            const uint32_t type = u ? pFx2Type : pFxType;
            drop(type, 1478, q, 196, 0);
            drop(type, 1690, q, 196, 1);
            dial(u ? pFx2Mix : pFxMix, 1545, at, "mix");
            dial(u ? pFx2Size : pFxSize, 1680, at, "");
            dial(u ? pFx2Decay : pFxDecay, 1815, at, "");
        }
        for (int u = 0; u < 2; ++u) {
            pg = u ? kFxB : kFxA;
            const uint32_t b0 = u ? pFx2Decay : pFxDecay;
            for (int n = 1; n < 7; ++n) dial(b0 + n, 1545 + ((n - 1) % 3) * 135.f, n < 4 ? kC : kE, "");
            sw(b0 + 7, 1586, kFoot, "hold");
        }
        pg = kFxOpt;
        button(kFxTabA, 1478, kP, 196, nullptr);
        button(kFxTabB, 1690, kP, 196, nullptr);
        sw(pFxSync, 1478, kFoot, "sync");
        sw(pFxOrder, 1690, kFoot, "");
        pg = kTop;
        add(Led, pFxOn, 1806, kHead, 0, 2, "");
    }

    bool shown(int page) const
    {
        const bool low = !matrixOpen;
        switch (page) {
        case kMorphSounds: return !opt[kSecMorph];
        case kMorphOpt: return opt[kSecMorph];
        case kOsc1: return !opt[kSecOsc1];
        case kOsc1Opt: return opt[kSecOsc1];
        case kOsc2: return !opt[kSecOsc2];
        case kOsc2Opt: return opt[kSecOsc2];
        case kPlayMain: return !opt[kSecPlay];
        case kPlayOpt: return opt[kSecPlay];
        case kSub: return !opt[kSecSub];
        case kSubOpt: return opt[kSecSub];
        case kBlend: return !opt[kSecBlend];
        case kBlendOpt: return opt[kSecBlend];
        case kEnv:
        case kEnvSw: return envTab == 2 && !opt[kSecEnv];
        case kEnvOpt: return envTab == 2 && opt[kSecEnv];
        case kEnv2: return envTab == (int)kSrcEnv2;
        case kEnv3: return envTab == (int)kSrcEnv3;
        case kFilterMain: return !opt[kSecFilter];
        case kFilterOpt: return opt[kSecFilter];
        case kDriveMain: return !opt[kSecDrive];
        case kDriveOpt: return opt[kSecDrive];
        case kLoop:
        case kLoopMain: return low;
        case kLfo: return tab == 1;
        case kSteps:
        case kStepsSw: return low && !opt[kSecMod];
        case kStepsOne: return low && !opt[kSecMod] && !rows();
        case kStepsTwo: return low && !opt[kSecMod] && rows();
        case kStepsLevel:
        case kStepsOpt: return low && opt[kSecMod];
        case kChaos: return tab == 3;
        case kRandom: return tab == 4;
        case kFx: return low && !opt[kSecFx];
        case kFxA: return low && opt[kSecFx] && fxTab == 0;
        case kFxB: return low && opt[kSecFx] && fxTab == 1;
        case kFxOpt: return low && opt[kSecFx];
        default: return true;
        }
    }
    using ComplexUI::shown;
    bool onPage(const Ctl& c) const override
    {
        if (!shown((int)c.page)) return false;
        if (c.p == pFxOn) return !matrixOpen && !opt[kSecFx];
        if (c.p == pFilterBase) return linked();
        if (c.p == pFoldMix) return shown((int)c.page) && vals[pParallel] > 0.5f;
        if (c.p == pCtrlLevel) return !linked();
        const bool poly = (int)vals[pVoiceMode] != kVmUnison; // one pair of dials for unison, another for the rest
        if (c.p == pVUnison || c.p == pVDetune) return !poly;
        if (c.p == pPolyVoices || c.p == pPolyDetune) return poly;
        const int n = fxAdvIndex(c.p);
        if (n >= 0) return hasFxKnob(c.p);
        if (c.p == pFxSync) return fxTimed((int)vals[pFxType]) || fxTimed((int)vals[pFx2Type]);
        return true;
    }
    static bool fxTimed(int t) { return fxIsDelay(t) || fxMotion(t) >= 0; }
    bool hasFxKnob(uint32_t p) const
    {
        const int n = fxAdvIndex(p);
        return n < 0 || fxAdvName((int)vals[p >= pFx2Decay ? pFx2Type : pFxType], n) != nullptr;
    }
    const char* fxSizeName(uint32_t p) const
    {
        const int t = (int)vals[p == pFx2Size ? pFx2Type : pFxType];
        return fxIsDelay(t)       ? "time"
               : fxDirt(t) >= 0   ? "drive"
               : fxMotion(t) >= 0 ? "rate"
               : fxFilter(t) >= 0 ? "cutoff"
                                  : "size";
    }

    const Ctl* hit(float x, float y) const override
    {
        const float X = x * kS, Y = (y + kTopPad) * kS;
        for (const Ctl& c : ctls) {
            if (!onPage(c)) continue;
            const float cx = c.x * kS, cy = (c.y + kTopPad) * kS, a = c.a * kS;
            const float words = c.label ? 9.f * (float)std::strlen(c.label) : 0.f;
            bool on = false;
            switch (c.t) {
            case Knob:
                if (upright(c)) {
                    on = std::fabs(X - cx) < 24 && std::fabs(Y - cy) < a + 14;
                    break;
                }
                on = std::hypot(X - cx, Y - cy) <
                     a + (carry < 0 && assignDest(c.p) >= 0 && !sourcesOf(assignDest(c.p)).empty() ? 5 : 10);
                break;
            case FaderH: on = std::fabs(Y - cy) < 26 && X > cx - 16 && X < cx + a + 16; break;
            case Radio: on = std::fabs(Y - cy) < 15 && X > cx - 8 && X < cx + (c.label ? 24 + words : 58); break;
            case Led:
            case Lamp:
                on = std::fabs(Y - cy) < 17 && X > cx - 6 && X < cx + (c.p == pFxOrder ? 230.f : 46 + words);
                break;
            case StepBar:
                on = X >= cx - 4 && X < cx + kBarStep - 4 && std::fabs(Y - cy - a * 0.5f) < a * 0.5f + 12;
                break;
            case Act:
                on = std::fabs(X - cx) < a && std::fabs(Y - cy) < (c.val >= kEnvShape && c.val < kLoopOn ? 26 : 18);
                break;
            default: on = std::fabs(X - cx) < a && std::fabs(Y - cy) < 18; break;
            }
            if (on) return &c;
        }
        return nullptr;
    }
    bool inLcd(float x, float y) const override // the presets in the bar, and the screen
    {
        const float X = x * kS, Y = (y + kTopPad) * kS;
        return inside(X, Y, kLcd[0], kLcd[1], kLcd[2], kLcd[3]) || inside(X, Y, kSetX, 0, kSetW, kTopH);
    }

    // ------------------------------------------------------------ words
    Color colorOf(int s) const
    {
        return s == 10                ? Color(238, 112, 176)
               : s == 11              ? Color(120, 214, 208)
               : s == 12              ? Color(196, 160, 255)
               : s == (int)kSrcLevels ? Color(232, 178, 96)
               : s >= 0 && s < 5      ? srcColor(s)
                                      : kNow.other;
    }
    static std::string pct(float v) { return std::to_string((int)std::lround(v * 100)) + "%"; }
    std::string fxWord(int u) const
    {
        const int a = fxFamily((int)vals[pFxType]), b = fxFamily((int)vals[pFx2Type]);
        return std::string(kFxFamNames[u ? b : a]) + (a == b ? (u ? " 2" : " 1") : "");
    }
    enum { kDstAmp = 100 };        // the loudness of each note: not one of the matrix, an envelope makes it
    std::string place(int d) const // a destination, called what the panel calls it
    {
        static const char* const name[kMatOld] = {
            "osc 2 pitch",   "osc 2 amount", "osc 1 pitch",  "fold",      "osc 1 shape", "blend to osc 1",
            "cutoff",        "cycle speed",  "env 1 length", nullptr,     "cycle shape", "cycle tilt",
            "cycle depth",   "env 1 shape",  "lfo speed",    nullptr,     nullptr,       nullptr,
            "drive",         "sub",          "morph",        "glide",     "analog",      "spread",
            "detune",        "resonance",    "release",      "cross",     "sub tone",    "output",
            nullptr,         nullptr,        nullptr,        nullptr,     nullptr,       nullptr,
            "cycle shape 2", "cycle mix",    "chaos speed",  "step slide"};
        if (d == kDstAmp) return "amp";
        if (d < (int)kMatOld && name[d]) return name[d];
        if (d == (int)kDstShape) return "osc 2 shape";
        if (d == (int)kDstStepRate) return "step speed";
        if (d == (int)kDstXlShape) return "lfo shape";
        if (d >= (int)kDstMore) {
            static const char* const more[kMatEvery - kDstMore] = {"noise",     "balance",   "corrupt",   "drive tone",
                                                                   "drive mix", "key track", "env amount"};
            return more[d - kDstMore];
        }
        if (d >= (int)kDstPan) return d == (int)kDstPan ? "osc 1 pan" : "osc 2 pan";
        if (d == 15) return fxWord(0) + " mix";
        if (d == 16) return fxWord(1) + " mix";
        const std::string s = dstName(d); // "fx 1 size"
        const bool two = s.compare(0, 4, "fx 2") == 0;
        return fxWord(two) + s.substr(4);
    }
    std::string brief(uint32_t p) const // the value under a dial
    {
        switch (p) {
        case pGateShape: return pct(gateEnvPos(gateZone(vals[p]) ? lastEnv : vals[p]));
        case pBlend: return pct(1 - vals[p]); // the dial has osc 1 on the left
        case pRandClose: return pct(vals[p]) + " close";
        case pCycShape:
        case pCycShape2:
        case pMorph: return pct(vals[p]);
        case pPolyVoices: return std::to_string((int)vals[pVoiceMode] == kVmPoly ? (int)std::lround(vals[p]) : 1);
        case pVUnison: return std::to_string((int)std::lround(vals[p]));
        case pVDetune:
        case pPolyDetune: return std::to_string((int)std::lround(50 * vals[p] * vals[p])) + " cents";
        case pCycSpeed:
            if (vals[p] < kKeyTrigZone) return "each key";
            break;
        }
        std::string s = formatValue(p);
        for (const char* cut : {" of ", " (", " / ", " a step", "  "}) {
            const size_t at = s.find(cut);
            if (at != std::string::npos && at > 0) s = s.substr(0, at);
        }
        for (const char* w : {" cents", " semitones", " steps", " step"}) {
            const size_t at = s.find(w);
            if (at != std::string::npos) s = s.substr(0, at);
        }
        if (p == pCPitch && s.size() > 2 && s.compare(s.size() - 2, 2, ".0") == 0)
            s = s == "+0.0" ? "0" : s.substr(0, s.size() - 2);
        char plain[16]; // the 0 .. 10 scale of the hardware-like panel reads better as a percentage here
        std::snprintf(plain, sizeof(plain), "%.1f", vals[p] * 10.0f);
        if (s == plain && P(p).kind == kCont && p != pChaosRate && p != pCPitch) return pct(vals[p]);
        return s;
    }

    // ------------------------------------------------------------ hover tips, in this panel's own words
    Tip tipAt(float x, float y) const override
    {
        if (menuOpen || naming || typing || learning || pop.open || own != kNone || carry >= 0 || pick >= 0)
            return {nullptr, nullptr};
        if (dropOpen) { // the filters explain themselves in their list too
            const int i = dropOpen->p == pFilterKind ? dropAt(x, y) : -1;
            return i < 0 ? Tip{nullptr, nullptr} : filterTip(i);
        }
        if (inLcd(x, y))
            return {"Screen",
                    "The sound, or a picture of what you are changing. Click the name for the preset folders. "
                    "Right-click for save as new and init."};
        if (!covered() && inside(x * kS, (y + kTopPad) * kS, kTopIcons + 3.5f * kTopStep, 0, kTopStep, kTopH))
            return {"settings", "MIDI learn for hardware knobs, and the skins."};
        if (overUnsure(x * kS, (y + kTopPad) * kS))
            return {"wander", "Pull the dot toward a dial and that one changes by itself from cycle to cycle. "
                              "Double-click to stop."};
        const Ctl* c = hit(x, y);
        if (c && c->t == Act && c->val == kRowsOn)
            return {"levels", "Shows how hard each step plays under the steps, on the front. "
                              "A sound that uses them always shows them."};
        if (c && c->t == Act && c->val == kPressOn)
            return {"pressure", "Pressing harder opens the envelope, instead of its shape."};
        if (c && c->t == Act && c->val == kLoopOn)
            return {"follow", "The envelope moves with the cycle, not its own shape."};
        if (!c || c->t == Act) return {nullptr, nullptr};
        if (c->p == pFilterKind) return filterTip((int)std::lround(vals[pFilterKind]));
        if (const char* t = tipText(c->p)) return {c->label && c->label[0] ? c->label : tipTitle(c->p), t};
        return ComplexUI::tipAt(x, y);
    }
    static Tip filterTip(int kind)
    {
        static const char* const t[kFilterKinds] = {
            "Low pass, 12 dB. Soft and plucky: it closes slowly, like something struck that rings out.",
            "Low pass, 24 dB. Fat and dark. With a lot of resonance it whistles.",
            "Low pass, 18 to 24 dB. Squelchy, and it keeps its bass when the resonance is up.",
            "Low pass, 12 dB. Rough and loud: its resonance breaks up into distortion.",
            "Low pass, 24 dB. Clean and even, with little colour of its own.",
            "Band pass. Keeps only what is around the cutoff: nasal, good for sweeps.",
            "High pass, 12 dB. Takes the bass away; opening it lets the bass back in.",
            "Sounds like a voice: from oo through ah to ee as it opens.",
            "A tiny echo, tuned by the cutoff: hollow and metallic, like a string or a tube.",
            "Low pass, 6 dB. Bright and gentle, but it snaps shut fast.",
            "Takes out only what is around the cutoff: moving it sounds like a phaser."};
        return {kFilterNames[kind], t[kind]};
    }
    static const char* tipTitle(uint32_t p)
    {
        switch (p) {
        case pVAnalog: return "analog";
        case pTune: return "tune";
        case pRandClose: return "random";
        case pVolume: return "output";
        case pCShapeTgt: return "shape";
        case pModWave: return "wave";
        case pBlendSrc: return "blend with";
        case pBlend: return "blend";
        case pVDrive: return "drive";
        case pVDriveType: return "kind of drive";
        case pMorph: return "morph";
        case pFxOn: return "effects";
        case pFxOrder: return "order";
        case pScale: return "scale";
        case pScaleRoot: return "root";
        case pTuning: return "tuning";
        default: return "step";
        }
    }
    static const char* tipText(uint32_t p)
    {
        if (p >= pStep1 && p <= pStep8)
            return "Drag up or down, or draw across all of them. Double-click for the middle.";
        if (p >= pStLev1 && p <= pStLev8) return "How hard this step plays its note. At the bottom it rests.";
        switch (p) {
        case pVAnalog: return "How much the voices differ from each other, like an old analog synth.";
        case pCPitchCyc: return "The cycle moves the pitch of osc 1.";
        case pCTimbreCyc: return "The cycle adds folding.";
        case pModFreqCyc: return "The cycle moves the pitch of osc 2.";
        case pModDepthCyc: return "The cycle adds to the amount.";
        case pBlendSrc: return "What osc 1 is blended with.";
        case pRandClose:
            return "How close the dice stay to the original: the sound on the left. 0% is anything at all.";
        case pTune:
            return "Tunes the whole synth, up to 12 semitones either way. Hold Shift for fine tuning. A preset "
                   "brings its own, unless this is locked.";
        case pVolume: return "The loudspeaker turns red when the sound is too loud.";
        case pCShapeTgt: return "The wave that the shape dial moves towards.";
        case pCPitch: return "Up to two octaves either side of the key you play.";
        case pCTimbre: return "Folds the wave back on itself: brighter and richer.";
        case pCShape: return "From a pure sine to the wave chosen above.";
        case pNoise: return "Noise under the oscillators. It opens and closes with them.";
        case pSub: return "A steady low tone under the sound.";
        case pSubTone: return "From a pure sine to a rounder, fuller tone.";
        case pQuantize: return "Keeps the pitch on the notes of the scale.";
        case pScale: return "The notes that osc 1 keeps to.";
        case pScaleRoot: return "The first note of the scale.";
        case pTuning: return "Normal, just, pythagorean or quarter tones.";
        case pCPitchKey: return "Off: the pitch stays where the dial is, whatever you play.";
        case pPanOne: return "Where osc 1 stands, from left to right.";
        case pPanTwo: return "Where osc 2, or the noise in its place, stands from left to right.";
        case pModPitchStep:
        case pPitchStep: return "The pitch dial jumps by this much each time.";
        case pTimbreSteps: return "Fold moves in even steps, whatever moves it.";
        case pDepthSteps: return "The amount moves in even steps, whatever moves it.";
        case pBlend: return "Left is osc 1. Right is osc 2 or noise.";
        case pModWave: return "The wave of osc 2.";
        case pSubOct: return "How far below the note the sub plays.";
        case pModFreq: return "With key track on it is a ratio of the key you play, so it stays in tune.";
        case pModDepth: return "How strongly osc 2 bends osc 1, through fm or am.";
        case pModSync: return "Osc 2 starts over with every cycle of osc 1. Turn its pitch up for the tearing sound.";
        case pModShape: return "Bends the wave: the square gets thin, the triangle leans, the saw turns brighter.";
        case pModXFm: return "Osc 1 bends osc 2 as well: wilder and less stable.";
        case pModFM: return "Osc 2 bends the pitch of osc 1: bells, metal, growls.";
        case pModAM: return "Osc 2 moves the loudness of osc 1.";
        case pModRange: return "Slow = as slow as an lfo. Fast = a fixed pitch. Key track = follows the keys you play.";
        case pModQuantize: return "Only clean ratios to osc 1, so nothing beats.";
        case pModCh2: return "Keys on midi channel 2 play osc 2 by itself.";
        case pLpgMode: return "What the envelope opens: the filter, the volume, or both together.";
        case pFilterBase:
        case pCtrlLevel: return "Where the filter stands. The envelope moves it from there.";
        case pEnvDown:
            return "How far the envelope moves the cutoff: right opens the filter, left closes it. Which envelope is "
                   "in "
                   "the matrix.";
        case pLpgRes: return "Boosts the sound around the cutoff, up to a whistle.";
        case pVactrol:
            return "How slowly the sound closes after it was open. At the bottom it is tight, higher up soft and "
                   "bouncy.";
        case pKeyTrack:
            return "Higher keys open the filter more. At 100% it follows the keys exactly, so every note is as bright.";
        case pVDrive: return "Distortion inside each voice, so chords stay clear.";
        case pVDriveType: return "Six kinds of distortion.";
        case pVDriveTone: return "Darker to the left, brighter to the right.";
        case pVDriveMix: return "Blends the clean sound back in.";
        case pDriveBefore: return "Drives each note before the filter, which then smooths it.";
        case pDriveAfter: return "Drives each note after the filter. The three can be on together.";
        case pDriveLast: return "Drives everything at the very end: chords, delay and reverb together.";
        case pMorph: return "Glides from the first sound to the second. Past the middle the panel shows the second.";
        case pPolyVoices: return "How many notes can sound at once.";
        case pVUnison: return "How many voices are stacked on each note.";
        case pPolyDetune: return "Each note of a chord is tuned a little apart.";
        case pVDetune: return "How far apart the stacked voices are tuned.";
        case pGlide: return "How long the pitch slides from one key to the next.";
        case pGlideAll: return "On: only keys that overlap slide. Off: every key does. Poly always slides.";
        case pVoiceMode: return "One note, one note without restarting, chords, or a stack on one note.";
        case pVSpread: return "Spreads the voices from left to right.";
        case pBendRange: return "How far the pitch wheel bends, in semitones.";
        case pNotePrio: return "Which key plays when you hold several, outside poly.";
        case pMpe: return "For controllers where each finger bends its own note.";
        case pKeepFx: return "The effects stay the same while you morph.";
        case pGateShape: return "From a short click to a slow swell. The pictures above are the same nine shapes.";
        case pEnvWidth: return "Stretches the whole envelope, from 4 ms to 8 s.";
        case pEnv2A:
        case pEnv3A: return "How long it takes to rise, from 1 ms to 10 s.";
        case pEnv2D:
        case pEnv3D: return "How long it takes to fall to the sustain level.";
        case pEnv2S:
        case pEnv3S: return "Where it stays while you hold the key.";
        case pEnv2R:
        case pEnv3R: return "How long it takes to fall after you let go.";
        case pGateAttack: return "How fast the sound opens. At the bottom every hit is sharp, higher up it is soft.";
        case pVelSens: return "How much louder and brighter a harder key is. At 0% they are all alike.";
        case pGateCyc: return "Every cycle starts the envelope again.";
        case pGateKey: return "Every key starts the envelope.";
        case pCycShape: return "From a short spike to a burst. Between two pictures it is a mix of both.";
        case pCycShape2: return "A second shape, to mix with the first.";
        case pCycMix: return "Mixes the second shape in.";
        case pCycSpeed: return "How fast it loops. All the way down it plays once for each key.";
        case pCycPoint: return "Leans the shape to one side.";
        case pCycHeight: return "How strongly it moves things.";
        case pCycSync: return "Speed picks note lengths and follows the tempo of the song.";
        case pXlfoSync: return "Speed picks note lengths and follows the tempo of the song.";
        case pCycKeyTrig: return "Every key starts the cycle from the beginning.";
        case pUncSpeed: return "How much the speed changes from cycle to cycle.";
        case pUncCycle: return "How much the shape changes from cycle to cycle.";
        case pUncWidth: return "How much the tilt changes from cycle to cycle.";
        case pUncHeight: return "How much the depth changes from cycle to cycle.";
        case pCycOnce: return "Off, it is an envelope: one cycle for every key and every step, as long as speed says.";
        case pXlfoOnce:
            return "Off, it is an envelope: once for every key and every step. In the middle, shape makes it a fall.";
        case pCycUni: return "It only pushes one way from where a dial is, and always comes back.";
        case pCycShapeQ: return "Clicks from one shape to the next, with nothing in between.";
        case pXlfoRate: return "How fast the lfo moves.";
        case pXlfoShape: return "The wave of the lfo: a triangle, in the middle a saw, all the way up a square.";
        case pStRate: return "The length of one step.";
        case pStPause: return "The pattern stops where it is.";
        case pStKey: return "Every key starts the pattern from the first step.";
        case pStSync: return "Speed picks note lengths and follows the tempo of the song.";
        case pStLen: return "How many steps before the pattern starts again.";
        case pStSmooth: return "Slides from one step to the next.";
        case pXlfoPause: return "The lfo stops where it is.";
        case pXlfoKey: return "Every key starts the lfo from the beginning.";
        case pStTrig: return "Each step plays the note again while you hold a key.";
        case pLvLen:
            return "How many levels before they start again. With another number than the steps, the rhythm and the "
                   "notes "
                   "drift apart and meet again.";
        case pLvRate: return "How fast the levels go, against the steps.";
        case pStAdv: return "Every key you play is the next step.";
        case pStCorrupt:
            return "The steps rewrite themselves as they play: now and then, then more, and past the middle the rhythm "
                   "too. Turn it down and your pattern is back.";
        case pParallel:
            return "The fold and the filter side by side, each with the whole sound, instead of the fold going into "
                   "the "
                   "filter.";
        case pFoldMix: return "Left is the fold, right is the filter.";
        case pChaosRate: return "How fast the chaos moves.";
        case pChaosType: return "Three kinds of chaos, from smooth to jumpy.";
        case pRandSlew: return "Slides between the random values instead of jumping.";
        case pFxOn: return "Switches both effects off and on. Their settings stay.";
        case pFxOrder: return "Which effect the sound goes through first.";
        case pFxSync: return "Times follow the tempo of the song.";
        case pFxMix:
        case pFx2Mix: return "How much of the effect you hear.";
        }
        return nullptr;
    }

    // ------------------------------------------------------------ undo
    // both sounds: a, then b
    std::vector<float> now() const
    {
        std::vector<float> v(sideA(), sideA() + kParamCount);
        v.insert(v.end(), morphVals, morphVals + kParamCount);
        return v;
    }
    static bool same(const std::vector<float>& a, const std::vector<float>& b)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!P(i).output &&
                (std::fabs(a[i] - b[i]) > 1e-6f || std::fabs(a[i + kParamCount] - b[i + kParamCount]) > 1e-6f))
                return false;
        return true;
    }
    void remember()
    {
        if (before.empty()) return;
        if (!same(before, now())) {
            past.push_back(before);
            if (past.size() > 60) past.erase(past.begin());
            future.clear();
        }
        before.clear();
    }
    void step(std::vector<std::vector<float>>& from, std::vector<std::vector<float>>& to)
    {
        before.clear();
        if (from.empty()) return;
        const OnA a(this);
        to.push_back(now());
        const std::vector<float> v = from.back();
        from.pop_back();
        for (uint32_t i = 0; i < kParamCount; ++i)
            if (!P(i).output) vals[i] = v[i];
        pushPatch();
        if (hasMorph && !std::equal(morphVals, morphVals + kParamCount, v.begin() + kParamCount)) {
            std::copy(v.begin() + kParamCount, v.end(), morphVals);
            sendMorph(morphName, autoB);
        }
        for (Slot& s : slots) s.held = false;
    }
    // ------------------------------------------------------------ back to the preset as it was saved
    unsigned looked = 0;
    bool changed = false; // since the preset was loaded: the reset icon lights up
    // the preset behind the side that shows, or -1 for one that was never saved (random or pasted)
    int savedAs() const
    {
        if (!sideB) return (int)preset;
        for (uint32_t i = 0; i < presetTotal(); ++i)
            if (morphName == presetName(i)) return (int)i;
        return -1;
    }
    bool isChanged() const
    {
        const int at = savedAs();
        if (at < 0) return false;
        float v[kParamCount];
        presetValues((uint32_t)at, v);
        for (uint32_t i = 0; i < kParamCount; ++i) {
            if (P(i).output || locked[i] || i == pMorph || i == pRandClose || i == pKeepFx || (sideB && isShared(i)))
                continue;
            if (std::fabs(v[i] - vals[i]) > 0.0005f * (P(i).max - P(i).min)) return true;
        }
        return false;
    }
    void resetSide()
    {
        const int at = savedAs();
        if (at < 0) {
            flash("this one was never saved");
            return;
        }
        for (Slot& s : slots) s.held = false;
        if (sideB) { // only the second sound: the first and the slider stay
            const OnA work(this);
            const std::vector<float> was(morphVals, morphVals + kParamCount);
            presetValues((uint32_t)at, morphVals);
            for (uint32_t i = 0; i < kParamCount; ++i)
                if (locked[i]) morphVals[i] = was[i];
            sendMorph(morphName);
        } else {
            const float m = vals[pMorph];
            loadPreset(at);
            if (m > 0) put(pMorph, m);
        }
        flash("reset to " + std::string(presetName((uint32_t)at)));
    }
    void put(uint32_t p, float v)
    {
        edit(p, true);
        setParam(p, v);
        edit(p, false);
    }

    // ------------------------------------------------------------ connections
    // keeps the list in step with the settings: new ones at the end, so nothing jumps about while you work
    void listSlots()
    {
        const std::string who = aName() + (sideB ? "/b" : "/a");
        if (who != slotsOf) {
            slots.clear();
            slotsOf = who;
        }
        for (Slot& s : slots)
            if (s.whole() && !s.link) s.amount = vals[s.param()];
        slots.erase(std::remove_if(slots.begin(), slots.end(),
                                   [&](const Slot& s) {
                                       return s.link == pVolEnv       ? vals[s.link] > 2.5f
                                              : s.link == pFilterFree ? vals[s.link] > 0.5f
                                              : s.link                ? vals[s.link] < 0.5f
                                                       : s.whole() && !s.held && std::fabs(s.amount) < 0.004f;
                                   }),
                    slots.end());
        const auto listed = [&](uint32_t p) {
            for (const Slot& s : slots)
                if (s.whole() && s.param() == p) return true;
            return false;
        };
        // first the two that every sound has: what opens the filter, and what makes the volume
        if (vals[pFilterFree] < 0.5f && !listed(pFilterFree))
            slots.insert(slots.begin(), Slot(kEnvOne, kDstCut, 0, pFilterFree));
        for (uint32_t e : {kSrcEnv3, kSrcEnv2})
            if (const uint32_t p = matParam(e, kDstCut);
                vals[pFilterFree] > 0.5f && std::fabs(vals[p]) > 0.004f && !listed(p))
                slots.insert(slots.begin(), Slot((int)e, kDstCut, vals[p], 0));
        if (vals[pVolEnv] < 2.5f && !listed(pVolEnv))
            slots.insert(slots.begin() + (slots.empty() || slots[0].dst != kDstCut ? 0 : 1),
                         Slot(kEnvOne, kDstAmp, 0, pVolEnv));
        for (Slot& s : slots)
            if (s.link == pVolEnv)
                s.src = envSource((int)std::lround(vals[pVolEnv]));
            else if (s.link == pFilterFree)
                s.amount = amount();
            else if (s.link)
                s.amount = asAmount(s.link);
        for (const Link& l : kLinks)
            if (vals[l.p] > 0.5f && !listed(l.p)) slots.push_back(Slot(l.src, l.dst, asAmount(l.p), l.p));
        for (const Word& w : kWords)
            for (uint32_t d = 0; d < kMatEvery; ++d) {
                const uint32_t p = matParam((uint32_t)w.src, d);
                if (std::fabs(vals[p]) > 0.004f && !listed(p)) slots.push_back(Slot(w.src, (int)d, vals[p], 0));
            }
        for (uint32_t d = 0; d < kMatEvery; ++d) // a controller some sounds use; the menus don't offer it
            if (std::fabs(vals[matParam(8, d)]) > 0.004f && !listed(matParam(8, d)))
                slots.push_back(Slot(8, (int)d, vals[matParam(8, d)], 0));
        slotTop = std::max(0, std::min(slotTop, (int)slots.size() + 1 - kSlotsShown));
    }
    // the fixed connections, as an amount of the matrix that does the same
    static float asAmount(uint32_t link)
    {
        switch (link) {
        case pCPitchCyc: return 0.25f;
        case pModDepthPress:
        case pModDepthCC2: return 2.f;
        case pCTimbrePress:
        case pCTimbreCC1: return 1.4f;
        default: return 0.8f;
        }
    }
    void unlink(int i) // it becomes an ordinary connection, to be changed like any other
    {
        Slot& s = slots[i];
        const float v = asAmount(s.link);
        put(s.link, 0.f);
        s.link = 0;
        s.amount = v;
        s.held = true;
        put(s.param(), v);
    }
    static constexpr int kEnvOne = 2, kDstCut = 6;
    static int envSource(int n) { return n == 0 ? kEnvOne : n == 1 ? (int)kSrcEnv2 : (int)kSrcEnv3; }
    static int envNumber(int src)
    {
        return src == kEnvOne ? 0 : src == (int)kSrcEnv2 ? 1 : src == (int)kSrcEnv3 ? 2 : -1;
    }
    // An envelope on the cutoff or the volume takes the place of the one that is there. The first opens the filter as
    // far as the cutoff says; the others lift it from the cutoff, so that dial changes over and the sound stays close.
    // False: this is an ordinary connection
    bool swapEnvelope(int src, int dst)
    {
        const int n = envNumber(src);
        if (n < 0 || (dst != kDstCut && dst != kDstAmp)) return false;
        if (dst == kDstAmp) {
            put(pVolEnv, (float)n);
        } else if (n == 0) {
            if (vals[pFilterFree] < 0.5f) return true;
            float top = 0;
            for (uint32_t e : {kSrcEnv2, kSrcEnv3}) {
                const uint32_t m = matParam(e, kDstCut);
                top += 0.6f * vals[m];
                if (vals[m] != 0) put(m, 0.f);
            }
            put(pFilterBase, vals[pCtrlLevel]);
            put(pCtrlLevel, clamp01(top));
            put(pEnvDown, clamp01(-top));
            put(pFilterFree, 0.f);
        } else {
            const uint32_t m = matParam((uint32_t)src, kDstCut),
                           other = matParam(n == 1 ? kSrcEnv3 : kSrcEnv2, kDstCut);
            if (vals[pFilterFree] > 0.5f) { // from one of the others to the other
                if (std::fabs(vals[m]) > 0.004f || std::fabs(vals[other]) < 0.004f) return false;
                put(m, vals[other]);
                put(other, 0.f);
            } else {
                put(m, std::max(-most(m), std::min(most(m), amount() / 0.6f)));
                put(pCtrlLevel, vals[pFilterBase]);
                put(pFilterFree, 1.f);
                put(pFilterBase, 0.f);
                put(pEnvDown, 0.f);
            }
        }
        slotsOf.clear(); // list them anew
        return true;
    }
    // How far the envelope moves the cutoff, -1 .. 1, whichever envelope it is. The first has two settings for it, up
    // and down, and one for where the filter stands; the others are in the matrix
    bool linked() const { return vals[pFilterFree] < 0.5f; }
    uint32_t amountParam() const // of the second or third; 0: neither
    {
        const uint32_t two = matParam(kSrcEnv2, kDstCut), three = matParam(kSrcEnv3, kDstCut);
        return std::fabs(vals[two]) > 1e-4f                     ? two
               : std::fabs(vals[three]) > 1e-4f                 ? three
               : lastPush && lastPushOf == aName() && !linked() ? lastPush
                                                                : 0;
    }
    uint32_t behind(const Ctl& c) const // the setting a control stands for
    {
        if (c.p != pEnvDown) return c.p;
        const uint32_t m = linked() ? 0 : amountParam();
        return m ? m : (uint32_t)pCtrlLevel;
    }
    float amount() const
    {
        if (blended) return blendedAmount;
        if (linked()) return vals[pCtrlLevel] - vals[pEnvDown];
        const uint32_t m = amountParam();
        return m ? vals[m] / most(m) : 0;
    }
    void takeAmount() // no envelope moves the filter: the first will
    {
        if (linked()) return;
        if (const uint32_t m = amountParam()) {
            lastPush = m; // still the one when it is at zero
            lastPushOf = aName();
            return;
        }
        put(pFilterBase, vals[pCtrlLevel]);
        put(pCtrlLevel, 0.f);
        put(pFilterFree, 0.f);
        slotsOf.clear();
    }
    void setAmount(float v)
    {
        if (linked()) {
            setParam(pCtrlLevel, std::max(0.f, v));
            setParam(pEnvDown, std::max(0.f, -v));
        } else if (const uint32_t m = amountParam()) {
            for (Slot& q : slots)
                if (q.whole() && !q.link && q.param() == m) q.held = true; // its row stays, also at zero
            setParam(m, v * most(m));
        }
    }
    bool pressAmount(float way, bool across, bool twice = false) // way: how far the mouse goes from none to all
    {
        const auto t = std::chrono::steady_clock::now();
        if (across) {
            twice = t - pressedAt < std::chrono::milliseconds(350);
            pressedAt = t;
        }
        takeAmount();
        if (twice) {
            setAmount(linked() && vals[pFilterBase] < 0.004f ? P(pCtrlLevel).def : 0.f);
            return true;
        }
        own = kPush;
        pushAcross = across;
        padW = way;
        ownFrom = amount();
        ownP = linked() ? (uint32_t)pCtrlLevel : amountParam();
        ownP2 = linked() ? (uint32_t)pEnvDown : ownP;
        edit(ownP, true);
        if (ownP2 != ownP) edit(ownP2, true);
        return false;
    }
    void freeFilter() // no envelope on it any more: it stands where the cutoff is, or was opened to
    {
        if (vals[pFilterBase] > 0.004f) put(pCtrlLevel, vals[pFilterBase]);
        put(pFilterFree, 1.f);
        put(pFilterBase, 0.f);
        put(pEnvDown, 0.f);
        lastPush = 0;
    }
    uint32_t lastPush = 0;
    std::string lastPushOf;
    bool pushAcross = false;
    bool taken(int src, int dst, int but) const
    {
        for (int i = 0; i < (int)slots.size(); ++i)
            if (i != but && !slots[i].link && slots[i].src == src && slots[i].dst == dst) return true;
        return false;
    }
    void change(int i, int src, int dst) // of a row
    {
        if (i < (int)slots.size() && ownEnvelope(slots[i])) { // one of the two that every sound has
            const uint32_t link = slots[i].link;
            const int here = link == pVolEnv ? kDstAmp : kDstCut;
            if (dst == here && envNumber(src) >= 0) {
                swapEnvelope(src, dst);
                return;
            }
            const bool there = dst == kDstCut   ? envNumber(src) == 0 && vals[pFilterFree] < 0.5f
                               : dst == kDstAmp ? envNumber(src) == (int)std::lround(vals[pVolEnv])
                                                : taken(src, dst, i);
            if (there) {
                flash(std::string(kSrcWords[src]) + " already moves " + place(dst), 2500);
                return;
            }
            if (link == pFilterFree) // it leaves: the volume follows the key, the cutoff stays put
                freeFilter();
            else
                put(link, 3.f);
            slots.erase(slots.begin() + i);
            i = (int)slots.size();
        } else if (i < (int)slots.size() && slots[i].link)
            unlink(i);
        if (src >= 0 && dst >= 0 && envNumber(src) >= 0) {
            const bool row = i < (int)slots.size() && slots[i].whole() && !slots[i].link;
            const uint32_t was = row ? slots[i].param() : 0;
            const bool same =
                row && envNumber(slots[i].src) > 0 && slots[i].dst == kDstCut && dst == kDstCut; // changed there
            if (swapEnvelope(src, dst)) {
                if (row && !same) put(was, 0.f);
                return;
            }
        }
        if (src >= 0 && dst == kDstAmp && envNumber(src) < 0) {
            flash("only an envelope makes the amp", 2500);
            return;
        }
        if (i >= (int)slots.size()) {
            slots.push_back(Slot());
            i = (int)slots.size() - 1;
        }
        if (src >= 0 && dst >= 0 && taken(src, dst, i)) {
            flash(std::string(kSrcWords[src]) + " already moves " + place(dst), 2500);
            return;
        }
        Slot& s = slots[i];
        const float v = s.amount;
        if (s.whole()) put(s.param(), 0.f);
        s.src = src;
        s.dst = dst;
        s.held = true;
        if (s.whole()) put(s.param(), std::max(-most(s.param()), std::min(most(s.param()), v)));
    }
    void connect(int src, uint32_t p)
    {
        armed = -1;
        const int d = assignDest(p);
        if (d < 0) return;
        listSlots();
        if (swapEnvelope(src, d)) {
            flash(std::string(kSrcWords[src]) + " to " + place(d), 2500);
            return;
        }
        const uint32_t m = matParam((uint32_t)src, (uint32_t)d);
        if (std::fabs(vals[m]) < 0.004f) put(m, 0.35f);
        if ((src == (int)kSrcSteps || src == (int)kSrcLevels) && !stepsOn()) put(pStOn, 1.f);
        flash(std::string(kSrcWords[src]) + " to " + place(d), 2500);
    }
    const Ctl* target(float x, float y) const
    {
        const Ctl* c = hit(x, y);
        return c && (c->t == Knob || c->t == FaderH) && assignDest(c->p) >= 0 && c->val != 1 ? c : nullptr;
    }
    static bool ownEnvelope(const Slot& s) { return s.link == pFilterFree || s.link == pVolEnv; }
    // the menus of the matrix
    void openPop(bool dst, int slot, float x, float y)
    {
        pop.open = true;
        pop.dst = dst;
        pop.item = false;
        pop.slot = slot;
        pop.hover = -1;
        pop.x = x;
        pop.y = y;
    }
    std::vector<int> popItems() const
    {
        std::vector<int> v;
        if (pop.item) {
            if (canType(pop.p)) v.push_back(kItType);
            v.push_back(kItReset);
            v.push_back(kItLock);
        } else if (!pop.dst && pop.slot < (int)slots.size() && slots[pop.slot].dst == kDstAmp)
            for (int n = 0; n < 3; ++n) v.push_back(envSource(n));
        else if (!pop.dst)
            for (const Word& w : kWords) v.push_back(w.src);
        else
            for (uint8_t d : kMatOrder)
                if (!dstIdle(d) && d != 36 && d != 37) v.push_back(d); // (36, 37: the second shape some sounds have)
        if (!pop.item && pop.dst) {
            v.insert(v.begin(), (int)kDstAmp);
            v.push_back((int)kDstPan);
            v.push_back((int)kDstPan + 1);
            for (uint32_t d = kDstMore; d < kMatEvery; ++d) v.push_back((int)d);
        }
        return v;
    }
    enum Item { kItType, kItReset, kItLock };
    std::string itemName(int i) const
    {
        switch (i) {
        case kItType: return "type value";
        case kItReset: return "reset";
        default: return locked[pop.p] ? "unlock" : "lock";
        }
    }
    static std::string ccName(int cc) { return "cc " + std::to_string(cc); }
    void doItem(int i, float x, float y)
    {
        const uint32_t p = pop.p;
        switch (i) {
        case kItType:
            typing = true;
            typeP = p;
            typed.clear();
            break;
        case kItReset:
            if (p == pMorph) ensureMorph();
            if (p == pEnvDown)
                setAmount(0);
            else
                put(p, p == pCtrlLevel ? P(p).def : initValue(p));
            remember();
            break;
        case kItLock:
            toggleLock(x, y);
            if (!locked[p]) { // the lock of its section held these too
                std::vector<uint32_t> v;
                connectionsOf(p, v);
                for (uint32_t q : v) locked[q] = false;
                sendLocks();
            }
            break;
        }
        repaint();
    }

    // ------------------------------------------------------------ locking a whole section
    // a section by its title: the controls on these pages, or if it has none of its own, the ones in this part of the
    // panel
    struct Module {
        const char* name;
        float x, y;
        int from, to;
        float box[4]; // left, top, right, bottom
    };
    static constexpr int kModules = 17;
    static const Module& module(int k)
    {
        static const Module m[kModules] = {{"OSC 1", 36, kT, kOsc1, kOsc1Opt, {}},
                                           {"OSC 2", 36, kT2, kOsc2, kOsc2Opt, {}},
                                           {"BLEND", 640, kT, 0, 0, {621, kR, 800, 494}},
                                           {"AMOUNT", 640, kT2, 0, 0, {621, 494, 800, kM}},
                                           {"SUB", 820, kT, 0, 0, {800, kR, 980, 494}},
                                           {"NOISE", 820, kT2, 0, 0, {800, 494, 980, kM}},
                                           {"ENV 1", 1006, kT, kEnv, kEnvOpt, {}},
                                           {"ENV 2", 1122, kT, kEnv2, kEnv2, {}},
                                           {"ENV 3", 1238, kT, kEnv3, kEnv3, {}},
                                           {"LFO", 1006, kT2, kLfo, kLfo, {}},
                                           {"CHAOS", 1092, kT2, kChaos, kChaos, {}},
                                           {"RANDOM", 1202, kT2, kRandom, kRandom, {}},
                                           {"FILTER", 1478, kT, 0, 0, {1454, kR, 1910, 494}},
                                           {"DRIVE", 1478, 524, 0, 0, {1454, 494, 1910, kM}},
                                           {"CYCLE", 36, kHead, 0, 0, {10, kM, 466, kZ}},
                                           {"STEPS", 492, kHead, 0, 0, {466, kM, 1454, kZ}},
                                           {"EFFECTS", 1478, kHead, 0, 0, {1454, kM, 1910, kZ}}};
        return m[k];
    }
    static bool inModule(const Ctl& c, const Module& m)
    {
        if (m.from) return (int)c.page >= m.from && (int)c.page <= m.to;
        const float x = c.x * kS, y = (c.y + kTopPad) * kS;
        return x > m.box[0] && x < m.box[2] && y > m.box[1] && y < m.box[3];
    }
    void connectionsOf(uint32_t p, std::vector<uint32_t>& v) const // so nothing new starts to move it either
    {
        if (const int d = assignDest(p); d >= 0)
            for (uint32_t s = 0; s < kMatRows; ++s) v.push_back(matParam(s, (uint32_t)d));
    }
    std::vector<uint32_t> moduleParams(int k) const
    {
        std::vector<uint32_t> v;
        for (const Ctl& c : ctls)
            if (c.t != Act && inModule(c, module(k)))
                for (uint32_t p : lockParams(c)) {
                    v.push_back(p);
                    connectionsOf(p, v);
                }
        if (!std::strcmp(module(k).name, "CYCLE")) // the pad, and what has no control of its own
            v.insert(v.end(), {pUncSpeed, pUncCycle, pUncWidth, pUncHeight, pCycShape2, pCycMix, pCycUni, pCycShapeQ});
        return v;
    }
    bool moduleLocked(int k) const
    {
        const std::vector<uint32_t> v = moduleParams(k);
        for (uint32_t p : v)
            if (!locked[p]) return false;
        return !v.empty();
    }
    int moduleAt(float X, float Y)
    {
        for (int k = 0; k < kModules; ++k) {
            const Module& m = module(k);
            if (matrixOpen && m.y > kM) continue;
            if (X > m.x - 26 && X < m.x + wide(m.name, 22) + 14 && std::fabs(Y - m.y) < 19) return k;
        }
        return -1;
    }
    void lockModule(int k)
    {
        const bool on = !moduleLocked(k);
        for (uint32_t p : moduleParams(k)) locked[p] = on;
        sendLocks();
        std::string s = module(k).name;
        for (char& ch : s) ch = (char)std::tolower(ch);
        flash(s + (on ? " locked" : " unlocked"));
        repaint();
    }
    // one padlock at the title; its controls then need none of their own
    bool whole[kModules] = {};
    void drawModuleLocks()
    {
        for (int k = 0; k < kModules; ++k) {
            whole[k] = moduleLocked(k);
            const Module& m = module(k);
            if (whole[k] && !(matrixOpen && m.y > kM)) icon(ICON(kPadlock), m.x - 13, m.y - 1, 17, kInk);
        }
    }
    void drawOwnLocks() // in the units of the shared parts
    {
        for (const Ctl& c : ctls) {
            if (!onPage(c)) continue;
            bool covered = false;
            for (int k = 0; k < kModules && !covered; ++k) covered = whole[k] && inModule(c, module(k));
            if (!covered) drawLock(c);
        }
    }

    // ------------------------------------------------------------ hardware knobs
    void startLearning()
    {
        openSetup(false);
        matrixOpen = false;
        learning = true;
        learnP = -1;
        if (links()) links()->last = -1;
    }
    void openSetup(bool on)
    {
        if (learning) { // finished: the list shows what there is now
            learning = false;
            on = true;
        }
        setup = matrixOpen = on;
    }
    static bool canLink(const Ctl& c) { return c.t != Act && !P(c.p).output; }
    // what a control is called where nothing around it helps: on the list, and while learning
    std::string fullName(uint32_t p) const
    {
        const int d = assignDest(p);
        if (p == pCtrlLevel && linked()) return "amount";
        if (d >= 0 && d < (int)kMatOld) return place(d);
        std::string n;
        for (char ch : plainName(p)) n += (char)std::tolower(ch);
        return n;
    }
    void followLinks() // several times a second: shows what the knobs moved, and learns
    {
        cx::Links* const l = links();
        if (!l) return;
        l->panelOnly = sideB;
        if (++ticks == 12 && !sideB) // moves from before the panel was opened
            if (const cx::Engine* e = complexEngine(getPluginInstancePointer()))
                for (int cc = 0; cc < 128; ++cc)
                    if (const int p = l->to[cc]; p >= 0) follow((uint32_t)p, e->base[p]);
        if (ticks < 12)
            for (auto& w : l->waiting) w = -1;
        else
            for (int cc = 0; cc < 128; ++cc)
                if (const int val = l->waiting[cc].exchange(-1), p = l->to[cc]; val >= 0 && p >= 0)
                    follow((uint32_t)p, cx::linkValue((uint32_t)p, val));
        const int cc = l->last.exchange(-1);
        if (learning && learnP >= 0 && cc >= 0) {
            l->link(cc, (uint32_t)learnP);
            writeLinks(*l);
            flash(ccName(cc) + " to " + fullName((uint32_t)learnP));
            learnP = -1;
            repaint();
        }
    }
    int ticks = 0;
    float menuX = 0, menuY = 0; // where the menu of a control was asked for
    void follow(uint32_t p, float v)
    {
        if (drag || own != kNone || std::fabs(vals[p] - v) < 1e-5f) return;
        if (p == pMorph) ensureMorph();
        put(p, v);
        for (const Ctl& c : ctls)
            if (c.p == p && onPage(c) && c.t != Act) {
                see(&c);
                break;
            }
        repaint();
    }
    void uiIdle() override
    {
        ComplexUI::uiIdle();
        followLinks();
        if (typing) repaint();
    }

    // ------------------------------------------------------------ typing a value
    bool canType(uint32_t p) const
    {
        if (p == pEnvDown) return false;
        for (const Ctl& c : ctls)
            if (c.p == p && (c.t == Knob || c.t == FaderH || c.t == StepBar)) return true;
        return false;
    }
    std::string shownAt(uint32_t p, float v) // what the screen says when the control is there
    {
        const float was = vals[p];
        vals[p] = v;
        std::string s = p >= pStLev1 && p <= pStLev8 ? pct(v) : p >= pStep1 && p <= pStep8 ? pct(v) : brief(p);
        vals[p] = was;
        return s;
    }
    static bool number(std::string s, float& v, std::string& unit)
    {
        for (char& ch : s) ch = ch == ',' ? '.' : (char)std::tolower(ch);
        char* end = nullptr;
        v = std::strtof(s.c_str(), &end);
        if (end == s.c_str()) return false;
        unit.clear();
        for (; *end; ++end)
            if (*end != ' ') unit += *end;
        return unit.find('/') == std::string::npos;
    }
    static int unitKind(const std::string& u) // time, speed, or its own
    {
        if (u.empty()) return 0;
        if (u == "s" || u == "sec" || u == "ms") return 1;
        return u == "hz" || u == "k" || u == "khz" ? 2 : 3;
    }
    static float unitSize(const std::string& u) // thousandths for times, plain for the rest
    {
        return u == "s" || u == "sec" || u == "k" || u == "khz" ? 1000.f : 1.f;
    }
    // finds the place where the control says what was typed; the nearest there is, for a number
    bool typedValue(uint32_t p, const std::string& text, float& out)
    {
        const ParamInfo& i = P(p);
        const float top = p == pGateShape ? kGateEnvTop : i.max;
        const int n = i.kind == kCont ? 4000 : (int)std::lround(top - i.min);
        const auto at = [&](float k) { return i.min + (top - i.min) * k / (float)n; };
        const auto low = [](std::string s) {
            std::string o;
            for (char ch : s)
                if (ch != ' ') o += (char)std::tolower(ch);
            return o;
        };
        float want = 0, best = 1e30f;
        std::string unit, now;
        float ignored;
        const bool isNumber = number(text, want, unit);
        if (unit.empty() && number(shownAt(p, vals[p]), ignored, now)) unit = now; // no unit: the one on the screen
        want *= unitSize(unit);
        const int kind = unitKind(unit);
        const std::string asked = unit;
        int first = -1, last = -1;
        bool exact = false;
        for (int k = 0; k <= n; ++k) {
            const std::string s = shownAt(p, at((float)k));
            float d;
            if (low(s) == low(text)) { // as it is written, like 1/8
                if (!exact) first = k;
                exact = true;
                last = k;
                continue;
            }
            if (exact || !isNumber || !number(s, d, now)) continue;
            const int is = unitKind(now);
            d *= unitSize(now);
            if (is + kind == 3 && is && kind) // a time for a speed, or the other way round
                d = d > 0 ? 1000.f / d : 1e9f;
            else if (kind && is != kind)
                continue;
            else if (kind == 3 && now != asked)
                continue;
            d = std::fabs(d - want);
            if (d < best - 1e-6f)
                best = d, first = last = k;
            else if (d < best + 1e-6f && k == last + 1)
                last = k;
        }
        if (first < 0) return false;
        // the ends of the range are ends, not the middle of what looks the same as them
        out = first == 0 && last < n ? at(0) : last == n && first > 0 ? at((float)n) : at((float)(first + last) * 0.5f);
        if (i.kind != kCont) out = std::round(out);
        return true;
    }
    bool onKeyboard(const KeyboardEvent& ev) override
    {
        if (learning && ev.press && ev.key == kKeyEscape) {
            learning = false;
            repaint();
            return true;
        }
        if (!typing) return ComplexUI::onKeyboard(ev);
        if (!ev.press) return playKey(ev), true;
        if (ev.key == kKeyEscape)
            typing = false;
        else if (ev.key == kKeyBackspace || ev.key == kKeyDelete) {
            if (!typed.empty()) typed.pop_back();
        } else if (ev.key == kKeyEnter) {
            typing = false;
            float v;
            if (typed.empty()) {
            } else if (typedValue(typeP, typed, v)) {
                before = now();
                if (typeP == pMorph) ensureMorph();
                put(typeP, v);
                remember();
            } else
                flash("not a value");
        }
        repaint();
        return true;
    }
    bool onCharacterInput(const CharacterInputEvent& ev) override
    {
        if (!typing) return ComplexUI::onCharacterInput(ev);
        if (!repeatedChar(ev.character) && ev.character >= 32 && ev.character < 127 && typed.size() < 12)
            typed += (char)ev.character;
        repaint();
        return true;
    }

    // ------------------------------------------------------------ the settings page
    static constexpr int kLinksShown = 14;
    std::vector<int> linkList() const
    {
        std::vector<int> v;
        if (const cx::Links* l = links())
            for (int cc = 0; cc < 128; ++cc)
                if (l->to[cc] >= 0) v.push_back(cc);
        return v;
    }
    static float linkX(int k) { return 36 + (k / 7) * 470.f; }
    static constexpr float kSkinX = 1240;
    static constexpr int kSkins = 2;
    static int skinAt(int k)
    {
        static const int s[kSkins] = {kSkinDark, kSkinLight};
        return s[k];
    }
    bool setupPress(float X, float Y)
    {
        if (inside(X, Y, 30, kP, 130, 30)) {
            startLearning();
            return true;
        }
        for (int k = 0; k < kSkins; ++k)
            if (inside(X, Y, kSkinX - 8, slotY(k) - 20, 260, 40)) {
                setSkin(skinAt(k));
                return true;
            }
        const std::vector<int> v = linkList();
        for (int k = 0; k < kLinksShown && k + linkTop < (int)v.size(); ++k)
            if (inside(X, Y, linkX(k) + 390, slotY(k) - 20, 40, 40)) {
                links()->to[v[(size_t)(k + linkTop)]] = -1;
                writeLinks(*links());
                return true;
            }
        return true;
    }
    void drawSetup()
    {
        toggle(36, kP + 14, false, "midi learn");
        const std::vector<int> v = linkList();
        linkTop = std::max(0, std::min(linkTop, (int)v.size() - kLinksShown));
        for (int k = 0; k < kLinksShown && k + linkTop < (int)v.size(); ++k) {
            const int cc = v[(size_t)(k + linkTop)];
            const float x = linkX(k), y = slotY(k);
            rule(x, y + 28, x + 424, y + 28, kNow.row, 1.5f);
            words(x, y, ccName(cc), 19, kDim, ALIGN_LEFT);
            words(x + 110, y, cut(fullName((uint32_t)links()->to[cc]), 270, 19), 19, kInk, ALIGN_LEFT);
            icon(ICON(kCross), x + 410, y, 22, kDim);
        }
        words(kSkinX, kP + 14, "skin", 19, kDim, ALIGN_LEFT);
        for (int k = 0; k < kSkins; ++k) {
            lamp(kSkinX, slotY(k), skin == skinAt(k));
            std::string n = skinName(skinAt(k));
            for (char& ch : n) ch = (char)std::tolower(ch);
            words(kSkinX + 21, slotY(k), n, 20, skin == skinAt(k) ? kInk : kDim, ALIGN_LEFT);
        }
    }
    // a line round everything a knob can turn, and on it the knob that does
    void drawLearning()
    {
        for (const Ctl& c : ctls) {
            if (!onPage(c) || !canLink(c)) continue;
            const float x = c.x * kS, y = (c.y + kTopPad) * kS, a = c.a * kS;
            const int cc = links() ? links()->of(behind(c)) : -1;
            const bool picked = learnP == (int)behind(c);
            if (!picked && cc < 0 && c.t != Knob && c.t != FaderH && c.t != StepBar) continue; // they work, quietly
            const float w = c.label ? wide(c.label, 20) : 0;
            float cx = x, cy = y;
            beginPath();
            switch (c.t) {
            case Knob:
                if (upright(c))
                    rect(x - 25, y - a - 14, 50, a * 2 + 28);
                else
                    circle(x, y, a + 9);
                break;
            case FaderH:
                rect(x - 14, y - 24, a + 28, 48);
                cx = x + a * 0.5f;
                break;
            case StepBar:
                rect(x + kStepMid - 25, y - 14, 50, a + 28);
                cx = x + kStepMid;
                cy = y + a * 0.5f;
                break;
            case Radio:
            case Lamp:
            case Led:
                rect(x - 8, y - 15, c.t == Radio ? (c.label ? w + 38 : 64) : w + 54, 30);
                cx = x + 20;
                break;
            default: rect(x - a - 4, y - 18, a * 2 + 8, 36); break;
            }
            strokeColor(picked || cc >= 0 ? kGreen : kNow.faint);
            strokeWidth(picked ? 5.f : 1.5f);
            stroke();
            if (cc >= 0 && c.t != Radio) {
                const std::string s = ccName(cc);
                const float tw = wide(s, 16) + 12;
                box(cx - tw * 0.5f, cy - 11, tw, 22, kGreen, 3);
                words(cx, cy, s, 16, Color(255, 255, 255));
            }
        }
    }
    static constexpr float kPopW = 212, kPopH = 32;
    static constexpr int kPopRows = 12;
    void popBox(float& x, float& y, float& w, float& h) const
    {
        const int n = (int)popItems().size();
        w = kPopW * (float)((n + kPopRows - 1) / kPopRows) + 8;
        h = kPopH * (float)std::min(n, kPopRows) + 8;
        x = std::min(pop.x, 1908 - w);
        y = std::min(pop.y, 1198 - h);
    }
    int popAt(float X, float Y) const
    {
        float x, y, w, h;
        popBox(x, y, w, h);
        if (!inside(X, Y, x + 4, y + 4, w - 8, h - 8)) return -1;
        const int i = (int)((X - x - 4) / kPopW) * kPopRows + (int)((Y - y - 4) / kPopH);
        return i < (int)popItems().size() ? i : -1;
    }
    static float slotX(int k) { return 36 + (k / 7) * 954.f; }
    static float slotY(int k) { return kP + 62 + (k % 7) * 52.f; }
    // a source dropped on the list: on a connection it takes it over, on the free row it starts a new one
    int rowUnder(float X, float Y) const
    {
        if (!matrixOpen || setup || Y < kM + 60) return -1;
        for (int k = 0; k < kSlotsShown; ++k)
            if (inside(X, Y, slotX(k), slotY(k) - 28, 900, 56)) return std::min(k + slotTop, (int)slots.size());
        return (int)slots.size();
    }
    void dropOnRow(int src, int i)
    {
        listSlots();
        i = std::min(i, (int)slots.size());
        if (i < (int)slots.size()) {
            if (slots[i].src != src) change(i, src, slots[i].dst);
            return;
        }
        change(i, src, -1);
        const int k = i - slotTop;
        if (i < (int)slots.size() && k >= 0 && k < kSlotsShown) openPop(true, i, slotX(k) + 620, slotY(k) + 22);
    }
    bool matrixPress(float X, float Y)
    {
        listSlots();
        for (int k = 0; k < kSlotsShown; ++k) {
            const int i = k + slotTop;
            const float x = slotX(k), y = slotY(k);
            if (!inside(X, Y, x, y - 28, 900, 56)) continue;
            const bool used = i < (int)slots.size();
            if (!used && i > (int)slots.size()) return true; // the next free row first
            if (X < x + 180)
                openPop(false, i, x, y + 22);
            else if (inside(X, Y, x + 578, y - 20, 36, 40)) { // the picker
                pick = i;
                carried = false;
                fromX = carryX = X;
                fromY = carryY = Y;
            } else if (inside(X, Y, x + 616, y - 20, 234, 40))
                openPop(true, i, x + 620, y + 22);
            else if (used && X > x + 855) {
                if (slots[i].link == pFilterFree)
                    freeFilter();
                else if (slots[i].whole())
                    put(slots[i].param(), slots[i].link == pVolEnv ? 3.f : 0.f);
                slots.erase(slots.begin() + i);
            } else if (used && slots[i].whole() && slots[i].link != pVolEnv && X > x + 180 && X < x + 510) {
                if (slots[i].link == pFilterFree) { // the same as the dial
                    ownX = X;
                    ownY = Y;
                    if (pressAmount(155, true)) return true;
                    if (std::fabs(X - (x + 345 + ownFrom * 155)) > 16)
                        setAmount(ownFrom = std::max(-1.f, std::min(1.f, (X - x - 345) / 155)));
                    return true;
                }
                if (slots[i].link) unlink(i);
                own = kAmount;
                ownSlot = i;
                ownP = slots[i].param();
                slots[i].held = true;
                const auto t = std::chrono::steady_clock::now();
                const bool twice = t - pressedAt < std::chrono::milliseconds(350);
                pressedAt = t;
                if (twice) {
                    put(ownP, 0.f);
                    own = kNone;
                    return true;
                }
                edit(ownP, true);
                ownFrom = vals[ownP];
                ownX = X;
                const float cap = x + 345 + ownFrom * 155 / most(ownP);
                if (std::fabs(X - cap) > 16) { // pressed beside the cap: it comes to the mouse
                    ownFrom = std::max(-1.f, std::min(1.f, (X - x - 345) / 155)) * most(ownP);
                    setParam(ownP, ownFrom);
                }
            }
            return true;
        }
        return true;
    }

    // ------------------------------------------------------------ amounts on the control itself
    // every connection is a dot in the source's colour in the gap under its dial: drag it for the amount. The ring does
    // the same for the strongest one
    struct Handle {
        int src = -1, dst = -1;
        Handle() {}
        Handle(int s, int d) : src(s), dst(d) {}
        bool on() const { return src >= 0; }
        bool operator==(const Handle& o) const { return src == o.src && dst == o.dst; }
    };
    Handle hot; // under the mouse, or being dragged
    std::vector<int> sourcesOf(int dst) const
    {
        std::vector<int> v;
        for (int a = 0; a < (int)kMatRows; ++a)
            if (std::fabs(vals[matParam((uint32_t)a, (uint32_t)dst)]) > 0.004f ||
                (own == kHandle && hot == Handle{a, dst}))
                v.push_back(a);
        return v;
    }
    static constexpr float kDotR = 8.f;
    static void dotAt(const Ctl& c, int k, int n, float& x, float& y)
    {
        if (upright(c)) { // one above the other beside it
            x = c.x * kS - kSide;
            y = (c.y + kTopPad) * kS + c.a * kS - (float)k * 16;
            return;
        }
        const float step = n < 4 ? 19.f : 48.f / (float)(n - 1);
        x = c.x * kS + ((float)k - 0.5f * (float)(n - 1)) * step;
        y = (c.y + kTopPad) * kS + c.a * kS * 0.95f;
    }
    Handle handleAt(float X, float Y) const
    {
        for (const Ctl& c : ctls) {
            const int d = c.t == Knob || c.t == FaderH ? assignDest(c.p) : -1;
            if (d < 0 || !onPage(c)) continue;
            const float x = c.x * kS, y = (c.y + kTopPad) * kS, a = c.a * kS;
            const std::vector<int> v = sourcesOf(d);
            if (v.empty()) continue;
            int strongest = v[0];
            for (int q : v)
                if (std::fabs(vals[matParam((uint32_t)q, (uint32_t)d)]) >
                    std::fabs(vals[matParam((uint32_t)strongest, (uint32_t)d)]))
                    strongest = q;
            if (c.t == FaderH) {
                if (inside(X, Y, x - 6, y - 33, a + 12, 14)) return {strongest, d};
                continue;
            }
            for (int k = 0; k < (int)v.size(); ++k) {
                float dx, dy;
                dotAt(c, k, (int)v.size(), dx, dy);
                if (std::hypot(X - dx, Y - dy) < 10) return {v[(size_t)k], d};
            }
            if (upright(c)) {
                if (inside(X, Y, x - kSide - 7, y - a - 6, 13, a * 2 + 12)) return {strongest, d};
                continue;
            }
            const float far = std::hypot(X - x, Y - y);
            if (far > a + 5 && far < a + 17 && (Y < y || std::fabs(X - x) > a * 0.62f)) return {strongest, d};
        }
        return {};
    }
    const Ctl* ctlOf(int dst) const
    {
        for (const Ctl& c : ctls)
            if ((c.t == Knob || c.t == FaderH) && onPage(c) && assignDest(c.p) == dst) return &c;
        return nullptr;
    }
    static float most(uint32_t p) { return P(p).max; } // the amount that is called 100%
    static uint32_t paramOf(Handle h) { return matParam((uint32_t)h.src, (uint32_t)h.dst); }
    std::string sayHandle(Handle h) const
    {
        char b[16];
        std::snprintf(b, sizeof(b), "%+d%%", (int)std::lround(vals[paramOf(h)] * 100 / most(paramOf(h))));
        return std::string(kSrcWords[h.src]) + " to " + place(h.dst) + "  " + b;
    }
    // how far one source alone can take a control
    void reachOf(Handle h, float& lo, float& hi) const
    {
        const float amt = vals[paramOf(h)];
        lo = hi = 0;
        if (h.src == (int)kSrcSteps) {
            for (int k = 0; k < (int)std::lround(vals[pStLen]); ++k) {
                const float q = 0.5f * amt * vals[pStep1 + k];
                lo = std::min(lo, q);
                hi = std::max(hi, q);
            }
            return;
        }
        const float k = 0.5f * std::fabs(amt) * (h.src == 0 ? 2.f * vals[pCycHeight] : 1.f);
        const bool both = (h.src == 0 && vals[pCycUni] < 0.5f && vals[pCycOnce] < 0.5f) ||
                          (h.src == 1 && vals[pXlfoOnce] < 0.5f) || h.src == 3 || h.src == 4;
        if (both || amt > 0) hi = k;
        if (both || amt < 0) lo = -k;
    }

    // ------------------------------------------------------------ the screen follows what you do
    static int seeOf(const Ctl& c)
    {
        switch (c.p) {
        case pBlend:
        case pBlendSrc:
        case pNoise:
        case pSub:
        case pSubOct:
        case pSubTone:
        case pVDrive:
        case pVDriveType:
        case pVDriveTone:
        case pVDriveMix: return kSeeSound;
        case pModDepth:
        case pModFM:
        case pModAM:
        case pQuantize:
        case pScale:
        case pScaleRoot:
        case pCPitchKey:
        case pCShapeTgt: return kSeeOsc1;
        case pModRange:
        case pModQuantize:
        case pModWave:
        case pModSync:
        case pModPitchStep:
        case pModShape: return kSeeOsc2;
        case pFilterKind:
        case pFilterBase:
        case pEnvDown:
        case pCtrlLevel:
        case pLpgRes:
        case pKeyTrack:
        case pParallel:
        case pFoldMix:
        case pLpgMode: return kSeeFilter;
        case pGateAttack:
        case pVactrol: return kSeeEnv;
        case pRandSlew: return kSeeRandom;
        default: break;
        }
        switch (c.page) {
        case kOsc1:
        case kOsc1Opt: return kSeeOsc1;
        case kOsc2:
        case kOsc2Opt: return kSeeOsc2;
        case kEnv:
        case kEnvSw:
        case kEnvOpt: return kSeeEnv;
        case kEnv2: return kSeeEnv2;
        case kEnv3: return kSeeEnv3;
        case kLoop:
        case kLoopMain: return kSeeLoop;
        case kLfo: return kSeeLfo;
        case kSteps:
        case kStepsOne:
        case kStepsTwo:
        case kStepsSw:
        case kStepsLevel:
        case kStepsOpt: return kSeeSteps;
        case kChaos: return kSeeChaos;
        default: return kSeeSound;
        }
    }
    void see(const Ctl* c)
    {
        seen = c;
        seeing = seeOf(*c);
        seenAt = std::chrono::steady_clock::now();
    }
    void seePage(int page)
    {
        seen = nullptr;
        seeing = page;
        seenAt = std::chrono::steady_clock::now();
    }
    std::string nameOf(const Ctl& c) const
    {
        if (c.p == pFxSize || c.p == pFx2Size) return fxSizeName(c.p);
        if (fxAdvIndex(c.p) >= 0 && c.t == Knob)
            if (const char* n = fxAdvName((int)vals[c.p >= pFx2Decay ? pFx2Type : pFxType], fxAdvIndex(c.p))) return n;
        return c.label ? c.label : "";
    }
    std::string reading() const // the control and its value, for the top right of the screen
    {
        if (hot.on()) return sayHandle(hot);
        if (!seen && !(over && seeing == kSeeSound)) {
            static const char* const page[] = {"",    "",      "",       "filter", "env 1", "cycle",
                                               "lfo", "chaos", "random", "steps",  "env 2", "env 3"};
            return page[seeing];
        }
        const Ctl& c = seen ? *seen : *over;
        const std::string n = nameOf(c);
        switch (c.t) {
        case Knob:
            if (c.p == pBlend)
                return "osc 1  " + pct(vals[pBlend]) + "    " + blendWord() + "  " + pct(1 - vals[pBlend]);
            if (c.p == pEnvDown) {
                char b[24];
                std::snprintf(b, sizeof(b), "amount  %+d%%", (int)std::lround(100 * amount()));
                return b;
            }
            if (c.p == pTune) return "tune  " + formatValue(pTune);
            if (c.p == pVAnalog) return "analog  " + pct(vals[c.p]);
            if (c.p == pVolume) return "output  " + pct(vals[c.p]);
            if (c.page >= kFx)
                return fxWord(c.p == pFx2Mix || c.p == pFx2Size || (c.p >= pFx2Decay && c.p <= pFx2Freeze)) + " " + n +
                       "  " + brief(c.p);
            return n + "  " + brief(c.p);
        case FaderH: return n + "  " + brief(c.p);
        case StepBar: return (c.val < 8 ? "step " : "level ") + std::to_string(c.val % 8 + 1) + "  " + pct(vals[c.p]);
        case Led:
        case Lamp:
            if (c.p == pFxOrder) return vals[pFxOrder] > 0.5f ? "order  fx2 > fx1" : "order  fx1 > fx2";
            if (n.empty()) return "";
            return n + ((vals[c.p] > 0.5f) != (c.val == 1) ? "  on" : "  off");
        case Num:
            if (c.label) return n + "  " + brief(c.p);
            return countText(c.p, (int)std::lround(vals[c.p]));
        case Drop: return dropText(c, c.val == 0 ? fxFamily((int)vals[c.p]) : (int)std::lround(vals[c.p]));
        default: return n;
        }
    }

    // ------------------------------------------------------------ the mouse
    bool covered() const { return menuOpen || ctxOpen || dropOpen; }
    bool looping() const { return gateZone(vals[pGateShape]) == 2; }
    bool pressing() const { return gateZone(vals[pGateShape]) == 1; }
    void gateMode(float pos) // loop and pressure are places past the shapes; switching off goes back to the shape
    {
        if (gateZone(vals[pGateShape]) == 0) lastEnv = vals[pGateShape];
        put(pGateShape, std::fabs(vals[pGateShape] - pos) < 0.04f ? lastEnv : pos);
    }

    bool onMouse(const MouseEvent& ev) override
    {
        const float sc = evScale(), x = ev.pos.getX() / sc, y = ev.pos.getY() / sc - kTopPad, X = x * kS,
                    Y = (y + kTopPad) * kS;
        if (ev.button == kMouseButtonRight) {
            if (pop.open) {
                if (ev.press) pop.open = false;
                return true;
            }
            if (ev.press && !covered())
                if (const Handle h = handleAt(X, Y); h.on()) {
                    before = now();
                    put(paramOf(h), 0.f);
                    hot = {};
                    remember();
                    return true;
                }
            if (ev.press && !covered() && overUnsure(X, Y)) {
                before = now();
                clearUnsure();
                remember();
                return true;
            }
            if (ev.press && !covered() && !naming)
                if (const int k = moduleAt(X, Y); k >= 0) {
                    lockModule(k);
                    return true;
                }
            if (ev.press && !covered() && !naming && !inLcd(x, y)) {
                const Ctl* c = hit(x, y);
                if (!c || c->t == Act || lockParams(*c).empty()) return true;
                typing = false;
                if (learning) { // takes the knob off it
                    if (links()) links()->forget(c->p), writeLinks(*links());
                    repaint();
                    return true;
                }
                openPop(false, 0, X + 4, Y + 4);
                pop.item = true;
                pop.p = c->p;
                menuX = x;
                menuY = y;
                hideTip();
                repaint();
                return true;
            }
            const bool bar = !covered() && inLcd(x, y), r = ComplexUI::onMouse(ev);
            if (bar && ctxOpen) ctxX = x;
            return r;
        }
        if (ev.button != 1) return ComplexUI::onMouse(ev);
        if (!ev.press) {
            if (own != kNone) {
                endOwn();
                remember();
                return true;
            }
            if (pick >= 0) { // on a control: that is where this row goes
                const int i = pick;
                pick = -1;
                if (!carried) {
                    const int k = i - slotTop;
                    openPop(true, i, slotX(k) + 620, slotY(k) + 22);
                } else if (const Ctl* c = target(x, y)) {
                    const int src = i < (int)slots.size() ? slots[i].src : -1, was = (int)slots.size();
                    change(i, src, assignDest(c->p));
                    const int k = i - slotTop;
                    if (src < 0 && i >= was && i < (int)slots.size()) openPop(false, i, slotX(k), slotY(k) + 22);
                }
                repaint();
                return true;
            }
            if (carry >= 0) {
                const int s = carry;
                carry = -1;
                if (carried) {
                    if (const int i = rowUnder(X, Y); i >= 0)
                        dropOnRow(s, i);
                    else if (const Ctl* c = target(x, y))
                        connect(s, c->p);
                } else
                    clickWord(s);
                repaint();
            }
            const bool r = ComplexUI::onMouse(ev);
            remember();
            return r;
        }
        before = now();
        hideTip();
        typing = false;
        if (pop.open) {
            const int i = popAt(X, Y);
            pop.open = false;
            if (i >= 0 && pop.item)
                doItem(popItems()[i], menuX, menuY);
            else if (i >= 0) {
                const bool have = pop.slot < (int)slots.size();
                const int v = popItems()[i], src = have ? slots[pop.slot].src : -1,
                          dst = have ? slots[pop.slot].dst : -1;
                pop.dst ? change(pop.slot, src, v) : change(pop.slot, v, dst);
            }
            repaint();
            return true;
        }
        if (covered()) return ComplexUI::onMouse(ev);
        if (naming && !inLcd(x, y)) finishNaming();
        repaint();
        // the top bar
        if (Y < kTopH) {
            if (inside(X, Y, 490, 0, 46, kTopH)) return press(kPrevious);
            if (inside(X, Y, 538, 0, 50, kTopH)) return press(kFollowing);
            static const int top[5] = {kSave, kReset, kUndo, kRedo, kCog};
            for (int k = 0; k < 5; ++k)
                if (inside(X, Y, kTopIcons + (k - 0.5f) * kTopStep, 0, kTopStep, kTopH)) return press(top[k]);
        }
        for (int k = 0; k < kSections; ++k)
            if (optionShown(k) && std::fabs(X - kOptX[k][0]) < 20 && std::fabs(Y - kOptX[k][1]) < 20) {
                opt[k] = !opt[k];
                return true;
            }
        if (learning)
            if (const Ctl* c = hit(x, y); c && canLink(*c)) {
                learnP = learnP == (int)behind(*c) ? -1 : (int)behind(*c);
                if (links()) links()->last = -1;
                return true;
            }
        // the sources
        if (const int s = wordAt(X, Y); s >= 0) {
            carry = s;
            carried = false;
            fromX = X;
            fromY = Y;
            return true;
        }
        if (Y > kHead - 24 && Y < kHead + 26) {
            const float mx = matrixOpen ? 1052.f : 1322.f; // the word
            if (setup) {
                if (X > 1850 || X < 170) setup = matrixOpen = false;
                return true;
            }
            if ((X > mx - 6 && X < mx + 64) ||
                (matrixOpen && (X > 1850 || X < 140))) { // the word, the cross, the title
                matrixOpen = !matrixOpen;
                return true;
            }
        }
        if (armed >= 0) {
            const int s = armed;
            armed = -1;
            if (const Ctl* c = target(x, y)) {
                connect(s, c->p);
                return true;
            }
        }
        if (matrixOpen && Y > kM + 60) return setup ? setupPress(X, Y) : matrixPress(X, Y);
        // the pictures: drag in them
        if (padAt(X, Y)) return true;
        if (overUnsure(X, Y)) {
            const auto at = std::chrono::steady_clock::now();
            const bool twice =
                pressedOn == nullptr && ownP == pUncSpeed && at - pressedAt < std::chrono::milliseconds(350);
            pressedAt = at;
            pressedOn = nullptr;
            seePage(kSeeLoop);
            if (twice) { // a double-click puts it back in the middle
                clearUnsure();
                return true;
            }
            own = kUnsure;
            ownP = pUncSpeed;
            for (int k = 0; k < 4; ++k) edit(unsure(k), true);
            moveUnsure(X, Y);
            return true;
        }

        const auto t = std::chrono::steady_clock::now();
        if (const Handle h = handleAt(X, Y); h.on()) {
            const uint32_t p = paramOf(h);
            const bool again = ownP == p && t - pressedAt < std::chrono::milliseconds(350);
            pressedAt = t;
            pressedOn = nullptr;
            ownP = p;
            if (again) { // a double-click takes the connection away
                hot = {};
                put(p, 0.f);
                return true;
            }
            hot = h;
            message.clear();
            own = kHandle;
            ownY = Y;
            ownFrom = vals[p];
            seePage(kSeeSound);
            if (const Ctl* c = ctlOf(h.dst)) seeing = seeOf(*c);
            edit(p, true);
            return true;
        }
        const Ctl* c = hit(x, y);
        if (!c) return ComplexUI::onMouse(ev);
        const bool twice = c == pressedOn && t - pressedAt < std::chrono::milliseconds(350);
        pressedAt = t;
        pressedOn = c;
        see(c);
        if (c->t == Act) return act(c->val);
        if (c->t == FaderH) { // the cap comes to the mouse
            if (c->p == pMorph) ensureMorph();
            if (twice) {
                put(c->p, P(c->p).def);
                return true;
            }
            own = kSlider;
            pressedOn = c;
            ownP = c->p;
            edit(ownP, true);
            const float v = c->val < 0 ? 1 - vals[c->p] : vals[c->p], len = c->a * kS;
            ownX = X;
            ownFrom = v;
            if (std::fabs(X - c->x * kS - v * len) > 18) {
                ownFrom = clamp01((X - c->x * kS) / len);
                setParam(ownP, c->val < 0 ? 1 - ownFrom : ownFrom);
            }
            showValue(ownP);
            return true;
        }
        if (c->p == pFilterBase && twice) {
            put(pFilterBase, initValue(pFilterBase));
            return true;
        }
        if (c->p == pEnvDown) {
            ownX = X;
            ownY = Y;
            pressAmount(200, false, twice);
            return true;
        }
        if (upright(*c)) { // here too
            if (twice) {
                put(c->p, P(c->p).def);
                return true;
            }
            own = kLift;
            ownP = c->p;
            ownY = Y;
            ownFrom = vals[ownP];
            edit(ownP, true);
            const float a = c->a * kS, y0 = (c->y + kTopPad) * kS;
            if (std::fabs(y0 + a - 2 * a * ownFrom - Y) > 14) {
                ownFrom = clamp01((y0 + a - Y) / (2 * a));
                setParam(ownP, ownFrom);
            }
            return true;
        }
        if (c->t == Knob && c->val < 0) { // blend: left is osc 1, which the engine counts from the other end
            if (twice) {
                put(c->p, P(c->p).def);
                return true;
            }
            own = kTurn;
            ownP = c->p;
            ownY = Y;
            ownFrom = vals[ownP];
            edit(ownP, true);
            return true;
        }
        if (c->t == Knob && c->p == pGateShape && gateZone(vals[pGateShape]) != 0) put(pGateShape, lastEnv);
        const bool r = ComplexUI::onMouse(ev);
        return r;
    }
    // The pad between the four dials of the cycle. Its corners are those dials: pulled toward one, the dot makes that
    // one change by itself from cycle to cycle. In the middle nothing does.
    static constexpr float kUnX = 245, kUnY = 975, kUnR = 74, kUnIn = 42; // middle, half its size, how far the dot goes
    bool overUnsure(float X, float Y) const
    {
        return shown(kLoopMain) && std::fabs(X - kUnX) < kUnR && std::fabs(Y - kUnY) < kUnR;
    }
    static uint32_t unsure(int corner) // speed, shape, tilt, depth
    {
        static const uint32_t p[4] = {pUncSpeed, pUncCycle, pUncWidth, pUncHeight};
        return p[corner];
    }
    static float cornerX(int k) { return k & 1 ? 1.f : -1.f; }
    static float cornerY(int k) { return k & 2 ? 1.f : -1.f; }
    void moveUnsure(float X, float Y)
    {
        float a = std::max(-1.f, std::min(1.f, (X - kUnX) / kUnIn)),
              b = std::max(-1.f, std::min(1.f, (Y - kUnY) / kUnIn));
        if (std::fabs(a) < 0.08f && std::fabs(b) < 0.08f) a = b = 0;
        for (int k = 0; k < 4; ++k) {
            const float v = (cornerX(k) * a + cornerY(k) * b) * 0.5f;
            setParam(unsure(k), v < 0.06f ? 0.f : v); // so pulling toward one means that one
        }
        const int percent = (int)std::lround(100 * std::max(std::fabs(a), std::fabs(b)));
        flash("wander " + (percent ? std::to_string(percent) + "%" : std::string("off")), 900);
    }
    void clearUnsure()
    {
        for (int k = 0; k < 4; ++k) put(unsure(k), 0.f);
        flash("wander off", 900);
    }
    void drawUnsure()
    {
        const Palette outside = kNow;
        if (day()) kNow = kDark; // this one stays black
        box(kUnX - kUnR, kUnY - kUnR, kUnR * 2, kUnR * 2, screen(), 5);
        snow(kUnX - kUnR + 2, kUnY - kUnR + 2, kUnR * 2 - 4, kUnR * 2 - 4);
        box(kUnX - 0.75f, kUnY - kUnIn, 1.5f, kUnIn * 2, kNow.cross);
        box(kUnX - kUnIn, kUnY - 0.75f, kUnIn * 2, 1.5f, kNow.cross);
        float a = 0, b = 0, most = 0;
        for (int k = 0; k < 4; ++k) {
            const float v = vals[unsure(k)];
            a += cornerX(k) * v;
            b += cornerY(k) * v;
            most = std::max(most, v);
            static const char* const name[4] = {"speed", "shape", "tilt", "depth"}; // lit while it is unsure
            words(kUnX + cornerX(k) * (kUnR - 9), kUnY + cornerY(k) * (kUnR - 14), name[k], 18,
                  v < 0.005f ? kDim : kYellow, k & 1 ? ALIGN_RIGHT : ALIGN_LEFT);
            if (v < 0.005f) continue;
            beginPath(); // a ray to each dial that is unsure, as long as it is much
            moveTo(kUnX, kUnY);
            lineTo(kUnX + cornerX(k) * kUnIn * v, kUnY + cornerY(k) * kUnIn * v);
            Color c = kYellow;
            c.alpha = 0.55f;
            strokeColor(c);
            strokeWidth(3);
            lineCap(ROUND);
            stroke();
        }
        beginPath();
        circle(kUnX + std::max(-1.f, std::min(1.f, a)) * kUnIn, kUnY + std::max(-1.f, std::min(1.f, b)) * kUnIn, 9);
        fillColor(most > 0.005f ? kYellow : kNow.mark);
        fill();
        kNow = outside;
    }
    void endOwn()
    {
        if (own == kUnsure)
            for (int k = 1; k < 4; ++k) edit(unsure(k), false);
        edit(ownP, false);
        if ((own == kPad || own == kPush) && ownP2 != ownP) edit(ownP2, false);
        own = kNone;
        repaint();
    }
    bool padAt(float X, float Y) // the picture on the screen: drag in it
    {
        if (!inside(X, Y, kPicX, kPicY, kPicW, kPicH)) return false;
        const auto begin = [&](uint32_t across, uint32_t up) {
            padW = 650;
            padH = 260;
            own = kPad;
            ownP = across;
            ownP2 = up;
            ownX = X;
            ownY = Y;
            ownFrom = vals[across];
            ownFrom2 = vals[up];
            edit(across, true);
            if (up != across) edit(up, true);
            seen = nullptr;
            seenAt = std::chrono::steady_clock::now();
            return true;
        };
        switch (seeing) {
        case kSeeFilter: return begin(linked() && vals[pFilterBase] > 0.004f ? pFilterBase : pCtrlLevel, pLpgRes);
        case kSeeEnv:
            if (gateZone(vals[pGateShape]) != 0) put(pGateShape, lastEnv);
            { // the dot that is nearest: how long it is, or how slowly it closes
                const float u = (X - kPicX - 14) / (kPicW - 28);
                const uint32_t p = vals[pVolEnv] < 0.5f && u > 0.5f * (envTop + envEnd) ? pVactrol : pEnvWidth;
                return begin(p, p);
            }
        case kSeeLoop: return begin(pCycPoint, pCycHeight);
        case kSeeEnv2:
        case kSeeEnv3: { // the corner that is nearest
            const uint32_t p = seeing == kSeeEnv2 ? pEnv2A : pEnv3A;
            float t[3];
            corners(vals + p, t);
            const float hAt[3] = {kStageH, kStageH * vals[p + 2], 0}, w = kPicW - 28, h = kPicH - 32;
            int near = 0;
            float best = 1e9f;
            for (int k = 0; k < 3; ++k) {
                const float d = std::hypot(X - (kPicX + 14 + t[k] * w), Y - (kPicY + kPicH - 16 - hAt[k] * h));
                if (d < best) best = d, near = k;
            }
            const uint32_t across = near == 0 ? p : near == 1 ? p + 1 : p + 3;
            begin(across, near == 1 ? p + 2 : across);
            padW = kStage * w;
            padH = kStageH * h;
            return true;
        }
        default: return false;
        }
    }
    bool onMotion(const MotionEvent& ev) override
    {
        const float sc = evScale(), x = ev.pos.getX() / sc, y = ev.pos.getY() / sc - kTopPad, X = x * kS,
                    Y = (y + kTopPad) * kS;
        const float fine = (ev.mod & kModifierShift) ? 0.15f : 1.f;
        over =
            covered() || own != kNone ? nullptr : hit(ev.pos.getX() / evScale(), ev.pos.getY() / evScale() - kTopPad);
        if (over && over->t != Knob && over->t != FaderH && over->t != StepBar) over = nullptr;
        inPicture = !covered() && inside(X, Y, kLcd[0], kLcd[1], kLcd[2], kLcd[3]);
        if (pop.open) {
            const int h = popAt(X, Y);
            if (h != pop.hover) repaint();
            pop.hover = h;
            return true;
        }
        if (carry >= 0 || pick >= 0) {
            carryX = X;
            carryY = Y;
            carried |= std::hypot(X - fromX, Y - fromY) > 9;
            repaint();
            return true;
        }
        switch (own) {
        case kSlider: {
            const float v = clamp01(ownFrom + (X - ownX) * fine / (pressedOn->a * kS));
            setParam(ownP, pressedOn->val < 0 ? 1 - v : v);
            showValue(ownP);
            return true;
        }
        case kLift: setParam(ownP, clamp01(ownFrom + (ownY - Y) * fine / (2 * pressedOn->a * kS))); return true;
        case kTurn: setParam(ownP, clamp01(ownFrom - (ownY - Y) * fine / 384)); return true;
        case kHandle: {
            const float top = most(ownP);
            float v = std::max(-top, std::min(top, ownFrom + (ownY - Y) * fine * top / 260));
            if (std::fabs(v) < 0.02f) v = 0;
            setParam(ownP, v);
            return true;
        }
        case kAmount: {
            const float top = most(ownP);
            float v = std::max(-top, std::min(top, ownFrom + (X - ownX) * fine * top / 155));
            if (std::fabs(v) < 0.015f) v = 0;
            setParam(ownP, v);
            return true;
        }
        case kUnsure: moveUnsure(X, Y); return true;
        case kPush: {
            float v = std::max(-1.f, std::min(1.f, ownFrom + (pushAcross ? X - ownX : ownY - Y) * fine / padW));
            if (std::fabs(v) < 0.015f) v = 0;
            setAmount(v);
            return true;
        }
        case kPad:
            setParam(ownP, clamp01(ownFrom + (X - ownX) * fine / padW));
            if (ownP2 == ownP) return true;
            setParam(ownP2,
                     std::min(ownP2 == pGateShape ? kGateEnvTop : 1.f, clamp01(ownFrom2 + (ownY - Y) * fine / padH)));
            return true;
        default: break;
        }
        if (!drag && !covered()) {
            const Handle h = handleAt(X, Y);
            if (!(h == hot)) {
                hot = h;
                if (h.on()) message.clear();
                repaint();
            }
            if (h.on()) {
                hideTip();
                return true;
            }
        }
        const bool r = ComplexUI::onMotion(ev);
        if (drag && drag->p == pGateShape && vals[pGateShape] > kGateEnvTop) setParam(pGateShape, kGateEnvTop);
        return r;
    }
    bool onScroll(const ScrollEvent& ev) override
    {
        const float sc = evScale(), x = ev.pos.getX() / sc, y = ev.pos.getY() / sc - kTopPad, Y = (y + kTopPad) * kS;
        const float dir = ev.delta.getY() > 0 ? 1.f : -1.f;
        if (pop.open || own != kNone) return true;
        if (covered()) return ComplexUI::onScroll(ev);
        if (setup && Y > kM) {
            linkTop -= (int)dir;
            repaint();
            return true;
        }
        if (matrixOpen && Y > kM) {
            slotTop = std::max(0, slotTop - (int)dir);
            listSlots();
            repaint();
            return true;
        }
        if (const Handle h = handleAt(x * kS, Y); h.on()) {
            before = now();
            hot = h;
            const float top = most(paramOf(h)), v = std::max(-top, std::min(top, vals[paramOf(h)] + dir * 0.01f * top));
            put(paramOf(h), std::fabs(v) < 0.005f ? dir * 0.01f : v); // the wheel goes past zero without losing it
            remember();
            return true;
        }
        const Ctl* c = hit(x, y);
        if (c && c->t != Radio && c->t != Led && c->t != Lamp && c->t != Act) see(c);
        before = now();
        bool r = true;
        if (c && c->p == pEnvDown) {
            takeAmount();
            setAmount(std::max(-1.f, std::min(1.f, amount() + dir * 0.02f)));
        } else if (c && (c->t == FaderH || (c->t == Knob && c->val < 0))) {
            if (c->p == pMorph) ensureMorph();
            put(c->p, vals[c->p] + (c->val < 0 ? -dir : dir) * 0.02f);
            showValue(c->p);
        } else if (c && c->p == pGateShape && c->t == Knob)
            put(pGateShape,
                std::max(0.f, std::min(kGateEnvTop,
                                       (gateZone(vals[pGateShape]) ? lastEnv : vals[pGateShape]) + dir * 0.016f)));
        else
            r = ComplexUI::onScroll(ev);
        remember();
        return r;
    }
    bool levelsUsed() const // heard: the steps play notes that loud, or they are sent somewhere
    {
        if (vals[pStTrig] > 0.5f && (stepsOn() || vals[pXShape] > 0.5f)) return true;
        for (uint32_t d = 0; d < kMatAll; ++d)
            if (vals[matParam(kSrcLevels, d)] != 0.f) return true;
        return false;
    }
    bool rows() const { return twoRows || levelsUsed(); } // the levels show on the front
    template <class Fn>
    void eachWord(Fn fn) const // every word that shows now, and whether it is in the row of the matrix
    {
        for (int k = 0; k < (matrixOpen ? kAbove : (int)(sizeof(kWords) / sizeof(kWords[0]))); ++k) {
            Word w = kWords[k];
            if (w.src == (int)kSrcLevels && (!rows() || opt[kSecMod])) continue; // only while they show
            if (w.src == (int)kSrcSteps && opt[kSecMod])
                w = {w.x, 76, "LEVELS", (int)kSrcLevels}; // there it is them alone
            fn(w, false);
        }
        if (matrixOpen && !setup)
            for (const Word& w : kMatrixWords)
                if (w.src != (int)kSrcLevels || rows()) fn(w, true);
    }
    int wordAt(float X, float Y) const // the source whose word, or grip, is there
    {
        int found = -1;
        eachWord([&](const Word& w, bool list) {
            const float y = lineOf(w, list);
            if (X > w.x - 10 && X < w.x + w.w + 32 && Y > y - 24 && Y < y + 26) found = w.src;
        });
        return found;
    }
    void clickWord(int s)
    {
        const auto home = [](int s) {
            return s == 0                            ? kSeeLoop
                   : s == 1                          ? kSeeLfo
                   : s == 2                          ? kSeeEnv
                   : s == 11                         ? kSeeEnv2
                   : s == 12                         ? kSeeEnv3
                   : s == 3                          ? kSeeChaos
                   : s == 10 || s == (int)kSrcLevels ? kSeeSteps
                                                     : kSeeRandom;
        };
        if (matrixOpen && (s == 0 || s == 10 || s == (int)kSrcLevels)) { // back to where this one lives
            matrixOpen = false;
            armed = -1;
            if (isTab(s)) bring(s);
            seePage(home(s));
        } else if (isTab(s) && !isHere(s)) { // these share a panel
            bring(s);
            armed = -1;
            seePage(home(s));
        } else
            armed = armed == s ? -1 : s; // waits for the dial you click next
    }
    bool press(int id)
    {
        switch (id) {
        case kPrevious: sideB ? morphStep(true, -1) : pickPreset((int)preset - 1); break; // of the side that shows
        case kFollowing: sideB ? morphStep(true, 1) : pickPreset((int)preset + 1); break;
        case kSave: store(false); break;
        case kReset: resetSide(); break;
        case kUndo: step(past, future); break;
        case kCog: openSetup(!setup); break;
        case kRedo: step(future, past); break;
        }
        repaint();
        return true;
    }
    bool act(int id)
    {
        if (id >= kEnvShape && id < kEnvShape + kEnvShapes)
            put(pGateShape, (float)(id - kEnvShape) * kGateEnvTop / (kEnvShapes - 1));
        else if (id >= kLoopShape && id < kLoopShape + 8)
            put(pCycShape, (float)(id - kLoopShape) / 7);
        else if (id == kLoopOn)
            gateMode(kGateCyclePos);
        else if (id == kPressOn)
            gateMode(kGatePressPos);
        else if (id == kRowsOn) {
            if (levelsUsed())
                flash("this sound uses its levels");
            else {
                twoRows = !twoRows;
                keepRows();
            }
        } else if (id == kFxTabA || id == kFxTabB)
            fxTab = id == kFxTabB;
        else if (id == kCopyA || id == kCopyB)
            copySide(id == kCopyB);
        else if (id == kPasteA || id == kPasteB)
            pasteSide(id == kPasteB);
        else if (id == kPickA || id == kPickB)
            morphAction(id == kPickA ? kMorphPickA : kMorphPickB);
        else
            morphAction(id);
        repaint();
        return true;
    }
    bool optionShown(int k) const
    {
        if (k == kSecLoop || (k == kSecEnv && envTab != 2)) return false; // these have none
        return !matrixOpen || k <= kSecEnv || k >= kSecFilter;
    }

    // ------------------------------------------------------------ drawing: the pieces
    static constexpr float kLetters = 0.93f; // the letters are wide, so they are set a little smaller
    void words(float x, float y, const std::string& s, float size = 18, Color c = kInk, int align = ALIGN_CENTER)
    {
        if (s.empty()) return;
        fontFaceId(fBold);
        fontSize(size * kLetters);
        textAlign(align | ALIGN_MIDDLE);
        fillColor(c);
        text(x, y, s.c_str(), nullptr);
    }
    float wide(const std::string& s, float size)
    {
        if (s.empty()) return 0;
        fontFaceId(fBold);
        fontSize(size * kLetters);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        Rectangle<float> r;
        textBounds(0, 0, s.c_str(), nullptr, r);
        return r.getWidth();
    }
    std::string cut(std::string s, float w, float size)
    {
        if (wide(s, size) <= w) return s;
        while (s.size() > 1 && wide(s + "..", size) > w) s.pop_back();
        return s + "..";
    }
    void box(float x, float y, float w, float h, Color c, float r = 0)
    {
        beginPath();
        if (r > 0)
            NanoVG::roundedRect(x, y, w, h, r);
        else
            rect(x, y, w, h);
        fillColor(c);
        fill();
    }
    void rule(float x0, float y0, float x1, float y1, Color c = kLine, float w = 2)
    {
        beginPath();
        moveTo(x0, y0);
        lineTo(x1, y1);
        strokeColor(c);
        strokeWidth(w);
        stroke();
    }
    void icon(Icon i, float x, float y, float size, Color c = kInk)
    {
        save();
        translate(x - size * 0.5f, y - size * 0.5f);
        scale(size / 24, size / 24);
        beginPath();
        for (int k = 0; k < i.n;) {
            const float* v = i.at + k;
            if (v[0] < 0.5f)
                moveTo(v[1], v[2]);
            else if (v[0] < 1.5f)
                lineTo(v[1], v[2]);
            else
                bezierTo(v[1], v[2], v[3], v[4], v[5], v[6]);
            k += v[0] > 1.5f ? 7 : 3;
        }
        lineCap(ROUND);
        lineJoin(ROUND);
        strokeColor(c);
        strokeWidth(2);
        stroke();
        restore();
    }
    void dice(float x, float y, float size, Color c) // one die, showing five
    {
        const float u = size / 24, far = 4.1f * u;
        beginPath();
        NanoVG::roundedRect(x - 9 * u, y - 9 * u, 18 * u, 18 * u, 5.2f * u);
        strokeColor(c);
        strokeWidth(2 * u);
        stroke();
        beginPath();
        for (int k = 0; k < 5; ++k)
            circle(x + (k == 4 ? 0.f : k & 1 ? far : -far), y + (k == 4 ? 0.f : k & 2 ? far : -far), 1.45f * u);
        fillColor(c);
        fill();
    }
    void wordmark(float right, float middle, float width, Color c)
    {
        const float k = width / 724.2f;
        const int n = (int)(sizeof(kWordmark) / sizeof(float));
        save();
        translate(right - width, middle - 62.8f * k);
        scale(k, k);
        beginPath();
        for (int i = 0; i < n;) {
            const float* v = kWordmark + i;
            const int op = (int)v[0];
            if (op == 1)
                lineTo(v[1], v[2]);
            else if (op == 2)
                bezierTo(v[1], v[2], v[3], v[4], v[5], v[6]);
            else {
                if (i) closePath();
                moveTo(v[1], v[2]);
                pathWinding(op == 3 ? CW : CCW);
            }
            i += op == 2 ? 7 : 3;
        }
        closePath();
        fillColor(c);
        fill();
        restore();
    }
    void moveIcon(float x, float y) // four arrows: this can be dragged. The same everywhere
    {
        const Color c = kNow.mark;
        const float size = 21;
        const float a = size * 0.5f, head = size * 0.2f, wing = size * 0.17f, half = size * 0.05f;
        save();
        translate(x, y);
        fillColor(c);
        strokeColor(c);
        strokeWidth(size * 0.05f);
        lineJoin(ROUND);
        for (int k = 0; k < 4; ++k) {
            beginPath();
            rect(-half, -a + head * 0.9f, half * 2, a - head * 0.9f + half);
            fill();
            beginPath();
            moveTo(0, -a);
            lineTo(wing, -a + head);
            lineTo(-wing, -a + head);
            closePath();
            fill();
            stroke();
            rotate(PI * 0.5f);
        }
        restore();
    }
    static float turn(float v) { return (-230.f + 280.f * clamp01(v)) * PI / 180.f; }
    void ring(float x, float y, float r, float a, float b, Color c, float w)
    {
        if (b - a < 0.004f) return;
        beginPath();
        arc(x, y, r, turn(a), turn(b), CW);
        lineCap(ROUND);
        strokeColor(c);
        strokeWidth(w);
        stroke();
    }
    // how far a fixed connection takes a control, as a share of its travel
    bool reach(uint32_t p, float& lo, float& hi, int& src) const
    {
        const int d = assignDest(p);
        if (d < 0) return false;
        const bool any = modReach(d, lo, hi, src);
        for (const Link& l : kLinks)
            if (l.dst == d && vals[l.p] > 0.5f) {
                const float h = l.src ? 0.7f : vals[pCycHeight] * (d == 0 ? 0.8f : d == 2 ? 0.25f : 1.f);
                hi += h;
                if (d == 0 || d == 2) lo -= h;
                if (!any) src = l.src;
                return true;
            }
        return any;
    }
    void knob(float x, float y, float r, float v, uint32_t p, bool moves = true, bool flipped = false)
    {
        const bool small = r < 25; // in the bar at the top
        if (day()) {               // a black knob with a white cap: its line alone shows the value
            beginPath();
            circle(x, y, r * 1.1f);
            fillColor(kNow.slot);
            fill();
        } else {
            ring(x, y, r, 0, 1, kNow.slot, r * 0.3f);
            ring(x, y, r * (small ? 1.f : 1.02f), 0, v, kNow.arc, small ? 3.5f : 4.5f);
        }
        float lo = 0, hi = 0;
        int s = -1;
        if (moves && reach(p, lo, hi, s)) {
            const bool one = hot.on() && hot.dst == assignDest(p);
            if (one) reachOf(hot, lo, hi);
            const Color c = colorOf(one ? hot.src : s);
            if (flipped) std::swap(lo, hi), lo = -lo, hi = -hi;
            const float a = clamp01(v + lo), b = clamp01(v + hi);
            ring(x, y, r + 11, a, std::max(b, a + 0.012f), c, one ? 7.f : 4.f);
            const float t = turn(v + (flipped ? -1 : 1) * modLive(assignDest(p)));
            beginPath();
            circle(x + std::cos(t) * (r + 11), y + std::sin(t) * (r + 11), 4.5f);
            fillColor(kInk);
            fill();
        }
        const float t = turn(v), c = std::cos(t), q = std::sin(t);
        lineCap(ROUND);
        beginPath();
        circle(x, y, r * (day() ? 0.62f : 0.56f));
        fillColor(kCap);
        fill();
        rule(x, y, x + c * r * 0.8f, y + q * r * 0.8f, kNow.pointer, r * 0.145f);
        lineCap(BUTT);
    }
    void lift(float x, float y, float a, float v, uint32_t p) // as tall as a dial, and looks like the steps
    {
        const auto at = [&](float q) { return y + a - 2 * a * clamp01(q); };
        box(x - 6, y - a - 8, 12, a * 2 + 16, kNow.slot);
        box(x - 3, at(v), 6, y + a + 8 - at(v), kNow.track);
        float lo = 0, hi = 0;
        int s = -1;
        if (reach(p, lo, hi, s)) {
            const bool one = hot.on() && hot.dst == assignDest(p);
            if (one) reachOf(hot, lo, hi);
            const float top = at(v + hi), low = std::max(at(v + lo), top + 2), w = one ? 7.f : 4.f;
            box(x - kSide - w * 0.5f, top, w, low - top, colorOf(one ? hot.src : s));
            beginPath();
            circle(x - kSide, at(v + modLive(assignDest(p))), 4.5f);
            fillColor(kInk);
            fill();
        }
        box(x - 19, at(v) - 11, 38, 22, kNow.thumb, 2);
        box(x - 13, at(v) - 1.5f, 26, 3, kNow.thumbMark);
    }
    Color screen() const { return kNow.slot; } // behind what is drawn with the mouse
    bool grainWhite = false;
    NanoImage grainPic, snowPic;                  // made when the night colours are first drawn
    void snow(float x, float y, float w, float h) // over the black of a screen, under what it shows
    {
        if (!snowPic.isValid())
            snowPic = createImageFromRGBA(texture::kSnow, texture::kSnow, texture::snow().data(),
                                          IMAGE_REPEAT_X | IMAGE_REPEAT_Y);
        const float tile = texture::kSnow * 1.5f; // a point to a pixel of the usual size
        beginPath();
        rect(x, y, w, h);
        fillPaint(imagePattern(x, y, tile, tile, 0, snowPic, 1));
        fill();
    }
    void slider(float x, float y, float w, float v, uint32_t p, bool flipped)
    {
        box(x, y - 6, w, 12, kNow.slot);
        box(x, y - 3, w * v, 6, kTrack);
        float lo = 0, hi = 0;
        int s = -1;
        Color mark = kNow.thumbMark;
        if (reach(p, lo, hi, s)) {
            mark = colorOf(s);
            if (flipped) std::swap(lo, hi), lo = -lo, hi = -hi;
            const float a = clamp01(v + lo), b = clamp01(v + hi),
                        n = clamp01(v + (flipped ? -1 : 1) * modLive(assignDest(p)));
            box(x + a * w, y - 27, std::max(3.f, (b - a) * w), 4, mark);
            beginPath();
            circle(x + n * w, y - 25, 4.5f);
            fillColor(kInk);
            fill();
        }
        box(x + v * w - 11, y - 19, 22, 38, kNow.thumb, 2);
        box(x + v * w - 1.5f, y - 12, 3, 24, mark);
    }
    void panSlider(float x, float y, float w, float v, uint32_t p) // from the middle
    {
        float lo = 0, hi = 0;
        int s = -1;
        if (reach(p, lo, hi, s)) {
            const float a = clamp01(v + lo), b = clamp01(v + hi);
            box(x + a * w, y - 27, std::max(3.f, (b - a) * w), 4, colorOf(s));
            beginPath();
            circle(x + clamp01(v + modLive(assignDest(p))) * w, y - 25, 4.5f);
            fillColor(kInk);
            fill();
        }
        const float mid = x + w * 0.5f, at = x + v * w;
        box(x, y - 6, w, 12, kNow.slot);
        rule(mid, y - 16, mid, y - 9, kNow.faint);
        rule(mid, y + 9, mid, y + 16, kNow.faint);
        box(std::min(mid, at), y - 3, std::fabs(at - mid), 6, kTrack);
        box(at - 11, y - 19, 22, 38, kNow.thumb, 2);
        box(at - 1.5f, y - 12, 3, 24, kNow.thumbMark);
    }
    void lamp(float x, float y, bool on) // round, and solid: the grain of the panel doesn't show through
    {
        const auto disc = [&](float r, Color c) {
            beginPath();
            circle(x + 6, y, r);
            fillColor(c);
            fill();
        };
        if (on) {
            Color none = kNow.glow;
            none.alpha = 0;
            beginPath();
            circle(x + 6, y, 14);
            fillPaint(radialGradient(x + 6, y, 5, 14, kNow.glow, none));
            fill();
        }
        disc(7, kBack);
        disc(7, on ? kGreen : kUnlit);
    }
    void toggle(float x, float y, bool on, const std::string& s)
    {
        box(x, y - 9, 34, 18, on ? kGreen : kNow.slot, 1);
        box(x + (on ? 20 : 4), y - 5, 10, 10, on ? kNow.on : kNow.off, 1);
        words(x + 45, y, s, 20, kInk, ALIGN_LEFT);
    }
    void menuBox(float x, float y, float w, const std::string& s, Color c = kInk, bool arrow = true)
    {
        box(x, y, w, 36, kWell, 5);
        const float in = !(matrixOpen && y > kM) ? 0.f : 13.f; // no box to see there: in line with the title
        words(x + in, y + 18, cut(s, w - (arrow ? 46 : 24), 19), 19, c, ALIGN_LEFT);
        if (arrow) icon(ICON(kDown), x + w - 19, y + 19, 20, kDim);
    }
    void wavePic(float x, float y, float w, float h, int k, Color c) // little waves beside the lights
    {
        static const float spike[] = {0, 0, .36f, 0, .5f, 1, .64f, 0, 1, 0},
                           square[] = {0, 0, 0, 1, .5f, 1, .5f, 0, 1, 0}, saw[] = {0, 0, 1, 1, 1, 0},
                           tri[] = {0, 0, .5f, 1, 1, 0},
                           noise[] = {0,    .4f, .12f, .8f, .22f, .1f, .34f, 1,   .46f, .25f,
                                      .56f, .7f, .67f, 0,   .78f, .9f, .89f, .3f, 1,    .55f};
        static const float* const at[5] = {spike, square, saw, tri, noise};
        static const int n[5] = {5, 5, 3, 3, 10};
        beginPath();
        for (int i = 0; i < n[k]; ++i) {
            const float a = x + at[k][i * 2] * w, b = y + h * 0.5f - at[k][i * 2 + 1] * h;
            i ? lineTo(a, b) : moveTo(a, b);
        }
        lineJoin(ROUND);
        lineCap(ROUND);
        strokeColor(c);
        strokeWidth(2.4f);
        stroke();
    }
    // a screen with a curve: values 0 .. 1 from left to right, filled to the line at base
    template <class Fn> void picture(float x, float y, float w, float h, float base, Fn at)
    {
        const auto X = [&](float t) { return x + 14 + t * (w - 28); };
        const auto Yy = [&](float v) { return y + h - 16 - clamp01(v) * (h - 32); };
        const int n = (int)(w / 2.4f);
        for (int pass = 0; pass < 2; ++pass) {
            beginPath();
            if (!pass) moveTo(X(0), Yy(base));
            for (int i = 0; i <= n; ++i) {
                const float t = (float)i / (float)n;
                i || !pass ? lineTo(X(t), Yy(at(t))) : moveTo(X(t), Yy(at(t)));
            }
            if (!pass) {
                lineTo(X(1), Yy(base));
                closePath();
                Color under = kYellow;
                under.alpha = 0; // there only the line
                fillColor(under);
                fill();
            } else {
                lineJoin(ROUND);
                strokeColor(kYellow);
                strokeWidth(3);
                stroke();
            }
        }
    }
    void dot(float x, float y, float w, float h, float t, float v, Color c) // the handle in a screen
    {
        beginPath();
        circle(x + 14 + clamp01(t) * (w - 28), y + h - 16 - clamp01(v) * (h - 32), 7);
        fillColor(kInk);
        fill();
        strokeColor(c);
        strokeWidth(3);
        stroke();
    }
    // where a dial of the cycle stands in this cycle, with what the uncertainty made of it
    float rolled(uint32_t p, float v) const
    {
        const cx::Engine* e = complexEngine(getPluginInstancePointer());
        if (!e) return v;
        switch (p) {
        case pCycSpeed: return vals[p] < kKeyTrigZone ? v : std::max(kKeyTrigZone, clamp01(v + e->cyc.speedOff()));
        case pCycShape:
        case pCycShape2: return clamp01(v + e->cyc.shapeOff);
        case pCycPoint: return clamp01(v + e->cyc.widthOff);
        case pCycHeight: return clamp01(v * e->cyc.ampMul);
        default: return v;
        }
    }
    float live(uint32_t p) const
    {
        const int d = assignDest(p);
        return rolled(
            p, clamp01((p == pEnvDown ? 0.5f + 0.5f * amount() : ComplexUI::shown(p)) + (d >= 0 ? modLive(d) : 0.f)));
    }
    static float wave(int kind, float p, float bend) // -1 .. 1
    {
        p -= std::floor(p);
        if (kind == 0) return 2 * p - 1 + bend * (2 * (p < 0.5f ? p + 0.5f : p - 0.5f) - 1);
        const float w = kind == 1 ? 0.5f - 0.45f * bend : 0.5f + 0.48f * bend;
        return kind == 1 ? (p < w ? 1.f : -1.f) : p < w ? 2 * p / w - 1 : 1 - 2 * (p - w) / (1 - w);
    }
    static float wave(int kind, float p)
    {
        p -= std::floor(p);
        return kind == 0 ? 2 * p - 1 : kind == 1 ? (p < 0.5f ? 1.f : -1.f) : p < 0.5f ? 4 * p - 1 : 3 - 4 * p;
    }

    std::string blendWord() const
    {
        const int s = (int)std::lround(vals[pBlendSrc]);
        return s == 2 ? "noise" : s == 1 ? "input" : "osc 2";
    }

    // ------------------------------------------------------------ drawing: the screens
    void drawOscScreen(bool two)
    {
        const float depth = live(pModDepth), bend = live(pModShape);
        const int range = (int)vals[pModRange], kind = (int)vals[pModWave];
        if (!two) {
            const float shape = live(pCShape), fold = live(pCTimbre);
            const int aim = (int)vals[pCShapeTgt];
            const float ratio = range == 2 ? std::max(1.f, std::round(std::exp2((live(pModFreq) - 0.5f) * 6))) : 2.f;
            picture(kPicX, kPicY, kPicW, kPicH, 0.5f, [&](float t) {
                const float p = t * 3, m = range ? wave(kind, p * ratio, bend) : 0.f;
                const float q = p + (vals[pModFM] > 0.5f ? m * depth * 0.3f : 0.f), f = q - std::floor(q);
                const float s = std::sin(2 * PI * q);
                const float e = aim == 0   ? 2 * std::exp(-90.f * (f - 0.25f) * (f - 0.25f)) - 0.6f
                                : aim == 1 ? (f < 0.5f ? 1.f : -1.f)
                                           : 1 - 2 * f;
                float w = s + (e - s) * shape;
                w += (std::sin(PI * 0.5f * (1 + fold * 8) * w) - w) * std::min(1.f, fold * 5); // as the engine folds it
                if (vals[pModAM] > 0.5f) w *= 1 + (0.5f + 0.5f * m - 1) * depth;
                return 0.5f + 0.46f * w;
            });
        }
        if (!two) return;
        picture(kPicX, kPicY, kPicW, kPicH, 0.5f, [&](float t) { return 0.5f + 0.46f * wave(kind, t * 4, bend); });
    }
    void drawFilterScreen()
    {
        const float open = linked() ? clamp01(live(pFilterBase) + amount()) : live(pCtrlLevel), res = live(pLpgRes),
                    at = 0.08f + 0.8f * open;
        const int mode = (int)vals[pLpgMode]; // filter, both, volume
        const float level = mode == 0 ? 0.62f : mode == 1 ? 0.2f + 0.42f * open : 0.05f + 0.75f * open;
        const int kind = (int)std::lround(vals[pFilterKind]);
        const float low = 0.96f - at; // where the edge of the thin one is
        const auto hump = [](float u, float mid, float wide) {
            return std::exp(-(u - mid) * (u - mid) / (wide * wide));
        };
        const auto curve = [&](float u) {
            if (mode == 2) return level;
            const float size = level / 0.62f;
            using C = cx::CharacterFilter;
            switch (kind) {
            case C::kSnappy:
                return 0.04f + level / (1 + std::exp((u - at) * 11)) + 0.12f * res * size * hump(u, at, 0.12f);
            case C::kBand: return 0.03f + size * (0.5f + 0.4f * res) * hump(u, at, 0.17f - 0.11f * res);
            case C::kThin:
                return 0.03f + level / (1 + std::exp((low - u) * 26)) +
                       0.36f * res * size * hump(u, low + 0.03f, 0.045f);
            case C::kVowel: { // the three humps of the mouth, from "oo" to "ee"
                static const float f[5][3] = {
                    {320, 800, 2250}, {450, 830, 2600}, {760, 1180, 2850}, {520, 1800, 2700}, {290, 2280, 3050}};
                static const float loud[3] = {0.8f, 0.62f, 0.4f};
                const float p = open * 4;
                const int k = std::min(3, (int)p);
                float y = 0.05f;
                for (int n = 0; n < 3; ++n) {
                    const float hz = f[k][n] + (f[k + 1][n] - f[k][n]) * (p - (float)k);
                    y += size * loud[n] * hump(u, std::log2(hz / 100) / 6.2f, 0.06f - 0.032f * res);
                }
                return y;
            }
            case C::kComb: { // teeth, closer together the higher they are
                const float hz = 45 * std::exp2(open * 6.2f), at0 = 30 * std::exp2(u * 9.2f), back = 0.45f + 0.5f * res;
                const float tooth = (1 - back) / std::sqrt(1 + back * back - 2 * back * std::cos(2 * PI * at0 / hz));
                return 0.04f + size * 0.8f * tooth * (1 - 0.35f * u);
            }
            case C::kNotch: return 0.03f + level * (1 - 0.95f * hump(u, at, 0.13f - 0.085f * res));
            default: break;
            }
            // the low passes: how steep, and how sharp they ring
            const float steep = kind == C::kGate || kind == C::kScream ? 26.f : 48.f;
            const float ring = (kind == C::kGate ? 0.36f : kind == C::kSmooth ? 0.3f : 0.46f) * res;
            const float bass = kind == C::kAcid     ? 1 - 0.3f * res * hump(u, at - 0.22f, 0.2f)
                               : kind == C::kLadder ? 1 - 0.16f * res
                                                    : 1.f;
            const float bite = kind == C::kGate ? 0.045f : 0.032f;
            return 0.03f + bass * level / (1 + std::exp((u - at) * steep)) + ring * size * hump(u, at - 0.03f, bite);
        };
        picture(kPicX, kPicY, kPicW, kPicH, 0.f, curve);
        const float gate = clamp01(vals[pOutLpg]); // how far a note has it open now
        if (gate > 0.01f) box(kPicX + 14 + (kPicW - 28) * (0.08f + 0.8f * gate), kPicY + 14, 2, kPicH - 30, kGreen);
        {
            const float t = kind == cx::CharacterFilter::kThin && mode != 2 ? low : at;
            dot(kPicX, kPicY, kPicW, kPicH, t, curve(t), kYellow);
        }
    }
    float envPos() const { return clamp01(gateEnvPos(vals[pGateShape]) + modLive(assignDest(pGateShape))); }
    void drawEnvScreen()
    {
        const int zone = gateZone(vals[pGateShape]);
        if (zone) { // the looper or the pressure takes over from the shape
            picture(kPicX, kPicY, kPicW, kPicH, 0.f, [&](float t) {
                return zone == 1 ? 0.9f * t
                                 : 0.5f + 0.45f * cx::Cycler::evalAt(vals[pCycShape], t * 3 - std::floor(t * 3),
                                                                     vals[pCycPoint]);
            });
            return;
        }
        const float pos = std::round(envPos() * 200) / 200, width = std::round(live(pEnvWidth) * 200) / 200;
        // while it makes the volume you hear it through the gate, which closes as slowly as the release says
        const bool heard = vals[pVolEnv] < 0.5f;
        const float top = linked()
                              ? std::max(0.05f, cx::lerpf(vals[pCtrlLevel], 1.f, std::min(1.f, 8 * vals[pFilterBase])))
                              : 1.f,
                    let = std::round(live(pVactrol) * 200) / 200,
                    snap = (int)std::lround(vals[pFilterKind]) == cx::CharacterFilter::kSnappy &&
                                   (int)std::lround(vals[pLpgMode]) != 2
                               ? 1.f
                               : 0.f;
        const std::array<float, 6> of = {pos, width, heard ? top : -1.f, let, snap, live(pGateAttack)};
        const float opens = gateOpens(of[5]);
        if (of != envOf || envCurve.empty()) { // played by the engine's own envelope and gate
            envOf = of;
            float aF, hF, dF, sL;
            envelopeShape(pos, aF, hF, dF, sL);
            const float w = 0.004f * std::pow(2000.0f, width), sr = 6000.f / std::max(1.f, 0.6f * w),
                        held = sL > 0.01f ? (aF + hF) * w * 1.16f + w : 1e9f;
            cx::Envelope e;
            e.setShape(pos, width);
            e.trigger();
            envCurve.assign(1, 0.f);
            float c = 0, most = 1e-3f;
            int from = 0, end = 1;
            for (int n = 0; n < 90000; ++n) {
                if (n == (int)(held * sr)) e.release();
                const float v = e.tick(sr) * top;
                c = heard ? c + (v - c) * cx::onePoleK(cx::LowPassGate::lag(v > c, c, let, snap, opens), sr) : v;
                envCurve.push_back(c / top);
                if (envCurve.back() > most) most = envCurve.back();
                if (held < 1e8f ? n <= (int)(held * sr) : envCurve.back() > 0.99f * most) from = n + 1;
                if (envCurve.back() > 0.02f * most) end = n + 1;
                if (n > 4 && n > from && envCurve.back() < 0.015f * most) break;
            }
            envCurve.resize((size_t)end + 1);
            // it goes up in one part of the picture and down in another, each as wide as it is long, more or less
            const auto wide = [&](int samples) { return 0.485f * std::log(1 + (float)samples / sr / 0.03f) / 6.6f; };
            envFrom = from;
            envTop = 0.01f + wide(from);
            envEnd = envTop + 0.01f + wide(end - from);
        }
        const auto at = [&](float t) {
            const float n = (float)envCurve.size() - 1,
                        k = t < envTop ? t / envTop * (float)envFrom
                                       : (float)envFrom + (t - envTop) / (envEnd - envTop) * (n - (float)envFrom);
            return k >= n ? 0.f : 0.94f * envCurve[(size_t)std::max(0.f, k)];
        };
        picture(kPicX, kPicY, kPicW, kPicH, 0.f, at);
        dot(kPicX, kPicY, kPicW, kPicH, envTop, 0.94f * envCurve[(size_t)envFrom], colorOf(2));
        if (heard) dot(kPicX, kPicY, kPicW, kPicH, envEnd, 0, colorOf(2));
    }
    // the four stages, each with its own part of the picture; the three corners can be dragged
    static constexpr float kStage = 0.28f, kStageHold = 0.12f, kStageH = 0.94f;
    static void corners(const float* e, float (&t)[3])
    {
        t[0] = 0.01f + kStage * e[0];
        t[1] = t[0] + 0.01f + kStage * e[1];
        t[2] = t[1] + kStageHold + 0.01f + kStage * e[3];
    }
    void drawStages(uint32_t p, int src)
    {
        const float* e = vals + p;
        float t[3];
        corners(e, t);
        const auto fall = [](float u) { return (std::exp(-4 * u) - std::exp(-4.f)) / (1 - std::exp(-4.f)); };
        const auto at = [&](float x) {
            if (x < t[0]) return kStageH * 1.25f * (1 - std::exp(-1.609f * std::max(0.f, x) / t[0]));
            if (x < t[1]) return kStageH * (e[2] + (1 - e[2]) * fall((x - t[0]) / (t[1] - t[0])));
            const float off = t[1] + kStageHold;
            return x < off ? kStageH * e[2] : x < t[2] ? kStageH * e[2] * fall((x - off) / (t[2] - off)) : 0.f;
        };
        picture(kPicX, kPicY, kPicW, kPicH, 0.f, at);
        dot(kPicX, kPicY, kPicW, kPicH, t[0], kStageH, colorOf(src));
        dot(kPicX, kPicY, kPicW, kPicH, t[1], kStageH * e[2], colorOf(src));
        dot(kPicX, kPicY, kPicW, kPicH, t[2], 0, colorOf(src));
    }
    // The shapes to pick from, drawn alike: the same size, on one line, spread from the title to the right edge of the
    // panel. The one the dial is nearest to is lit; the screen shows what lies between two.
    void shapeRow(const ShapeRow& r, float pos)
    {
        static const std::vector<std::pair<float, float>>
            env[kEnvShapes] = {{{0, 0}, {0, 1}, {.12f, .55f}, {.28f, .25f}, {.55f, .06f}, {1, 0}},
                               {{0, 0}, {.25f, 0}, {.25f, 1}, {.75f, 1}, {.75f, 0}, {1, 0}},
                               {{0, 0}, {.5f, 1}, {1, 0}},
                               {{0, 0}, {0, 1}, {.14f, .5f}, {.86f, .5f}, {1, 0}},
                               {{0, 0}, {0, 1}, {.2f, .5f}, {.66f, .5f}, {1, 0}},
                               {{0, 0}, {0, 1}, {.28f, .5f}, {.46f, .5f}, {1, 0}},
                               {{0, 0}, {0, 1}, {.8f, 1}, {1, 0}},
                               {{0, 0}, {.22f, 1}, {.7f, 1}, {1, 0}},
                               {{0, 0}, {.42f, 1}, {.58f, 1}, {1, 0}}},
            cycle[8] = {{{0, 0}, {.5f, 0}, {.5f, 1}, {.5f, 0}, {1, 0}},
                        {{0, 0}, {.25f, 0}, {.25f, 1}, {.75f, 1}, {.75f, 0}, {1, 0}},
                        {{0, 0}, {0, 1}, {1, 0}},
                        {{0, 0}, {1, 1}, {1, 0}},
                        {{0, 0}, {.5f, 1}, {1, 0}},
                        {{0, 0}, {0, 1}, {.3f, 1}, {.3f, 0}, {1, 0}},
                        {{0, 0}, {0, 1}, {.5f, 1}, {.5f, 0}, {1, 0}},
                        {{0, 0},
                         {0, 1},
                         {.2f, 1},
                         {.2f, 0},
                         {.4f, 0},
                         {.4f, 1},
                         {.6f, 1},
                         {.6f, 0},
                         {.8f, 0},
                         {.8f, 1},
                         {1, 1},
                         {1, 0}}};
        box(r.left, r.y - kShapeBar * 0.5f, r.right - r.left, kShapeBar, kWell, 5);
        const int now = pos < 0 ? -1 : (int)std::lround(pos);
        for (int i = 0; i < r.n; ++i) {
            const auto& p = r.n == kEnvShapes ? env[i] : cycle[i];
            const float x = r.at(i) - kShapeW * 0.5f, y = r.y + kShapeH * 0.5f;
            beginPath();
            for (size_t k = 0; k < p.size(); ++k)
                k ? lineTo(x + p[k].first * kShapeW, y - p[k].second * kShapeH)
                  : moveTo(x + p[k].first * kShapeW, y - p[k].second * kShapeH);
            lineJoin(ROUND);
            lineCap(ROUND);
            strokeColor(i == now ? kYellow : kNow.faint);
            strokeWidth(i == now ? 2.8f : 2.2f);
            stroke();
        }
    }
    void drawModScreen()
    {
        if (seeing == kSeeLoop) {
            const bool whole = vals[pCycShapeQ] > 0.5f;
            const float a = whole ? std::round(live(pCycShape) * 7) / 7 : live(pCycShape), mix = live(pCycMix),
                        b = live(pCycShape2), tilt = live(pCycPoint), h = live(pCycHeight);
            const bool once = vals[pCycOnce] > 0.5f; // one shot, standing on the floor
            const float times = once ? 1.f : 2.f;
            const auto f = [&](float u) {
                const float p = u * times - std::floor(u * times);
                const float v = cx::Cycler::evalAt(a, p, tilt);
                const float w = v + (cx::Cycler::evalAt(b, p, tilt) - v) * mix;
                return once ? 0.03f + 0.94f * h * (0.5f + 0.5f * (u < 0.999f ? w : -1.f)) : 0.5f + 0.47f * h * w;
            };
            picture(kPicX, kPicY, kPicW, kPicH, 0.f, f);
            if (const cx::Engine* e = complexEngine(getPluginInstancePointer())) { // where it is now
                const float at = std::min(0.998f, e->cyc.phase) / times;
                dot(kPicX, kPicY, kPicW, kPicH, at, f(at), colorOf(0));
            }
        } else if (seeing == kSeeLfo || seeing == kSeeSteps) {
            const cx::Engine* e = complexEngine(getPluginInstancePointer());
            if (seeing == kSeeSteps) {
                const int n = std::max(1, (int)std::lround(vals[pStLen]));
                const auto f = [&](float t) {
                    const int k = std::min(n - 1, (int)(t * (float)n));
                    const float in = t * (float)n - (float)k, slide = vals[pStSmooth];
                    const float a = vals[pStep1 + (k + n - 1) % n], b = vals[pStep1 + k];
                    return 0.5f + 0.47f * (slide < 0.01f ? b : a + (b - a) * std::min(1.f, in / slide));
                };
                picture(kPicX, kPicY, kPicW, kPicH, 0.5f, f);
                if (e && stepsOn()) {
                    const float t = std::min(0.999f, ((float)e->stepIdx + std::min(0.98f, e->stepPhase)) / (float)n);
                    dot(kPicX, kPicY, kPicW, kPicH, t, f(t), colorOf(10));
                }
                return;
            }
            picture(kPicX, kPicY, kPicW, kPicH, 0.f, [&](float t) {
                if (vals[pXlfoOnce] > 0.5f)
                    return t > 0.999f ? 0.03f
                                      : 0.03f + 0.94f * (0.5f + 0.5f * cx::Engine::lfoWave(1 - t, live(pXlfoShape)));
                return 0.03f + 0.94f * (0.5f + 0.5f * cx::Engine::lfoWave(t * 2 - std::floor(t * 2), live(pXlfoShape)));
            });
            if (e && vals[pXlfoOnce] < 0.5f)
                dot(kPicX, kPicY, kPicW, kPicH, e->xlfoPhase * 0.5f,
                    0.03f + 0.94f * (0.5f + 0.5f * cx::Engine::lfoWave(e->xlfoPhase, live(pXlfoShape))), colorOf(1));
        } else {
            const float* q = hist[seeing == kSeeRandom];
            picture(kPicX, kPicY, kPicW, kPicH, 0.5f,
                    [&](float t) { return 0.5f + 0.47f * q[std::min(239, (int)(t * 239))]; });
        }
    }
    void drawSound() // what you hear, straight from the engine
    {
        const cx::Engine* e = complexEngine(getPluginInstancePointer());
        const uint32_t L = cx::Engine::kScopeLen, end = e ? e->scopePos : 0, len = std::min<uint32_t>(L / 2, 1400);
        uint32_t from = (end + L - len) & (L - 1);
        for (uint32_t i = 0; e && i < L / 3; ++i) { // start where the wave rises through zero, so it stands still
            const uint32_t a = (end + L - len - i) & (L - 1), b = (a + 1) & (L - 1);
            if (e->scope[a] <= 0.f && e->scope[b] > 0.f) {
                from = a;
                break;
            }
        }
        picture(kPicX, kPicY, kPicW, kPicH, 0.5f, [&](float t) {
            return e ? 0.5f + 0.5f * e->scope[(from + (uint32_t)(t * (float)(len - 1))) & (L - 1)] : 0.5f;
        });
    }
    void drawScreenPicture()
    {
        const auto t = std::chrono::steady_clock::now();
        if (own != kNone || drag || (inPicture && seeing != kSeeSound)) seenAt = t;
        if (t - seenAt > std::chrono::milliseconds(3000)) {
            seeing = kSeeSound;
            seen = nullptr;
        }
        switch (seeing) {
        case kSeeSound: drawSound(); break;
        case kSeeOsc1: drawOscScreen(false); break;
        case kSeeOsc2: drawOscScreen(true); break;
        case kSeeFilter: drawFilterScreen(); break;
        case kSeeEnv: drawEnvScreen(); break;
        case kSeeEnv2: drawStages(pEnv2A, kSrcEnv2); break;
        case kSeeEnv3: drawStages(pEnv3A, kSrcEnv3); break;
        default: drawModScreen(); break;
        }
    }
    void bar(const Ctl& c, float x, float y, float h)
    {
        const int k = c.val % 8;
        const bool level = c.val >= 8; // from the bottom up; a step itself goes either way from the middle
        const int many = (int)std::lround(level && vals[pLvLen] > 0.5f ? vals[pLvLen] : vals[pStLen]);
        const bool used = stepsOn() && k < many && (!level || vals[pStTrig] > 0.5f);
        const cx::Engine* e = complexEngine(getPluginInstancePointer());
        const bool here = e && (level ? e->levelIdx : e->stepIdx) == k && used;
        const float v = vals[c.p], at = x + kStepMid, zero = y + h * (level ? 1 : 0.5f),
                    top = y + h * (level ? 1 - v : 0.5f - 0.5f * v);
        save();
        box(at - 6, y - 11, 12, h + 22, kNow.slot);
        if (!level) // the middle, where a step does nothing
            for (float side : {-1.f, 1.f}) rule(at + side * 13, zero, at + side * 21, zero, kNow.faint);
        box(at - 3, std::min(top, zero), 6, std::fabs(top - zero), kNow.track);
        if (e && used && e->rewritten[k].on) { // what it has become
            const float now = level ? e->rewritten[k].level : e->rewritten[k].pitch;
            box(at - 13, y + h * (level ? 1 - now : 0.5f - 0.5f * now) - 1.5f, 26, 3, kGreen);
        }
        box(at - 19, top - 11, 38, 22, kNow.thumb, 2);
        box(at - 13, top - 1.5f, 26, 3, here ? kGreen : kNow.thumbMark);
        restore();
        if (!level || !rows() || opt[kSecMod]) lamp(at - 6, y + h + (rows() && !opt[kSecMod] ? 23 : 26), here);
    }

    // ------------------------------------------------------------ drawing: the panel
    void drawTop()
    {
        save();
        scale(kS, kS);
        drawWireLogo(37.5f / kS, (kTopMid - 9.3f) / kS, 18.6f / kS);
        restore();
        box(kLcd[0], kLcd[1], kLcd[2], kLcd[3], Color(5, 5, 5), 3);
        snow(kLcd[0] + 1, kLcd[1] + 1, kLcd[2] - 2, kLcd[3] - 2);
        const Palette outside = kNow;
        if (day()) // the screen is dark in both
            kNow = kDark;
        std::string said;
        {
            const Blend mix(*this);
            drawScreenPicture();
            said = reading();
        } // the control and its value, on the top line
        if (typing) said = fullName(typeP) + "  " + typed + (blinkOn() ? "_" : " ");
        if (learning) said = learnP < 0 ? "midi learn  click a control" : fullName((uint32_t)learnP) + "  turn a knob";
        const size_t gap = said.find("  ");
        words(508, 101, said.substr(0, gap), 23, kInk, ALIGN_LEFT);
        if (gap != std::string::npos) words(1080, 101, said.substr(gap + 2), 23, kInk, ALIGN_RIGHT);
        kNow = outside;
        icon(ICON(kLeft), 512, kTopMid, 34);
        icon(ICON(kRight), 562, kTopMid, 34);
        icon(ICON(kDown), 1013, kTopMid, 28, kDim);
        std::string name = sideB ? bName() : aName(), side;
        if (naming) {
            name = nameBuf + (blinkOn() ? "_" : " ");
            side = "enter";
        } else if (!message.empty())
            side = message;
        const float all = 377; // for the name, and a message at its right; a long one takes the place of the name
        if (!naming && !side.empty() && wide(name, 26) + 16 + wide(side, 20) > all)
            words(606, kTopMid - 1, cut(side, all, 20), 20, kInk, ALIGN_LEFT);
        else {
            words(606, kTopMid - 1, cut(name, side.empty() ? all : all - 16 - wide(side, 20), 26), 26, kYellow,
                  ALIGN_LEFT);
            words(606 + all, kTopMid - 1, side, 20, kInk, ALIGN_RIGHT);
        }
        if (++looked % 10 == 0) changed = isChanged();
        const Icon top[4] = {ICON(kSave), ICON(kReset), ICON(kUndo), ICON(kRedo)};
        for (int k = 0; k < 4; ++k)
            icon(top[k], kTopIcons + k * kTopStep, kTopMid, 32,
                 (k == 1 && !changed) || (k == 2 && past.empty()) || (k == 3 && future.empty()) ? kNow.faint : kInk);
        icon(ICON(kCog), kTopIcons + 4 * kTopStep, kTopMid, 30, setup || learning ? kGreen : kInk);
        words(1387, kTopMid - 1, "analog", 20, kInk, ALIGN_RIGHT);
        words(1532, kTopMid - 1, "tune", 20, kInk, ALIGN_RIGHT);
        // "output" turns red for a moment when the output clips
        const auto t = std::chrono::steady_clock::now();
        if (const cx::Engine* e = complexEngine(getPluginInstancePointer())) {
            if (e->outPeak >= 1.f) clipped = t;
            const float dt = std::min(0.2f, std::chrono::duration<float>(t - meterAt).count());
            meterAt = t;
            meterDb = std::max(20.f * std::log10(e->outPeak + 1e-6f), meterDb - 40.f * dt);
            e->outPeak = 0;
            const float m = clamp01((meterDb + 48) / 54), h = kPicH - 32; // the level, -48 to +6 dB
            if (h * m > 1)
                box(1100, kPicY + 16 + h * (1 - m), 6, h * m,
                    t - clipped < std::chrono::seconds(1) ? Color(236, 74, 52) : kDark.ink);
        }
        words(1677, kTopMid - 1, "output", 20, t - clipped < std::chrono::seconds(1) ? Color(236, 74, 52) : kInk,
              ALIGN_RIGHT);
    }
    void drawFrame()
    {
        const auto card = [&](float x, float y, float X, float Y) {
            beginPath();
            rect(x, y, X - x, Y - y);
            strokeColor(kLine);
            strokeWidth(2);
            stroke();
        };
        card(10, 4, 1910, 62);  // logo, presets and the rest of the bar
        card(10, 62, 1910, kR); // how it plays, the screen, the morph
        rule(466, 62, 466, kR);
        rule(1136, 62, 1136, kR);
        rule(1758, 21.5f, 1758, 44.5f);
        wordmark(1883, kTopMid - 2.4f, 107, !day() ? Color(255, 255, 255) : kInk); // its small letters on the middle
        card(10, kR, 1910, kM);
        for (float x : {620.f, 800.f, 980.f, 1454.f}) rule(x, kR, x, kM);
        rule(10, 497, 1454, 497);
        const auto title = [&](float x, float y, const char* s) { words(x, y, s, 22, kYellow, ALIGN_LEFT); };
        title(36, kT, "OSC 1");
        title(36, kT2, "OSC 2");
        title(640, kT, "BLEND");
        title(640, kT2, "AMOUNT");
        title(820, kT, opt[kSecSub] ? "SUB TONE" : "SUB");
        title(820, kT2, "NOISE");
        title(1162, 96, "MORPH");
        title(1478, kT, "FILTER");
        title(1478, 524, "DRIVE");
        if (matrixOpen) {
            card(10, kM, 1910, kZ);
            title(36, kHead, setup ? "SETTINGS" : "MATRIX");
            icon(ICON(kCross), 1878, kHead, 30);
        } else {
            card(10, kM, 466, kZ);
            card(466, kM, 1454, kZ);
            card(1454, kM, 1910, kZ);
            title(1478, kHead, "EFFECTS");
        }
        for (int k = 0; k < kSections; ++k)
            if (optionShown(k)) {
                icon(ICON(kOptions), kOptX[k][0], kOptX[k][1], 24, opt[k] ? kGreen : kDim);
            }
        if (opt[kSecOsc1]) words(340, 444, "tuning", 20, kInk, ALIGN_LEFT);
        if (!opt[kSecBlend])
            words(640, 460, "osc 1", 20, kInk, ALIGN_LEFT), words(782, 460, blendWord(), 20, kInk, ALIGN_RIGHT);
        // the sources: the line under each glows with what it is doing
        eachWord([&](const Word& w, bool list) {
            const float y = lineOf(w, list);
            const char* name = w.name;
            const bool title = !list && (w.src < 5 || w.src >= 10), tabs = !list && isTab(w.src),
                       here = !tabs || isHere(w.src), on = armed == w.src || carry == w.src || (title && here);
            words(w.x, title ? y : y - 2, name, title ? 22 : 18,
                  title ? (armed == w.src || carry == w.src ? kInk
                           : here                           ? kYellow
                                                            : kDim)
                  : on  ? kInk
                        : kDim,
                  ALIGN_LEFT);
            moveIcon(w.x + wide(name, title ? 22 : 18) + (title ? 20 : 18), y - 1); // beside it the arrows
        });
        if (setup) return;
        const float mx = matrixOpen ? 1052.f : 1322.f;
        rule(mx - 13, kHead - 14, mx - 13, kHead + 14);
        words(mx, kHead - 2, "matrix", 18, matrixOpen ? kYellow : kInk, ALIGN_LEFT);
    }
    // While the morph is between the two sounds the controls stand between them too: for as long as this is there, the
    // panel reads the mix. (what is edited stays the side that shows)
    bool blended = false;
    float blendedAmount = 0, kept[kParamCount];
    struct Blend {
        EasyUI& u;
        const bool mine;
        explicit Blend(EasyUI& ui) : u(ui), mine(!ui.blended && ui.morphing())
        {
            if (!mine) return;
            float a[kParamCount], b[kParamCount], both[kParamCount];
            std::copy(u.vals, u.vals + kParamCount, u.kept);
            std::copy(u.sideB ? u.aVals : u.vals, (u.sideB ? u.aVals : u.vals) + kParamCount, a);
            std::copy(u.sideB ? u.vals : u.morphVals, (u.sideB ? u.vals : u.morphVals) + kParamCount, b);
            const float m = u.kept[pMorph];
            morphParams(a, b, m, both);
            const auto of = [&](const float* v, float& cut) { // what the two dials of the filter stand for in each
                std::copy(v, v + kParamCount, u.vals);
                cut = u.vals[u.linked() ? pFilterBase : pCtrlLevel];
                return u.amount();
            };
            float cutA, cutB;
            const float one = of(a, cutA), two = of(b, cutB);
            std::copy(both, both + kParamCount, u.vals);
            u.vals[pMorph] = m;
            u.vals[u.linked() ? pFilterBase : pCtrlLevel] = cx::lerpf(cutA, cutB, m);
            u.blendedAmount = cx::lerpf(one, two, m);
            u.blended = true;
        }
        ~Blend()
        {
            if (!mine) return;
            std::copy(u.kept, u.kept + kParamCount, u.vals);
            u.blended = false;
        }
    };
    void drawItem(const Ctl& c)
    {
        const float x = c.x * kS, y = (c.y + kTopPad) * kS, a = c.a * kS;
        const bool on = vals[c.p] > 0.5f;
        save();
        switch (c.t) {
        case Knob: {
            float v = rolled(c.p, ComplexUI::shown(c.p));
            if (c.p == pGateShape) v = gateEnvPos(gateZone(vals[c.p]) ? lastEnv : vals[c.p]);
            if ((c.p == pPolyVoices) && (int)vals[pVoiceMode] != kVmPoly) v = 0;
            if (c.val < 0) v = 1 - v;
            if (c.p == pEnvDown) v = 0.5f + 0.5f * amount();
            if (upright(c))
                lift(x, y, a, v, c.p);
            else
                knob(x, y, a, v, c.p, true, c.val < 0);
            if (const int d = assignDest(c.p); d >= 0) {
                const std::vector<int> v2 = sourcesOf(d);
                for (int k = 0; k < (int)v2.size(); ++k) {
                    float dx, dy;
                    dotAt(c, k, (int)v2.size(), dx, dy);
                    const bool here = hot == Handle{v2[(size_t)k], d};
                    beginPath();
                    circle(dx, dy, here ? kDotR + 2.f : kDotR);
                    fillColor(colorOf(v2[(size_t)k]));
                    fill();
                    strokeColor(here ? kInk : kBack);
                    strokeWidth(here ? 2.f : 2.5f);
                    stroke();
                }
            }
            if (!c.label) break;
            if (c.val == 2) { // its section is named after it
                break;
            }
            words(x, y + a + 22, nameOf(c), a < 39 ? 20 : 22); // its value is on the screen
            break;
        }
        case FaderH:
            if (c.p == pPanOne || c.p == pPanTwo)
                panSlider(x, y, a, vals[c.p], c.p);
            else
                slider(x, y, a, vals[c.p], c.p, false);
            if (c.p == pRandClose)
                words(1162, y, "random", 18, kInk, ALIGN_LEFT);
            else if (c.p != pMorph)
                words(36, y, c.label, c.p == pPanOne || c.p == pPanTwo ? 20 : 18, kInk, ALIGN_LEFT);
            break;
        case Radio: {
            const bool lit = (int)std::lround(vals[c.p]) == c.val;
            lamp(x, y, lit);
            if (c.label)
                words(x + 21, y, c.label, 20, lit ? kInk : kDim, ALIGN_LEFT);
            else
                wavePic(x + 21, y, 34, 15,
                        c.p == pCShapeTgt ? c.val
                                          : (c.val == 0   ? 2
                                             : c.val == 1 ? 1
                                                          : 3),
                        lit ? kYellow : kDim);
            break;
        }
        case Led:
            if (c.val == 3) {
                lamp(x, y, on);
                words(x + 21, y, c.label, 20, on ? kInk : kDim, ALIGN_LEFT);
                break;
            }
            toggle(x, y, c.val == 1 ? !on : on,
                   c.p == pFxOrder ? std::string(on ? "fx2 > fx1" : "fx1 > fx2") : std::string(c.label));
            break;
        case Lamp: toggle(x, y, on, c.label); break;
        case Num: {
            const int v = (int)std::lround(vals[c.p]);
            const bool voices = c.p == pPolyVoices || c.p == pVUnison;
            if (voices) words(x, y + 54, c.label, 20);
            const float half =
                voices ? 36 : 18; // a little screen; that of the voices is as high as the dials beside it
            const Palette outside = kNow;
            if (day()) kNow = kDark; // black in both skins, like the others
            box(x - a, y - half, a * 2, half * 2, screen(), 5);
            snow(x - a + 2, y - half + 2, a * 2 - 4, half * 2 - 4);
            words(x, y, voices ? brief(c.p) : countText(c.p, v ? v : lastCount(c.p)), voices ? 32 : 18);
            icon(ICON(kLeft), x - a + 17, y, 20, kDim);
            icon(ICON(kRight), x + a - 17, y, 20, kDim);
            kNow = outside;
            break;
        }
        case Drop:
            menuBox(x - a, y - 18, a * 2,
                    dropText(c, c.val == 0 ? fxFamily((int)vals[c.p]) : (int)std::lround(vals[c.p])));
            break;
        case StepBar: bar(c, x, y, a); break;
        case Act:
            if (c.val == kLoopOn || c.val == kPressOn || c.val == kRowsOn)
                toggle(x - a, y, c.val == kLoopOn ? looping() : c.val == kPressOn ? pressing() : rows(), c.label);
            else if (c.val >= kCopyA && c.val <= kPasteB) {
                const bool paste = c.val == kPasteA || c.val == kPasteB, off = paste && clip().empty();
                icon(paste ? ICON(kPaste) : ICON(kCopy), x, y, 26,
                     off                          ? kNow.gone
                     : (c.val >= kCopyB) == sideB ? kInk
                                                  : kDim);
            } else if (c.val == kMorphSoundA || c.val == kMorphSoundB)
                dice(x, y, 26, (c.val == kMorphSoundB) == sideB ? kInk : kDim);
            else if (c.val == kPickA)
                menuBox(x - a, y - 18, a * 2, aName(), sideB ? kDim : kInk);
            else if (c.val == kPickB)
                menuBox(x - a, y - 18, a * 2, bName(), sideB ? kInk : kDim);
            else if (c.val == kFxTabA || c.val == kFxTabB) {
                const bool here = fxTab == (c.val == kFxTabB);
                words(x - a, y - 2, fxWord(c.val == kFxTabB), 20, here ? kInk : kDim, ALIGN_LEFT);
                box(x - a, y + 17, a * 2, 3, here ? kYellow : kLine);
            } else if (c.label)
                menuBox(x - a, y - 18, a * 2, c.label, kInk, false);
            break;
        default: break;
        }
        restore();
    }
    void drawMatrixRows()
    {
        listSlots();
        const Color empty = kNow.empty;
        for (int k = 0; k < 2; ++k) {
            const float x = 36 + k * 954.f;
            words(x, kP + 14, "source", 19, kDim, ALIGN_LEFT);
            words(x + 190, kP + 14, "amount", 19, kDim, ALIGN_LEFT);
            words(x + 620, kP + 14, "destination", 19, kDim, ALIGN_LEFT);
        }
        for (int k = 0; k < kSlotsShown; ++k) {
            const int i = k + slotTop;
            const float x = slotX(k), y = slotY(k), mid = x + 345;
            rule(x, y + 28, x + 894, y + 28, kNow.row, 1.5f);
            if (i >= (int)slots.size()) {
                const bool next = i == (int)slots.size(); // the row a new connection goes in
                box(x, y - 18, 170, 36, next ? kWell : empty, 5);
                box(x + 190, y - 6, 310, 12, empty);
                rule(mid, y - 11, mid, y + 11, kNow.faint);
                box(x + 620, y - 18, 220, 36, next ? kWell : empty, 5);
                if (next) {
                    icon(ICON(kPick), x + 596, y, 24, kDim);
                    icon(ICON(kDown), x + 151, y + 1, 20, kDim);
                    icon(ICON(kDown), x + 821, y + 1, 20, kDim);
                }
                continue;
            }
            const Slot& s = slots[i];
            const Color c = colorOf(s.src);
            menuBox(x, y - 18, 170, s.src < 0 ? "" : kSrcWords[s.src], kInk);
            if (s.src >= 0) box(x, y - 18, 4, 36, c);
            const float v = s.link == pFilterFree ? s.amount
                            : s.whole()           ? s.amount / most(matParam((uint32_t)s.src, (uint32_t)s.dst))
                                                  : s.amount,
                        e = mid + 155 * v;
            box(x + 190, y - 6, 310, 12, kNow.slot);
            if (s.link != pVolEnv && s.whole()) box(std::min(mid, e), y - 3, std::fabs(e - mid), 6, kTrack);
            rule(mid, y - 11, mid, y + 11, kDim);
            if (s.link == pVolEnv)
                words(x + 566, y, "on", 18, kInk, ALIGN_RIGHT);
            else if (s.whole()) {
                box(e - 10, y - 17, 20, 34, kNow.thumb, 2);
                box(e - 1.5f, y - 11, 3, 22, c);
                char b[16];
                std::snprintf(b, sizeof(b), "%+d%%", (int)std::lround(v * 100));
                words(x + 566, y, b, 18, kInk, ALIGN_RIGHT);
            }
            icon(ICON(kPick), x + 596, y, 24, pick == i ? kInk : kDim);
            menuBox(x + 620, y - 18, 220, s.dst < 0 ? "" : place(s.dst), kInk);
            icon(ICON(kCross), x + 876, y, 22, kDim);
        }
        const int all = (int)slots.size() + 1;
        if (all > kSlotsShown) { // more rows than fit: the wheel scrolls
            box(1901, kP + 34, 4, 364, kWell);
            box(1901, kP + 34 + 364.f * (float)slotTop / (float)all, 4, 364.f * kSlotsShown / (float)all, kDim);
        }
    }
    void drawPop()
    {
        const std::vector<int> items = popItems();
        float x, y, w, h;
        popBox(x, y, w, h);
        box(x + 4, y + 6, w, h, Color(0, 0, 0, 0.35f), 5);
        box(x, y, w, h, kBack, 5);
        beginPath();
        NanoVG::roundedRect(x, y, w, h, 5);
        strokeColor(kNow.edge);
        strokeWidth(2);
        stroke();
        const int cur = pop.slot < (int)slots.size() ? (pop.dst ? slots[pop.slot].dst : slots[pop.slot].src) : -1;
        for (int i = 0; i < (int)items.size(); ++i) {
            const float X = x + 4 + (float)(i / kPopRows) * kPopW, Y = y + 4 + (float)(i % kPopRows) * kPopH;
            if (i == pop.hover) box(X, Y, kPopW, kPopH, kNow.hover, 3);
            if (pop.item) {
                words(X + 12, Y + kPopH * 0.5f, itemName(items[i]), 17, kInk, ALIGN_LEFT);
                continue;
            }
            if (!pop.dst) box(X + 8, Y + 8, 4, 16, colorOf(items[i]));
            words(X + (pop.dst ? 12 : 22), Y + kPopH * 0.5f,
                  cut(pop.dst ? place(items[i]) : kSrcWords[items[i]], kPopW - 26, 17), 17,
                  items[i] == cur ? kYellow : kInk, ALIGN_LEFT);
        }
    }
    void onNanoDisplay() override
    {
        for (int k = 0; k < 2; ++k) {
            std::memmove(hist[k], hist[k] + 1, sizeof(float) * 239);
            hist[k][239] = srcNow[3 + k];
        }
        kNow = day() ? kLight : kDark;
        const float sc = getWidth() / W;
        scale(sc, sc);
        box(0, 0, W, kWinH, kBack);
        // powder coat, a grain to a pixel of the full size
        if (!grainPic.isValid() || grainWhite != day()) {
            grainWhite = day();
            grainPic = createImageFromRGBA(texture::kGrain, texture::kGrain, texture::grain(day()).data(),
                                           IMAGE_GENERATE_MIPMAPS | IMAGE_REPEAT_X | IMAGE_REPEAT_Y);
        }
        const float tile = texture::kGrain / kS;
        beginPath();
        rect(0, 0, W, kWinH);
        fillPaint(imagePattern(0, 0, tile, tile, 0, grainPic, 1));
        fill();
        save();
        scale(1 / kS, 1 / kS);
        drawFrame();
        drawTop();
        {
            const Blend mix(*this);
            if (shown(kEnv))
                shapeRow(kEnvRow, gateZone(vals[pGateShape]) ? -9 : 8 * envPos()); // where the modulation has it
        }
        if (setup)
            drawSetup();
        else if (matrixOpen)
            drawMatrixRows();
        else {
            const Blend mix(*this);
            if (shown(kLoop)) shapeRow(kCycleRow, 7 * live(pCycShape)); // the shape of this cycle
            if (shown(kLoopMain)) drawUnsure();
        }
        {
            const Blend mix(*this);
            for (const Ctl& c : ctls)
                if (onPage(c)) drawItem(c);
        }
        if (((carry >= 0 || pick >= 0) && carried) || armed >= 0) { // what the source can move
            const int from = pick >= 0 && pick < (int)slots.size() ? slots[pick].src : -1;
            const int s = pick >= 0 ? (from >= 0 ? from : 0) : carry >= 0 ? carry : armed;
            const Ctl* over = carry >= 0 || pick >= 0 ? target(px(carryX), py(carryY)) : nullptr;
            for (const Ctl& c : ctls) {
                if ((c.t != Knob && c.t != FaderH) || !onPage(c) || assignDest(c.p) < 0 || c.val == 1) continue;
                const float x = c.x * kS, y = (c.y + kTopPad) * kS, a = c.a * kS;
                beginPath();
                if (upright(c))
                    rect(x - 25, y - a - 14, 50, a * 2 + 28);
                else if (c.t == Knob)
                    circle(x, y, a + 11);
                else
                    rect(x - 14, y - 24, a + 28, 48);
                strokeColor(colorOf(s));
                strokeWidth(over == &c ? 5.f : 1.5f);
                stroke();
            }
            if (const int i = carry >= 0 ? rowUnder(carryX, carryY) : -1; i >= slotTop && i < slotTop + kSlotsShown) {
                beginPath();
                rect(slotX(i - slotTop) - 6, slotY(i - slotTop) - 24, 906, 48);
                strokeColor(colorOf(s));
                strokeWidth(2);
                stroke();
            }
            if (pick >= 0) icon(ICON(kPick), carryX, carryY, 36, over ? kInk : colorOf(s));
            if (carry >= 0) {
                const float w = wide(kSrcWords[s], 18) + 24;
                box(carryX + 14, carryY + 12, w, 32, colorOf(s), 3);
                words(carryX + 14 + w * 0.5f, carryY + 28, kSrcWords[s], 18, Color(16, 16, 17));
            }
        }
        drawModuleLocks();
        if (learning) drawLearning();
        if (pop.open) drawPop();
        restore();
        translate(0, kTopPad); // from here the shared parts, in their own units
        if (lockCount()) drawOwnLocks();
        if (dropOpen) drawDropList();
        if (menuOpen) drawMenu();
        if (ctxOpen) drawCtx();
        drawTip();
    }
};

UI* createUI()
{
    return new EasyUI();
}

END_NAMESPACE_DISTRHO
