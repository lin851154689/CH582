/**
 * @file ws2812.h
 * @brief WS2812 RGB LED 驱动 - WS2812 RGB LED Driver
 *
 * SPI 驱动方式, PB14 = SPI MOSI (WS2812 DIN)
 * SPI-based driving, PB14 = SPI MOSI (WS2812 DIN)
 *
 * 41 颗 LED: 36 颗按键灯 + 5 颗氛围灯
 * 41 LEDs total: 36 per-key + 5 underglow
 */

#ifndef __WS2812_H__
#define __WS2812_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== LED 数量配置 / LED Count Configuration ========== */
#define WS2812_TOTAL_LEDS         41    /* 总 LED 数 */
#define WS2812_KEY_LEDS           36    /* 按键灯数 */
#define WS2812_UNDERGLOW_LEDS     5     /* 氛围灯数 */
#define WS2812_UNDERGLOW_START    36    /* 氛围灯起始索引 */

/* ========== WS2812 时序参数 (ns) / Timing Parameters ========== */
#define WS2812_T0H                350   /* 0-code high time */
#define WS2812_T0L                800   /* 0-code low time */
#define WS2812_T1H                700   /* 1-code high time */
#define WS2812_T1L                600   /* 1-code low time */
#define WS2812_RESET_US           280   /* Reset pulse (>=280us) */

/* ========== SPI 配置 / SPI Configuration ========== */
/*
 * SPI 时钟 = 系统时钟 / 分频 = 60MHz / 8 = 7.5MHz
 * 每个 WS2812 bit 用 SPI 发送若干 bit 来模拟时序
 * SPI clock = sysclk / div = 60MHz / 8 = 7.5MHz
 * Each WS2812 bit is simulated by multiple SPI bits
 */
#define WS2812_SPI_PRESCALER      8
#define WS2812_BITS_PER_LED_BIT   4     /* 每个 WS2812 bit 用 4 SPI bits 模拟 */

/* ========== 亮度范围 / Brightness Range ========== */
#define WS2812_BRIGHTNESS_MIN     0
#define WS2812_BRIGHTNESS_MAX     255
#define WS2812_BRIGHTNESS_DEFAULT 128

/* ========== RGB 颜色结构体 / RGB Color Structure ========== */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ws2812_color_t;

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化 WS2812 驱动 / Initialize WS2812 driver
 * 配置 SPI 外设 (PB14), 分配 LED 缓冲区
 * Configure SPI peripheral (PB14), allocate LED buffer
 */
void ws2812_init(void);

/**
 * @brief 设置单颗 LED 颜色 / Set single LED color
 * @param index LED 索引 (0-40)
 * @param r     红色 (0-255)
 * @param g     绿色 (0-255)
 * @param b     蓝色 (0-255)
 */
void ws2812_set_color(uint8_t index, uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief 设置单颗 LED 颜色 (结构体) / Set single LED color (struct)
 * @param index LED 索引 (0-40)
 * @param color RGB 颜色
 */
void ws2812_set_color_rgb(uint8_t index, ws2812_color_t color);

/**
 * @brief 批量设置所有 LED 颜色 / Set all LEDs to same color
 * @param r, g, b 颜色值
 */
void ws2812_set_all(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief 刷新 LED 显示 (发送数据到 WS2812 链) / Refresh LED display
 * 通过 SPI 发送 GRB 数据, 并产生 reset 脉冲
 * Send GRB data via SPI and generate reset pulse
 */
void ws2812_show(void);

/**
 * @brief 清除所有 LED (全灭) / Clear all LEDs (off)
 */
void ws2812_clear(void);

/**
 * @brief 设置全局亮度 / Set global brightness
 * @param brightness 亮度 (0-255)
 */
void ws2812_set_brightness(uint8_t brightness);

/**
 * @brief 获取当前全局亮度 / Get current global brightness
 * @return 亮度值 (0-255)
 */
uint8_t ws2812_get_brightness(void);

/**
 * @brief HSV 转 RGB / Convert HSV to RGB
 * @param h 色相 (0-255, 映射到 0-360°)
 * @param s 饱和度 (0-255)
 * @param v 明度 (0-255)
 * @return RGB 颜色结构体
 */
ws2812_color_t ws2812_hsv_to_rgb(uint8_t h, uint8_t s, uint8_t v);

/**
 * @brief 获取 LED 缓冲区指针 (供效果引擎使用) / Get LED buffer pointer
 * @return 指向 LED 颜色数组的指针
 */
ws2812_color_t *ws2812_get_buffer(void);

#endif /* __WS2812_H__ */
