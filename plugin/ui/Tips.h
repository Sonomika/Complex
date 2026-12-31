// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// Hover tips: a short title and one or two plain sentences for everything on the panel
#pragma once
#include "../Params.h"

struct Tip {
    const char* title;
    const char* text;
};

// the seven knobs of an echo, in the order of fxAdvName
inline Tip echoTip(int n)
{
    static const Tip t[7] = {
        {"Feedback",
         "How many repeats. Near the top the echo keeps itself going; the saturation stops it running away."},
        {"Saturate",
         "Drives the echo, not the dry sound: warmer, then thicker, then dirty. Each type breaks up its own way."},
        {"High cut", "Takes the treble off the repeats. It is inside the loop, so every repeat is a little darker."},
        {"Wobble",
         "How unsteady the machine runs: the slow drift of tape, or the chorus of the analog and ambient types."},
        {"Low cut", "Takes the bass off the repeats, so a long echo stays out of the way of the notes."},
        {"Stereo", "Left = normal, middle = wide, right = ping pong, bouncing from side to side."},
        {"Glide", "What happens when you move the time: off (left) = no change of pitch, up = it bends like a tape "
                  "machine changing speed, slower and slower."}};
    return t[n];
}
inline Tip paramTip(uint32_t p)
{
    if (p >= pStep1 && p <= pStep8)
        return {"Step value", "Drag up or down; drag sideways to draw the whole pattern. Double-click = middle. It "
                              "goes wherever the XLFO is assigned: on pitch it lands on semitones."};
    if (p >= pStLev1 && p <= pStLev8)
        return {"Step level", "How hard this step hits when trigger is on. At the bottom the step is a rest."};
    switch (p) {
    case pCycSpeed:
        return {"Cycler speed", "How fast the cycler repeats, from .01 s to 6.25 s per cycle. At the very bottom (key "
                                "trig) it runs once per note, like an envelope."};
    case pCycShape:
        return {"Cycle shape", "The cycler's shape: LFO waves at the top, envelope-like shapes lower down. The icons "
                               "show exactly what each position plays."};
    case pCycSync:
        return {"Sync cycler to tempo", "The speed slider picks note lengths (4 bars to 1/32, with dotted and "
                                        "triplets) at the host tempo, locked to the song position while playing."};
    case pXlfoSync:
        return {"Sync XLFO to tempo",
                "The XLFO rate knob picks note lengths at the host tempo, locked to the song position while playing."};
    case pFxSync:
        return {"Sync delays to tempo",
                "Delay times follow the host tempo: the FX size knob picks 1/32 up to a dotted half note."};
    case pMpe:
        return {"MPE", "For MPE controllers: each note gets its own pitch bend (48 semitones), pressure "
                       "and slide (CC74, moves timbre). Poly aftertouch always works per note."};
    case pMorph:
        return {
            "Morph",
            "Glides from your sound (a) to another preset (b). It starts with the next preset as b; "
            "choose another with the small icon above. Past the middle the panel shows b and moving a control changes "
            "b; before it, a. Automatable in your host."};
    case pVAnalog:
        return {"Analog", "How different each voice is, like an old analog poly: 0 = identical voices, up = each voice "
                          "drifts and has its own tuning, brightness, envelope and filter."};
    case pRandSlew:
        return {
            "Random slew",
            "Glides between the random values instead of jumping: 0 = stepped (sample & hold), up = smooth wandering."};
    case pVDrive:
        return {
            "Voice drive",
            "Distortion inside each voice, after its low pass gate, so chords stay clean instead of turning to mush. "
            "The volume is pulled down as you turn it up, so you hear the tone and not just more level. 0 = off."};
    case pVDriveType:
        return {"Voice drive type",
                "Soft clip = warm, like a tube. Hard clip = aggressive fuzz. Foldback = folds the "
                "peaks over, metallic. Corrode = bit crusher and lower sample rate. Tape = a worn tape for each note: "
                "pitch wow, warm saturation and small dropouts. Circuit bent = a rewired toy: coarse, with sudden "
                "pitch jumps, stuck scraps and sputters."};
    case pVDriveTone: return {"Voice drive tone", "Left = darker, right = brighter, middle = as it comes."};
    case pKeepFx:
        return {"Keep fx",
                "On: the effects stay as they are when you morph, and belong to both sounds. Off: they morph "
                "along, and each side has its own."};
    case pFxOrder:
        return {"Effect order", "The arrow shows which way the sound goes. Click to put the other effect first."};
    case pFxOn: return {"FX on / off", "Switches both effects off and on again. Their settings are kept."};
    case pVDriveMix: return {"Voice drive mix", "Blends the clean voice back in."};
    case pCycPoint:
        return {"Cycler width", "Moves each shape's point (the blue dot on the screen): the square's duty, the "
                                "triangle's peak, the ramps' bend, the gate's length."};
    case pCycHeight:
        return {
            "Cycler height",
            "How strongly the cycler moves whatever it is switched on for: frequency, modulation, pitch or timbre."};
    case pXlfoRate:
        return {"XLFO rate", "Speed of the XLFO: 0.2 to 10 s for the triangle, or the time of one step. Click assign, "
                             "then move a control to send it there."};
    case pXShape:
        return {"XLFO shape",
                "Triangle = a slow, even sweep. Steps = a pattern of up to 8 values, like an analog sequencer."};
    case pLvLen: return {"Steps", "How many levels before they start again."};
    case pLvRate: return {"Speed", "How fast the levels go, against the steps."};
    case pStLen: return {"Length", "How many steps before the pattern starts again."};
    case pStSmooth: return {"Smooth", "Slides from one step to the next. Zero = hard steps, full = always moving."};
    case pStAdv:
        return {"Advance",
                "Time = the XLFO rate moves the pattern on. Per note = each note you play is the next step."};
    case pStTrig:
        return {"Trigger", "Every step plays the note again while a key is held, as hard as its level bar. Off = the "
                           "steps only move what they are assigned to."};
    case pModWave:
        return {"Mod osc waveshape", "Saw, square or triangle for the modulation oscillator. Click to step through."};
    case pModAM:
        return {"AM",
                "The modulation oscillator changes the complex oscillator's volume: ring-mod and tremolo sounds."};
    case pModFM: return {"FM", "The modulation oscillator bends the complex oscillator's pitch: bells, metal, growls."};
    case pModFreq:
        return {"Mod osc frequency",
                "low = LFO speeds, high = audio pitches, track = a ratio of the note you play (stays in tune)."};
    case pModRange:
        return {"Mod osc range",
                "low = LFO speeds, high = audio pitches, track = follows the keyboard as a ratio of the note."};
    case pModFreqCyc:
        return {"Cycle > frequency", "Lets the cycler move the modulation oscillator's frequency. A blue ring (light "
                                     "off) means the mod matrix sends the cycler here."};
    case pModCh2:
        return {"ch2", "Notes on MIDI channel 2 play the modulation oscillator's pitch separately. Switch it on in the "
                       "mod osc options."};
    case pModDepth:
        return {"Modulation",
                "How much the modulation oscillator affects the complex oscillator (the FM or AM amount)."};
    case pModDepthCC2: return {"cc2 > modulation", "MIDI CC2 (breath / second wheel) adds modulation."};
    case pModDepthPress: return {"press > modulation", "Aftertouch adds modulation: press harder for more."};
    case pModDepthCyc:
        return {"cycle > modulation", "The cycler adds modulation in rhythm. A blue ring (light off) means the mod "
                                      "matrix sends the cycler here."};
    case pCShape:
        return {"Complex waveshape",
                "Morphs the complex oscillator's sine toward the shape picked below: spike, square or saw."};
    case pCShapeTgt: return {"Waveshape target", "Which shape the waveshape knob morphs toward: spike, square or saw."};
    case pCPitch:
        return {"Pitch", "Complex oscillator pitch. With key on it is +-2 octaves around the note you play; with key "
                         "off it is a fixed frequency."};
    case pCPitchKey:
        return {"Key > pitch",
                "On: the keyboard plays the pitch. Off: the pitch stays where the slider is, for drones."};
    case pCPitchCyc:
        return {"Cycle > pitch", "The cycler moves the pitch: vibrato, trills, or melodies with quantize on. A blue "
                                 "ring (light off) means the mod matrix sends the cycler here."};
    case pCTimbre:
        return {"Timbre", "The wavefolder: folds the wave back on itself for the bright, harmonic West Coast sound."};
    case pCTimbreCC1: return {"cc1 > timbre", "The mod wheel (CC1) adds folding."};
    case pCTimbrePress: return {"press > timbre", "Aftertouch adds folding: press harder for brighter."};
    case pCTimbreCyc:
        return {
            "cycle > timbre",
            "The cycler adds folding in rhythm. A blue ring (light off) means the mod matrix sends the cycler here."};
    case pBlend:
        return {"Audio blend", "Mix between the source on the left (mod osc, aux input or noise) and the complex "
                               "oscillator on the right."};
    case pBlendSrc:
        return {"Blend source",
                "What sits on the left of the blend: the mod osc, the aux input (sidechain audio) or noise."};
    case pLpgMode:
        return {
            "Low pass gate mode",
            "lpg = filter only, cmbo = filter and volume together (the classic west coast pluck), vca = volume only."};
    case pGateShape:
        return {"Gate control", "The envelope each note plays, drawn beside the slider. Above sus, notes hold while "
                                "the key is down. press = aftertouch alone opens the gate, cycle = the cycler does. "
                                "For aftertouch on top of an envelope, route pressure > gate in the matrix."};
    case pGateKey: return {"Trigger: key", "Playing a key starts the envelope."};
    case pGateCyc:
        return {"Trigger: cycle", "Every cycler cycle starts the envelope, for rhythms and generative patterns."};
    case pEnvWidth: return {"Envelope width", "Stretches the envelope's timing, from 4 ms to 8 s."};
    case pLevelOffset:
        return {"Level offset",
                "Holds the gate partly open all the time, for drones. If a sound never stops, turn this down."};
    case pCtrlLevel: return {"Control level", "How far the envelope opens the gate. Lower is softer and darker."};
    case pGateAttack:
        return {"Attack", "How fast the gate opens. At the bottom every hit is sharp, higher up it is soft."};
    case pParallel: return {"Parallel", "The fold and the filter side by side, instead of one after the other."};
    case pFoldMix: return {"Balance", "Left is the fold, right is the filter."};
    case pStCorrupt: return {"Corrupt", "The steps rewrite themselves as they play."};
    case pFilterBase: return {"Cutoff", "Where the filter stands."};
    case pEnvDown: return {"Amount", "How far the envelope moves the filter."};
    case pPanOne:
    case pPanTwo: return {"Pan", "Where the oscillator stands, from left to right."};
    case pVelSens: return {"Velocity", "How much louder and brighter a harder key is. At 0% they are all alike."};
    case pFxType: return {"FX 1", "Turn to choose the kind of effect; pick the type at the top. FX 1 feeds FX 2."};
    case pFxMix: return {"FX 1 mix", "How much of FX 1 you hear (dry to wet)."};
    case pFxDecay:
    case pFx2Decay:
        return {"Decay", "How long it rings: scales the time set by the size knob, from a fifth to five times. On "
                         "echoes, the feedback."};
    case pFxPre:
    case pFx2Pre:
        return {"Pre-delay",
                "A gap before the reverb starts, up to 1.5 s, so the note stays clear. On nonlinear, the feedback."};
    case pFxTone:
    case pFx2Tone: return {"Tone", "The brightness of the effect only. Middle = flat."};
    case pFxMod:
    case pFx2Mod: return {"Mod", "Movement inside the reverb, from still to lush. On echoes, tape wobble."};
    case pFxLow:
    case pFx2Low:
        return {"Low end", "The bass of the effect only: left keeps a mix clean, right is fuller. Middle = flat."};
    case pFxP1:
    case pFx2P1:
        return {"Effect setting 1", "Changes with the effect: its name is under the knob, its value on the screen."};
    case pFxP2:
    case pFx2P2:
        return {"Effect setting 2", "Changes with the effect: its name is under the knob, its value on the screen."};
    case pFxFreeze:
    case pFx2Freeze:
        return {"Freeze", "Holds the sound in the reverb for as long as it is on, so you can play over it."};
    case pFxSize:
        return {"FX 1 size", "The main setting of FX 1: size and length of a reverb, delay time, speed or drive "
                             "amount. More in the FX options."};
    case pFx2Type:
        return {"FX 2", "The second effect, after FX 1: turn to choose the kind of effect; pick the type at the top. "
                        "Turn its mix up to hear it."};
    case pCycUni:
        return {"One way", "The cycler only pushes from where a control is set (up, or down with a negative amount) "
                           "and always comes back to it. Off = it swings both ways."};
    case pSub:
        return {"Sub level", "A steady sine under the complex oscillator. It follows the note but ignores fm, folding "
                             "and the filter, so the bottom stays solid."};
    case pSubOct: return {"Sub octave", "How far below the note the sub plays."};
    case pSubTone:
        return {"Sub tone",
                "From a pure sine to a rounded square with more overtones, so it can be heard on small speakers."};
    case pFx2Mix: return {"FX 2 mix", "How much of FX 2 you hear (dry to wet). At zero FX 2 is off."};
    case pFx2Size: return {"FX 2 size", "The main setting of FX 2: room size, delay time, speed or drive amount."};
    case pVolume:
        return {"Main volume", "Overall output level. The sound stays clean up to -3 dB, then peaks are rounded off; "
                               "the meter on the screen turns red over 0 dB."};
    case pGlide:
        return {"Glide", "Slides the pitch between notes that overlap. The options at the top of this section can make "
                         "every note slide."};
    case pGlideAll:
        return {"Glide every note",
                "Off = only overlapping notes slide, as on old acid bass boxes. On = every note slides from "
                "the one before it. Poly mode always slides."};
    case pVoiceMode:
        return {"Voices", "mono, legato (slurred notes don't retrigger), poly (8 voices) or unison (stacked). Click to "
                          "change; hold for the unison screen (how many voices and detune)."};
    case pCycShape2: return {"Cycler shape 2", "A second cycler shape to blend with the first."};
    case pCycMix: return {"Cycler mix", "Blends cycle shape 1 into shape 2 for in-between shapes."};
    case pChaosType:
        return {"Chaos type", "Lorenz, Rossler or logistic: three kinds of chaotic movement, smooth to jumpy. Route "
                              "chaos in the matrix."};
    case pChaosRate: return {"Chaos rate", "How fast the chaos source moves."};
    case pModShape:
        return {"Mod osc shape", "Bends the wave: the square gets thin, the triangle leans, the saw turns brighter."};
    case pModXFm:
        return {"Cross FM", "The complex oscillator also modulates the mod osc, for wilder, more unstable tones."};
    case pQuantize:
        return {"Scale lock", "Keeps the pitch on the notes of the scale. With steps on as well, each step lands on "
                              "the nearest note of the scale."};
    case pModQuantize:
        return {"Frequency quantize", "In track: locks the mod osc to clean harmonic ratios, no beating. In high: "
                                      "snaps it to the scale. Scale and root are in the complex osc options."};
    case pCycShapeQ:
        return {"Whole shapes", "On: the slider clicks from one shape to the next, and modulation or uncertainty jumps "
                                "between them too. Off: they blend into each other."};
    case pDepthSteps:
        return {"Modulation in steps",
                "On: modulation moves in even steps, whatever moves it: the slider, the cycler, a key. "
                "Choose how many in the options."};
    case pTimbreSteps:
        return {"Timbre in steps",
                "On: the folding moves in even steps, whatever moves it, for stepped, sequenced sounding "
                "changes. Choose how many in the options."};
    case pModPitchStep:
    case pPitchStep:
        return {"Steps", "How far the pitch slider jumps, in semitones from the note you play, in any key: drag, "
                         "scroll or use the arrows. Oct + 5th is the feet setting of old organs."};
    case pScale:
        return {"Scale", "The scale the pitch slider snaps to. Choosing one turns pitch quantize on. The keyboard "
                         "shows its notes. Picking one switches the scale lock on."};
    case pScaleRoot: return {"Root", "The key of the scale."};
    case pTuning: return {"Tuning", "12-tet (normal), just intonation, Pythagorean or quarter tones (24-tet)."};
    case pBendRange: return {"Bend range", "How far the pitch bend wheel bends, in semitones."};
    case pLpgRes: return {"Resonance", "Low pass gate resonance: adds a ring at the cutoff."};
    case pVactrol: return {"Vactrol", "How slowly the low pass gate closes. Longer gives the soft, bouncy decay."};
    case pCycKeyTrig:
        return {"Restart cycler on note",
                "The cycler keeps looping, but every new note starts it again from the beginning. (Key trig on the "
                "speed slider instead plays just one cycle per note.)"};
    case pUncSpeed:
        return {"Uncertainty: speed",
                "Lit = the cycler's speed is randomised each cycle. Set it with the uncertainty button."};
    case pUncCycle:
        return {"Uncertainty: cycle",
                "Lit = the cycler's shape is randomised each cycle. Set it with the uncertainty button."};
    case pUncWidth:
        return {"Uncertainty: width",
                "Lit = the cycler's width is randomised each cycle. Set it with the uncertainty button."};
    case pUncHeight:
        return {"Uncertainty: height",
                "Lit = the cycler's height is randomised each cycle. Set it with the uncertainty button."};
    case pFilterKind: return {"Filter character", "Which filter is in the gate."};
    case pNoise: return {"Noise", "Noise added to the oscillators. It goes through the gate with them."};
    case pXlfoPause: return {"Pause", "The lfo stops where it is."};
    case pXlfoKey: return {"Restart on each note", "Every note starts the lfo from its beginning."};
    case pPolyVoices: return {"Voices", "How many notes can sound at once in poly, 2 to 8."};
    case pPolyDetune:
        return {"Detune", "Each note of a chord is tuned a little apart, by up to 50 cents. 0 = all in tune."};
    case pNotePrio:
        return {"Which key plays", "Outside poly one note sounds at a time. With several keys held it is the last one "
                                   "pressed, the lowest or the highest."};
    case pVDetune: return {"Unison detune", "How far apart the unison voices are tuned, up to +-50 cents."};
    case pVUnison:
        return {"Unison voices", "How many voices stack, 2 to 8. Shows in place of analog while the voices button is "
                                 "on unison; hold the voices button to set detune."};
    case pVVariations:
        return {"Variations", "How many slightly different versions of the voice the round robin steps through, 1 to "
                              "8. 1 = every note the same."};
    case pVSpread: return {"Spread", "Spreads the voices and round robin notes across the stereo field."};
    case pVDrift:
        return {"Drift",
                "Each variation gets its own slight tuning, plus a slow random wander, like analogue oscillators."};
    case pVTimbreVar: return {"Timbre variation", "Each variation gets a different amount of folding."};
    case pVEnvVar: return {"Envelope variation", "Each variation gets a slightly longer or shorter envelope."};
    case pVFilterVar:
        return {"Filter variation", "Each variation opens the low pass gate a little differently, brighter or darker."};
    case pVDialCount:
        return {"Variation dials", "How many variation dials to use, 0 to 8. Each dial gives every voice (and every "
                                   "round robin note) its own offset of the parameter it is assigned to."};
    case pVStrum: return {"Strum", "Notes played together start one after another, like a strummed chord."};
    }
    if (p >= pVDialTgt0 && p < pVDialTgt0 + kDialMax)
        return {"Dial target",
                "Click to choose what this dial varies (shift-click goes back): mod freq, modulation, waveshape, "
                "pitch, timbre, blend, env width, gate shape, control, resonance, vactrol or cross fm."};
    if (p >= pVDialAmt0 && p < pVDialAmt0 + kDialMax)
        return {"Dial amount", "How much each voice's value of the dial's target differs. Every voice and round robin "
                               "note gets its own fixed offset."};
    return {nullptr, nullptr};
}
