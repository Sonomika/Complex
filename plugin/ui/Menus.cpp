// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// The option menus in the top strip.
#include "Panel.h"

START_NAMESPACE_DISTRHO

void ComplexUI::setMenu(int m)
{
    dropOpen = nullptr;
    menu = m;
#ifdef COMPLEX_LINT
    linted = false;
#endif
    repaint();
}

END_NAMESPACE_DISTRHO
