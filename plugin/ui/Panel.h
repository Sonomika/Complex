// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The panel: everything you see and click. Drawn with NanoVG in a space of 1000 x 620 that scales with the window.
// This file has the state and the list of functions; each group of functions is in the .cpp named after it.
#pragma once

#include "DistrhoUI.hpp"
#include "../Dsp.h"
#include "../Params.h"
#include "../presets/Packs.h"
#include "../presets/Genome.h"
#include "Tips.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <future>
#include <initializer_list>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

START_NAMESPACE_DISTRHO
// the engine behind this panel, for the lights, meters and the scope (defined in Plugin.cpp)
const cx::Engine* complexEngine(void* plugin);
const char* complexSound(void* plugin);

// sizes, positions and the kinds of control, shared by all the panel files
namespace panel {
constexpr float W = 1000.f, H = 620.f, kTopPad = 10.f, kWinH = H + kTopPad,
                PI = 3.14159265f; // the panel is drawn below a small margin, to match the space at the bottom
constexpr float FY = 324.f, FL = 148.f;
constexpr float kKnobL = 24.f, kKnobS = 19.f; // two knob sizes
// shared rows so buttons and knobs line up across sections
constexpr float kRowKnob = 144.f; // row B: dial, suspend, xlfo, assign, waveshape knob
constexpr float kRowBtn = 212.f;
constexpr float kCapHW = 9.f;
constexpr float kBlackBtn = 12.f;
// half width of a slider cap (narrow)
constexpr float kVoicesTopY = 55.f, kVoicesLabY = 85.f, kTopHead = 24.f; // voices row, top left strip
constexpr float kVoicesXs[6] = {
    50.f,  110.f, 170.f, 230.f,
    290.f, 350.f}; // glide analog voices spread | drive amount, type       // row B: every black button + its LED group
constexpr float kRowLow = 564.f;       // row C: width, uncertainty, height, env, control, size
constexpr float kRowBottomBtn = 594.f; // row C: the black buttons under the sliders + trigger // vertical fader top +
                                       // travel (cap stays clear of labels and LEDs)
enum CtlType {
    FaderV,
    FaderH,
    Knob,
    Led,
    Radio,
    CycleBtn,
    PresetBtn,
    MatCell,
    DialKnob,
    ModeBtn,
    KeyTrigLed,
    UncLed,
    ComboBtn,
    Lamp,
    DialTgt,
    Pick,
    OptIcon,
    OptClose,
    Act,
    Drop,
    StepBar,
    Num
};
// option menus, shown in the top strip in place of the logo; each opens from the small icon in its section
enum Menu {
    kMenuNone,
    kMenuMatrix,
    kMenuPitch,
    kMenuCycler,
    kMenuModOsc,
    kMenuGate,
    kMenuFx,
    kMenuXlfo,
    kMenuVoices,
    kMenuMorph,
    kMenuSub,
    kMenuDrive,
    kMenuCount
};
enum ComboId { kCbModAmFm, kCbFreq, kCbDepth, kCbPitch, kCbTimbre, kCbTrigger };
enum PresetAction { kEsc, kRecall, kStore, kEdit, kRand, kPrev, kNext };
static const int kProgBtns[5] = {kPrev, kNext, kRecall, kStore, kRand}; // the row under the screen, left to right
inline float progBtnX(int k)
{
    for (int i = 0; i < 5; ++i)
        if (kProgBtns[i] == k) return 42.f + 42.f * i;
    return 0;
}
enum ArmMode { kArmNone, kArmSuspend, kArmUncert, kArmAssign };
// the matrix list
static constexpr uint8_t kMatOrder[kMatAll] = {2,  3,  4,  0,  1,  48, 27, 5,  19, 28, // oscillators
                                               6,  13, 8,  25, 26, 18,                 // gate
                                               7,  10, 11, 12, 36, 37, 14, 39, 38,     // modulators
                                               21, 22, 23, 24,                         // voices
                                               20, 29,                                 // the whole sound
                                               15, 9,  30, 40, 31, 32, 41, 42, 43,  // fx 1, in the order of its knobs
                                               16, 17, 33, 44, 34, 35, 45, 46, 47}; // fx 2
struct Ctl {
    CtlType t;
    uint32_t p;
    float x, y, a;
    int val;
    const char* label;
    int page; // 0 always, 1 main, 2 edit
};
} // namespace panel
using namespace panel;

class ComplexUI : public UI {
public:
    ComplexUI();

protected:
    // ------------------------------------------------------------ host callbacks
    void parameterChanged(uint32_t index, float value) override;
    void uiIdle() override;

    // ------------------------------------------------------------ layout
    static constexpr float kFx1X = 848, kFx2X = 934;
    // the slider offset as the engine quantizes it (relative to the root; the note played adds the key)
    int quantSemis(float semis) const;
    float kStepX = 522, kStepW = 33; // the step bars
    int xlPage = 0;
    bool xlSteps() const { return vals[pXShape] > 0.5f; }
    static constexpr uint32_t kMatCols = 8;
    // the columns from left to right; the midi controllers come last, on the second page
    static uint32_t matColumn(uint32_t i) { return i < 7 ? i : i == 7 ? kMatPaged : i - 1; }
    static constexpr int kMatVis = 6;
    int matPage = 0, matTop = 0;
    bool matDrag = false;
    float matWheel = 0; // cycler .. pressure across, or the two midi controllers
    static int matRowOf(int d);
    void placeCells();
    void matScrollTo(int top);
    static constexpr float kBarX = 961, kBarH = 76; // the scroll bar
    bool overMatrix(float x, float y) const;
    static constexpr float kGridX = 484, kGridY = 26.5f, kCellW = 58.6f, kCellH = 12.7f, kLcdX = 33, kLcdY = 117.f,
                           kLcdW = 185, kLcdH = 68;

    // ------------------------------------------------------------ drawing helpers
    // ---------------- skins (Skin.cpp): Dark is black with white print and red lamps, Light its opposite
    enum SkinId { kSkinDark = 4, kSkinLight = 5 }; // these numbers are saved
    int skin = kSkinDark;                          // until another is chosen
    bool day() const { return skin == kSkinLight; }
    Color grey(int dark, int light, float a = 1.f) const
    {
        return day() ? Color(light, light, light, a) : Color(dark, dark, dark, a);
    }
    void loadSkin(); // the choice is kept on disk, so every Complex opens with it
    void setSkin(int s);
    static const char* skinName(int s);
    void drawWireLogo(float left, float top, float h);
    void roundedRect(float x, float y, float w, float h, float r) // the panel is square
    {
        NanoVG::roundedRect(x, y, w, h, std::min(r, 1.f));
    }
    Color onAccent() const { return day() ? Color(250, 250, 249) : Color(16, 16, 17); } // text on the accent
    const char* say(const char* s) const; // the same in the words of this panel (Words.cpp)
    bool verbatim = false;                // while a preset name is drawn: leave the words alone
    mutable std::unordered_map<std::string, std::string> said;
    Color ink(float a = 1.f) const { return day() ? Color(18, 18, 19, a) : Color(226, 227, 228, a); }
    Color tint(Color c) const; // the lists and pop-ups are given in blues: the same, in this skin
    void label(float x, float y, const char* s, float size, int align = ALIGN_CENTER | ALIGN_MIDDLE,
               Color c = Color(0, 0, 0, 0.f));
#ifdef COMPLEX_LINT
    struct LBox {
        float x0, y0, x1, y1;
        std::string s;
    };
    std::vector<LBox> lintText, lintLines, lintCtl;
    bool linted = false;
#endif
    void line(float x0, float y0, float x1, float y1, float w = 1.5f, Color c = Color(0, 0, 0, 0.f));
    float norm(uint32_t p) const;
    static bool isFxSelect(uint32_t p) { return p == pFxType || p == pFx2Type; }

    // ---------------- modulation on the control itself: a coloured arc (or bar) for how far the matrix can move it, a
    // dot for where it is now
    static int modDest(uint32_t p) { return assignDest(p); }
    static Color srcColor(int s);
    // the reach of every source from the control's position, as a fraction of its travel
    bool modReach(int d, float& lo, float& hi, int& strongest) const;
    float modLive(int d) const;
    int oldSteps = 0;
    float srcNow[kMatRows] = {}, gateNow = 0; // read straight from the engine (uiIdle)
    static float cx_shape(int i, float p) { return cx::Cycler::shapeAt(i, p, 0.5f); } // the engine's own shapes

    // ------------------------------------------------------------ edit page
    // one step of the xlfo: its value (up / down from the middle) or its level (from the bottom)
    float stepSemis() const; // a full bar in semitones when the xlfo goes to pitch (0 = it doesn't)
    void setStep(const Ctl& c, float y);
    // ---------------- dropdowns: val 0 = kind of effect, 1 = its type, 2 = a list setting (scale, root, tuning)
    const Ctl* dropOpen = nullptr;
    int dropHover = -1;
    static constexpr float kDropRow = 17.f;
    static constexpr int kDropRows = 12;
    int dropCount(const Ctl& c) const;
    // list position <-> value (the scales are listed in groups, not in number order)
    int dropValue(const Ctl& c, int i) const;
    int dropCurrent(const Ctl& c) const;
    const char* dropText(const Ctl& c, int v) const;
    void dropPick(const Ctl& c, int i);
    bool twoRows = false; // show the levels under the steps when the sound doesn't use them too; yours, not the sound's
    void keepRows();
    int lastStep = 1, lastDepth = 5, lastTimbre = 5, lastTwo = 1; // what each steps switch comes back to
    int& lastCount(uint32_t p)
    {
        return p == pDepthSteps ? lastDepth : p == pTimbreSteps ? lastTimbre : p == pModPitchStep ? lastTwo : lastStep;
    }
    static bool isPitch(uint32_t p) { return p == pPitchStep || p == pModPitchStep; }
    static bool isCount(uint32_t p) { return isPitch(p) || p == pDepthSteps || p == pTimbreSteps; }
    static int minCount(uint32_t p) { return isPitch(p) ? 1 : 2; }
    std::string countText(uint32_t p, int v) const;
    float shown(uint32_t p) const; // where a slider really is once its steps are on, 0 .. 1
    bool pitchSnaps() const { return vals[pPitchStep] > 0.5f || vals[pQuantize] > 0.5f; }
    void switchCount(uint32_t p, bool on);
    // from the number box: 1 = octaves and fifths, then 1 .. 12 semitones
    void setCount(uint32_t p, int v);
    // the scale and its root are faded while the scale lock is off (with the keyboard off the steps count from the
    // root)
    float dropColW(const Ctl& c) const { return c.p == pScale ? 92.f : c.a * 2; }
    int dropCols(const Ctl& c) const { return (dropCount(c) + kDropRows - 1) / kDropRows; }
    int dropAt(float x, float y) const;
    void dropPlace(const Ctl& c, float& x, float& y) const; // where an open list has its corner
    std::vector<float> diceFrom, diceGave; // the sound the dice started from, and the last one they made
    void drawDropList();
    // does a menu hold anything switched on or changed? (its icon is then solid)

    // ------------------------------------------------------------ preset browser: folders on the left, presets on the
    // right
    // ---------------- preset browser: directories on the left, the list in columns, what the preset is on the right.
    // A click loads and leaves it open, so you can audition; right-click marks a favourite; typing searches.
    struct MenuItem {
        float x, y, w, h;
        uint32_t preset;
    };
    static constexpr float kFolderX = 32, kFolderW = 178, kFolderY = 62, kFolderH = 21.0f; // room for all the folders
    static constexpr float kListX = 238, kListY = 62, kRowH = 23, kColW = 163, kInfoX = 742;
    static constexpr int kListRows = 21, kListCols = 3;
    static constexpr uint32_t kFolderUser = 1000, kFolderAll = 1001, kFolderFav = 1002, kFolderTitle = 1003;
    std::string query;
    uint32_t lastItem = ~0u, lastItemTime = 0;
    int menuScroll = 0;
    std::vector<std::string> favs;
    uint32_t folderCount() const { return 3 + (uint32_t)folders.size() + (firstPack < folders.size() ? 1 : 0); }
    static constexpr int kFoldersShown = 26; // the rest are reached with the wheel
    int folderTop = 0;
    void scrollFolders(int top) { folderTop = std::max(0, std::min((int)folderCount() - kFoldersShown, top)); }
    uint32_t folderRow(int row) const; // all, favourites, user, the numbered ones, the packs
    const char* folderName(uint32_t f) const;
    uint32_t folderOf(uint32_t presetIndex) const;
    std::string favKey(uint32_t i) const { return (i < ownFrom() ? "F:" : "U:") + std::string(presetName(i)); }
    // ---------------- its other page: tags instead of folders (TagPage.cpp). Kinds add up, the others narrow it down
    bool tagPage = false;
    uint64_t tagPick = 0;
    uint32_t tagging = ~0u; // the preset that is being given its tags
    int tagHover = -1;
    std::unordered_map<std::string, uint64_t> ownTags; // kind and sound as chosen by the user
    std::unordered_map<std::string, uint64_t> heard;   // the user's presets, as measured
    std::future<uint64_t> hearing;                     // one of them, being listened to
    std::string hearingKey;
    std::string heardKey(const UserPreset& u) const;
    uint64_t tagsFor(uint32_t i) const;
    bool tagRect(int t, float& x, float& y) const;
    int tagAt(float x, float y) const;
    void tagClick(int t);
    void loadTags();
    void saveTags() const;
    void listen();
    void drawTags();
    void drawTagsOf(uint32_t i, float y);
    bool isFav(uint32_t i) const { return std::find(favs.begin(), favs.end(), favKey(i)) != favs.end(); }
    void toggleFav(uint32_t i);
    void loadFavs();
    void saveFavs() const;
    static std::string lower(std::string s);
    std::vector<uint32_t> folderPresets(uint32_t f) const;
    // what the middle shows: the open directory, or the search over everything
    std::vector<uint32_t> menuList() const;
    int menuCols() const { return ((int)menuList().size() + kListRows - 1) / kListRows; }
    void scrollMenu(int d);
    // scroll so the loaded preset is in view
    void showCurrent();
    void openBrowser(uint32_t folder, bool forB = false);
    // arrows: step through the list that is showing
    void stepInList(int d);
    std::vector<MenuItem> menuLayout() const;
    // actions, bottom right: two columns
    static constexpr float kActY = 494, kActW = 104, kActH = 24, kActGap = 10;
    // ---------------- genome page of the browser: up to three parents, how much of 2 and 3, how far to wander, eight
    // children
    struct Kid {
        std::string name;
        std::vector<float> v;
        bool kept = false;
    };
    struct Parent {
        std::string name;
        std::vector<float> v;
        int from = -1;
    }; // empty name = free; from = its preset (-1 = a child)
    bool genome = false;
    Parent parents[3];
    float genMix = 0.5f, genMutate = 0.2f;
    int genDrag = -1, kidSel = -1, genHover = -1, gen = -1;
    std::vector<std::vector<Kid>>
        gens; // every generation since the browser was opened, so nothing is lost by generating again
    std::mt19937 genRng{(uint32_t)std::chrono::steady_clock::now().time_since_epoch().count()};
    static constexpr float kGenW = 224.f, kSlotY = 104, kSlideY = 198, kGenBtnY = 246, kKidY = 306, kKidH = 23,
                           kKeepY = 500;
    static constexpr int kKids = 8;
    // what is under the mouse: 0-2 slot, 10-12 clear slot, 20/21 sliders, 30 generate, 40-47 child, 50 keep, 51 use as
    // parent, 60/61 older / newer generation
    int genAt(float x, float y) const;
    // selecting in the list: click adds a preset (and plays it), click again takes it out; past three, the newest
    // replaces the last
    int parentOf(uint32_t k) const;
    int parentCount() const;
    void dropParent(int i);
    void toggleParent(uint32_t k);
    void setParent(int i);
    void generate();
    void hearKid(int k);
    void keepKid();
    bool genClick(int g, float x);
    void genSlide(float x);
    void drawGenome();
    static constexpr int kActCount = 7;
    static const char* actName(int i);
    bool actEnabled(int i) const { return i >= 3 ? true : (i == 2 ? !userPresets.empty() : preset >= ownFrom()); }
    void actRect(int i, float& x, float& y, float& w) const;
    int actionAt(float mx, float my) const;
    void star(float x, float y, float r, bool on);
    void drawActions();
    void doAction(int a);
    static std::string documentsDir();
    void uiFileBrowserSelected(const char* filename) override;
    int folderAt(float x, float y) const;
    void folderIcon(float x, float y, bool open);
    // a few facts about a preset, read from its settings
    std::vector<std::pair<std::string, std::string>> presetFacts(uint32_t idx) const;
    // ---------------- the whole matrix at once, over the panel: every control down the side, every source across the
    // top
    bool bigMat = false;
    int bigCell = -1, bigLast = -1; // the cell under the mouse: row * 16 + column
    static constexpr float kBigX = 262, kBigW = 70, kBigY = 48, kBigGap = 6;
    static constexpr int kBigGroups = 7;
    static constexpr int kFxRow = 31; // the first row that belongs to the effects
    int bigPage = 0;                  // 0 the sound, 1 the effects
    int bigFirst() const { return bigPage ? kFxRow : 0; }
    int bigEnd() const { return bigPage ? (int)kMatAll : kFxRow; }
    float bigH() const { return bigPage ? 28.f : 18.1f; }
    int dstKnob(int d) const;         // which of its seven settings an effect destination is, or -1
    std::string dstName(int d) const; // as the knob is called with the effect chosen now
    bool dstIdle(int d) const;        // a setting that effect does not have
    static int groupStart(int g);
    float bigRowY(int k) const;
    int bigAt(float x, float y) const;
    static uint32_t bigParam(int cell) { return matParam((uint32_t)(cell % 16), kMatOrder[cell / 16]); }
    void bigEdit(uint32_t p, float v);
    void drawMenu();
    // ------------------------------------------------------------ the screen (a cyan OLED)
    // pages: idle = preset + oscilloscope; moving a control = its page (value bar, cycler shape, envelope, assignment)
    enum ReadKind { kReadText, kReadBar, kReadBipolar, kReadShape, kReadEnv, kReadAssign };
    int readKind = kReadText;
    uint32_t readParam = 0;
    int uncSel = 0;
    // output level down the right edge of the screen: -48 .. +6 dB, amber near the top, red = clipping (the red tip
    // stays lit for 2 s)
    float meterDb = -60, meterHold = -60;
    std::chrono::steady_clock::time_point clipAt{}, holdAt{}, meterT{};
    static constexpr float kXAt = 169.f, kUncW = 71.f; // the uncertainty columns leave room for the cross
    bool screenMode() const;
    bool overScreenX(float x, float y) const;
    void closeScreenMode();
    virtual bool inLcd(float x, float y) const
    {
        return x >= kLcdX && x <= kLcdX + kLcdW && y >= kLcdY && y <= kLcdY + kLcdH;
    }

    // window pixels per panel unit: mouse positions arrive in window pixels, while getWidth() stays at the panel's own
    // size
    float evScale() const;

    // ------------------------------------------------------------ main draw
    void drawControls(); // every control that is on the page

    // ------------------------------------------------------------ interaction
    bool dialHidden(const Ctl& c) const;
    virtual bool onPage(const Ctl& c) const;
    // the small lights on the front panel only show state; the black buttons change it (switches in the option menus
    // stay clickable)
    static bool isPanelLight(const Ctl& c);
    virtual const Ctl* hit(float x, float y) const;

    void edit(uint32_t p, bool started);
    void setParam(uint32_t p, float v);
    bool blinkOn() const;

    // ---------------- hold-and-move modes (click to hold, click again to release)
    void arm(int mode);
    void disarm(bool commit);
    static int assignDest(uint32_t p);
    // while uncertainty or assign is held: which parameter does moving control p set?
    //   uncertainty: the cycler controls set their randomness; any assignable control gets a cycler route
    //   assign:      any assignable control gets an XLFO route
    static uint32_t armTarget(int mode, uint32_t p);
    static uint32_t uncertTarget(uint32_t p);
    // the black buttons under each column: step through the LED combinations (shift = the "hold" function)
    void setMany(std::initializer_list<std::pair<uint32_t, float>> list);
    static int bit(float v) { return v > 0.5f ? 1 : 0; }
    void comboPress(int id, bool hold);
    // black buttons that also do something when held: step straight away on the press and remember how to undo it
    void pressHoldable(const Ctl* c, bool shift);
    // The computer keyboard belongs to the host (it plays notes) except while you are typing a name or a search.
    bool searchFocus = false;
    bool typing = false; // a value
    bool wantKeys() const { return naming || typing || (menuOpen && searchFocus); }
    void shareKeyboard();
    bool wantedKeys = false;
    uint lastChar = 0;
    std::chrono::steady_clock::time_point lastCharAt; // some hosts deliver a typed letter twice
    bool repeatedChar(uint ch);
    static bool mouseReallyDown();
    void escape();
    // presets by number: Init, what is in the packs, then the user's own
    uint32_t ownFrom() const { return 1 + (uint32_t)packs.size(); }
    uint32_t presetTotal() const { return ownFrom() + (uint32_t)userPresets.size(); }
    const char* presetName(uint32_t i) const;
    // is the cycler / xlfo actually reaching the sound? (they always run, west coast style; the lights only show it
    // when they're used)
    bool xlfoUsed() const;
    // after a whole-patch change (preset, recall, rand): also hand the full patch to the engine in one message
    void pushPatch() { setState("patch", patchText(vals).c_str()); }
    // ---------------- locks: right-click a control and it keeps its value when the preset changes (saved with the
    // session)
    bool locked[kParamCount] = {};
    std::vector<uint32_t> lockParams(const Ctl& c) const;
    void sendLocks();
    // ---------------- right-click menu on the screen: init and friends
    bool ctxOpen = false;
    int ctxHover = -1;
    float ctxX = 0, ctxY = 0;
    static constexpr float kCtxW = 116.f, kCtxRow = 19.f;
    // in the preset browser: favourite (on a preset) and the folder on disk
    bool ctxBrowser = false;
    uint32_t ctxPreset = ~0u;
    std::vector<int> ctxItems() const;
    float ctxW() const { return ctxBrowser ? 150.f : kCtxW; }
    int ctxCount() const { return (int)ctxItems().size(); } // recall, store and rand have their own buttons
    int ctxAt(float x, float y) const;
    void ctxPick(int i);
    void drawCtx();
    int lockCount() const;
    bool toggleLock(float x, float y);
    // new preset values are in vals: put the locked ones back
    void keepLocked(const std::vector<float>& before);
    void drawLock(const Ctl& c);
    // ---------------- preset morph: a = the panel, b = morphVals
    bool hasMorph = false, pickB = false;
    std::string morphName, panelName; /* after a swap: whose sound the panel holds */
    float morphVals[kParamCount] = {};
    void stateChanged(const char* key, const char* value) override;
    bool autoB = false; // b is simply the next preset, until one is chosen
    void sendMorph(const std::string& name, bool automatic = false);
    void presetValues(uint32_t idx, float* out) const;
    // The name of the sound outlives the window: the plugin keeps it, and it is saved in the song
    std::string soundText() const;
    void readSound(const std::string& text);
    void findSound();
    bool isPreset(uint32_t i) const; // are these its settings?
    void keepSound();
    std::string soundSent;
    int soundWait = 0; // -1: known
    std::string aName() const { return panelName.empty() ? std::string(presetName(preset)) : panelName; }
    // turning morph before choosing b: take the next preset, so the knob always does something
    void ensureMorph();
    bool morphing() const { return hasMorph && vals[pMorph] > 0.0005f; }
    // The panel shows the side the morph knob is nearer to: vals is what is shown and edited. On side b the sound of
    // the panel proper (a, the values the host knows) waits in aVals, and changes go to morphVals.
    bool sideB = false, bChanged = false;
    float aVals[kParamCount] = {};
    int onA = 0;                    // > 0 while something works on a itself
    bool isShared(uint32_t p) const // how you play, not part of either sound; and the effects, if they stay
    {
        return P(p).output || p == pMorph || p == pTune || p == pRandClose || p == pBendRange || p == pMpe ||
               p == pModCh2 || p == pKeepFx || p == pPolyVoices || p == pNotePrio ||
               (vals[pKeepFx] > 0.5f && isFxParam(p));
    }
    const float* sideA() const { return sideB ? aVals : vals; }
    void goSide(bool b);
    void updateSide();
    void saveB(); // edits of b so far, into the session
    struct OnA {  // while it lives, vals is a
        ComplexUI* ui;
        explicit OnA(ComplexUI* u) : ui(u)
        {
            ++ui->onA;
            ui->goSide(false);
        }
        ~OnA()
        {
            if (--ui->onA == 0) ui->updateSide();
        }
    };
    // make the blend you hear the panel's own sound, morph back at a
    void bakeMorph();
    enum MorphAct {
        kMorphPickB,
        kMorphPresetB,
        kMorphCopy,
        kMorphSwap,
        kMorphKeep,
        kMorphSoundB,
        kMorphPickA,
        kMorphPresetA,
        kMorphSoundA,
        kMorphBoth
    };
    static constexpr float kMorphA = 485.f, kMorphB = 889.f; // the two columns of the morph menu
    void morphAction(int k);
    void morphStep(bool b, int dir);             // the next or previous preset on that side
    void pinB();                                 // b stops being "whatever comes next" and stays what it is
    template <class Fn> void changeA(Fn change); // a new sound on the panel, b and the morph knob where they were
    void randomB(bool preset);
    // one side of the morph, kept until the host closes: every open panel can paste it
    static std::string& clip();
    void copySide(bool b);
    void pasteSide(bool b);
    // where a factory preset or randomise sent the xlfo. Anything else was assigned by hand, and randomise keeps it
    float autoLfo[kMatAll] = {};
    bool lfoByHand() const;
    void keepLfo(const float* from, float* to) const; // its targets, amounts and rate
    std::string bName() const;
    static bool isMorphPick(int k) { return k == kMorphPickA || k == kMorphPickB; }
    void loadPreset(int idx);
    void pickPreset(int i);
    // ---------------- value readout on the program display
    std::string readName, readValue;
    std::chrono::steady_clock::time_point readUntil;
    static std::string fmtTime(float sec);
    static std::string fmtHz(float hz);
    static int fxAdvIndex(uint32_t p);
    std::string fxAdvValue(uint32_t p) const;
    std::string formatValue(uint32_t p) const;
    static bool isMatrix(uint32_t p) { return isMatParam(p); }
    void showText(const char* name, const char* value);
    // ---------------- the open matrix points at whatever control you are moving: its column (what can move it), or its
    // row (what it drives)
    int hlDst = -1, hlSrc = -1;
    std::chrono::steady_clock::time_point hlAt{};
    static int modSource(uint32_t p);
    void pointMatrixAt(uint32_t p);
    // full while the control is held, then fades
    void showValue(uint32_t p);
    // ---------------- hover tips
    virtual Tip tipAt(float x, float y) const;
    void hoverAt(float x, float y);
    void hideTip();
    void drawTip();
    void flash(const std::string& m, int ms = 1600);
    void finishNaming();
    bool onKeyboard(const KeyboardEvent& ev) override;
    // the standalone: MIDI keyboards, and notes from the computer's keys
    bool standalone() const;
    void findMidi();
    bool playKey(const KeyboardEvent& ev);
    void letKeysGo();
    void uiFocus(bool focus, CrossingMode mode) override;
    std::map<uint, uint8_t> keysDown; // which note each computer key holds
    int keyOctave = 4;
    std::chrono::steady_clock::time_point lookedForMidi;
    bool onCharacterInput(const CharacterInputEvent& ev) override;
    void randomise();
    void store(bool asNew);

    static std::string presetDir();
    static std::string settingsDir(); // the skin and the favourites
    void loadUserPresets();
    void findPresets(); // the packs in the folder
    void refreshPacks();
    void refreshUserPresets();         // files may have come or gone in the folder
    bool addUserPreset(UserPreset up); // saves it under a free name, at the end of the list
    void renameUserPreset(uint32_t u, const std::string& name);
    // in Explorer / Finder / the file manager
    static void openPresetFolder();

    bool onMouse(const MouseEvent& ev) override;
    bool onMotion(const MotionEvent& ev) override;
    bool onScroll(const ScrollEvent& ev) override;

protected: // the panel (Easy.cpp) is built on this one
    float vals[kParamCount];
    std::vector<Ctl> ctls;
    const Ctl* drag = nullptr;
    const Ctl* lastClick = nullptr;
    uint lastTime = 0;
    float dragStartX = 0, dragStartY = 0, dragStart = 0;
    uint32_t preset = 0;
    int menu = kMenuNone; // the option menu open in the top strip
    void setMenu(int m);
    bool menuOpen = false, naming = false, typedName = false;
    int armMode = kArmNone, browse = 0;
    float snapshot[kParamCount];
    bool dirty[kParamCount] = {};
    float lastSpeed = 0.5f;
    Ctl gesture = {MatCell, 0, 0, 0, 0, 0, nullptr, 0};
    std::string nameBuf;
    uint32_t menuHover = ~0u, menuFolder = 0;
    int folderHover = -1, actHover = -1, fileAction = -1;
    bool deleteArmed = false;
    uint32_t scopeTick = 0;
    // hold a black selector button: its assignment page (pick a source, drag on the screen for the amount)
    // the button under the finger, by its place: lit while it is held, and for a moment after a quick click
    float tapX = -1, tapY = -1;
    bool tapOn = false, tapHeld = false;
    std::chrono::steady_clock::time_point tapUntil;
    void tap(float x, float y);
    bool tapped(float x, float y) const { return tapOn && std::fabs(x - tapX) < 0.5f && std::fabs(y - tapY) < 0.5f; }
    const Ctl* heldBtn = nullptr;
    bool heldFired = false;
    std::vector<std::pair<uint32_t, float>> heldUndo;
    std::chrono::steady_clock::time_point heldSince;
    bool assignPage = false;
    int assignSrc = 0, assignDst = 0;
    bool voicePage = false; // hold the voices button: unison size and detune on the screen
    bool uncPageShown() const;
    int lastFx[2][kFxFams] = {{kDelayType, 0, 37, 48, 6, 9, 54, 69},
                              {kDelayType, 0, 37, 48, 6, 9, 54, 69}}; // each kind comes back with the type last used
    // and with its own seven settings; a kind not used yet in this sound starts from its defaults
    float fxKnobs[2][kFxFams][7] = {}, mixWas[2] = {-1, -1};
    bool fxKnown[2][kFxFams] = {};
    void setFxFamily(uint32_t p, int f);
    static constexpr int kAssignRows = 4;
    static constexpr float kAssignTop = 18.f, kAssignRowH = 12.4f;
    // the destinations listed on the assign page: everything this source drives, plus the one being set
    std::vector<int> assignRows(int src, int dst) const;
    // the cycler's panel switches (the blue "cycle" lights) count as cycler routes on the assign list
    bool panelCyc(int src, int d) const;
    static int comboDest(int id);
    std::vector<float> envPageTrace;
    float envPagePos = -1, envPageWidth = -1;
    int syncDiff = 0;
    uint32_t syncFirst = 0;
    bool syncKnown = false;
    std::chrono::steady_clock::time_point syncSince;
    Tip tipNow = {nullptr, nullptr};
    bool tipShown = false;
    float tipX = 0, tipY = 0;
    std::chrono::steady_clock::time_point tipSince;
    float actX[4] = {}, actW[4] = {}, actY = -100; // (activity lights retired: the voices took their place)
    std::chrono::steady_clock::time_point armUsed;
    std::chrono::steady_clock::time_point deleteUntil;
    int page = 0;
    std::vector<UserPreset> userPresets;
    mutable std::vector<PackPreset> packs; // each is read when it is needed
    std::vector<std::string> folders{"Init"};
    uint32_t firstPack = 1; // the folders from here on are packs, before it kinds of sound
    std::string message;
    std::chrono::steady_clock::time_point messageUntil;
    FontId fBold = -1; // the one font

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ComplexUI)
};

END_NAMESPACE_DISTRHO
