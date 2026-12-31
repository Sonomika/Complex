// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The two skins, Dark and Light, and switching between them; and the logo.
#include "../presets/Folder.h"
#include "Panel.h"

START_NAMESPACE_DISTRHO

const char* ComplexUI::skinName(int s)
{
    return s == kSkinLight ? "Light" : "Dark";
}

static const char* const kSkinFile = "/skin2.txt";
static const char* const kRowsFile = "/steprows.txt";

void ComplexUI::loadSkin()
{
    if (FILE* f = openUtf8(settingsDir() + kSkinFile, "rb")) {
        int s = 0;
        if (std::fscanf(f, "%d", &s) == 1 && (s == kSkinDark || s == kSkinLight)) skin = s;
        std::fclose(f);
    }
    if (FILE* f = openUtf8(settingsDir() + kRowsFile, "rb")) {
        twoRows = std::fgetc(f) == '2';
        std::fclose(f);
    }
}

void ComplexUI::keepRows()
{
    if (FILE* f = openUtf8(settingsDir() + kRowsFile, "wb")) {
        std::fputc(twoRows ? '2' : '1', f);
        std::fclose(f);
    }
}

void ComplexUI::setSkin(int s)
{
    skin = s;
    makeFolders(settingsDir());
    if (FILE* f = openUtf8(settingsDir() + kSkinFile, "wb")) {
        std::fprintf(f, "%d\n", s);
        std::fclose(f);
    }
    flash(skinName(s));
    repaint();
}

void ComplexUI::drawWireLogo(float cx, float top, float h)
{
    // the proportions of Futura capitals drawn as one even line: widths of C O M P L E X at a height of 52
    static const float wide[7] = {43, 52, 62, 29, 25, 29, 43};
    static const float gap[7] = {11, 13, 15, 13, 12, 11, 0};
    const float k = h / 52.f, thick = 5.6f, e = thick * 0.5f; // e: keeps the line inside the height
    float total = 0;
    for (int i = 0; i < 7; ++i) total += wide[i] + gap[i];
    save();
    translate(cx - total * k * 0.5f, top);
    scale(k, k);
    lineCap(BUTT);
    lineJoin(MITER);
    miterLimit(20);
    strokeColor(ink());
    strokeWidth(thick);
    fillColor(ink());
    const auto next = [&](int i) { translate(wide[i] + gap[i], 0); };

    beginPath(); // C
    arc(26, 26, 26 - e, -0.27f * PI, 0.27f * PI, CCW);
    stroke();
    next(0);

    beginPath(); // O
    circle(26, 26, 26 - e);
    stroke();
    next(1);

    const auto cutFlat = [&](float w) { // slanted strokes run past the edge and are trimmed level with it
        save();
        intersectScissor(-6, 0, w + 12, 52);
        stroke();
        restore();
    };
    beginPath(); // M, a triangle wave
    moveTo(1.5f, 58);
    lineTo(14, 8);
    lineTo(31, 44);
    lineTo(48, 8);
    lineTo(60.5f, 58);
    cutFlat(62);
    next(2);

    beginPath(); // P
    moveTo(e, 52);
    lineTo(e, e);
    lineTo(13, e);
    arc(13, 15.5f, 15.5f - e, -0.5f * PI, 0.5f * PI, CW);
    lineTo(e, 31 - e);
    stroke();
    next(3);

    beginPath(); // L
    moveTo(e, 0);
    lineTo(e, 52 - e);
    lineTo(25, 52 - e);
    stroke();
    next(4);

    beginPath(); // E, three bars
    for (int i = 0; i < 3; ++i) rect(0, (26 - e) * i, 29, thick);
    fill();
    next(5);

    beginPath(); // X
    moveTo(-0.9f, -5.2f);
    lineTo(43.9f, 57.2f);
    moveTo(43.9f, -5.2f);
    lineTo(-0.9f, 57.2f);
    cutFlat(43);
    restore();
}

static Color darkTint(Color c, Color accent)
{
    if (c.blue <= c.red + 0.015f) return c; // only the blues change
    const float light = std::max(c.red, std::max(c.green, c.blue));
    if (c.blue - c.red > 0.25f && light < 0.99f) { // the accent
        const float k = std::min(1.f, light * 1.12f);
        return Color(accent.red * k, accent.green * k, accent.blue * k, c.alpha);
    }
    return light < 0.5f ? Color(light * 0.8f, light * 0.79f, light * 0.77f, c.alpha)
                        : Color(light, light * 0.975f, light * 0.93f, c.alpha);
}

Color ComplexUI::tint(Color c) const
{
    c = darkTint(c, day() ? Color(228, 228, 226) : Color(227, 227, 227));
    // by day the greys change places, black for white; colours and shadows stay
    const float most = std::max(c.red, std::max(c.green, c.blue)), least = std::min(c.red, std::min(c.green, c.blue));
    if (!day() || most - least > 0.12f || (c.alpha < 0.6f && most < 0.1f)) return c;
    const float v = 1.0f - 0.95f * (most + least) * 0.5f;
    return Color(v, v, v * 0.995f, c.alpha);
}

END_NAMESPACE_DISTRHO
