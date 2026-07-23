/**
 * @file ssd1306.c
 * @brief SSD1306 OLED 显示驱动实现 - SSD1306 OLED Display Driver Implementation
 *
 * I2C 接口, 128x32, 5x7 字体
 * I2C interface, 128x32, 5x7 font
 */

#include "ssd1306.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * CH582 SDK 头文件占位 / CH582 SDK header placeholders
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_i2c.h"
  #include "CH58x_gpio.h"
#endif

/* ==========================================================================
 * 显示缓冲区 / Display Buffer (128x32 = 512 bytes)
 * 每字节控制一个 8 像素的垂直列
 * Each byte controls a vertical column of 8 pixels
 * ========================================================================== */
static uint8_t oled_buffer[OLED_BUFFER_SIZE];

static bool g_oled_on = false;

/* ==========================================================================
 * 5x7 ASCII 字体 / 5x7 ASCII Font
 * 字符宽度 5 pixels + 1 pixel 间距 = 6 pixels per char
 * 一行最多显示 128/6 = 21 个字符
 * Character width: 5px + 1px gap = 6px per char
 * Max chars per line: 128/6 = 21
 * ========================================================================== */
static const uint8_t font_5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},  /* Space (0x20) */
    {0x00, 0x00, 0x5F, 0x00, 0x00},  /* ! */
    {0x00, 0x07, 0x00, 0x07, 0x00},  /* " */
    {0x14, 0x7F, 0x14, 0x7F, 0x14},  /* # */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12},  /* $ */
    {0x23, 0x13, 0x08, 0x64, 0x62},  /* % */
    {0x36, 0x49, 0x55, 0x22, 0x50},  /* & */
    {0x00, 0x05, 0x03, 0x00, 0x00},  /* ' */
    {0x00, 0x1C, 0x22, 0x41, 0x00},  /* ( */
    {0x00, 0x41, 0x22, 0x1C, 0x00},  /* ) */
    {0x08, 0x2A, 0x1C, 0x2A, 0x08},  /* * */
    {0x08, 0x08, 0x3E, 0x08, 0x08},  /* + */
    {0x00, 0x50, 0x30, 0x00, 0x00},  /* , */
    {0x08, 0x08, 0x08, 0x08, 0x08},  /* - */
    {0x00, 0x60, 0x60, 0x00, 0x00},  /* . */
    {0x20, 0x10, 0x08, 0x04, 0x02},  /* / */
    {0x3E, 0x51, 0x49, 0x45, 0x3E},  /* 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00},  /* 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46},  /* 2 */
    {0x21, 0x41, 0x45, 0x4B, 0x31},  /* 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10},  /* 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39},  /* 5 */
    {0x3C, 0x4A, 0x49, 0x49, 0x30},  /* 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03},  /* 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36},  /* 8 */
    {0x06, 0x49, 0x49, 0x29, 0x1E},  /* 9 */
    {0x00, 0x36, 0x36, 0x00, 0x00},  /* : */
    {0x00, 0x56, 0x36, 0x00, 0x00},  /* ; */
    {0x00, 0x08, 0x14, 0x22, 0x41},  /* < */
    {0x14, 0x14, 0x14, 0x14, 0x14},  /* = */
    {0x41, 0x22, 0x14, 0x08, 0x00},  /* > */
    {0x02, 0x01, 0x51, 0x09, 0x06},  /* ? */
    {0x32, 0x49, 0x79, 0x41, 0x3E},  /* @ */
    {0x7E, 0x11, 0x11, 0x11, 0x7E},  /* A */
    {0x7F, 0x49, 0x49, 0x49, 0x36},  /* B */
    {0x3E, 0x41, 0x41, 0x41, 0x22},  /* C */
    {0x7F, 0x41, 0x41, 0x22, 0x1C},  /* D */
    {0x7F, 0x49, 0x49, 0x49, 0x41},  /* E */
    {0x7F, 0x09, 0x09, 0x01, 0x01},  /* F */
    {0x3E, 0x41, 0x41, 0x51, 0x32},  /* G */
    {0x7F, 0x08, 0x08, 0x08, 0x7F},  /* H */
    {0x00, 0x41, 0x7F, 0x41, 0x00},  /* I */
    {0x20, 0x40, 0x41, 0x3F, 0x01},  /* J */
    {0x7F, 0x08, 0x14, 0x22, 0x41},  /* K */
    {0x7F, 0x40, 0x40, 0x40, 0x40},  /* L */
    {0x7F, 0x02, 0x04, 0x02, 0x7F},  /* M */
    {0x7F, 0x04, 0x08, 0x10, 0x7F},  /* N */
    {0x3E, 0x41, 0x41, 0x41, 0x3E},  /* O */
    {0x7F, 0x09, 0x09, 0x09, 0x06},  /* P */
    {0x3E, 0x41, 0x51, 0x21, 0x5E},  /* Q */
    {0x7F, 0x09, 0x19, 0x29, 0x46},  /* R */
    {0x46, 0x49, 0x49, 0x49, 0x31},  /* S */
    {0x01, 0x01, 0x7F, 0x01, 0x01},  /* T */
    {0x3F, 0x40, 0x40, 0x40, 0x3F},  /* U */
    {0x1F, 0x20, 0x40, 0x20, 0x1F},  /* V */
    {0x7F, 0x20, 0x18, 0x20, 0x7F},  /* W */
    {0x63, 0x14, 0x08, 0x14, 0x63},  /* X */
    {0x03, 0x04, 0x78, 0x04, 0x03},  /* Y */
    {0x61, 0x51, 0x49, 0x45, 0x43},  /* Z */
};
#define FONT_CHAR_COUNT  (sizeof(font_5x7) / sizeof(font_5x7[0]))
#define FONT_START_CHAR  0x20  /* 空格 / Space */

/* ==========================================================================
 * I2C 辅助函数 / I2C Helper Functions
 * ========================================================================== */

/**
 * @brief I2C 发送命令 / Send I2C command
 * @param cmd SSD1306 命令字节
 */
static void oled_send_cmd(uint8_t cmd)
{
#ifdef CH582_SDK
    /*
     * I2C 命令格式: [START] [ADDR<<1|W] [0x00] [CMD] [STOP]
     * 0x00 = Co=0, D/C#=0 (command)
     */
    /* TODO: I2C_Start(); I2C_SendByte(OLED_I2C_ADDR << 1); I2C_SendByte(0x00); I2C_SendByte(cmd); I2C_Stop(); */
#endif
    (void)cmd;
}

/**
 * @brief I2C 发送数据 / Send I2C data
 * @param data 数据缓冲区
 * @param len  数据长度
 */
static void oled_send_data(const uint8_t *data, uint16_t len)
{
#ifdef CH582_SDK
    /*
     * I2C 数据格式: [START] [ADDR<<1|W] [0x40] [DATA...] [STOP]
     * 0x40 = Co=0, D/C#=1 (data)
     */
    /* TODO:
     * I2C_Start();
     * I2C_SendByte(OLED_I2C_ADDR << 1);
     * I2C_SendByte(0x40);
     * for (uint16_t i = 0; i < len; i++) { I2C_SendByte(data[i]); }
     * I2C_Stop();
     */
#endif
    (void)data;
    (void)len;
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void oled_init(void)
{
    memset(oled_buffer, 0, sizeof(oled_buffer));

#ifdef CH582_SDK
    /*
     * I2C 初始化 (PB12=SCL, PB13=SDA) / I2C initialization
     *
     * GPIOB_ModeCfg(GPIO_Pin_12 | GPIO_Pin_13, GPIO_ModeOut_OD_20mA);
     * I2C_Init(I2C_Mode_Fast, OLED_I2C_SPEED);
     */
#endif

    /* SSD1306 初始化命令序列 / SSD1306 init command sequence */
    oled_send_cmd(0xAE);  /* Display OFF / 关闭显示 */
    oled_send_cmd(0xD5);  /* Set display clock / 设置时钟分频 */
    oled_send_cmd(0x80);  /* 默认分频 / Default divider */
    oled_send_cmd(0xA8);  /* Set multiplex ratio / 设置 MUX */
    oled_send_cmd(0x1F);  /* 1/32 duty (for 128x32) */
    oled_send_cmd(0xD3);  /* Set display offset / 设置偏移 */
    oled_send_cmd(0x00);  /* 无偏移 / No offset */
    oled_send_cmd(0x40);  /* Set start line = 0 */
    oled_send_cmd(0x8D);  /* Charge pump / 电荷泵 */
    oled_send_cmd(0x14);  /* Enable charge pump / 启用电荷泵 */
    oled_send_cmd(0x20);  /* Memory addressing mode / 寻址模式 */
    oled_send_cmd(0x00);  /* Horizontal addressing / 水平寻址 */
    oled_send_cmd(0xA1);  /* Segment remap (col 127 = SEG0) */
    oled_send_cmd(0xC8);  /* COM scan direction (remapped) */
    oled_send_cmd(0xDA);  /* COM pins config / COM 引脚配置 */
    oled_send_cmd(0x02);  /* Sequential COM / 顺序 COM */
    oled_send_cmd(0x81);  /* Contrast control / 对比度 */
    oled_send_cmd(0x7F);  /* 中等对比度 / Medium contrast */
    oled_send_cmd(0xD9);  /* Pre-charge period / 预充电 */
    oled_send_cmd(0xF1);
    oled_send_cmd(0xDB);  /* VCOMH deselect level / VCOMH 电平 */
    oled_send_cmd(0x40);
    oled_send_cmd(0xA4);  /* Entire display ON (follow RAM) */
    oled_send_cmd(0xA6);  /* Normal display (not inverted) / 正常显示 */
    oled_send_cmd(0xAF);  /* Display ON / 开启显示 */

    oled_clear();
    oled_update();
    g_oled_on = true;
}

void oled_clear(void)
{
    memset(oled_buffer, 0, sizeof(oled_buffer));
}

void oled_update(void)
{
    /* 设置写入范围: 整个屏幕 / Set write range: full screen */
    oled_send_cmd(0x21);  /* Column address / 列地址 */
    oled_send_cmd(0x00);  /* Start = 0 */
    oled_send_cmd(0x7F);  /* End = 127 */
    oled_send_cmd(0x22);  /* Page address / 页地址 */
    oled_send_cmd(0x00);  /* Start = 0 */
    oled_send_cmd(0x03);  /* End = 3 (4 pages for 32px) */

    /* 发送全部缓冲区 / Send entire buffer */
    oled_send_data(oled_buffer, OLED_BUFFER_SIZE);
}

void oled_write_char(uint8_t x, uint8_t y, char ch)
{
    if (ch < FONT_START_CHAR || ch >= FONT_START_CHAR + FONT_CHAR_COUNT) {
        ch = ' ';  /* 未知字符显示空格 / Unknown char shows space */
    }

    uint8_t char_idx = ch - FONT_START_CHAR;
    if (char_idx >= FONT_CHAR_COUNT) return;

    /* 写入 5 列 / Write 5 columns */
    for (uint8_t col = 0; col < 5; col++) {
        uint16_t buf_pos = y * OLED_WIDTH + x + col;
        if (buf_pos < OLED_BUFFER_SIZE) {
            oled_buffer[buf_pos] = font_5x7[char_idx][col];
        }
    }
}

void oled_write_string(uint8_t x, uint8_t y, const char *str)
{
    while (*str) {
        oled_write_char(x, y, *str);
        x += 6;  /* 5px 字符 + 1px 间距 */
        if (x > OLED_WIDTH - 6) {
            x = 0;
            y++;
            if (y >= OLED_PAGE_COUNT) break;
        }
        str++;
    }
}

void oled_show_time(uint8_t hour, uint8_t minute)
{
    char buf[6];
    /* 格式化 HH:MM / Format HH:MM */
    buf[0] = '0' + (hour / 10);
    buf[1] = '0' + (hour % 10);
    buf[2] = ':';
    buf[3] = '0' + (minute / 10);
    buf[4] = '0' + (minute % 10);
    buf[5] = '\0';

    /* 居中显示 / Center display */
    uint8_t x = (OLED_WIDTH - 5 * 6) / 2;  /* 5 chars * 6px = 30px */
    oled_write_string(x, 1, buf);
}

void oled_show_layer(uint8_t layer)
{
    char buf[8];
    buf[0] = 'L';
    buf[1] = '0' + (layer % 10);
    buf[2] = '\0';
    oled_write_string(0, 0, buf);
}

void oled_show_battery(uint8_t percentage, bool charging)
{
    char buf[8];
    uint8_t idx = 0;

    if (charging) {
        buf[idx++] = '+';  /* 充电指示 / Charging indicator */
    }

    if (percentage >= 100) {
        buf[idx++] = '1';
        buf[idx++] = '0';
        buf[idx++] = '0';
    } else if (percentage >= 10) {
        buf[idx++] = '0' + (percentage / 10);
        buf[idx++] = '0' + (percentage % 10);
    } else {
        buf[idx++] = '0' + percentage;
    }
    buf[idx++] = '%';
    buf[idx] = '\0';

    /* 右上角显示 / Show in top-right corner */
    uint8_t x = OLED_WIDTH - idx * 6;
    oled_write_string(x, 0, buf);
}

void oled_show_mode(const char *mode)
{
    oled_write_string(0, 3, mode);  /* 底行显示 / Bottom line */
}

void oled_set_brightness(uint8_t brightness)
{
    oled_send_cmd(0x81);
    oled_send_cmd(brightness);
}

void oled_off(void)
{
    oled_send_cmd(0xAE);  /* Display OFF */
    g_oled_on = false;
}

void oled_on(void)
{
    oled_send_cmd(0xAF);  /* Display ON */
    g_oled_on = true;
}

void oled_set_flip(bool flip)
{
    if (flip) {
        oled_send_cmd(0xA0);  /* Segment remap: col 0 = SEG0 */
        oled_send_cmd(0xC0);  /* COM scan: normal */
    } else {
        oled_send_cmd(0xA1);  /* Segment remap: col 127 = SEG0 */
        oled_send_cmd(0xC8);  /* COM scan: remapped */
    }
}
