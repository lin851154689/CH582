/**
 * @file rgb_effects.c
 * @brief RGB 灯效引擎实现 - RGB Lighting Effects Engine Implementation
 *
 * QMK 风格的灯效系统, 支持多种内置效果和逐键响应
 * QMK-style effects system with built-in effects and per-key reactive lighting
 */

#include "rgb_effects.h"
#include "board_config.h"
#include <string.h>
#include <stdlib.h>

/* ==========================================================================
 * 灯效状态 / Effect State
 * ========================================================================== */
static rgb_effect_type_t g_current_effect = RGB_EFFECT_RAINBOW;
static uint8_t g_hue = 0;           /* 当前色相 / Current hue */
static uint8_t g_sat = 255;         /* 饱和度 (默认全饱和) / Saturation */
static uint8_t g_speed = RGB_SPEED_DEFAULT;
static bool    g_enabled = true;    /* 灯效总开关 / Master toggle */

/* 动画时间轴 / Animation timeline */
static uint32_t g_timer = 0;        /* 累计时间 (ms) / Accumulated time */
static uint16_t g_frame = 0;        /* 帧计数器 / Frame counter */

/* ==========================================================================
 * 逐键响应状态 / Per-key Reactive State
 * ========================================================================== */
typedef struct {
    uint16_t timer;      /* 衰减计时器 (ms) / Decay timer */
    uint8_t  hue;        /* 该键触发时的色相 / Hue at trigger time */
} reactive_key_t;

static reactive_key_t g_reactive[WS2812_KEY_LEDS];

/* ==========================================================================
 * 效果渲染函数 / Effect Render Functions
 * ========================================================================== */

/**
 * @brief 纯色效果 / Solid color effect
 */
static void effect_solid(void)
{
    ws2812_color_t color = ws2812_hsv_to_rgb(g_hue, g_sat, 255);
    ws2812_set_all(color.r, color.g, color.b);
}

/**
 * @brief 呼吸效果 / Breathing effect
 * 使用正弦波近似实现亮度变化
 * Uses sine wave approximation for brightness modulation
 */
static void effect_breathing(void)
{
    /*
     * 使用查表法近似 sin 曲线
     * Use lookup table to approximate sin curve
     *
     * 一个完整周期 = 256 帧
     * One full cycle = 256 frames
     */
    uint8_t index = (uint8_t)(g_timer >> 2);  /* 速度受 g_speed 影响 */

    /* 简化的正弦近似: 三角波 + 平滑 */
    /* Simplified sine approximation: triangle wave + smoothing */
    uint8_t val;
    if (index < 128) {
        val = index * 2;  /* 上升 / Rising */
    } else {
        val = (255 - index) * 2;  /* 下降 / Falling */
    }

    /* 应用最小亮度避免完全熄灭 / Apply minimum brightness to avoid full off */
    val = val / 2 + 128;  /* 范围: 128-255 */

    ws2812_color_t color = ws2812_hsv_to_rgb(g_hue, g_sat, val);
    ws2812_set_all(color.r, color.g, color.b);
}

/**
 * @brief 彩虹循环效果 / Rainbow cycle effect
 * 所有 LED 同时渐变, 色相随时间旋转
 * All LEDs shift together, hue rotates over time
 */
static void effect_rainbow(void)
{
    uint8_t hue_offset = (uint8_t)(g_timer >> 3);
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        uint8_t h = hue_offset + (i * 255 / WS2812_TOTAL_LEDS);
        ws2812_color_t color = ws2812_hsv_to_rgb(h, g_sat, 255);
        ws2812_set_color_rgb(i, color);
    }
}

/**
 * @brief 彩虹漩涡效果 / Rainbow swirl effect
 * 色相波浪在 LED 链上流动
 * Hue wave flows across LED chain
 */
static void effect_rainbow_swirl(void)
{
    uint8_t base_hue = (uint8_t)(g_timer >> 2);
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        /*
         * 每颗 LED 的色相偏移: 基础色相 + 位置偏移 * 速度
         * Each LED hue offset: base + position * speed
         */
        uint8_t h = base_hue + i * (255 / WS2812_TOTAL_LEDS);
        ws2812_color_t color = ws2812_hsv_to_rgb(h, g_sat, 255);
        ws2812_set_color_rgb(i, color);
    }
}

/**
 * @brief 贪吃蛇效果 / Snake effect
 * 一段亮色在 LED 链上移动
 * A lit segment moves across the LED chain
 */
static void effect_snake(void)
{
    #define SNAKE_LENGTH 6
    uint8_t head = (g_timer >> 3) % (WS2812_TOTAL_LEDS + SNAKE_LENGTH);

    ws2812_clear();
    for (uint8_t i = 0; i < SNAKE_LENGTH; i++) {
        if (head >= i && (head - i) < WS2812_TOTAL_LEDS) {
            uint8_t brightness = 255 - (i * 255 / SNAKE_LENGTH);  /* 尾部渐暗 */
            ws2812_color_t color = ws2812_hsv_to_rgb(g_hue, g_sat, brightness);
            ws2812_set_color_rgb(head - i, color);
        }
    }
}

/**
 * @brief 骑士灯效果 / Knight rider effect
 * 一个光点在 LED 链上来回移动
 * A light dot bounces back and forth across LED chain
 */
static void effect_knight(void)
{
    #define KNIGHT_LENGTH 3
    /* 三角波: 0 -> max -> 0 */
    uint16_t pos_raw = (g_timer >> 3) % (2 * (WS2812_TOTAL_LEDS - 1));
    uint8_t pos;
    if (pos_raw < WS2812_TOTAL_LEDS) {
        pos = (uint8_t)pos_raw;
    } else {
        pos = (uint8_t)(2 * (WS2812_TOTAL_LEDS - 1) - pos_raw);
    }

    ws2812_clear();
    for (int i = -KNIGHT_LENGTH; i <= KNIGHT_LENGTH; i++) {
        int idx = pos + i;
        if (idx >= 0 && idx < WS2812_TOTAL_LEDS) {
            uint8_t brightness = 255 - (abs(i) * 255 / (KNIGHT_LENGTH + 1));
            ws2812_color_t color = ws2812_hsv_to_rgb(g_hue, g_sat, brightness);
            ws2812_set_color_rgb((uint8_t)idx, color);
        }
    }
}

/**
 * @brief 圣诞效果 / Christmas effect
 * 红绿交替闪烁
 * Red-green alternating flash
 */
static void effect_christmas(void)
{
    uint8_t phase = (g_timer >> 5) & 0x01;  /* 每 32 帧切换 / Toggle every 32 frames */

    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        uint8_t is_even = (i & 0x01);
        uint8_t is_red = (phase ^ is_even);
        ws2812_color_t color = is_red
            ? ws2812_hsv_to_rgb(0, 255, 255)      /* 红色 / Red */
            : ws2812_hsv_to_rgb(85, 255, 255);     /* 绿色 (hue=85 ≈ 120°) / Green */
        ws2812_set_color_rgb(i, color);
    }
}

/**
 * @brief 渐变效果 / Gradient effect
 * 从一种颜色平滑过渡到另一种
 * Smooth transition from one color to another
 */
static void effect_gradient(void)
{
    uint8_t phase = (g_timer >> 4) & 0xFF;  /* 渐变进度 / Gradient progress */

    /* 起始色: 当前色相 / Start color: current hue */
    /* 结束色: 色相 + 128 / End color: hue + 128 */
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        uint8_t h = g_hue + (uint16_t)phase * 128 / 255
                  + (uint16_t)i * 64 / WS2812_TOTAL_LEDS;
        ws2812_color_t color = ws2812_hsv_to_rgb(h, g_sat, 255);
        ws2812_set_color_rgb(i, color);
    }
}

/**
 * @brief 按键响应效果 / Reactive effect
 * 按键时改变该键颜色, 然后逐渐衰减回底色
 * Key press changes key color, then gradually fades back
 */
static void effect_reactive(void)
{
    /* 先设置底色 / Set base color first */
    ws2812_color_t base = ws2812_hsv_to_rgb(g_hue, g_sat, 64);  /* 暗底色 */
    for (uint8_t i = 0; i < WS2812_TOTAL_LEDS; i++) {
        ws2812_set_color_rgb(i, base);
    }

    /* 叠加逐键响应 / Overlay per-key reactive */
    for (uint8_t i = 0; i < WS2812_KEY_LEDS; i++) {
        if (g_reactive[i].timer > 0) {
            /* 计算衰减亮度 / Calculate fade brightness */
            uint8_t brightness = (uint16_t)g_reactive[i].timer * 255 / REACTIVE_DECAY_MS;
            ws2812_color_t color = ws2812_hsv_to_rgb(g_reactive[i].hue, g_sat, brightness);
            ws2812_set_color_rgb(i, color);
        }
    }
}

/**
 * @brief 涟漪效果 / Ripple effect
 * 按键触发从该键位置向外扩散的光波
 * Key press triggers a light wave expanding from key position
 *
 * TODO: 完整实现需要键位坐标映射 / Full impl requires key position mapping
 */
static void effect_ripple(void)
{
    /* 简化版: 等同于 reactive, 后续可扩展为径向扩散 */
    /* Simplified: same as reactive, can extend to radial expansion later */
    effect_reactive();
}

/* ==========================================================================
 * 速度调节辅助 / Speed Adjustment Helper
 * ========================================================================== */

/**
 * @brief 将 g_speed (0-255) 映射为时间缩放因子
 * Map g_speed (0-255) to time scaling factor
 *
 * speed=0   -> 非常慢 (factor=4x)
 * speed=128 -> 正常 (factor=1x)
 * speed=255 -> 非常快 (factor=0.25x)
 */
static uint32_t speed_scaled_time(uint16_t delta_ms)
{
    /*
     * 简化映射: speed 越大, delta 越大, 动画越快
     * Simplified: higher speed = larger delta = faster animation
     */
    if (g_speed == 0) return 0;
    return (uint32_t)delta_ms * g_speed / 128;
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void rgb_effect_init(void)
{
    g_current_effect = RGB_EFFECT_RAINBOW;
    g_hue = 0;
    g_sat = 255;
    g_speed = RGB_SPEED_DEFAULT;
    g_enabled = true;
    g_timer = 0;
    g_frame = 0;
    memset(g_reactive, 0, sizeof(g_reactive));
}

void rgb_effect_task(uint16_t delta_ms)
{
    if (!g_enabled || g_current_effect == RGB_EFFECT_OFF) {
        ws2812_clear();
        ws2812_show();
        return;
    }

    /* 更新动画时间 / Update animation timer */
    uint32_t scaled_delta = speed_scaled_time(delta_ms);
    g_timer += scaled_delta;
    g_frame++;

    /* 衰减逐键响应计时器 / Decay reactive timers */
    for (uint8_t i = 0; i < WS2812_KEY_LEDS; i++) {
        if (g_reactive[i].timer > 0) {
            if (g_reactive[i].timer <= delta_ms) {
                g_reactive[i].timer = 0;
            } else {
                g_reactive[i].timer -= delta_ms;
            }
        }
    }

    /* 渲染当前效果 / Render current effect */
    switch (g_current_effect) {
    case RGB_EFFECT_OFF:          ws2812_clear(); break;
    case RGB_EFFECT_SOLID:        effect_solid(); break;
    case RGB_EFFECT_BREATHING:    effect_breathing(); break;
    case RGB_EFFECT_RAINBOW:      effect_rainbow(); break;
    case RGB_EFFECT_RAINBOW_SWIRL:effect_rainbow_swirl(); break;
    case RGB_EFFECT_SNAKE:        effect_snake(); break;
    case RGB_EFFECT_KNIGHT:       effect_knight(); break;
    case RGB_EFFECT_CHRISTMAS:    effect_christmas(); break;
    case RGB_EFFECT_GRADIENT:     effect_gradient(); break;
    case RGB_EFFECT_REACTIVE:     effect_reactive(); break;
    case RGB_EFFECT_RIPPLE:       effect_ripple(); break;
    default: break;
    }

    /* 刷新 LED / Flush LEDs */
    ws2812_show();
}

void rgb_effect_set(rgb_effect_type_t effect)
{
    if (effect < RGB_EFFECT_COUNT) {
        g_current_effect = effect;
        g_timer = 0;  /* 重置动画 / Reset animation */
    }
}

rgb_effect_type_t rgb_effect_get(void)
{
    return g_current_effect;
}

void rgb_effect_next(void)
{
    g_current_effect = (rgb_effect_type_t)((g_current_effect + 1) % RGB_EFFECT_COUNT);
    g_timer = 0;
}

void rgb_effect_prev(void)
{
    if (g_current_effect == 0) {
        g_current_effect = (rgb_effect_type_t)(RGB_EFFECT_COUNT - 1);
    } else {
        g_current_effect = (rgb_effect_type_t)(g_current_effect - 1);
    }
    g_timer = 0;
}

void rgb_effect_set_hue(uint8_t hue)   { g_hue = hue; }
void rgb_effect_set_sat(uint8_t sat)   { g_sat = sat; }
void rgb_effect_set_speed(uint8_t speed) { g_speed = speed; }

void rgb_effect_hue_up(void)   { g_hue += 8; }
void rgb_effect_hue_down(void) { g_hue -= 8; }
void rgb_effect_speed_up(void)   { if (g_speed < 240) g_speed += 16; else g_speed = 255; }
void rgb_effect_speed_down(void) { if (g_speed > 16) g_speed -= 16; else g_speed = 0; }

void rgb_effect_trigger_key(uint8_t key_index)
{
    if (key_index >= WS2812_KEY_LEDS) return;
    g_reactive[key_index].timer = REACTIVE_DECAY_MS;
    g_reactive[key_index].hue = g_hue + 64;  /* 偏移色相, 形成对比 / Offset hue for contrast */
}

void rgb_effect_toggle(void)
{
    g_enabled = !g_enabled;
    if (!g_enabled) {
        ws2812_clear();
        ws2812_show();
    }
}
