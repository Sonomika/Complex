// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
#pragma once
#define DISTRHO_PLUGIN_BRAND   "Sonomika"
#define DISTRHO_PLUGIN_NAME    "Complex"
#define DISTRHO_PLUGIN_URI     "https://sonomika.app/complex"
#define DISTRHO_PLUGIN_CLAP_ID "app.sonomika.complex"
#define DISTRHO_PLUGIN_BRAND_ID Snmk
#define DISTRHO_PLUGIN_UNIQUE_ID Cx02
#define DISTRHO_PLUGIN_HAS_UI        1
#define DISTRHO_PLUGIN_IS_RT_SAFE    1
#define DISTRHO_PLUGIN_IS_SYNTH      1
#define DISTRHO_PLUGIN_NUM_INPUTS    2
#define DISTRHO_PLUGIN_NUM_OUTPUTS   2
#define DISTRHO_PLUGIN_WANT_TIMEPOS  1
#define DISTRHO_PLUGIN_WANT_PROGRAMS 0 // presets live in the panel; a host program parameter reloaded Init behind its back
#define DISTRHO_UI_USE_NANOVG        1
#define DISTRHO_UI_USER_RESIZABLE    1
#define DISTRHO_UI_DEFAULT_WIDTH     1280
#define DISTRHO_UI_DEFAULT_HEIGHT    806
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Instrument|Synth"
#define DISTRHO_PLUGIN_CLAP_FEATURES   "instrument", "synthesizer", "stereo"
#define DISTRHO_UI_FILE_BROWSER     1
#define DISTRHO_PLUGIN_WANT_STATE      1 // "patch": the panel sends a whole preset straight to the engine
#define DISTRHO_PLUGIN_WANT_FULL_STATE 1
#define DISTRHO_PLUGIN_WANT_DIRECT_ACCESS 1 // one object: panel changes reach the engine directly, not via a round trip through the host

#include <cstdint>
bool complexSongDefault(uint32_t index, float& value); // what a song means that was saved before this setting existed
#define DISTRHO_PLUGIN_SONG_DEFAULT complexSongDefault
