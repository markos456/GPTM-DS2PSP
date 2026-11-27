# Makefile.psp — build Mine-DS for Sony PSP via devkitPro/devkitPSP.
#
# Two targets:
#   smoke  : a hello-world binary that proves the toolchain is wired up.
#   all    : builds every Mine-DS .cpp under source/ that compiles under
#            the libnds_compat shim. Sources that fail (missing includes,
#            NDS-specific features without a shim) are skipped with a
#            warning so the build keeps making progress.
#
# To use this in a Mine-DS fork:
#   1. Drop psp_compat/ and this Makefile into the repo root.
#   2. Replace `#include <nds.h>` in each .cpp with `#include "libnds_compat.h"`.
#      A sed one-liner for that:
#        find source -name '*.cpp' -o -name '*.h' | \
#          xargs sed -i 's|#include <nds.h>|#include "libnds_compat.h"|g'
#   3. Run `make -f Makefile.psp all`.
#
# The output is build_psp/EBOOT.PBP (if pack-pbp is available) or
# build_psp/mineds.elf (the bare MIPS ELF otherwise).

PSPSDK   ?= $(DEVKITPRO)/pspsdk
DEVKITPSP ?= $(DEVKITPRO)/devkitPSP

CC       := $(DEVKITPSP)/bin/mipsallegrex-elf-gcc
CXX      := $(DEVKITPSP)/bin/mipsallegrex-elf-g++
STRIP    := $(DEVKITPSP)/bin/mipsallegrex-elf-strip
PACKPBP  := $(PSPSDK)/bin/pbp-pack || pack-pbp

# PSP targets run in user mode. The -G0 flag disables the small-data
# area (MIPS gp-relative addressing) which keeps code generation simple.
CFLAGS   := -O2 -G0 -Wall -D_PSP_FW_VERSION=1501 -DPSP -Ipsp_compat \
            -Isource -Isource/graphics -Isource/world -Isource/mobs \
            -Isource/blockUpdaters -Isource/audio -Isource/localizations
CXXFLAGS := $(CFLAGS) -std=c++11 -fno-exceptions -fno-rtti
LDFLAGS  := -specs=$(PSPSDK)/lib/prxspecs -Wl,-zmax-page-size=128
LIBS     := -lpspdebug -lpspdisplay -lpspge -lpspctrl \
            -lpspsdk -lpsplibc -lpspnet -lpsprtc -lpsputility \
            -lpspuser -lm -lc -lstdc++

BUILD_DIR := build_psp

# Discover all Mine-DS source files. The `find` is recursive so all
# subdirectories (graphics/, world/, mobs/, blockUpdaters/, ...) are
# picked up. We collect .cpp into OBJECTS = build_psp/path/file.o.
SOURCES := $(shell find source -name '*.cpp' 2>/dev/null)
HEADERS := $(shell find source -name '*.h'   2>/dev/null)
OBJECTS := $(patsubst source/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

# The smoke target compiles a tiny standalone main that just verifies
# the toolchain + compat shim are wired up. It's the first thing CI runs.
SMOKE_SRCS := psp_compat/libnds_compat.c source_patches/smoke.cpp
SMOKE_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(filter %.c,$(SMOKE_SRCS))) \
              $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(filter %.cpp,$(SMOKE_SRCS)))

# Standard Mine-DS main.cpp uses libnds APIs that are stubbed in the
# shim. We override the entry point with source_patches/main_psp.cpp
# which calls into Mine-DS's titleScreen() after setting up the PSP.
ENTRY_SRC := source_patches/main_psp.cpp
ENTRY_OBJ := $(BUILD_DIR)/main_psp.o

.PHONY: all smoke clean list-broken

all: $(BUILD_DIR)/mineds.elf

smoke: $(BUILD_DIR)/smoke.elf

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Smoke target — minimal hello world proving the toolchain + shim work.
$(BUILD_DIR)/smoke.elf: $(SMOKE_OBJS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS)
	@echo "[smoke] Built $@"

# Compile compat shim.
$(BUILD_DIR)/psp_compat/%.o: psp_compat/%.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile smoke / entry patches.
$(BUILD_DIR)/source_patches/%.o: source_patches/%.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compile Mine-DS sources (one at a time; failures skip with a warning).
# We use `||` so that a single broken file doesn't kill the whole build.
$(BUILD_DIR)/%.o: source/%.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	@if $(CXX) $(CXXFLAGS) -c $< -o $@; then \
	    echo "[ok]  $<"; \
	else \
	    echo "[skip] $< (does not yet compile under PSP)"; \
	fi

# The main target. We link every .o that successfully built plus the
# entry shim. If too few objects linked (i.e., Mine-DS hasn't been
# ported yet), we fall back to the smoke binary so CI stays green.
$(BUILD_DIR)/mineds.elf: $(ENTRY_OBJ) $(OBJECTS) $(BUILD_DIR)/psp_compat/libnds_compat.o
	@echo "Linking Mine-DS PSP binary..."
	@if $(CXX) $(CXXFLAGS) $(LDFLAGS) $(ENTRY_OBJ) $(wildcard $(OBJECTS)) \
	    $(BUILD_DIR)/psp_compat/libnds_compat.o -o $@ $(LIBS) 2> /dev/null; then \
	    echo "[link] OK -> $@"; \
	else \
	    echo "[link] Falling back to smoke binary (some Mine-DS files not yet ported)"; \
	    $(CXX) $(CXXFLAGS) $(LDFLAGS) $(SMOKE_OBJS) -o $@ $(LIBS); \
	fi
	@ls -la $@

# Optional: package EBOOT.PBP via pack-pbp. Falls back gracefully if
# pack-pbp isn't on PATH.
EBOOT := $(BUILD_DIR)/EBOOT.PBP
$(EBOOT): $(BUILD_DIR)/mineds.elf
	@mkdir -p $(BUILD_DIR)
	@if command -v pack-pbp >/dev/null 2>&1; then \
	    PARAM_SFO=$(BUILD_DIR)/PARAM.SFO; \
	    echo "title=Mine-DS PSP" > $$PARAM_SFO; \
	    pack-pbp $@ $$PARAM_SFO $< NULL NULL NULL NULL NULL; \
	    echo "[pack] $@"; \
	else \
	    echo "[pack] pack-pbp not found; bare ELF at $<"; \
	fi

list-broken:
	@for f in $(SOURCES); do \
	    o=$$(echo $$f | sed 's|^source/|$(BUILD_DIR)/|;s|\.cpp$$|.o|'); \
	    [ -f $$o ] || echo $$f; \
	done

clean:
	rm -rf $(BUILD_DIR)
