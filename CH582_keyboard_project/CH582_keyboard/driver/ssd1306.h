/**
 * @file ssd1306.h
 * @brief SSD1306 OLED 显示驱动 - SSD1306 OLED Display Driver
 *
 * I2C 接口, PB12=SCL, PB13=SDA, 128x32 像素
 * I2C interface, PB12=SCL, PB13=SDA, 128x32 pixels
 */

#ifndef __SSD1306_H__
#define __SSD1306_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== OLED 配置 / OLED Configuration ========== */
#define OLED_WIDTH              128
#define OLED_HEIGHT             32
#define OLED_I2C_ADDR           0x3C    /* 7-bit I2C address */
#define OLED_I2C_SPEED          400000  /* 400kHz (Fast mode) */
#define OLED_BUFFER_SIZE        (OLED_WIDTH * OLED_HEIGHT / 8)  /* 512 bytes */

/* ========== 显示页面 / Display Pages (每个 page = 8 像素高) ========== */
#define OLED_PAGE_COUNT         (OLED_HEIGHT / 8)  /* 4 pages for 128x32 */

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化 OLED / Initialize OLED display
 * 配置 I2C, 发送初始化命令序列, 清屏
 * Configure I2C, send init command sequence, clear screen
 */
void oled_init(void);

/**
 * @brief 清屏 / Clear display buffer and screen
 */
void oled_clear(void);

/**
 * @brief 将缓冲区刷新到屏幕 / Flush buffer to screen
 */
void oled_update(void);

/**
 * @brief 写入字符串 (5x7 字体) / Write string (5x7 font)
 * @param x   起始列 (像素, 0-127)
 * @param y   起始行 (page, 0-3)
 * @param str 字符串 (ASCII)
 */
void oled_write_string(uint8_t x, uint8_t y, const char *str);

/**
 * @brief 写入单个字符 / Write single character
 * @param x  起始列 (像素)
 * @param y  起始行 (page)
 * @param ch 字符 (ASCII)
 */
void oled_write_char(uint8_t x, uint8_t y, char ch);

/**
 * @brief 显示时间 (HH:MM 格式) / Show time (HH:MM format)
 * @param hour   时 (0-23)
 * @param minute 分 (0-59)
 */
void oled_show_time(uint8_t hour, uint8_t minute);

/**
 * @brief 显示当前层号 / Show current layer number
 * @param layer 层号 (0-15)
 */
void oled_show_layer(uint8_t layer);

/**
 * @brief 显示电池百分比 / Show battery percentage
 * @param percentage 百分比 (0-100)
 * @param charging   是否充电中
 */
void oled_show_battery(uint8_t percentage, bool charging);

/**
 * @brief 显示连接模式 / Show connection mode
 * @param mode "USB" / "BLE" / "2.4G"
 */
void oled_show_mode(const char *mode);

/**
 * @brief 设置屏幕亮度 / Set display brightness
 * @param brightness 亮度 (0-255)
 */
void oled_set_brightness(uint8_t brightness);

/**
 * @brief 关闭 OLED (进入低功耗) / Turn off OLED (low power)
 */
void oled_off(void);

/**
 * @brief 开启 OLED / Turn on OLED
 */
void oled_on(void);

/**
 * @brief 设置屏幕翻转 (180°) / Set screen rotation (180°)
 * @param flip true = 翻转 / Flipped
 */
void oled_set_flip(bool flip);

#endif /* __SSD1306_H__ */
