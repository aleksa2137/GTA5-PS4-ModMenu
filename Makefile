# PS4 GoldHEN Plugin Makefile (OpenOrbis PS4 Toolchain + GoldHEN_Plugins_SDK)

TARGET_NAME := gtav_menu
TARGET      := $(TARGET_NAME).prx

TOOLCHAIN   ?= $(OO_PS4_TOOLCHAIN)
GOLDHEN_SDK ?= $(CURDIR)/external/GoldHEN_Plugins_SDK

ifeq ($(OS),Windows_NT)
  CDIR := windows
else
  UNAME_S := $(shell uname -s)
  ifeq ($(UNAME_S),Darwin)
    CDIR := macos
  else
    CDIR := linux
  endif
endif

CC      := clang
CXX     := clang++
LD      := ld.lld
CREATE_FSELF := $(TOOLCHAIN)/bin/$(CDIR)/create-fself

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
OUT_PRX   := $(BUILD_DIR)/$(TARGET)
OUT_ELF   := $(BUILD_DIR)/$(TARGET_NAME).elf
OUT_OELF  := $(BUILD_DIR)/$(TARGET_NAME).oelf

# Patch selection: GTAV_PATCH_155, GTAV_PATCH_148, GTAV_PATCH_146, or GTAV_PATCH_CUSTOM
GTAV_PATCH ?= GTAV_PATCH_155

SRCS := $(wildcard src/*.cpp src/*/*.cpp)
OBJS := $(patsubst src/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

COMMON_FLAGS := \
	--target=x86_64-pc-freebsd12-elf \
	-fPIC \
	-funwind-tables \
	-O2 \
	-Wall \
	-Wextra \
	-D__ORBIS__ \
	-D$(GTAV_PATCH) \
	-isysroot $(TOOLCHAIN) \
	-isystem $(TOOLCHAIN)/include \
	-isystem $(TOOLCHAIN)/include/c++/v1 \
	-I$(GOLDHEN_SDK)/include \
	-Isrc

CXXFLAGS := $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti

LDFLAGS := \
	-m elf_x86_64 \
	-pie \
	--script $(TOOLCHAIN)/link.x \
	-e _init \
	--eh-frame-hdr \
	-L$(TOOLCHAIN)/lib \
	-L$(GOLDHEN_SDK) \
	-lSceLibcInternal \
	-lGoldHEN_Hook \
	-lkernel \
	-lSceSysmodule

.PHONY: all clean check-env

all: check-env $(OUT_PRX)

check-env:
	@test -n "$(TOOLCHAIN)" || (echo "ERROR: OO_PS4_TOOLCHAIN is not set." && exit 1)
	@test -d "$(GOLDHEN_SDK)/include" || (echo "ERROR: GOLDHEN_SDK not found at $(GOLDHEN_SDK). Clone GoldHEN/GoldHEN_Plugins_SDK there or set GOLDHEN_SDK." && exit 1)

$(OBJ_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT_ELF): $(OBJS)
	@mkdir -p $(dir $@)
	$(LD) $(GOLDHEN_SDK)/build/crtprx.o $(OBJS) -o $@ $(LDFLAGS)

$(OUT_PRX): $(OUT_ELF)
	$(CREATE_FSELF) -in=$(OUT_ELF) -out=$(OUT_OELF) --lib=$(OUT_PRX) --paid 0x3800000000000011
	@echo "[+] Built $(OUT_PRX)"

clean:
	rm -rf $(BUILD_DIR)
