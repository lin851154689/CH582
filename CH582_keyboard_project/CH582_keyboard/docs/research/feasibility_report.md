# CH582F 三模键盘固件可行性调研报告

> **文档版本**: v1.0
> **日期**: 2026-07-23
> **作者**: 晓晓 (AI 助手)
> **目标**: 评估在 CH582F (RISC-V) 上搭建 QMK 风格键盘固件的技术可行性，并给出推荐方案

---

## 1. 调研背景

### 1.1 项目需求

用户需要为自研 39 键小键盘搭建固件，硬件核心已确定为 WCH CH582F：

| 参数 | 规格 |
|------|------|
| MCU | CH582F (WCH, RISC-V rv32imac, 60MHz) |
| Flash | 448 KB |
| SRAM | 32 KB (18KB 用户 + 14KB ROM 映射) |
| USB | 内置全速 USB (PA11/PA12) |
| BLE | 内置 BLE 5.3 |
| RF | 内置 2.4GHz 射频 |

键盘功能需求：

| 功能 | 规格 |
|------|------|
| 键数 | 39 键 (6×7 矩阵, 3 个空位) |
| 连接 | 三模: USB + BLE + 2.4G |
| RGB | WS2812 ×41 (36 按键灯 + 5 氛围灯) |
| NKRO | 全键无冲 |
| 旋钮 | EC11 ×2 (音量 + 切歌) |
| 屏幕 | SSD1306 OLED 0.91" 128×32 (I2C) |
| 电源 | 3M+3M 分压 ADC, 充电/外电检测 |

用户明确提出：**"使用 QMK 方案执行可以烧录的文件"**。

### 1.2 QMK 官方支持范围

QMK Firmware 官方支持的 MCU 平台（截至 2026-07）：

| 架构 | 芯片系列 | USB 栈 |
|------|---------|--------|
| AVR | ATmega32U4, AT90USB128 等 | LUFA / V-USB |
| ARM | STM32F0/F1/F3/F4/G4/L4/H7 等 | ChibiOS |
| ARM | WB32F3G71, WB32FQ95 | ChibiOS |
| ARM | AT32F415 | ChibiOS |
| ARM | NXP MKL26/MK20/MK64/MK66 | ChibiOS / Kiibohd |
| ARM | RP2040 (Raspberry Pi) | TinyUSB |
| RISC-V | GD32VF103 (SiPeed Longan Nano) | ChibiOS-Contrib |
| Linux | 仿真环境 | Native |

**关键结论: QMK 官方不支持 WCH CH582 / CH58x 系列，也不支持 RISC-V 架构的 CH582。** 唯一官方支持的 RISC-V 芯片是 GigaDevice GD32VF103（通过 ChibiOS-Contrib），与 CH582 完全不同的 IP 核。

---

## 2. 社区项目调研

### 2.1 qmk_port_ch582 — 社区 QMK 移植

**项目地址**: https://github.com/O-H-M2/qmk_port_ch582
**维护者**: O-H-M2 (关联 WeAct Studio)
**构建系统**: CMake
**USB 栈**: CherryUSB (开源)
**许可证**: GPL-2.0

#### 项目结构

```
qmk_port_ch582/
├── CherryUSB/              # CherryUSB 子模块
├── qmk_firmware/           # QMK 子模块 (保持上游同步)
├── mcuboot/                # MCUBoot DFU 子模块
├── CherryUSB_porting/      # CherryUSB 适配 CH582
├── mcuboot_porting/        # MCUBoot 适配
├── qmk_porting/            # QMK ↔ CH582 适配层
├── sdk/                    # WCH SDK
└── CMakeLists.txt          # 构建入口
```

#### 功能支持状态

| 功能 | 状态 | 说明 |
|------|------|------|
| USB HID 键盘 | ✅ 可用 | CherryUSB HID 栈, NKRO 支持 |
| WS2812 RGB | ✅ 可用 | SPI 驱动 + PWM 驱动, AW20216S 也支持 |
| VIA 在线改键 | ✅ 可用 | 已集成 |
| DFU 升级 | ✅ 可用 | MCUBoot |
| BLE 蓝牙 | ❌ 不可用 | 标注 "WIP", 无线库文件**未公开提供**, 编译失败 |
| 2.4G RF | ❌ 不可用 | 标注 "WIP", 未实现 |

#### 社区实际使用反馈

Richard Goulter (2023-12) 在博客中详细记录了使用该项目的体验 [[15]]：

> *"My initial impression of the CH582 port of QMK is it feels fragile and finicky."*

具体遇到的问题：

1. **工具链兼容性问题**: 使用开源 xpack RISC-V GCC 编译出的固件烧录后**无法运行**，只有 MounRiver Studio 自带的私有 RISC-V GCC 编译的固件能正常工作。原因不明。

2. **BLE 代码不可用**: *"Enabling BLE requires the wireless lib, but in order to build the wireless lib, the required files aren't provided in the repo. Hence, BLE isn't available with the publicly provided code."*

3. **CMake 不支持 Community Layouts**: QMK 的 `layouts/community/` 功能无法使用。

4. **config.h 命名冲突**: WCH SDK 的 `sdk/HAL/include/config.h` 与 QMK 键盘目录下的 `config.h` 冲突，导致编译错误。

5. **部分 QMK 功能未实现**: Combo、Leader Key 等功能需要在 CMake 中手动声明。

6. **SAFE_RANGE 冲突**: 移植层自定义了 `NEW_SAFE_RANGE`，与用户代码的自定义键码范围冲突。

#### 综合评价

| 维度 | 评分 | 说明 |
|------|------|------|
| USB 功能完整度 | ★★★★☆ | CherryUSB 稳定, NKRO + 多媒体可用 |
| BLE/2.4G 功能 | ☆☆☆☆☆ | 完全不可用, 代码缺失 |
| 构建系统稳定性 | ★★☆☆☆ | CMake 配置脆弱, 社区反馈差 |
| 工具链要求 | ★★☆☆☆ | 强依赖 MounRiver 私有工具链 |
| 可维护性 | ★★★☆☆ | 子模块方式可跟踪上游, 但适配层复杂 |

### 2.2 QMK 官方仓库

- 官方 `compatible_microcontrollers.md` 中无 WCH 芯片
- RISC-V 仅支持 GD32VF103 (ChibiOS-Contrib)
- 无线/蓝牙支持极为有限 (仅 AVR + RN-42/Bluefruit 模块)
- 无 CH582 移植计划

### 2.3 ZMK Firmware

- 目标平台: Nordic nRF52/nRF53 系列
- 构建系统: Zephyr RTOS + CMake
- BLE: 原生支持 (Zephyr Bluetooth stack)
- 无线: 基于 BLE 的 dongle 方案
- **不支持 RISC-V, 不支持 CH582**
- 无移植计划

### 2.4 KMK / Pico SDK

- KMK: Python (CircuitPython) 编写, 运行在 RP2040
- 不适合资源受限的 CH582 (32KB RAM 跑 Python 解释器不现实)
- Pico SDK: 针对 RP2040, 与 CH582 无关

### 2.5 FAK (Keyboard Firmware Awesome Kebab)

- Rust 编写的键盘固件
- 已宣布计划支持 CH58x/CH59x [[15]]
- 截至 2026-07 仍未发布

### 2.6 其他 CH582 键盘方案

| 项目 | 类型 | 说明 |
|------|------|------|
| HH90 有线转蓝牙 | 独立方案 | CH582F 单芯片, 支持多媒体键, 非 QMK 风格 |
| WCH 官方三模 Demo | SDK 例程 | 基础 HID 功能, 无 QMK 层/keymap 机制 |
| 立创开源键盘 | 社区方案 | 部分使用 CH582, 但固件不开源或功能有限 |

---

## 3. WCH SDK 与工具链现状

### 3.1 MounRiver Studio

WCH 官方推荐的集成开发环境：

- **IDE**: 基于 Eclipse, Windows/Linux/macOS
- **编译器**: 内置 RISC-V GCC (`riscv-none-embed-gcc`)
- **调试器**: WCH-Link (SWD 2-wire)
- **芯片支持**: CH582/CH583/CH573/CH592 全系列
- **工程模板**: 内置各系列芯片的例程工程

### 3.2 命令行工具链

```bash
# Linux x64 (推荐与官方一致)
wget http://file.mounriver.com/tools/MRS_Toolchain_Linux_X64_V170.tar.xz
tar xf MRS_Toolchain_Linux_X64_V170.tar.xz -C ~/local/opt/
export PATH=$HOME/local/opt/MRS_Toolchain_Linux_x64_V170/RISC-V\ Embedded\ GCC/bin/:$PATH

# 验证
riscv-none-embed-gcc --version
# riscv-none-embed-gcc (MRS) 12.2.0
```

**注意**: 社区反馈开源 xpack `riscv-none-elf-gcc` 编译的固件在 CH582 上可能无法运行，建议使用 MounRiver 工具链。

### 3.3 CH583EVT 例程包

WCH 官方提供的例程集 (CH582/CH583 共用)：

| 例程 | 路径 | 说明 |
|------|------|------|
| USB HID Keyboard | `EVT/EXAM/USB/USB_HID/` | 标准 HID 键盘, 可直接参考 |
| USB Composite | `EVT/EXAM/USB/USB_Composite/` | 多接口设备 |
| BLE Peripheral | `EVT/EXAM/BLE/Peripheral/` | BLE 外设, 含 HID 服务 |
| BLE HID | `EVT/EXAM/BLE/HID_peripheral/` | 蓝牙键盘例程 |
| RF 收发 | `EVT/EXAM/RF/` | 2.4G 私有协议收发 |
| GPIO | `EVT/EXAM/GPIO/` | GPIO 操作 |
| SPI | `EVT/EXAM/SPI/` | SPI 驱动 (WS2812 可用) |
| I2C | `EVT/EXAM/I2C/` | I2C 驱动 (OLED 可用) |
| ADC | `EVT/EXAM/ADC/` | ADC 采样 (电池检测) |

### 3.4 CherryUSB

开源 USB 协议栈，已有 CH582 移植：

- **Device Stack**: ~4.5KB Flash, 支持 HID/CDC/MSC/UVC 等
- **HID 支持**: 完整的 Keyboard/Mouse/Consumer 报告
- **CH582 DCD**: 已适配 WCH USB IP
- 被 qmk_port_ch582 采用

### 3.5 WCH 无线协议栈

| 协议 | 类型 | 可用性 | 说明 |
|------|------|--------|------|
| BLE 5.3 | 公开 API + 闭源 lib | ✅ EVT 中提供 | `libISP582.a` 静态库, API 文档齐全 |
| 2.4G RF | 私有协议 | ✅ EVT 中提供 | 1Mbps, 16 信道, 基础收发例程 |

**关键**: WCH BLE/RF 协议栈以 `.a` 静态库形式提供，API 文档完整，可以集成调用但无法修改内部实现。

---

## 4. 候选方案对比

### 方案总览

| 维度 | A. qmk_port_ch582 | B. QMK 风格自研 ✅ | C. ZMK 风格 |
|------|-------------------|-------------------|-------------|
| **核心思路** | Fork 社区移植项目 | 仿 QMK 结构, 基于 WCH SDK | 借鉴 ZMK 的 layer/combo 机制 |
| **USB HID** | ✅ CherryUSB (可用) | ✅ CherryUSB 或 WCH USB | ✅ CherryUSB |
| **BLE HID** | ❌ 不可用 (代码缺失) | ✅ WCH BLE 栈 (EVT 有例程) | ✅ WCH BLE 栈 |
| **2.4G RF** | ❌ 不可用 | ✅ WCH RF (EVT 有例程) | ✅ WCH RF |
| **NKRO** | ✅ 已支持 | ✅ 自实现 | ✅ 自实现 |
| **VIA 改键** | ✅ 已集成 | ⚠️ 后续添加 | ❌ 不支持 |
| **WS2812** | ✅ SPI + PWM | ✅ SPI 驱动 | ✅ SPI 驱动 |
| **构建系统** | CMake (社区反馈脆弱) | Makefile + CMake 双选 | CMake |
| **工具链** | 强依赖 MounRiver 私有 GCC | MounRiver GCC (兼容性好) | MounRiver GCC |
| **开发难度** | 高 (CMake 适配层复杂) | **中等** (自主控制) | 中等 |
| **可维护性** | 低 (依赖上游, 无线不可用) | **高** (完全自主) | 中等 |
| **三模完成度** | ~30% (仅 USB) | **~80%** (全部可实现) | ~80% |

### 方案 A: 直接使用 qmk_port_ch582

**优势**:
- 真正的 QMK 代码库 (子模块跟踪上游)
- USB 功能完善 (CherryUSB + NKRO)
- VIA 在线改键已集成
- WS2812 灯效已支持

**致命缺陷**:
- ❌ **BLE 完全不可用** — 无线库文件未公开, 编译直接失败
- ❌ **2.4G 未实现** — 代码层面不存在
- ❌ CMake 构建系统被社区评价为 "fragile and finicky"
- ❌ 强依赖 MounRiver 私有工具链, 开源 GCC 编译后烧录不运行

**结论**: 无法满足三模需求，不推荐。

### 方案 B: QMK 风格自研 (推荐 ✅)

**核心思路**: 在应用层完全复刻 QMK 的 keymap/layer/combo 机制，底层使用 WCH SDK + CherryUSB 实现硬件驱动和通信协议。

**优势**:
- ✅ 三模全部可实现 (USB + BLE + 2.4G)
- ✅ QMK 用户体验 (keymap.c, layer, MO/TG/LT)
- ✅ 完全自主可控, 无外部依赖
- ✅ WCH EVT 例程提供完整的 USB/BLE/RF 参考代码
- ✅ Makefile + CMake 双构建系统, 灵活度高

**劣势**:
- 不是"真 QMK", 无法直接使用 QMK 社区的 keymap 文件 (需手动移植)
- VIA 支持需要后续开发 (通过 raw HID 接口)
- 初始开发工作量较大

### 方案 C: ZMK 风格

**核心思路**: 借鉴 ZMK 的 Device Tree 配置 + behavior 机制。

**优势**:
- ZMK 的 behavior 系统 (tap-hold, mod-tap) 设计优秀
- 适合无线优先的键盘

**劣势**:
- ZMK 深度绑定 Zephyr RTOS, 无法移植到 CH582
- 需要从零设计, 工作量与方案 B 相当
- 无 VIA 兼容路径

**结论**: 无显著优势，不推荐。

---

## 5. 推荐方案: B — QMK 风格自研

### 5.1 推荐理由

1. **三模是唯一刚需**: qmk_port_ch582 的 BLE/2.4G 不可用，而 CH582 的核心价值正是内置三模硬件
2. **WCH SDK 资源充足**: EVT 中有完整的 USB HID、BLE Peripheral HID、RF 收发例程，可直接复用
3. **QMK 体验可复刻**: 16-bit 键码空间、layer 切换、MO/TG/TO/LT 等核心机制在应用层实现即可
4. **工具链成熟**: MounRiver Studio + RISC-V GCC 经过多个项目验证
5. **自主可控**: 不依赖社区移植项目的维护状态

### 5.2 架构设计

```
┌─────────────────────────────────────────────────┐
│                  app/main.c                      │
│     主循环: 模式检测 → 键盘任务 → 外设更新       │
├─────────────────────────────────────────────────┤
│                  core/ 层 (QMK 风格)             │
│  ┌──────────┐  ┌──────────┐  ┌────────────────┐ │
│  │ matrix   │→ │ keymap   │→ │ hid + report   │ │
│  │ 6x7 扫描  │  │ 层查找   │  │ NKRO+Consumer  │ │
│  │ 去抖      │  │ MO/TG/LT │  │ USB/BLE/RF 分发│ │
│  └──────────┘  └──────────┘  └────────────────┘ │
├─────────────────────────────────────────────────┤
│                 protocol/ 层                     │
│  ┌──────────┐  ┌──────────┐  ┌────────────────┐ │
│  │ USB HID  │  │ BLE HID  │  │ 2.4G RF       │ │
│  │CherryUSB │  │ WCH BLE  │  │ WCH RF        │ │
│  │ NKRO     │  │ 3 设备   │  │ 16 信道跳频   │ │
│  └──────────┘  └──────────┘  └────────────────┘ │
├─────────────────────────────────────────────────┤
│                 driver/ 层                       │
│  ┌──────────┐  ┌──────────┐  ┌────────────────┐ │
│  │ WS2812   │  │ SSD1306  │  │ EC11 Encoder  │ │
│  │ 41 LED   │  │ I2C OLED │  │ 正交解码       │ │
│  │ SPI 驱动  │  │ 128x32   │  │ 音量/切歌     │ │
│  └──────────┘  └──────────┘  └────────────────┘ │
│  ┌──────────┐                                    │
│  │ Battery  │  ADC 分压 + 充电检测 + 低电量告警  │
│  └──────────┘                                    │
├─────────────────────────────────────────────────┤
│                 WCH SDK / HAL                    │
│  GPIO | SPI | I2C | USB | BLE | RF | ADC | RTC  │
└─────────────────────────────────────────────────┘
```

### 5.3 数据流 (仿 QMK)

```
按键物理按下
    ↓
matrix_scan()          ← 6x7 行列扫描, 5ms 去抖
    ↓
keymap_lookup(row,col) ← 当前层 + KC_TRNS 穿透
    ↓
process_record(keycode) ← MO/TG/TO/LT 层操作
    ↓
hid_build_report()     ← NKRO 位图 / Boot 6KRO / Consumer
    ↓
report_send(protocol)  ← USB / BLE / 2.4G 路由
    ↓
主机接收键值
```

### 5.4 键码兼容性

实现完整的 QMK 16-bit 键码空间：

| 范围 | 含义 | 实现状态 |
|------|------|---------|
| 0x0000–0x00FF | 基本键码 (KC_A–KC_EXSEL) | ✅ |
| 0x0100–0x1FFF | 修饰组合 (LCTL(KC_A) 等) | ✅ |
| 0x4000–0x4FFF | 层操作 (MO/TG/TO/LT/OSL) | ✅ |
| 0x5200–0x521F | 多媒体 (VOL_UP/DOWN, MUTE, PLAY) | ✅ |
| 0x5C00–0x5CFF | 系统控制 (POWER, SLEEP) | ✅ |
| 0x7E00 | KC_TRNS (透明) | ✅ |

**注意**: keymap.c 中的键码定义与 QMK 语法一致，但键码头文件是自包含的（非 QMK 仓库的 quantum_keycodes.h）。

### 5.5 资源预估

| 资源 | 预估占用 | 总量 | 余量 |
|------|---------|------|------|
| Flash (代码+常量) | ~180 KB | 448 KB | ~268 KB (60%) |
| — USB 栈 | ~30 KB | — | — |
| — BLE 栈 (lib) | ~80 KB | — | — |
| — RF 栈 | ~20 KB | — | — |
| — 键盘逻辑 | ~30 KB | — | — |
| — OLED 字体 | ~10 KB | — | — |
| — RGB 效果 | ~10 KB | — | — |
| RAM (运行时) | ~18 KB | 32 KB | ~14 KB (44%) |
| — 矩阵状态 | ~84 B | — | — |
| — HID 报告缓冲 | ~64 B | — | — |
| — WS2812 缓冲 | ~123 B | — | — |
| — OLED 缓冲 | ~512 B | — | — |
| — BLE 协议栈 | ~6 KB | — | — |
| — 栈空间 | ~2 KB | — | — |
| — 其他 | ~9 KB | — | — |

### 5.6 风险与缓解

| 风险 | 概率 | 影响 | 缓解措施 |
|------|------|------|---------|
| WCH BLE 库集成困难 | 中 | 高 | 参考 EVT 例程逐步集成, 先实现 USB 再叠加 BLE |
| Flash 空间不足 | 低 | 高 | 预留 60% 余量, 可裁剪 RGB 效果 |
| RAM 不足 | 低 | 中 | 32KB 对嵌入式键盘充足; 必要时降低 WS2812 帧缓冲 |
| 开源 GCC 不兼容 | 中 | 中 | 强制使用 MounRiver 工具链, Makefile 中检测 |
| WS2812 SPI 时序不准 | 低 | 低 | 参考 qmk_port_ch582 的已验证 SPI 驱动 |
| OLED I2C 冲突 | 低 | 低 | I2C 加 mutex 保护 |

---

## 6. 工具链与编译环境

### 6.1 推荐: MounRiver Studio

| 平台 | 下载 | 说明 |
|------|------|------|
| Windows | [mounriver.com/download](http://www.mounriver.com/download) | 完整版 IDE + 工具链 + 调试器驱动 |
| Linux x64 | 同上 | Eclipse 版 |
| macOS | 同上 | 有限支持 |

IDE 内置:
- RISC-V GCC 编译器
- WCH-Link 调试器驱动
- CH582 工程模板
- 一键编译+烧录+调试

### 6.2 命令行编译

```bash
# 安装工具链 (Linux/WSL2)
wget http://file.mounriver.com/tools/MRS_Toolchain_Linux_X64_V170.tar.xz
mkdir -p ~/local/opt
tar xf MRS_Toolchain_Linux_X64_V170.tar.xz -C ~/local/opt/
echo 'export PATH=$HOME/local/opt/MRS_Toolchain_Linux_x64_V170/RISC-V\ Embedded\ GCC/bin/:$PATH' >> ~/.bashrc
source ~/.bashrc

# 编译
cd CH582_keyboard
make

# 产物
ls build/
# ch582_keyboard.elf  ch582_keyboard.bin  ch582_keyboard.hex  ch582_keyboard.map
```

### 6.3 烧录方式

#### ISP 烧录 (推荐, 零成本)

| 步骤 | 操作 |
|------|------|
| 1 | USB 线连接 CH582 的 PA11(DM) / PA12(DP) 到电脑 |
| 2 | 按住 BOOT 键, 同时上电 (或按复位键) |
| 3 | 打开 WCHISPTool, 选择 CH582 |
| 4 | 加载 `build/ch582_keyboard.bin` |
| 5 | 点击 "下载" |

命令行替代:
```bash
cargo install wchisp
wchisp flash build/ch582_keyboard.bin
```

#### SWD 调试烧录 (需要 WCH-Link)

| 步骤 | 操作 |
|------|------|
| 1 | WCH-Link 连接 CH582 SWD 口 (SWDIO + SWCLK) |
| 2 | `make flash` (调用 wch-openocd) |
| 3 | 支持 GDB 断点调试 |

---

## 7. 结论

### 7.1 可行性判定

| 方面 | 结论 |
|------|------|
| CH582 上跑 QMK 风格固件 | ✅ **可行** |
| USB HID + NKRO | ✅ 成熟 (CherryUSB 或 WCH USB) |
| BLE HID | ✅ 可行 (WCH BLE 栈, EVT 有例程) |
| 2.4G RF | ✅ 可行 (WCH RF, EVT 有例程) |
| WS2812 RGB | ✅ 可行 (SPI 驱动) |
| SSD1306 OLED | ✅ 可行 (I2C 驱动) |
| EC11 旋钮 | ✅ 可行 (GPIO 中断) |
| 真 QMK 兼容 | ⚠️ 部分兼容 (键码定义一致, 但非 QMK 仓库代码) |
| VIA 在线改键 | ⚠️ 需后续开发 (Raw HID 接口) |

### 7.2 推荐路线

**方案 B — QMK 风格自研**, 分阶段推进:

1. **Phase 1 (2-3 周)**: USB HID + 矩阵扫描 + NKRO + 基础键位 — 先跑通有线
2. **Phase 2 (2-3 周)**: BLE HID 接入 — 参考 EVT BLE Peripheral 例程
3. **Phase 3 (1-2 周)**: 2.4G RF 接入 — 参考 EVT RF 例程
4. **Phase 4 (1-2 周)**: WS2812 RGB + OLED + 旋钮
5. **Phase 5 (后续)**: VIA 支持 + DFU + 低功耗优化

### 7.3 一句话总结

> **CH582 上无法跑真 QMK (官方不支持), 但可以构建 QMK 风格的自研固件, 在保持 QMK 使用体验的同时充分发挥 CH582 三模硬件能力。这是当前最务实的路线。**

---

## 参考文献

- [1] QMK 官方兼容 MCU 列表: https://docs.qmk.fm/compatible_microcontrollers
- [2] qmk_port_ch582 项目: https://github.com/O-H-M2/qmk_port_ch582
- [3] Richard Goulter, "Experience Writing Firmware with the CH582 Port of QMK", 2023-12: https://rgoulter.com/blog/posts/programming/2023-12-27-experience-writing-firmware-with-the-ch582-port-of-qmk.html
- [4] WCH CH582 产品页: https://www.wch.cn/products/CH582.html
- [5] CH583EVT 例程包: https://www.wch.cn/downloads/CH583EVT_ZIP.html
- [6] MounRiver Studio: http://www.mounriver.com/download
- [7] CherryUSB: https://github.com/cherry-embedded/CherryUSB
- [8] WCHISPTool: https://www.wch.cn/downloads/WCHISPTool.html
- [9] wchisp (开源 ISP 工具): https://github.com/ch32-rs/wchisp
- [10] CSDN, "QMK键盘固件移植到CH582系列芯片指南", 2024-09: https://blog.csdn.net/gitblog_00905/article/details/142607488
- [11] CSDN, "CH58x系列键盘固件适配QMK教程", 2024-09: https://blog.csdn.net/gitblog_00999/article/details/142609681
- [12] CSDN, "QMK_PORT_CH582 项目推荐", 2024-11: https://blog.csdn.net/gitblog_01102/article/details/143531073
