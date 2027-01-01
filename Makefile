DPF ?= dpf
NAME = Saitenwerk
VPATH = src
FILES_DSP = src/Plugin.cpp src/Params.cpp src/Presets.cpp
FILES_UI = src/UI.cpp
DPF_PATH = $(DPF)
DPF_BUILD_DIR = build/$(shell uname -s)$(if $(CROSS_COMPILING),-cross)
DPF_TARGET_DIR = bin$(if $(CROSS_COMPILING),-win)
UI_TYPE = opengl
include $(DPF)/Makefile.plugins.mk
BUILD_CXX_FLAGS += -Isrc -std=c++17 -ffast-math
TARGETS = vst3 clap $(EXTRA)
all: $(TARGETS)
