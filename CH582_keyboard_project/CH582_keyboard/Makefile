# ============================================================
# CH582 USB HID Keyboard Firmware - Makefile
# ============================================================
#
# Toolchain: WCH RISC-V GCC (from MounRiver Studio)
#   - riscv-none-embed-gcc  (MounRiver toolchain)
#   - riscv64-unknown-elf-gcc (generic RISC-V toolchain)
#
# Usage:
#   make            # Build firmware.elf and firmware.bin
#   make clean      # Remove build artifacts
#   make flash      # Flash via WCH-Link (requires openocd)
#
# ============================================================

# ---- Project Configuration ----
PROJECT     = ch582_keyboard
BUILD_DIR   = build
TARGET_ELF  = $(BUILD_DIR)/$(PROJECT).elf
TARGET_BIN  = $(BUILD_DIR)/$(PROJECT).bin
TARGET_HEX  = $(BUILD_DIR)/$(PROJECT).hex
TARGET_MAP  = $(BUILD_DIR)/$(PROJECT).map

# ---- Toolchain ----
# Priority: MounRiver toolchain > generic riscv64 toolchain
# Adjust TOOLCHAIN_PREFIX if your toolchain has a different name
ifeq ($(shell which riscv-none-embed-gcc 2>/dev/null),)
  ifeq ($(shell which riscv64-unknown-elf-gcc 2>/dev/null),)
    TOOLCHAIN_PREFIX = riscv-none-elf
  else
    TOOLCHAIN_PREFIX = riscv64-unknown-elf
  endif
else
  TOOLCHAIN_PREFIX = riscv-none-embed
endif

CC      = $(TOOLCHAIN_PREFIX)-gcc
AS      = $(TOOLCHAIN_PREFIX)-gcc
LD      = $(TOOLCHAIN_PREFIX)-gcc
OBJCOPY = $(TOOLCHAIN_PREFIX)-objcopy
OBJDUMP = $(TOOLCHAIN_PREFIX)-objdump
SIZE    = $(TOOLCHAIN_PREFIX)-size

# ---- Architecture Flags ----
ARCH_FLAGS  = -march=rv32imac -mabi=ilp32

# ---- Compiler Flags ----
CFLAGS  = $(ARCH_FLAGS)
CFLAGS += -Os -g
CFLAGS += -ffunction-sections -fdata-sections
CFLAGS += -fmessage-length=0
CFLAGS += -fsigned-char
CFLAGS += -Wall -Wextra -Wno-unused-parameter
CFLAGS += -std=gnu11
CFLAGS += -DCH582

# Add WCH_TOOLCHAIN define when using MounRiver's toolchain
ifeq ($(TOOLCHAIN_PREFIX),riscv-none-embed)
  CFLAGS += -DWCH_TOOLCHAIN
endif

# ---- Assembler Flags ----
ASFLAGS  = $(ARCH_FLAGS)
ASFLAGS += -x assembler-with-cpp

# ---- Linker Flags ----
LDFLAGS  = $(ARCH_FLAGS)
LDFLAGS += -T startup/ch582f.ld
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -Wl,-Map=$(TARGET_MAP)
LDFLAGS += -nostartfiles
LDFLAGS += --specs=nano.specs
LDFLAGS += -lnosys

# ---- Source Files ----
# Core modules
# Note: keyboard.c and keymap_core.c are the QMK-style alternative architecture;
#       they conflict with the simpler main.c + keymap.c approach and are excluded.
C_SRCS  = core/matrix.c
C_SRCS += core/hid.c
C_SRCS += core/report.c
C_SRCS += core/keymap.c

# Protocol layer
C_SRCS += protocol/usb.c
C_SRCS += protocol/ble.c
C_SRCS += protocol/rf2g4.c

# LED
C_SRCS += led/ws2812.c
C_SRCS += led/rgb_effects.c

# Drivers
C_SRCS += driver/ssd1306.c
C_SRCS += driver/encoder.c
C_SRCS += driver/battery.c

# Application
C_SRCS += app/main.c

# Startup assembly
ASM_SRCS = startup/startup_ch582.s

# ---- Include Paths ----
INCLUDES = \
    -I. \
    -Idriver \
    -Iconfig \
    -Icore \
    -Iprotocol \
    -Iled \
    -Iapp \
    -Istartup

# ---- Object Files ----
C_OBJS   = $(C_SRCS:%.c=$(BUILD_DIR)/%.o)
ASM_OBJS = $(ASM_SRCS:%.s=$(BUILD_DIR)/%.o)
ALL_OBJS = $(ASM_OBJS) $(C_OBJS)

# ---- Dependency Files ----
DEPS = $(ALL_OBJS:.o=.d)

# ============================================================
# Build Rules
# ============================================================

.PHONY: all clean flash size info

all: $(TARGET_BIN) $(TARGET_HEX) size

# Link
$(TARGET_ELF): $(ALL_OBJS)
	@echo "[LD] $@"
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) $(ALL_OBJS) -o $@

# Generate .bin
$(TARGET_BIN): $(TARGET_ELF)
	@echo "[BIN] $@"
	$(OBJCOPY) -O binary $< $@

# Generate .hex
$(TARGET_HEX): $(TARGET_ELF)
	@echo "[HEX] $@"
	$(OBJCOPY) -O ihex $< $@

# Compile C sources
$(BUILD_DIR)/%.o: %.c
	@echo "[CC] $<"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

# Assemble .s files
$(BUILD_DIR)/%.o: %.s
	@echo "[AS] $<"
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $(INCLUDES) -c $< -o $@

# ---- Size Report ----
size: $(TARGET_ELF)
	@echo "======== Firmware Size ========"
	$(SIZE) $<
	@echo "==============================="

# ---- Print build info ----
info:
	@echo "Toolchain: $(TOOLCHAIN_PREFIX)-gcc"
	@$(CC) --version | head -1
	@echo "Sources: $(C_SRCS) $(ASM_SRCS)"
	@echo "Objects: $(ALL_OBJS)"

# ---- Clean ----
clean:
	rm -rf $(BUILD_DIR)

# ---- Flash via WCH-Link (OpenOCD) ----
# Requires: WCH OpenOCD in PATH
flash: $(TARGET_BIN)
	@echo "[FLASH] Flashing $(TARGET_BIN) via WCH-Link..."
	wch-openocd -f wch-riscv.cfg \
		-c "init; halt; flash write_image erase $(TARGET_ELF); reset; exit" || \
	echo "Flash failed. Ensure WCH-Link is connected and wch-openocd is in PATH."

# ---- Include Dependencies ----
-include $(DEPS)
