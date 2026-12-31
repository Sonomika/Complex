// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Mouse and wheel: finding what is under the pointer and acting on it.
#include "Panel.h"

START_NAMESPACE_DISTRHO

bool ComplexUI::dialHidden(const Ctl& c) const
{
    // in unison mode the analog knob's place shows the unison dial (how many voices stack)
    const bool uni = (int)vals[pVoiceMode] == kVmUnison;
    if (c.t == Knob && c.p == pVAnalog) return uni;
    if (c.t == Knob && c.p == pVUnison && c.page == 0) return !uni;
    return false;
}

bool ComplexUI::onPage(const Ctl& c) const
{
    if (c.t == MatCell && (c.val != matPage || (int)c.a < matTop || (int)c.a >= matTop + kMatVis)) return false;
    if (c.page >= 60)
        return menu == kMenuXlfo && (c.page == 60   ? !xlSteps()
                                     : c.page == 61 ? xlSteps() && xlPage == 0
                                     : c.page == 62 ? xlSteps()
                                                    : !xlSteps() || xlPage == 1);
    if (c.page == 10 + kMenuFx && menu == kMenuFx) {
        const int t = (int)vals[c.x > 668 ? pFx2Type : pFxType];
        if (c.p == pFxFreeze || c.p == pFx2Decay + 7)
            if ((fxGrain(t) >= 0) != (c.y < 20)) return false; // the granular effects have it in the title bar
        if (c.p == pFxSync) return fxIsDelay(t) || fxMotion(t) >= 0 || (fxIsCombo(t) && t != 20);
    }
    if (c.page >= 10)
        return menu == c.page - 10 &&
               (fxAdvIndex(c.p) < 0 || c.page != 10 + kMenuFx ||
                fxAdvName((int)vals[c.p >= pFx2Decay ? pFx2Type : pFxType], fxAdvIndex(c.p)) != nullptr);
    if (c.t == OptClose) return menu != kMenuNone;
    if (c.t == OptIcon && c.val == kMenuMatrix) return menu == kMenuNone; // the close cross takes its place
    return !dialHidden(c);
}

bool ComplexUI::isPanelLight(const Ctl& c)
{
    return (c.t == Led || c.t == Radio || c.t == KeyTrigLed || c.t == UncLed) && c.page < 2;
}

const Ctl* ComplexUI::hit(float x, float y) const
{
    for (const Ctl& c : ctls) {
        if (!onPage(c)) continue;
        switch (c.t) {
        case StepBar:
            if (x >= c.x - 2 && x < c.x + kStepW - 2 && y >= c.y - 3 && y < c.y + c.a + 3) return &c;
            break;
        case MatCell:
            if (x >= c.x && x < c.x + kCellW - 1 && y >= c.y && y < c.y + kCellH) return &c;
            break;
        case DialTgt:
            if (std::fabs(x - c.x) < 29 && std::fabs(y - c.y) < 9) return &c;
            break;
        case FaderV:
            if (x > c.x - 18 && x < c.x + 18 && y > c.y - 26 && y < c.y + c.a + 26) return &c;
            break;
        case FaderH:
            if (y > c.y - 16 && y < c.y + 16 && x > c.x - 26 && x < c.x + c.a + 26) return &c;
            break;
        case Knob:
        case CycleBtn:
        case PresetBtn:
        case DialKnob:
        case ModeBtn:
        case ComboBtn:
            if (std::hypot(x - c.x, y - c.y) < c.a + 4) return &c;
            break;
        case OptIcon:
        case OptClose:
            if (std::fabs(x - c.x) < 11 && std::fabs(y - c.y) < 9) return &c;
            break;
        case Act:
        case Pick:
        case Drop:
        case Num:
            if (std::fabs(x - c.x) < c.a && std::fabs(y - c.y) < 9) return &c;
            break;
        case Lamp:
            if (std::hypot(x - c.x, y - c.y) < 11) return &c;
            break;
        case UncLed:
            if (std::hypot(x - c.x, y - c.y) < 8) return &c;
            break;
        case KeyTrigLed:
            if (x > c.x - 9 && x < c.x + 30 && y > c.y - 12 && y < c.y + 12) return &c;
            break;
        case Led:
        case Radio: {
            const float wl = c.label ? (isPanelLight(c) ? 14.f : 25.f) + 7.f * (float)std::strlen(c.label)
                                     : 10.f; // only as wide as its own label
            if (x > c.x - 9 && x < c.x + wl && y > c.y - 9 && y < c.y + 9) return &c;
            break;
        }
        }
    }
    return nullptr;
}

void ComplexUI::escape()
{
    if (naming) {
        naming = false;
        flash("kept " + userPresets[preset - ownFrom()].name);
    } else if (assignPage)
        assignPage = false;
    else if (voicePage)
        voicePage = false;
    else if (ctxOpen)
        ctxOpen = false;
    else if (dropOpen)
        dropOpen = nullptr;
    else if (menuOpen)
        menuOpen = pickB = false;
    else if (bigMat)
        bigMat = false;
    else if (armMode != kArmNone)
        disarm(false);
    else if (browse != (int)preset)
        browse = (int)preset;
    else if (menu != kMenuNone)
        setMenu(kMenuNone);
    repaint();
}

bool ComplexUI::onMouse(const MouseEvent& ev)
{
    const float sc = evScale();
    const float x = ev.pos.getX() / sc, y = ev.pos.getY() / sc - kTopPad;
    if (ev.button == kMouseButtonRight && bigMat && !menuOpen) return true;
    if (ev.button == kMouseButtonRight) return ev.press && !drag && !heldBtn && toggleLock(x, y);
    if (ev.button != 1) return false;
    if (ev.press) {
        tipShown = false;
        tipNow = {nullptr, nullptr};
    }
    if (!ev.press) {
        tapHeld = false;
        genDrag = -1;
        if (matDrag) {
            matDrag = false;
            repaint();
        }
        if (heldBtn) {
            heldBtn = nullptr;
            repaint();
        }
        if (drag) {
            if (drag->t != DialKnob) edit(drag->p, false);
            drag = nullptr;
        }
        return true;
    }
    if (ctxOpen) {
        const int i = ctxAt(x, y);
        ctxOpen = false;
        ctxPick(i);
        repaint();
        return true;
    }
    if (bigMat && !menuOpen) {
        if (x > 938 && y < 32) {
            bigMat = false;
            repaint();
            return true;
        }
        if (x >= 36 && x < 200 && y > 18 && y < 42) {
            bigPage = x > 118;
            bigCell = -1;
            repaint();
            return true;
        }
        const int cell = bigAt(x, y);
        if (cell < 0) return true;
        const uint32_t p = bigParam(cell);
        const bool dbl = cell == bigLast && ev.time - lastTime < 350;
        bigLast = cell;
        lastTime = ev.time;
        if (dbl) {
            bigEdit(p, 0.f);
            return true;
        }
        gesture = {MatCell, p, x, y, 0, 0, nullptr, 0};
        drag = &gesture;
        dragStartX = x;
        dragStartY = y;
        dragStart = vals[p];
        edit(p, true);
        showValue(p);
        return true;
    }
    if (dropOpen) { // a list is open: pick from it, anywhere else closes it
        const int i = dropAt(x, y);
        const Ctl* c = dropOpen;
        dropOpen = nullptr;
        repaint();
        dropPick(*c, i);
        return true;
    }
    if (overMatrix(x, y) && std::fabs(x - kBarX) < 9) {
        matDrag = true;
        matScrollTo((int)std::lround((y - kGridY) / kBarH * (float)kMatAll - kMatVis * 0.5f));
        repaint();
        return true;
    }
    if (overScreenX(x, y)) {
        closeScreenMode();
        return true;
    }
    if (uncPageShown() && inLcd(x, y)) { // uncertainty page: drag an amount up or down
        uncSel = (x > kLcdX + 17 + kUncW ? 1 : 0) + (y > kLcdY + kLcdH * 0.5f ? 2 : 0);
        const uint32_t t = pUncSpeed + (uint32_t)uncSel;
        armUsed = std::chrono::steady_clock::now();
        showValue(t);
        gesture = {Knob, t, x, y, 0, 0, nullptr, 0};
        drag = &gesture;
        dragStartX = x;
        dragStartY = y;
        dragStart = vals[t];
        edit(t, true);
        return true;
    }
    if (voicePage) { // unison page: drag the left half for how many voices, the right half for detune
        if (inLcd(x, y)) {
            const uint32_t target = x < kLcdX + kLcdW * 0.5f ? pVUnison : pVDetune;
            gesture = {Knob, target, x, y, 0, 0, nullptr, 0};
            drag = &gesture;
            dragStartX = x;
            dragStartY = y;
            dragStart = vals[target];
            edit(target, true);
            return true;
        }
        voicePage = false;
        repaint();
    }
    if (assignPage) { // the assignment page has the screen until you click elsewhere
        if (inLcd(x, y)) {
            if (y < kLcdY + kAssignTop) {
                assignSrc = (assignSrc + ((x < kLcdX + kLcdW * 0.5f) ? (int)kMatSrc - 1 : 1)) % (int)kMatSrc;
                repaint();
                return true;
            }
            { // click a line to pick that destination, then drag to set it
                const std::vector<int> rows = assignRows(assignSrc, assignDst);
                int sel = 0;
                for (size_t r = 0; r < rows.size(); ++r)
                    if (rows[r] == assignDst) sel = (int)r;
                const int first = std::max(0, std::min(sel - 1, (int)rows.size() - kAssignRows));
                const int r = (int)((y - kLcdY - kAssignTop + 1) / kAssignRowH);
                if (r >= 0 && r < kAssignRows && first + r < (int)rows.size()) assignDst = rows[first + r];
            }
            const uint32_t target = matParam((uint32_t)assignSrc, (uint32_t)assignDst);
            gesture = {MatCell, target, x, y, 0, 0, nullptr, 0};
            drag = &gesture;
            dragStartX = x;
            dragStartY = y;
            dragStart = vals[target];
            edit(target, true);
            return true;
        }
        assignPage = false;
        repaint();
    }
    if (naming) finishNaming();
    if (menuOpen) {
        searchFocus = y < 44 && x > kListX - 8 &&
                      x < kListX + 320; // click the box to type in it, anywhere else gives the keyboard back
        if (y < 44) {
            if (!pickB && x > 786 && x < 898)
                genome = !genome;
            else if (x > 672 && x < 784) {
                tagPage = !tagPage;
                tagging = ~0u;
                menuScroll = 0;
                showCurrent();
            } else if (x > 940) {
                menuOpen = pickB = false;
            } else if (!query.empty() && x > kListX + 290 && x < kListX + 320) {
                query.clear();
                menuScroll = 0;
            }
            repaint();
            return true;
        }
        if (tagPage && x < 222) {
            tagClick(tagAt(x, y));
            return true;
        }
        const int f = folderAt(x, y);
        if (f >= 0) {
            menuFolder = (uint32_t)f;
            query.clear();
            menuScroll = 0;
            menuHover = ~0u;
            deleteArmed = false;
            showCurrent();
            repaint();
            return true;
        }
        if (genome && !pickB && x > kInfoX - 14) {
            genClick(genAt(x, y), x);
            return true;
        }
        const int act = pickB || genome ? -1 : actionAt(x, y);
        if (act >= 0) {
            if (act != 1) deleteArmed = false;
            float ax, ay, aw;
            actRect(act, ax, ay, aw);
            if (actEnabled(act)) tap(ax, ay);
            doAction(act);
            return true;
        }
        for (const MenuItem& it : menuLayout())
            if (x >= it.x - 6 && x < it.x - 6 + it.w && y >= it.y && y < it.y + it.h) {
                deleteArmed = false;
                if (pickB) {
                    const OnA a(this);
                    presetValues(it.preset, morphVals);
                    sendMorph(presetName(it.preset));
                    pickB = menuOpen = false;
                    flash("b: " + morphName);
                    repaint();
                    return true;
                }
                if (genome || (ev.mod & kModifierControl)) { // breeding: clicks select
                    if (!genome) {
                        genome = true;
                        if (preset != it.preset && preset != 0 && parentCount() == 0) toggleParent(preset);
                    } // ctrl-click: the current preset and this one
                    toggleParent(it.preset);
                    repaint();
                    return true;
                }
                const bool dbl = it.preset == lastItem && ev.time - lastItemTime < 400;
                lastItem = it.preset;
                lastItemTime = ev.time;
                if (dbl)
                    menuOpen = false;
                else
                    pickPreset((int)it.preset);
                repaint();
                return true;
            }
        return true;
    }
    if (inLcd(x, y)) {
        openBrowser(folderOf(preset), sideB); // of the side that shows
        return true;
    }
    const Ctl* c = hit(x, y);
    if (c && isPanelLight(*c)) {
        flash(say("use the black button"));
        return true;
    } // lights only show state
    if (!c) return false;
    const bool dbl = (c == lastClick && ev.time - lastTime < 350);
    lastClick = c;
    lastTime = ev.time;
    switch (c->t) {
    case CycleBtn:
    case PresetBtn:
    case ModeBtn:
    case ComboBtn:
    case Act:
    case Pick:
    case Num:
    case OptIcon:
    case OptClose: tap(c->x, c->y); break;
    default: break;
    }
    // uncertainty / assign: moving a control edits its randomness or xlfo amount instead of the control itself
    if ((armMode == kArmUncert || armMode == kArmAssign) && (c->t == FaderV || c->t == FaderH || c->t == Knob)) {
        const uint32_t target = armTarget(armMode, c->p);
        if (target == kParamCount) {
            // not a target: you're done with the mode, so release it and let this control move normally
            const bool unc = armMode == kArmUncert;
            disarm(true);
            flash(unc ? "uncertainty off" : "assign off");
        } else {
            armUsed = std::chrono::steady_clock::now();
            gesture = *c;
            gesture.t = MatCell;
            gesture.p = target;
            drag = &gesture;
            dragStartX = x;
            dragStartY = y;
            dragStart = vals[target];
            edit(target, true);
            return true;
        }
    }
    switch (c->t) {
    case DialKnob:
        drag = c;
        dragStartY = y;
        dragStart = (float)browse;
        return true;
    case ModeBtn: arm(c->val); return true;
    case ComboBtn:
        if (comboDest(c->val) >= 0 || c->val == kCbFreq) {
            pressHoldable(c, (ev.mod & kModifierShift) != 0);
            return true;
        } // steps now; a hold undoes the step
        comboPress(c->val, (ev.mod & kModifierShift) != 0);
        return true;
    case UncLed:
        edit(c->p, true);
        setParam(c->p, 0.f);
        edit(c->p, false);
        return true;
    case DialTgt: {
        const int n = kDialTargets, cur = (int)vals[c->p];
        edit(c->p, true);
        setParam(c->p, (float)(((cur + ((ev.mod & kModifierShift) ? -1 : 1)) % n + n) % n));
        edit(c->p, false);
        showValue(c->p);
        return true;
    }
    case Lamp: // on / off; the one by the pitch slider also opens the pitch menu
        if (c->p == pPitchStep) {
            const bool on = c->val == 2 ? !pitchSnaps() : vals[pPitchStep] < 0.5f;
            switchCount(pPitchStep, on);
            showValue(pPitchStep);
            if (c->val == 2) { // the switch by the slider: on = steps, off = steps and scale lock both off
                if (!on && vals[pQuantize] > 0.5f) {
                    edit(pQuantize, true);
                    setParam(pQuantize, 0.f);
                    edit(pQuantize, false);
                }
                if (on)
                    setMenu(kMenuPitch);
                else if (menu == kMenuPitch)
                    setMenu(kMenuNone);
            }
        } else if (isCount(c->p)) {
            switchCount(c->p, vals[c->p] < 0.5f);
            showValue(c->p);
        } else {
            const bool on = vals[c->p] < 0.5f;
            edit(c->p, true);
            setParam(c->p, on ? 1.f : 0.f);
            edit(c->p, false);
            showValue(c->p);
        }
        repaint();
        return true;
    case OptIcon: setMenu(menu == c->val ? kMenuNone : c->val); return true;
    case OptClose: setMenu(kMenuNone); return true;
    case Num: { // the arrows step by one, dragging anywhere else runs through them
        const int dir = x < c->x - c->a + 17 ? -1 : x > c->x + c->a - 17 ? 1 : 0, cur = (int)std::lround(vals[c->p]);
        edit(c->p, true);
        setCount(c->p, cur == 0 ? lastCount(c->p) : cur + dir);
        if (dir)
            edit(c->p, false);
        else {
            drag = c;
            dragStartY = y;
            dragStart = vals[c->p];
        }
        repaint();
        return true;
    }
    case Drop:
        hideTip();
        dropOpen = c;
        dropHover = -1;
        repaint();
        return true;
    case StepBar:
        edit(c->p, true);
        if (dbl) {
            setParam(c->p, c->val < 8 ? 0.f : 1.f);
            edit(c->p, false);
            showValue(c->p);
            return true;
        }
        drag = c;
        setStep(*c, y);
        return true;
    case Act:
        if (c->val >= 20) {
            xlPage = c->val - 20;
            repaint();
        } else if (c->val == 15) {
            hideTip();
            bigMat = true;
            if (hlDst >= 0) bigPage = matRowOf(hlDst) >= kFxRow; // open where you were working
            bigCell = -1;
            repaint();
        } else if (c->val == 14) {
            matPage = 1 - matPage;
            repaint();
        } else if (isMorphPick(c->val) && std::fabs(x - c->x) > c->a - 17)
            morphStep(c->val == kMorphPickB, x < c->x ? -1 : 1);
        else
            morphAction(c->val);
        return true;
    case Pick:
        edit(c->p, true);
        setParam(c->p, (float)c->val);
        edit(c->p, false);
        showValue(c->p);
        if (c->p == pXShape) {
            xlPage = 0;
            if (c->val == 1 && !xlfoUsed()) { // nothing assigned yet: start on pitch, an octave either way, so the
                                              // pattern is heard
                const uint32_t t = matParam(1, 2);
                edit(t, true);
                setParam(t, 0.5f);
                edit(t, false);
                flash(say("steps > pitch"), 2500);
            }
        }
        repaint();
        return true;
    case KeyTrigLed:
        edit(pCycSpeed, true);
        if (vals[pCycSpeed] < kKeyTrigZone)
            setParam(pCycSpeed, lastSpeed);
        else {
            lastSpeed = vals[pCycSpeed];
            setParam(pCycSpeed, 0.f);
        }
        edit(pCycSpeed, false);
        showValue(pCycSpeed);
        return true;
    case FaderV:
    case FaderH:
    case Knob:
        if (c->p == pMorph) ensureMorph();
        if (dbl) {
            edit(c->p, true);
            const int n = fxAdvIndex(c->p);
            setParam(c->p, n >= 0 && n < 7
                               ? fxStartValue((int)vals[c->p >= pFx2Decay ? pFx2Type : pFxType], (uint32_t)n)
                               : P(c->p).def);
            edit(c->p, false);
            showValue(c->p);
            return true;
        }
        showValue(c->p);
        drag = c;
        dragStartX = x;
        dragStartY = y;
        dragStart = vals[c->p];
        edit(c->p, true);
        return true;
    case Led:
        edit(c->p, true);
        setParam(c->p, vals[c->p] > 0.5f ? 0.f : 1.f);
        edit(c->p, false);
        showValue(c->p);
        return true;
    case Radio:
        edit(c->p, true);
        setParam(c->p, (float)c->val);
        edit(c->p, false);
        showValue(c->p);
        return true;
    case CycleBtn:
        if (c->p == pVoiceMode) {
            pressHoldable(c, false);
            return true;
        } // steps now; hold = unison page
        edit(c->p, true);
        setParam(c->p, (float)(((int)vals[c->p] + 1) % c->val));
        edit(c->p, false);
        showValue(c->p);
        return true;
    case PresetBtn:
        switch (c->val) {
        case kEsc: escape(); break;
        case kPrev: loadPreset((int)preset - 1); break;
        case kNext: loadPreset((int)preset + 1); break;
        case kRecall:
            loadPreset(browse);
            flash(std::string(say("recalled ")) + presetName(preset));
            break;
        case kStore:
            if (armMode == kArmSuspend) disarm(true);
            store((ev.mod & kModifierShift) != 0);
            break;
        case kRand:
            if (armMode == kArmSuspend) disarm(false);
            armMode = kArmNone;
            randomise();
            break;
        }
        return true;
    case MatCell:
        if (dbl) {
            edit(c->p, true);
            setParam(c->p, 0.f);
            edit(c->p, false);
            showValue(c->p);
            return true;
        }
        showValue(c->p);
        drag = c;
        dragStartX = x;
        dragStartY = y;
        dragStart = vals[c->p];
        edit(c->p, true);
        return true;
    }
    return false;
}

bool ComplexUI::onMotion(const MotionEvent& ev)
{
    if (ctxOpen) {
        const float s2 = evScale();
        const int h = ctxAt(ev.pos.getX() / s2, ev.pos.getY() / s2 - kTopPad);
        if (h != ctxHover) {
            ctxHover = h;
            repaint();
        }
        return true;
    }
    if (menuOpen) {
        const float sc0 = evScale();
        const float mx = ev.pos.getX() / sc0, my = ev.pos.getY() / sc0 - kTopPad;
        if (genDrag >= 0) {
            genSlide(mx);
            return true;
        }
        {
            const int gh = pickB ? -1 : genAt(mx, my);
            if (gh != genHover) {
                genHover = gh;
                repaint();
            }
        }
        uint32_t h = ~0u;
        for (const MenuItem& it : menuLayout())
            if (mx >= it.x - 6 && mx < it.x - 6 + it.w && my >= it.y && my < it.y + it.h) {
                h = it.preset;
                break;
            }
        const int fh = folderAt(mx, my), ah = genome ? -1 : actionAt(mx, my), th = tagPage ? tagAt(mx, my) : -1;
        if (h != menuHover || fh != folderHover || ah != actHover || th != tagHover) {
            tagHover = th;
            menuHover = h;
            folderHover = fh;
            actHover = ah;
            repaint();
        }
        return true;
    }
    if (bigMat && !drag) {
        const int cell = bigAt(ev.pos.getX() / evScale(), ev.pos.getY() / evScale() - kTopPad);
        if (cell != bigCell) {
            bigCell = cell;
            repaint();
        }
        return true;
    }
    if (matDrag) {
        matScrollTo(
            (int)std::lround((ev.pos.getY() / evScale() - kTopPad - kGridY) / kBarH * (float)kMatAll - kMatVis * 0.5f));
        return true;
    }
    if (dropOpen) {
        const float s1 = evScale();
        const int h = dropAt(ev.pos.getX() / s1, ev.pos.getY() / s1 - kTopPad);
        if (h != dropHover) {
            dropHover = h;
            repaint();
        }
        hoverAt(ev.pos.getX() / s1, ev.pos.getY() / s1 - kTopPad);
        return true;
    }
    if (!drag) {
        const float s0 = evScale();
        hoverAt(ev.pos.getX() / s0, ev.pos.getY() / s0 - kTopPad);
        return false;
    }
    hideTip();
    const float sc = evScale();
    const float x = ev.pos.getX() / sc, y = ev.pos.getY() / sc - kTopPad;
    if (drag->t == StepBar) { // draw across the bars
        const int k = std::max(0, std::min(7, (int)((x - kStepX + 2) / kStepW))), cur = drag->val % 8;
        if (k != cur) {
            edit(drag->p, false);
            drag += k - cur;
            edit(drag->p, true);
        }
        setStep(*drag, y);
        return true;
    }
    if (drag->t == Num) {
        setCount(drag->p, (int)std::lround(dragStart + (dragStartY - y) / 9.f));
        repaint();
        return true;
    }
    const ParamInfo& i = P(drag->p);
    const float fine = (ev.mod & kModifierShift) ? 0.15f : 1.0f;
    float d;
    if (drag->t == FaderH)
        d = (x - dragStartX) / drag->a;
    else if (drag->t == FaderV)
        d = (dragStartY - y) / drag->a;
    else if (drag->t == MatCell)
        d = (dragStartY - y) / 260.f;
    else if (drag->t == DialKnob) {
        const int total = (int)presetTotal();
        browse = std::max(0, std::min(total - 1, (int)std::lround(dragStart + (dragStartY - y) / 12.f)));
        repaint();
        return true;
    } else
        d = (dragStartY - y) / 200.f;
    if (isFxSelect(drag->p)) {
        const int f = std::max(
            0, std::min(kFxFams - 1, (int)std::lround(fxFamily((int)dragStart) + d * fine * (kFxFams - 1) * 1.5f)));
        setFxFamily(drag->p, f);
        return true;
    }
    setParam(drag->p, dragStart + d * fine * (i.max - i.min));
    if (drag != &gesture) showValue(drag->p);
    if (drag == &gesture) {
        armUsed = std::chrono::steady_clock::now();
        showValue(drag->p);
    }
    return true;
}

bool ComplexUI::onScroll(const ScrollEvent& ev)
{
    const float sc = evScale();
    if (dropOpen || ctxOpen) return true;
    if (menuOpen && !tagPage && ev.pos.getX() / sc < kFolderX + kFolderW + 8) {
        scrollFolders(folderTop + (ev.delta.getY() > 0 ? -2 : 2));
        folderHover = -1;
        repaint();
        return true;
    }
    if (menuOpen) {
        scrollMenu(ev.delta.getY() > 0 ? -1 : 1);
        return true;
    }
    if (bigMat) {
        const int cell = bigAt(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad);
        if (cell >= 0) {
            const uint32_t p = bigParam(cell);
            bigEdit(p, vals[p] + (ev.delta.getY() > 0 ? 0.01f : -0.01f));
        }
        return true;
    }
    if (overMatrix(ev.pos.getX() / sc,
                   ev.pos.getY() / sc - kTopPad)) { // the wheel moves through the list, three rows a notch
        matWheel -= (float)ev.delta.getY() * 3.f;
        const int n = (int)matWheel;
        matWheel -= (float)n;
        matScrollTo(matTop + n);
        return true;
    }
    if (const Ctl* dc = menuOpen ? nullptr : hit(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad))
        if (dc->t == Drop) { // wheel over a dropdown steps it
            const int dir = ev.delta.getY() > 0 ? -1 : 1, n = dropCount(*dc);
            dropPick(*dc, std::max(0, std::min(n - 1, dropCurrent(*dc) + dir)));
            return true;
        }
    if (const Ctl* nc = hit(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad))
        if (nc->t == Act && menu == kMenuMorph && isMorphPick(nc->val)) {
            morphStep(nc->val == kMorphPickB, ev.delta.getY() > 0 ? -1 : 1);
            return true;
        } else if (nc->t == Num) {
            const int cur = (int)std::lround(vals[nc->p]);
            edit(nc->p, true);
            setCount(nc->p, cur == 0 ? lastCount(nc->p) : cur + (ev.delta.getY() > 0 ? 1 : -1));
            edit(nc->p, false);
            repaint();
            return true;
        }
    if (uncPageShown() && inLcd(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad)) { // wheel over an amount
        uncSel = (ev.pos.getX() / sc > kLcdX + 17 + kUncW ? 1 : 0) +
                 (ev.pos.getY() / sc - kTopPad > kLcdY + kLcdH * 0.5f ? 2 : 0);
        const uint32_t t = pUncSpeed + (uint32_t)uncSel;
        armUsed = std::chrono::steady_clock::now();
        edit(t, true);
        setParam(t, vals[t] + (ev.delta.getY() > 0 ? 0.02f : -0.02f));
        edit(t, false);
        showValue(t);
        return true;
    }
    if (voicePage && inLcd(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad)) {
        const uint32_t t = ev.pos.getX() / sc < kLcdX + kLcdW * 0.5f ? pVUnison : pVDetune;
        const float step = t == pVUnison ? 1.0f : 0.01f;
        edit(t, true);
        setParam(t, std::max(P(t).min, std::min(P(t).max, vals[t] + (ev.delta.getY() > 0 ? step : -step))));
        edit(t, false);
        repaint();
        return true;
    }
    if (assignPage && inLcd(ev.pos.getX() / sc,
                            ev.pos.getY() / sc - kTopPad)) { // wheel on the assignment page: amount in 1% steps
        const uint32_t t = matParam((uint32_t)assignSrc, (uint32_t)assignDst);
        edit(t, true);
        setParam(t, vals[t] + (ev.delta.getY() > 0 ? 0.01f : -0.01f));
        edit(t, false);
        repaint();
        return true;
    }
    const Ctl* c = hit(ev.pos.getX() / sc, ev.pos.getY() / sc - kTopPad);
    if (c && c->t == DialKnob) {
        browse = std::max(0, std::min((int)presetTotal() - 1, browse + (ev.delta.getY() > 0 ? -1 : 1)));
        repaint();
        return true;
    }
    if (c && c->t == Knob && c->p == pMorph) ensureMorph();
    if (!c || (c->t != Knob && c->t != FaderV && c->t != FaderH && c->t != MatCell && c->t != StepBar)) return false;
    if (armMode == kArmUncert ||
        armMode == kArmAssign) { // same rule as clicking: targets get their amount, anything else ends the mode
        uint32_t target = kParamCount;
        if (c->t != MatCell && c->t != StepBar) target = armTarget(armMode, c->p);
        if (target != kParamCount) {
            armUsed = std::chrono::steady_clock::now();
            edit(target, true);
            setParam(target, vals[target] + (ev.delta.getY() > 0 ? 0.02f : -0.02f) * (P(target).max - P(target).min));
            edit(target, false);
            showValue(target);
            return true;
        }
        const bool unc = armMode == kArmUncert;
        disarm(true);
        flash(unc ? "uncertainty off" : "assign off");
    }
    if (isFxSelect(c->p)) {
        edit(c->p, true);
        setFxFamily(c->p,
                    std::max(0, std::min(kFxFams - 1, fxFamily((int)vals[c->p]) + (ev.delta.getY() > 0 ? 1 : -1))));
        edit(c->p, false);
        return true;
    }
    const ParamInfo& i = P(c->p);
    const float step = c->t == StepBar && c->val < 8 && std::fabs(stepSemis()) >= 1.f ? 1.f / std::fabs(stepSemis())
                       : i.kind == kCont                                              ? 0.02f * (i.max - i.min)
                                         : 1.f; // bars on pitch: a semitone
    edit(c->p, true);
    setParam(c->p, vals[c->p] + (ev.delta.getY() > 0 ? step : -step));
    edit(c->p, false);
    showValue(c->p);
    return true;
}

END_NAMESPACE_DISTRHO
