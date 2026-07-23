# CH582 USB HID Keyboard Firmware

基于 CH582F (RISC-V) 的 USB HID 键盘固件，QMK 风格模块化架构。

## 特性

- **USB HID 标准键盘**: Boot Protocol 支持，BIOS/UEFI 兼容，6KRO
- **Consumer 多媒体控制**: 静音 / 音量 / 播放 / 切歌，独立 Report ID
- **6x7 矩阵扫描**: 42 键位（39 有效键 + 3 空位），逐行拉低 + 5ms 软件防抖
- **多层支持**: Base / Fn / Media / System 四层，支持 MO / TO / TG 层切换
- **模块化架构**: 预留 BLE / 2.4G / RGB / OLED / 旋钮 / 电池接口

## 硬件规格

| 项目 | 规格 |
|------|------|
| MCU | WCH CH582F (RISC-V rv32imac, 60MHz) |
| Flash | 448 KB |
| SRAM | 32 KB |
| USB | 内置全速 PHY (PA11=D+, PA12=D-) |
| 矩阵 | 6行(PB19/20/21/5/6/18) × 7列(PB23/0/1/2/3/4 + PA6) |

## 工程结构

```
CH582_keyboard/
├── .github/workflows/
│   └── build.yml              # GitHub Actions CI 自动编译
├── app/
│   └── main.c                 # 主程序入口, 系统初始化, 主循环
├── config/
│   └── keymap.h               # 键码定义 + 键位映射表 (4层 6x7)
├── core/
│   ├── matrix.h / .c          # 矩阵扫描 (行列驱动 + 防抖)
│   ├── keymap.h / .c          # 键码查询 + 层切换 (MO/TO/TG)
│   ├── hid.h / .c             # HID 报告构建 (Keyboard + Consumer)
│   └── report.h / .c          # 报告分发 (USB/BLE/2.4G 路由)
├── driver/
│   ├── ch58x_reg.h            # CH582 寄存器定义 (GPIO/USB/Timer/PFIC)
│   └── board_config.h         # 板级 I/O 引脚配置
├── protocol/
│   ├── usb.h / .c             # USB 设备协议栈 (枚举 + HID 传输)
│   ├── ble.h / .c             # BLE 蓝牙 (占位)
│   └── rf2g4.h / .c           # 2.4G 无线 (占位)
├── led/
│   ├── ws2812.h / .c          # WS2812 RGB 驱动 (占位)
│   └── rgb_effects.h / .c     # RGB 灯效 (占位)
├── startup/
│   ├── startup_ch582.s        # RISC-V 启动代码 (向量表 + 栈初始化)
│   └── ch582f.ld              # 链接脚本 (Flash/SRAM 分区)
├── docs/
│   └── pinout_v2.md           # 中文引脚配置文档
├── Makefile                    # 构建系统
└── README.md                   # 本文件
```

## 键位布局 (Base Layer)

```
Row 0:  Q      W      E      R      T      Y      [静音]
Row 1:  A      S      D      F      G      H      Enter
Row 2:  Z      X      C      V      B      N      Backspace
Row 3:  LShift LCtrl  LGui   LAlt   Space  RAlt   RShift
Row 4:  Esc    Tab    Caps   FN     Del    RCtrl  [空]
Row 5:  I      O      P      J      K      [空]   [空]
```

- **R0C0** = Q（验证：按下后电脑收到 'q'）
- **R0C6** = Mute（验证：按下后触发系统静音，Consumer Report）
- **FN 层**: 按住 R4C3 进入，提供 F1-F12 / 导航键 / 数字键
- **Media 层**: 多媒体控制（播放/静音/切歌/音量）
- **System 层**: RGB 控制 + 输出模式切换（预留）

## 编译

### 方式 A: GitHub Actions 自动编译 (最简单)

**无需本地安装任何工具链**, push 代码后自动在云端编译:

1. 将本工程 push 到 GitHub 仓库
2. Actions 自动触发构建 (`.github/workflows/build.yml`)
3. 构建完成后, 在 Actions 页面下载 `ch582-keyboard-firmware` 产物 (含 .bin / .hex / .elf)
4. 打 tag (如 `v1.0.0`) 时自动创建 Release 并附带固件文件

手动触发: 在 GitHub Actions 页面点击 "Run workflow"。

```bash
# 本地验证 (确保能在 CI 通过)
# 安装 xPack RISC-V GCC:
wget https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/download/v14.2.0-3/xpack-riscv-none-elf-gcc-14.2.0-3-linux-x64.tar.gz
tar xf xpack-riscv-none-elf-gcc-14.2.0-3-linux-x64.tar.gz
export PATH=$(pwd)/xpack-riscv-none-elf-gcc-14.2.0-3/bin:$PATH

# 编译
make info all
```

### 方式 B: MounRiver Studio (推荐本地开发)

1. 下载 [MounRiver Studio](http://www.mounriver.com/download)（自带 RISC-V GCC 工具链）
2. File → Import → General → Existing Projects → 选择本工程目录
3. 选择芯片型号 CH582F
4. Project → Build Project
5. 产物在 `build/` 目录

### 方式 B: 命令行 (Linux / WSL)

#### 1. 安装工具链

```bash
# 方式 1: MounRiver 工具链 (推荐, 与官方一致)
wget http://file.mounriver.com/tools/MRS_Toolchain_Linux_X64_V170.tar.xz
mkdir -p ~/local/opt
tar xf MRS_Toolchain_Linux_X64_V170.tar.xz -C ~/local/opt/
export PATH=$HOME/local/opt/MRS_Toolchain_Linux_x64_V170/RISC-V\ Embedded\ GCC/bin/:$PATH

# 方式 2: xPack RISC-V GCC (开源社区版)
# 从 https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases 下载
# 解压后添加到 PATH

# 验证工具链
riscv-none-embed-gcc --version
```

#### 2. 编译

```bash
cd CH582_keyboard

# 使用 MounRiver 工具链 (自动检测, 会定义 WCH_TOOLCHAIN)
make

# 使用标准 RISC-V 工具链
make TOOLCHAIN_PREFIX=riscv64-unknown-elf

# 清理
make clean

# 查看编译信息
make info
```

#### 3. 编译产物

| 文件 | 用途 |
|------|------|
| `build/ch582_keyboard.elf` | ELF 可执行文件 (调试用) |
| `build/ch582_keyboard.bin` | 裸二进制 (ISP 烧录用) |
| `build/ch582_keyboard.hex` | Intel HEX (OpenOCD 烧录用) |

## 烧录

### ISP 烧录 (推荐，无需调试器)

1. **接线**: USB 线连接 CH582 的 USB 口 (PA11=D+, PA12=D-) 到电脑
2. **进入 ISP 模式**: 按住 BOOT 键 → 插入 USB → 松开 BOOT 键
3. **使用 WCHISPTool 烧录**:
   - 下载 [WCHISPTool](https://www.wch.cn/downloads/WCHISPTool.html)（Windows GUI）
   - 打开工具 → 自动识别芯片型号 CH582
   - 加载 `build/ch582_keyboard.bin`
   - 点击"下载"
4. **命令行烧录** (wchisp，开源 Rust 工具):
   ```bash
   # 安装
   cargo install wchisp
   # 或下载: https://github.com/ch32-rs/wchisp/releases
   
   # 烧录
   wchisp flash build/ch582_keyboard.bin
   ```

### WCH-Link 调试烧录

1. 连接 WCH-Link 到 CH582 的 SWD 调试口 (SWDIO/SWCLK/GND/3V3)
2. 执行:
   ```bash
   make flash
   ```

## 验证步骤

烧录完成后:

1. **设备枚举**: USB 接入电脑，设备管理器应显示 HID Keyboard Device
   - VID: `0x4348` (WCH), PID: `0x5801`
2. **键盘输入**: 打开记事本，按下 R0C0 键 → 输入 'q'
3. **多媒体**: 按下 R0C6 键 → 系统静音
4. **BIOS 兼容**: 重启进入 BIOS → 键盘可正常操作 (Boot Protocol)
5. **层切换**: 按住 FN 键 (R4C3) → F1-F12 和导航键生效

## USB HID 描述符

| 报告 | Report ID | 端点 | 大小 | 说明 |
|------|-----------|------|------|------|
| Keyboard | 0x01 | EP1 IN | 9 字节 | Report ID(1) + modifier(1) + reserved(1) + 6 keycodes |
| Consumer | 0x02 | EP2 IN | 3 字节 | Report ID(1) + 2 字节 usage |

Boot Protocol 模式下使用标准 8 字节键盘报告（无 Report ID），确保 BIOS 兼容。

## 扩展接口 (预留)

以下模块已预留接口和占位定义，后续逐步实现:

| 模块 | 引脚 | 状态 |
|------|------|------|
| BLE 蓝牙 | PA2 检测 | 占位，待集成 WCH BLE 协议栈 |
| 2.4G 无线 | — | 占位，主循环 hook |
| WS2812 RGB | PB14 (SPI) | 36 颗按键灯，占位 |
| OLED 显示屏 | PB12/13 (I2C) | SSD1306 128x32，占位 |
| 旋钮编码器 | PB10/11, PB15/18 | 2 个 EC11，占位 |
| 电池检测 | PA15 (ADC) | 3M+3M 分压，占位 |

## 技术参考

- [CH582 数据手册](https://www.wch.cn/products/CH582.html)
- [CH583EVT 例程](https://www.wch.cn/downloads/CH583EVT_ZIP.html) — USB HID 例程在 `EVT/EXAM/USB/USB_HID/`
- [MounRiver Studio](http://www.mounriver.com/) — 官方 IDE
- [qmk_port_ch582](https://github.com/O-H-M2/qmk_port_ch582) — 社区 QMK 移植参考
