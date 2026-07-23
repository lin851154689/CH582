#
# CMakeLists.txt - CH582F 三模键盘固件构建系统
# 兼容 MounRiver Studio 和命令行 CMake 构建
#

cmake_minimum_required(VERSION 3.16)

# ═══════════════════════════════════════════
#  工具链配置 (RISC-V 交叉编译)
# ═══════════════════════════════════════════

# 优先使用 MounRiver Studio 工具链, 也可使用 xpack riscv-none-embed-gcc
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv)

# 查找 RISC-V GCC
find_program(RISCV_GCC
    NAMES riscv-none-embed-gcc riscv-none-elf-gcc riscv64-unknown-elf-gcc
    HINTS
        "$ENV{MRS_TOOLCHAIN_PATH}/RISC-V Embedded GCC/bin"
        "$ENV{HOME}/local/opt/MRS_Toolchain_Linux_x64_V170/RISC-V Embedded GCC/bin"
        "/opt/MRS_Toolchain/RISC-V Embedded GCC/bin"
)

if(RISCV_GCC)
    get_filename_component(RISCV_TOOLCHAIN_DIR ${RISCV_GCC} DIRECTORY)
    set(CMAKE_C_COMPILER   "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-gcc")
    set(CMAKE_CXX_COMPILER "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-g++")
    set(CMAKE_ASM_COMPILER "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-gcc")
    set(CMAKE_OBJCOPY      "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-objcopy")
    set(CMAKE_OBJDUMP      "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-objdump")
    set(CMAKE_SIZE         "${RISCV_TOOLCHAIN_DIR}/riscv-none-embed-size")
else()
    message(WARNING "RISC-V GCC not found. Set MRS_TOOLCHAIN_PATH or add to PATH.")
    # 使用默认名称, 依赖 PATH
    set(CMAKE_C_COMPILER   "riscv-none-embed-gcc")
    set(CMAKE_CXX_COMPILER "riscv-none-embed-g++")
    set(CMAKE_ASM_COMPILER "riscv-none-embed-gcc")
    set(CMAKE_OBJCOPY      "riscv-none-embed-objcopy")
    set(CMAKE_SIZE         "riscv-none-embed-size")
endif()

# ═══════════════════════════════════════════
#  项目定义
# ═══════════════════════════════════════════

project(ch582_keyboard
    VERSION 1.0.0
    LANGUAGES C ASM
)

# ═══════════════════════════════════════════
#  WCH SDK 路径
# ═══════════════════════════════════════════

# SDK 路径 (MounRiver Studio 安装目录下)
set(WCH_SDK_PATH "" CACHE PATH "Path to WCH CH582 SDK (EVT/CH582EVT)")

if(NOT WCH_SDK_PATH OR NOT EXISTS "${WCH_SDK_PATH}")
    # 尝试常见路径
    foreach(_sdk_path
        "$ENV{HOME}/MRS/ch582"
        "$ENV{HOME}/MounRiver/MounRiver_Studio/toolchain/EVT/CH582"
        "/opt/MRS/EVT/CH582"
    )
        if(EXISTS "${_sdk_path}")
            set(WCH_SDK_PATH "${_sdk_path}")
            break()
        endif()
    endforeach()
endif()

if(WCH_SDK_PATH AND EXISTS "${WCH_SDK_PATH}")
    message(STATUS "WCH SDK: ${WCH_SDK_PATH}")
else()
    message(WARNING "WCH SDK not found. Set -DWCH_SDK_PATH=/path/to/sdk")
endif()

# ═══════════════════════════════════════════
#  编译选项
# ═══════════════════════════════════════════

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# RISC-V 架构标志
set(ARCH_FLAGS "-march=rv32imac -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8")

# 通用编译标志
set(COMMON_FLAGS
    "-Os -Wall -fdata-sections -ffunction-sections -fno-strict-aliasing -fno-builtin"
)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${ARCH_FLAGS} ${COMMON_FLAGS}")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DCH582_KEYBOARD -DLAYER_COUNT=4")

# 功能宏
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DNKRO_ENABLE -DRGBLIGHT_ENABLE -DENCODER_ENABLE")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DOLED_ENABLE -DBATTERY_ENABLE -DEXTRAKEY_ENABLE")

# Linker flags
set(LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/startup/ch582f.ld")
set(CMAKE_EXE_LINKER_FLAGS
    "${CMAKE_EXE_LINKER_FLAGS} ${ARCH_FLAGS}"
    "-T ${LINKER_SCRIPT}"
    "-Wl,--gc-sections -Wl,-Map=${PROJECT_NAME}.map"
    "-nostartfiles -nostdlib"
    "-lm -lc -lgcc"
)

# ═══════════════════════════════════════════
#  头文件搜索路径
# ═══════════════════════════════════════════

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/config
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/protocol
    ${CMAKE_CURRENT_SOURCE_DIR}/led
    ${CMAKE_CURRENT_SOURCE_DIR}/driver
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/startup
)

# WCH SDK 头文件
if(WCH_SDK_PATH)
    include_directories(
        ${WCH_SDK_PATH}/HAL/include
        ${WCH_SDK_PATH}/HAL/lib/ISP582
        ${WCH_SDK_PATH}/StdPeriphDriver/inc
    )
endif()

# ═══════════════════════════════════════════
#  源文件列表
# ═══════════════════════════════════════════

set(FIRMWARE_SOURCES
    # 核心模块
    core/matrix.c
    core/keymap.c
    core/hid.c
    core/report.c
    core/keyboard.c

    # 协议层
    protocol/usb.c
    protocol/ble.c
    protocol/rf2g4.c

    # LED
    led/ws2812.c
    led/rgb_effects.c

    # 驱动
    driver/ssd1306.c
    driver/encoder.c
    driver/battery.c

    # 应用入口
    app/main.c
)

# WCH SDK 源文件 (如果 SDK 存在)
if(WCH_SDK_PATH)
    set(SDK_SOURCES
        # 根据实际 SDK 目录结构调整
        # ${WCH_SDK_PATH}/Startup/startup_ch582.S
        # ${WCH_SDK_PATH}/StdPeriphDriver/src/CH58x_gpio.c
        # ${WCH_SDK_PATH}/StdPeriphDriver/src/CH58x_spi.c
        # ${WCH_SDK_PATH}/StdPeriphDriver/src/CH58x_i2c.c
        # ${WCH_SDK_PATH}/StdPeriphDriver/src/CH58x_adc.c
        # ${WCH_SDK_PATH}/StdPeriphDriver/src/CH58x_usbdev.c
    )
endif()

# ═══════════════════════════════════════════
#  构建目标
# ═══════════════════════════════════════════

add_executable(${PROJECT_NAME}.elf
    ${FIRMWARE_SOURCES}
    ${SDK_SOURCES}
)

# 链接器脚本依赖
set_target_properties(${PROJECT_NAME}.elf PROPERTIES
    LINK_DEPENDS ${LINKER_SCRIPT}
    SUFFIX ".elf"
)

# ═══════════════════════════════════════════
#  后处理: 生成 .bin 和 .hex
# ═══════════════════════════════════════════

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    # 生成 .bin
    COMMAND ${CMAKE_OBJCOPY} -O binary
        $<TARGET_FILE:${PROJECT_NAME}.elf>
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.bin
    # 生成 .hex (Intel HEX)
    COMMAND ${CMAKE_OBJCOPY} -O ihex
        $<TARGET_FILE:${PROJECT_NAME}.elf>
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.hex
    # 打印固件大小
    COMMAND ${CMAKE_SIZE} --format=berkeley
        $<TARGET_FILE:${PROJECT_NAME}.elf>
    COMMENT "Generating .bin and .hex ..."
)

# ═══════════════════════════════════════════
#  烧录目标 (使用 WCHISPTool CLI 或 OpenOCD)
# ═══════════════════════════════════════════

add_custom_target(flash
    COMMAND WCHISPTool -f ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.bin -d CH582
    DEPENDS ${PROJECT_NAME}.elf
    COMMENT "Flashing via WCHISPTool (ISP mode)..."
)

add_custom_target(flash-swd
    COMMAND openocd -f interface/wch-riscv.cfg -f target/ch582.cfg
        -c "program ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.elf verify reset exit"
    DEPENDS ${PROJECT_NAME}.elf
    COMMENT "Flashing via SWD (WCH-Link)..."
)
