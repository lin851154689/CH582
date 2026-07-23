#
# rules.mk - QMK 风格编译规则
# CH582F 三模键盘固件
#
# 本文件定义编译选项和功能开关
# 被 Makefile 或 CMakeLists.txt 读取
#

# ═══════════════════════════════════════════
#  芯片 / 架构
# ═══════════════════════════════════════════
MCU          = ch582f
ARCH         = riscv
CPU_ARCH     = rv32imac
BOARD        = ch582_keyboard

# ═══════════════════════════════════════════
#  优化等级
# ═══════════════════════════════════════════
OPT          = -Os

# ═══════════════════════════════════════════
#  编译宏定义
# ═══════════════════════════════════════════
OPT_DEFS    += -DCH582_KEYBOARD
OPT_DEFS    += -DMATRIX_ROWS=6
OPT_DEFS    += -DMATRIX_COLS=7
OPT_DEFS    += -DLAYER_COUNT=4

# ═══════════════════════════════════════════
#  功能开关 (yes/no)
# ═══════════════════════════════════════════

# 键盘核心功能
NKRO_ENABLE       = yes
EXTRAKEY_ENABLE   = yes      # 多媒体键 (Consumer Page)

# RGB 灯光
RGBLIGHT_ENABLE   = yes
RGB_MATRIX_ENABLE = no       # 暂时不用 RGB Matrix (per-key 独立控制用 rgblight 实现)

# 外设
ENCODER_ENABLE    = yes
OLED_ENABLE       = yes

# 无线模式
BLE_ENABLE        = yes
RF2G4_ENABLE      = yes

# 其他
VIA_ENABLE        = yes      # VIA 在线改键支持
MOUSEKEY_ENABLE   = no       # 暂不启用鼠标键
CONSOLE_ENABLE    = no
COMMAND_ENABLE    = no
BOOTMAGIC_ENABLE  = no

# ═══════════════════════════════════════════
#  根据功能开关添加源文件
# ═══════════════════════════════════════════

# 核心源文件 (始终编译)
SRC += \
    core/matrix.c \
    core/keymap.c \
    core/hid.c \
    core/report.c \
    core/keyboard.c \
    app/main.c

# 协议层
SRC += \
    protocol/usb.c

ifeq ($(BLE_ENABLE), yes)
    SRC += protocol/ble.c
    OPT_DEFS += -DBLE_ENABLE
endif

ifeq ($(RF2G4_ENABLE), yes)
    SRC += protocol/rf2g4.c
    OPT_DEFS += -DRF2G4_ENABLE
endif

# RGB
ifeq ($(RGBLIGHT_ENABLE), yes)
    SRC += led/ws2812.c
    SRC += led/rgb_effects.c
    OPT_DEFS += -DRGBLIGHT_ENABLE
endif

# 编码器
ifeq ($(ENCODER_ENABLE), yes)
    SRC += driver/encoder.c
    OPT_DEFS += -DENCODER_ENABLE
endif

# OLED
ifeq ($(OLED_ENABLE), yes)
    SRC += driver/ssd1306.c
    OPT_DEFS += -DOLED_ENABLE
endif

# 电池管理
SRC += driver/battery.c
OPT_DEFS += -DBATTERY_ENABLE

# NKRO
ifeq ($(NKRO_ENABLE), yes)
    OPT_DEFS += -DNKRO_ENABLE
endif

# Extra Key (多媒体)
ifeq ($(EXTRAKEY_ENABLE), yes)
    OPT_DEFS += -DEXTRAKEY_ENABLE
endif

# VIA
ifeq ($(VIA_ENABLE), yes)
    OPT_DEFS += -DVIA_ENABLE
endif
