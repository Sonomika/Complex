#!/usr/bin/make -f
NAME = Complex
FILES_DSP = Plugin.cpp
FILES_UI  = \
    ui/Browser.cpp \
    ui/Buttons.cpp \
    ui/Controls.cpp \
    ui/Drawing.cpp \
    ui/Dropdowns.cpp \
    ui/Easy.cpp \
    ui/GenomePage.cpp \
    ui/HoverTips.cpp \
    ui/Input.cpp \
    ui/Keyboard.cpp \
    ui/Locks.cpp \
    ui/Matrix.cpp \
    ui/Menus.cpp \
    ui/Modes.cpp \
    ui/Morph.cpp \
    ui/Panel.cpp \
    ui/Presets.cpp \
    ui/Screen.cpp \
    ui/Skin.cpp \
    ui/ScreenMenu.cpp \
    ui/Steps.cpp \
    ui/TagPage.cpp \
    ui/Values.cpp \
    ui/Words.cpp
DPF_PATH ?= ../../DPF
DPF_TARGET_DIR = ../bin
DPF_BUILD_DIR = ../build/$(NAME)
include $(DPF_PATH)/Makefile.plugins.mk
BUILD_CXX_FLAGS += -std=gnu++14 # DPF asks for 11
TARGETS = vst3 clap jack # jack is the standalone
all: $(TARGETS)
