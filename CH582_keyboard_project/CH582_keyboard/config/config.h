/*
 * config.h - QMK-style 全局配置头文件
 * CH582F 三模键盘固件
 *
 * 本文件定义键盘的全局参数：矩阵尺寸、去抖、USB 描述符、RGB、外设引脚等。
 * 遵循 QMK 的 config.h 约定，可被上层 keymap / rules 覆盖。
 */

#pragma once

/* ───────────── 基本信息 ───────────── */
#define PRODUCT         "CH582 Keyboard"
#define MANUFACTURER    "Custom"
#define DESCRIPTION     "39-key triple-mode keyboard with CH582F"

/* USB 描述符 */
#define VENDOR_ID       0xFEED
#define PRODUCT_ID      0x6060
#define DEVICE_VER      0x0001

/* ───────────── 矩阵配置 ───────────── */
#define MATRIX_ROWS     6
#define MATRIX_COLS     7
#define MATRIX_SIZE     (MATRIX_ROWS * MATRIX_COLS)   /* 42 键位, 实际使用 39 键 */

/* 去抖时间 (ms) */
#define DEBOUNCE        5

/* ───────────── 层数 ───────────── */
#define LAYER_COUNT     4

/* ───────────── NKRO ───────────── */
#define NKRO_ENABLE
#ifdef NKRO_ENABLE
  #define KEYBOARD_REPORT_SIZE  32   /* 支持 256 键同时按下 */
#endif

/* ───────────── RGB / WS2812 ───────────── */
#define RGBLIGHT_ENABLE

#define RGB_LED_COUNT       41      /* 36 颗按键灯 + 5 颗氛围灯 */
#define RGB_PERKEY_COUNT    36
#define RGB_UNDERGLOW_COUNT 5

/* WS2812 数据引脚 (SPI MOSI) */
#define WS2812_DI_PIN       GPIO_Pin_14     /* PB14 */
#define WS2812_PORT         GPIOB

/* RGB 效果参数 */
#define RGBLIGHT_HUE_STEP       8
#define RGBLIGHT_SAT_STEP       17
#define RGBLIGHT_VAL_STEP       17
#define RGBLIGHT_LIMIT_VAL      200     /* 最大亮度 (0-255) */
#define RGBLIGHT_ANIMATIONS     /* 启用内置动画 */

/* ───────────── OLED / SSD1306 ───────────── */
#define OLED_ENABLE

/* I2C 引脚 */
#define I2C_SCL_PIN       GPIO_Pin_12     /* PB12 */
#define I2C_SDA_PIN       GPIO_Pin_13     /* PB13 */
#define I2C_PORT          GPIOB

/* SSD1306 参数 */
#define OLED_DISPLAY_WIDTH    128
#define OLED_DISPLAY_HEIGHT   32
#define OLED_I2C_ADDRESS      0x78        /* 7-bit: 0x3C << 1 */

/* ───────────── 旋钮 / EC11 编码器 ───────────── */
#define ENCODER_ENABLE

#define ENCODER_COUNT     2
/* 编码器 0: 左侧 (音量) */
#define ENCODER0_A_PIN    GPIO_Pin_10     /* PB10 */
#define ENCODER0_B_PIN    GPIO_Pin_11     /* PB11 */
/* 编码器 1: 右侧 (切歌) */
#define ENCODER1_A_PIN    GPIO_Pin_15     /* PB15 */
#define ENCODER1_B_PIN    GPIO_Pin_18     /* PB18 */
#define ENCODER_PORT      GPIOB

/* 编码器分辨率 (每圈脉冲数) */
#define ENCODER_RESOLUTION  4

/* ───────────── 电池 / 电源管理 ───────────── */
#define BATTERY_ENABLE

/* ADC 引脚: PA15, 3M+3M 分压 */
#define BATT_ADC_PIN      GPIO_Pin_15     /* PA15 */
#define BATT_ADC_PORT     GPIOA
#define BATT_ADC_CHANNEL  ADC_Channel_15

/* 分压比: R_top=3M, R_bot=3M → V_batt = V_adc * 2 */
#define BATT_DIVIDER_RATIO  2.0f

/* 充电检测: PB7 (低有效, 连接 TP4056 CHRG 脚) */
#define CHARGE_DETECT_PIN     GPIO_Pin_7  /* PB7 */
#define CHARGE_DETECT_PORT    GPIOB
#define CHARGE_ACTIVE_LOW     1

/* 外部供电检测: PA3 */
#define EXT_POWER_PIN         GPIO_Pin_3  /* PA3 */
#define EXT_POWER_PORT        GPIOA

/* 电池电压阈值 (mV) */
#define BATT_VOLTAGE_FULL     4200
#define BATT_VOLTAGE_LOW      3400
#define BATT_VOLTAGE_CRITICAL 3200

/* ───────────── 蓝牙 / 模式切换 ───────────── */
#define BLE_ENABLE
#define RF2G4_ENABLE

/* 蓝牙模式切换引脚: PA2 (低电平=蓝牙模式) */
#define BLE_MODE_PIN        GPIO_Pin_2    /* PA2 */
#define BLE_MODE_PORT       GPIOA

/* USB 引脚: PA11 (DM), PA12 (DP) */
#define USB_DM_PIN          GPIO_Pin_11   /* PA11 */
#define USB_DP_PIN          GPIO_Pin_12   /* PA12 */
#define USB_PORT            GPIOA

/* ───────────── 输出模式 ───────────── */
typedef enum {
    OUTPUT_MODE_USB = 0,
    OUTPUT_MODE_BLE,
    OUTPUT_MODE_RF2G4,
    OUTPUT_MODE_COUNT
} output_mode_t;

/* 默认输出模式 */
#define DEFAULT_OUTPUT_MODE   OUTPUT_MODE_USB

/* ───────────── 系统 Tick ───────────── */
#define SYSTEM_TICK_HZ      1000    /* 1ms 基准 */
#define SCAN_RATE_HZ        1000    /* 矩阵扫描频率 */

/* ───────────── 调试 ───────────── */
/* #define DEBUG_ENABLE */
#ifdef DEBUG_ENABLE
  #define DEBUG_LED_PIN     GPIO_Pin_0
  #define DEBUG_LED_PORT    GPIOA
#endif
