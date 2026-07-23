/**
 * @file ws2812.c
 * @brief WS2812 RGB LED 驱动实现 - WS2812 RGB LED Driver Implementation
 *
 * SPI 驱动方式, PB14 = SPI MOSI (WS2812 DIN)
 * SPI-based driving, PB14 = SPI MOSI (WS2812 DIN)
 *
 * 原理: 每个 WS2812 bit 用多个 SPI bit 模拟
 * Principle: Each WS2812 bit is simulated by multiple SPI bits
 *
 * WS2812 时序 (800kHz):
 *   0-code: 高 0.35us, 低 0.8us (周期 1.25us)
 *   1-code: 高 0.7us,  低 0.6us (周期 1.25us)
 *   Reset:  低电平 >= 280us
 *
 * SPI 模拟方案 (SPI CLK = 7.5MHz, 1 bit = 133ns):
 *   0-code: 发送 0b0111 (高 1bit + 低 3bit) -> 高 133ns, 低 400ns ≈ 不对
 *   改进: 每 WS2812 bit 用 4 SPI bits:
 *     0-code: 0b1000 (高 133ns, 低 400ns)  -- 接近 T0H=350ns
 *     1-code: 0b1110 (高 400ns, 低 133ns)  -- 接近 T1H=700ns
 *
 * 41 LEDs * 24 bits * 4 SPI bits = 3936 SPI bits = 492 SPI bytes per frame
 * 传输时间: 492 * 8 / 7.5MHz ≈ 0.525ms
 * Reset: 需要额外 >= 280us 低电平
 */

#include "ws2812.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * CH582 SDK 头文件占位 / CH582 SDK header placeholders
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_spi.h"
  #include "CH58x_gpio.h"
#endif

/* ==========================================================================
 * SPI DMA 缓冲区 / SPI DMA Buffer
 *
 * 每个 LED 24 bits (8R + 8G + 8B), 每 bit 用 4 SPI bits = 12 SPI bytes/LED
 * Each LED: 24 bits, each bit = 4 SPI bits = 12 SPI bytes/LED
 * Total: 41 LEDs * 12 bytes = 492 bytes
 * + reset 缓冲 (约 42 bytes 的 0x00 用于产生 >=280us 低电平)
 * ========================================================================== */
#define SPI_BYTES_PER_LED    12    /* 每颗 LED 的 SPI 字节数 */
#define SPI_RESET_BYTES      42    /* reset 脉冲: 42*8/7.5MHz = 44.8us * 8 = ~358us */
#define SPI_BUFFER_SIZE      (WS2812_TOTAL_LEDS * SPI_BYTES_PER_LED + SPI_RESET_BYTES)

static uint8_t spi_buffer[SPI_BUFFER_SIZE];

/* LED 颜色缓冲区 / LED color buffer */
static ws2812_color_t led_buffer[WS2812_TOTAL_LEDS];

/* 全局亮度 / Global brightness */
static uint8_t g_brightness = WS2812_BRIGHTNESS_DEFAULT;

/* ==========================================================================
 * SPI 编码查找表 / SPI Encoding Lookup Table
 *
 * 每个 WS2812 bit -> 4 SPI bits
 * 0-bit: 0b1000 (0x8)
 * 1-bit: 0b1110 (0xE)
 *
 * 预计算: 一个字节 (8 bits) -> 4 个 SPI 字节
 * Precomputed: one byte (8 bits) -> 4 SPI bytes
 * ========================================================================== */
static const uint8_t bit_encode[2] = {
    0x88,  /* 0-bit: 1000 1000 (两个 0-bit 编码为一字节) */
    0xEE,  /* 1-bit: 1110 1110 (两个 1-bit 编码为一字节) */
};

/**
 * @brief 将一个字节 (8 WS2812 bits) 编码为 4 SPI 字节
 * Encode one byte (8 WS2812 bits) into 4 SPI bytes
 *
 * @param value    源字节值 / Source byte value
 * @param spi_out  输出 4 个 SPI 字节 / Output 4 SPI bytes
 */
static void encode_byte(uint8_t value, uint8_t *spi_out)
{
    /*
     * 将 8 bits 分成 4 组, 每组 2 bits, 编码为 1 个 SPI 字节
     * Split 8 bits into 4 groups of 2 bits, encode each to 1 SPI byte
     *
     * bit7,bit6 -> spi_out[0]
     * bit5,bit4 -> spi_out[1]
     * bit3,bit2 -> spi_out[2]
     * bit1,bit0 -> spi_out[3]
     */
    for (int i = 0; i < 4; i++) {
        uint8_t hi_bit = (value >> (7 - i * 2)) & 0x01;
        uint8_t lo_bit = (value >> (6 - i * 2)) & 0x01;
        spi_out[i] = (hi_bit ? 0xE0 : 0x80) | (lo_bit ? 0x0E : 0x08);
    }
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void ws2812_init(void)
{
    /* 清空 LED 缓冲区 / Clear LED buffer */
    memset(led_buffer, 0, sizeof(led_buffer));
    memset(spi_buffer, 0, sizeof(spi_buffer));

#ifdef CH582_SDK
    /*
     * SPI0 初始化 (PB14 = MOSI) / SPI0 initialization (PB14 = MOSI)
     *
     * 1. 配置 PB14 为 SPI MOSI / Configure PB14 as SPI MOSI
     *    GPIOB_ModeCfg(GPIO_Pin_14, GPIO_ModeOut_20mA);
     *
     * 2. SPI0 参数配置 / SPI0 parameter configuration
     *    SPI0_MasterDefInit();
     *    SPI0_CLKCfg(8);  // 分频 = 8, SPI CLK = 60MHz/8 = 7.5MHz
     *    SPI0_DataMode(SPI0_Data_Mode0);  // Mode 0: CPOL=0, CPHA=0
     *
     * 3. 可选: 配置 DMA 用于批量传输 / Optional: configure DMA for bulk transfer
     *    SPI0_DMADefInit(spi_buffer, SPI_BUFFER_SIZE);
     */

    /* TODO: 实现 SPI 初始化 / Implement SPI initialization */
#endif

    g_brightness = WS2812_BRIGHTNESS_DEFAULT;
}

void ws2812_set_color(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= WS2812_TOTAL_LEDS) return;
    led_buffer[index].r = r;
    led_buffer[index].g = g;
    led_buffer[index].b = b;
}

void ws2812_set_color_rgb(uint8_t index, ws2812_color_t color)
{
    if (index >= WS2812_TOTAL_LEDS) return;
    led_buffer[index] = color;
}

void ws2812_set_all(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        led_buffer[i].r = r;
        led_buffer[i].g = g;
        led_buffer[i].b = b;
    }
}

void ws2812_show(void)
{
    uint16_t buf_idx = 0;

    /*
     * WS2812 数据格式: GRB (先绿, 再红, 再蓝), MSB first
     * WS2812 data format: GRB (Green first, Red, Blue), MSB first
     *
     * 每颗 LED: G[7:0] R[7:0] B[7:0] = 24 bits = 12 SPI bytes
     * Each LED: G[7:0] R[7:0] B[7:0] = 24 bits = 12 SPI bytes
     */
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        /* 应用全局亮度 / Apply global brightness */
        uint8_t r = (uint16_t)led_buffer[i].r * g_brightness / 255;
        uint8_t g = (uint16_t)led_buffer[i].g * g_brightness / 255;
        uint8_t b = (uint16_t)led_buffer[i].b * g_brightness / 255;

        /* 编码 GRB 顺序 / Encode in GRB order */
        encode_byte(g, &spi_buffer[buf_idx]); buf_idx += 4;  /* Green */
        encode_byte(r, &spi_buffer[buf_idx]); buf_idx += 4;  /* Red */
        encode_byte(b, &spi_buffer[buf_idx]); buf_idx += 4;  /* Blue */
    }

    /* Reset 脉冲: 填充 0x00 产生低电平 / Reset pulse: fill 0x00 for low level */
    memset(&spi_buffer[buf_idx], 0x00, SPI_RESET_BYTES);

#ifdef CH582_SDK
    /*
     * 通过 SPI 发送数据 / Transmit data via SPI
     *
     * 方式 1: DMA 传输 (推荐) / Method 1: DMA transfer (recommended)
     *   SPI0_DMATransmit(spi_buffer, SPI_BUFFER_SIZE);
     *   // 等待 DMA 完成 / Wait for DMA complete
     *
     * 方式 2: 逐字节发送 / Method 2: Byte-by-byte
     *   for (uint16_t i = 0; i < SPI_BUFFER_SIZE; i++) {
     *       SPI0_MasterSendByte(spi_buffer[i]);
     *   }
     *
     * DMA 方式更优, 不会占用 CPU 时间
     * DMA is better as it doesn't occupy CPU time
     */

    /* TODO: 实现 SPI 传输 / Implement SPI transmission */
#endif
}

void ws2812_clear(void)
{
    memset(led_buffer, 0, sizeof(led_buffer));
}

void ws2812_set_brightness(uint8_t brightness)
{
    g_brightness = brightness;
}

uint8_t ws2812_get_brightness(void)
{
    return g_brightness;
}

ws2812_color_t ws2812_hsv_to_rgb(uint8_t h, uint8_t s, uint8_t v)
{
    ws2812_color_t rgb;

    if (s == 0) {
        rgb.r = rgb.g = rgb.b = v;
        return rgb;
    }

    /*
     * HSV -> RGB 转换
     * H: 0-255 映射到 0-360° (每 unit = 1.41°)
     * S: 0-255 映射到 0-100%
     * V: 0-255 映射到 0-100%
     *
     * 使用整数运算避免浮点 / Use integer math to avoid floating point
     */
    uint8_t region = h / 43;         /* 0-5: 6 个色相区间 */
    uint8_t remainder = (h - (region * 43)) * 6; /* 区间内偏移 */

    uint8_t p = (uint16_t)v * (255 - s) >> 8;
    uint8_t q = (uint16_t)v * (255 - ((uint16_t)s * remainder >> 8)) >> 8;
    uint8_t t = (uint16_t)v * (255 - ((uint16_t)s * (255 - remainder) >> 8)) >> 8;

    switch (region) {
    case 0:  rgb.r = v; rgb.g = t; rgb.b = p; break;
    case 1:  rgb.r = q; rgb.g = v; rgb.b = p; break;
    case 2:  rgb.r = p; rgb.g = v; rgb.b = t; break;
    case 3:  rgb.r = p; rgb.g = q; rgb.b = v; break;
    case 4:  rgb.r = t; rgb.g = p; rgb.b = v; break;
    default: rgb.r = v; rgb.g = p; rgb.b = q; break;
    }

    return rgb;
}

ws2812_color_t *ws2812_get_buffer(void)
{
    return led_buffer;
}
