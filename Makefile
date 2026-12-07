CXX ?= g++
OPT ?= -O2

THIRD := third_party
BUILD := build
RAYLIB := $(THIRD)/raylib
RAYGUI := $(THIRD)/raygui
RAYGUI_COMMIT := 8b9ac6a6ec4497ae0ddb86a62af814ebad607ba8
SNES9X := $(THIRD)/snes9x
SNES9X_COMMIT := 204ea1c0b851f960cbf223075eb1c25641cb483c
S9X_COMMON := $(SNES9X)/libretro/libretro-common

ifeq ($(origin TARGET)$(findstring sh,$(notdir $(SHELL))),undefinedsh)
    ifneq ($(shell grep -si microsoft /proc/version),)
        TARGET := windows
    endif
endif

ifeq ($(TARGET),windows)
    CROSS ?= x86_64-w64-mingw32-
    CXX := $(CROSS)g++
    CC := $(CROSS)gcc
    AR := $(CROSS)ar
    BUILD := build/windows
    WINDOWS := 1
    RAYLIB_TARGET := PLATFORM_OS=WINDOWS CC=$(CC) AR=$(AR)
else ifeq ($(OS),Windows_NT)
    WINDOWS := 1
endif

RAYLIB_LIB := $(BUILD)/libraylib.a

ifeq ($(findstring sh,$(notdir $(SHELL))),)
    mkdir = @if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
    copyfile = @copy /y "$(subst /,\,$(1))" "$(subst /,\,$(2))" >nul
    rmtree = -@rmdir /s /q "$(subst /,\,$(1))" 2>nul
    rmfile = -@del /q "$(subst /,\,$(1))" 2>nul
else
    mkdir = @mkdir -p $(1)
    copyfile = @cp $(1) $(2)
    rmtree = @rm -rf $(1)
    rmfile = @rm -f $(1)
endif

gitfetch = git init -q $(1) && git -C $(1) fetch -q --depth 1 $(2) $(3) && git -C $(1) checkout -q FETCH_HEAD

ifdef WINDOWS
    EXE := .exe
    LDFLAGS += -static -lshell32
    APP_LIBS := -lopengl32 -lgdi32 -lwinmm -lcomdlg32
else ifeq ($(shell uname -s),Darwin)
    APP_LIBS := -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
    APP_LIBS := -lGL -lm -lpthread -ldl -lrt -lX11
endif

APP := snes3d$(EXE)
WINDOW_FLAG := $(if $(WINDOWS),-mwindows)

APP_CXXFLAGS := $(CXXFLAGS) $(OPT) -std=c++17 -pthread -Wall -Wextra -MMD -MP -Isrc -isystem $(RAYLIB)/src -isystem $(RAYGUI)/src -isystem $(SNES9X)/libretro -isystem $(S9X_COMMON)/include
S9X_DEFS := -D__LIBRETRO__ -DALLOW_CPU_OVERCLOCK -DSKIP_STDIO_REDEFINES -DHAVE_STRINGS_H
S9X_INC := -I$(SNES9X) -I$(SNES9X)/apu -I$(SNES9X)/apu/bapu -I$(SNES9X)/libretro -I$(S9X_COMMON)/include
S9X_CFLAGS := $(OPT) -w -fomit-frame-pointer -MMD -MP $(S9X_DEFS) $(S9X_INC)
S9X_CXXFLAGS := $(S9X_CFLAGS) -std=c++17 -fno-rtti -fno-exceptions

APP_SRC := $(wildcard src/*.cpp src/*/*.cpp)
APP_OBJ := $(APP_SRC:%.cpp=$(BUILD)/%.o)

S9X_C := c4emu msu1 zipfile srtc obc1 bsflash tile bsx spc7110 fxemu sdd1 seta sa1hw dsp filter/snes_ntsc
S9X_CXX := apu/apu apu/bapu/dsp/sdsp apu/bapu/smp/smp apu/bapu/smp/smp_state cheats2 clip controls cpu cpuexec cpuops crosshairs dma gfx globals loadzip memmap ppu sa1 sa1cpu snapshot sha256 bml fscompat libretro/libretro
S9X_COMMON_C := compat/compat_posix_string compat/compat_strcasestr compat/compat_snprintf compat/compat_strl compat/fopen_utf8 encodings/encoding_utf encodings/encoding_crc32 encodings/encoding_deflate features/features_cpu file/file_path file/file_path_io file/retro_dirent streams/file_stream streams/file_stream_transforms string/rstrtod string/stdstring time/rtime vfs/vfs_implementation vfs/vfs_hybrid
S9X_OBJ := $(addprefix $(BUILD)/snes9x/,$(addsuffix .o,$(S9X_C) $(S9X_CXX))) $(addprefix $(BUILD)/snes9x_common/,$(addsuffix .o,$(S9X_COMMON_C)))

.PHONY: all build artifacts deps clean
all build: deps
	$(MAKE) --no-print-directory artifacts

artifacts: $(APP)

deps: $(RAYLIB) $(RAYGUI) $(SNES9X)

$(RAYLIB):
	git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git $@
$(RAYGUI):
	$(call gitfetch,$@,https://github.com/raysan5/raygui.git,$(RAYGUI_COMMIT))
$(SNES9X):
	$(call gitfetch,$@,https://github.com/libretro/snes9x.git,$(SNES9X_COMMIT))

$(RAYLIB_LIB): | $(RAYLIB)
	$(call mkdir,$(BUILD))
	$(MAKE) -C $(RAYLIB)/src clean
	$(MAKE) -C $(RAYLIB)/src PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC $(RAYLIB_TARGET)
	$(call copyfile,$(RAYLIB)/src/libraylib.a,$@)

$(BUILD)/src/%.o: src/%.cpp | $(RAYLIB) $(RAYGUI) $(SNES9X)
	$(call mkdir,$(patsubst %/,%,$(dir $@)))
	$(CXX) $(APP_CXXFLAGS) -c $< -o $@

$(BUILD)/src/s9x/%.o: src/s9x/%.cpp | $(SNES9X)
	$(call mkdir,$(patsubst %/,%,$(dir $@)))
	$(CXX) $(S9X_CXXFLAGS) -Isrc -c $< -o $@

$(BUILD)/snes9x/%.o: $(SNES9X)/%.cpp
	$(call mkdir,$(patsubst %/,%,$(dir $@)))
	$(CXX) $(S9X_CXXFLAGS) -c $< -o $@

$(BUILD)/snes9x/%.o: $(SNES9X)/%.c
	$(call mkdir,$(patsubst %/,%,$(dir $@)))
	$(CC) $(S9X_CFLAGS) -c $< -o $@

$(BUILD)/snes9x_common/%.o: $(S9X_COMMON)/%.c
	$(call mkdir,$(patsubst %/,%,$(dir $@)))
	$(CC) $(S9X_CFLAGS) -c $< -o $@

$(APP): $(APP_OBJ) $(S9X_OBJ) $(RAYLIB_LIB)
	$(CXX) $^ $(APP_LIBS) $(LDFLAGS) $(WINDOW_FLAG) -Wl,--wrap=RenderLine -o $@

clean:
	$(call rmtree,$(BUILD))
	$(call rmfile,$(APP))

-include $(APP_OBJ:.o=.d) $(S9X_OBJ:.o=.d)
