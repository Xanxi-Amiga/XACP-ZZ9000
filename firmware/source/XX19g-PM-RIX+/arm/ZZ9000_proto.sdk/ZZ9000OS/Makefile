# ZZ9000OS Standalone Makefile
# Replaces Xilinx SDK auto-generated build system
#
# Requires: ARM GNU Toolchain with newlib (NOT picolibc)
#
# macOS:  brew install --cask gcc-arm-embedded
# Linux:  Download the official toolchain from:
#         https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
#         (The Debian gcc-arm-none-eabi package uses picolibc, which is
#         incompatible with the Xilinx BSP that depends on newlib internals
#         like _impure_ptr and stdout.)
#
# Tested with: arm-none-eabi-gcc 12.2, 14.2, 15.2 (Arm GNU Toolchain)
#
# XX18d: ReSID removed (caused Z3 RAM autoconfig red screen on ZZ9000AX).
# ReSID C++ static constructors corrupted memory at boot before main().
# zz_midi_sf2.c added (ZZ-MIDI TinySoundFont service).

# MSYS setup: explicit Windows toolchain paths, no PATH export.
# MSYS: force the shell by executable name. Never use /bin/sh or /usr/bin/sh.
SHELL := sh
CC = C:/ArmGNUToolchain/13.2\ Rel1/bin/arm-none-eabi-gcc.exe
OBJCOPY = C:/ArmGNUToolchain/13.2\ Rel1/bin/arm-none-eabi-objcopy.exe
SIZE = C:/ArmGNUToolchain/13.2\ Rel1/bin/arm-none-eabi-size.exe
PYTHON ?= python

CPU_FLAGS = -mcpu=cortex-a9 -marm -mfpu=neon -mfloat-abi=hard

# Paths
SRC_DIR = src
BSP_DIR = ../zz9000_bsp_new/ps7_cortexa9_0
BSP_INC = $(BSP_DIR)/include
BSP_LIB = $(BSP_DIR)/lib
BUILD_DIR = build

# Include paths
INCLUDES = -I$(SRC_DIR) -I$(BSP_INC)

# Common flags (shared by all optimization levels)
COMMON_FLAGS = $(INCLUDES) -Wall -c
COMMON_FLAGS += -ffunction-sections -fdata-sections
COMMON_FLAGS += -fno-unwind-tables -fno-asynchronous-unwind-tables
COMMON_FLAGS += -fno-strict-aliasing
COMMON_FLAGS += -Wno-incompatible-pointer-types -Wno-return-mismatch -Wno-implicit-function-declaration
COMMON_FLAGS += -DCONFIG_EHCI_IS_TDI
# TXFIFO threshold tuning: raises the EHCI TX FIFO fill threshold
# from 2 to 4 DWORDs before a transaction is launched. Compensates
# for DDR / AXI pipeline latency on platforms where the RTG engine
# contests the AXI bus -- the EHCI controller would otherwise drain
# its FIFO faster than DDR can refill it, producing Data Buffer
# Errors (status=0x20) on HS bulk OUT.
COMMON_FLAGS += -DCONFIG_USB_EHCI_TXFIFO_THRESH=4

# -O2 flags
EXTRA_CFLAGS ?=
CFLAGS = $(CPU_FLAGS) $(COMMON_FLAGS) -O2 $(EXTRA_CFLAGS)

# Linker flags
LDFLAGS = $(CPU_FLAGS)
LDFLAGS += -Wl,-build-id=none
LDFLAGS += -specs=$(SRC_DIR)/Xilinx.spec
LDFLAGS += -Wl,-T -Wl,$(SRC_DIR)/lscript.ld
LDFLAGS += -L$(BSP_LIB)

# Libraries (order matters for --start-group)
LIBS = -lm -Wl,--start-group,-lxil,-lxilffs,-lgcc,-lc,--end-group

# Source files (C only -- ReSID C++ sources removed for XX18d)
C_SRCS = \
	$(SRC_DIR)/main.c \
	$(SRC_DIR)/gfx.c \
	$(SRC_DIR)/video.c \
	$(SRC_DIR)/ethernet.c \
	$(SRC_DIR)/hdmi.c \
	$(SRC_DIR)/interrupt.c \
	$(SRC_DIR)/platform.c \
	$(SRC_DIR)/adc.c \
	$(SRC_DIR)/ax.c \
	$(SRC_DIR)/bootrom.c \
	$(SRC_DIR)/core2.c \
	$(SRC_DIR)/dma_acc.c \
	$(SRC_DIR)/dma_rtg.c \
	$(SRC_DIR)/usb.c \
	$(SRC_DIR)/mp3/decode_mp3.c \
	$(SRC_DIR)/compression/audio/adpcm.c \
	$(SRC_DIR)/usb/ehci-hcd.c \
	$(SRC_DIR)/usb/ehci-zynq.c \
	$(SRC_DIR)/usb/ulpi-viewport.c \
	$(SRC_DIR)/usb/ulpi.c \
	$(SRC_DIR)/usb/usb_hub.c \
	$(SRC_DIR)/usb/usb_storage.c \
	$(SRC_DIR)/usb/usb.c \
	$(SRC_DIR)/sd_storage.c \
	$(SRC_DIR)/sd_boot.c \
	$(SRC_DIR)/fw_update.c \
	$(SRC_DIR)/usb_proxy.c \
	$(SRC_DIR)/newlib_compat.c \
	$(SRC_DIR)/zz_midi_sf2.c \
	$(SRC_DIR)/zz_image.c

# Object files (C only)
OBJS  = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SRCS))
BOOTROM_IMAGE_BIN = $(BUILD_DIR)/bootrom_image.bin
BOOTROM_IMAGE_OBJ = $(BUILD_DIR)/bootrom_image.o
OBJS += $(BOOTROM_IMAGE_OBJ)
BOOTROM_PY = tools/make_bootrom_image.py

# Output
TARGET = $(BUILD_DIR)/ZZ9000OS.elf

.PHONY: all clean size FORCE

all: $(TARGET) size

$(TARGET): $(OBJS)
	@echo 'Linking: $@'
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)
	@echo 'Done.'

# --- Per-file rules ---

$(BOOTROM_IMAGE_BIN): $(BOOTROM_PY) $(SRC_DIR)/bootrom_layout.h $(SRC_DIR)/bootrom.h $(SRC_DIR)/diag-code.h $(SRC_DIR)/zzsd-device.h FORCE
	@$(PYTHON) $(BOOTROM_PY) $@

$(BOOTROM_IMAGE_OBJ): $(BOOTROM_IMAGE_BIN)
	$(OBJCOPY) -I binary -O elf32-littlearm -B arm \
		--rename-section .data=.bootrom_image,alloc,load,readonly,data,contents \
		$< $@

# ulpi.c: GCC 15 null-pointer offset UB workaround (-O0 for this file only)
$(BUILD_DIR)/usb/ulpi.o: $(SRC_DIR)/usb/ulpi.c
	@$(PYTHON) -c "from pathlib import Path; Path(r'$(dir $@)').mkdir(parents=True, exist_ok=True)"
	$(CC) $(CPU_FLAGS) $(COMMON_FLAGS) -O0 -MMD -MP -o $@ $<

# zz_image.c: compact JPEG+PNG backend. Keep the rest of firmware at -O2.
$(BUILD_DIR)/zz_image.o: $(SRC_DIR)/zz_image.c $(SRC_DIR)/zz_image.h $(SRC_DIR)/xacp_image_service.h $(SRC_DIR)/xacp_memory_map_v1_8.h $(SRC_DIR)/xacp_memory_map_v1_7.h $(SRC_DIR)/stb_image.h $(SRC_DIR)/zz_image_jpeg_stream.inc
	@$(PYTHON) -c "from pathlib import Path; Path(r'$(dir $@)').mkdir(parents=True, exist_ok=True)"
	$(CC) $(CPU_FLAGS) $(COMMON_FLAGS) -Os -DZZIMAGE_ENABLE_DECODE=1 -MMD -MP -o $@ $<

# Default rule for all .c files (-O2)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@$(PYTHON) -c "from pathlib import Path; Path(r'$(dir $@)').mkdir(parents=True, exist_ok=True)"
	$(CC) $(CFLAGS) -MMD -MP -o $@ $<

size: $(TARGET)
	$(SIZE) $(TARGET)

clean:
	@$(PYTHON) -c "from pathlib import Path; import shutil; p=Path(r'$(BUILD_DIR)'); shutil.rmtree(p) if p.exists() else None"

-include $(OBJS:.o=.d)