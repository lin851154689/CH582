/**
 * @file rgb_effects.h
 * @brief RGB 灯效引擎 - RGB Lighting Effects Engine
 *
 * QMK 风格的 RGB 灯效系统, 支持多种内置效果和逐键响应
 * QMK-style RGB lighting effects system with built-in effects and per-key reactive lighting
 */

#ifndef __RGB_EFFECTS_H__
#define __RGB_EFFECTS_H__

#include <stdint.h>
#include <stdbool.h>
#include "ws2812.h"

/* ========== 灯效类型枚举 / Effect Type Enum ========== */
typedef enum {
    RGB_EFFECT_OFF = 0,         /* 关闭 */
    RGB_EFFECT_SOLID,           /* 纯色 / Solid color */
    RGB_EFFECT_BREATHING,       /* 呼吸 / Breathing */
    RGB_EFFECT_RAINBOW,         /* 彩虹循环 / Rainbow cycle */
    RGB_EFFECT_RAINBOW_SWIRL,   /* 彩虹漩涡 / Rainbow swirl */
    RGB_EFFECT_SNAKE,           /* 贪吃蛇 / Snake */
    RGB_EFFECT_KNIGHT,          /* 骑士灯 / Knight rider */
    RGB_EFFECT_CHRISTMAS,       /* 圣诞 / Christmas */
    RGB_EFFECT_GRADIENT,        /* 渐变 / Gradient */
    RGB_EFFECT_REACTIVE,        /* 按键响应 / Reactive */
    RGB_EFFECT_RIPPLE,          /* 涟漪 / Ripple */
    RGB_EFFECT_COUNT            /* 效果总数 (用于循环) */
} rgb_effect_type_t;

/* ========== 灯效参数 / Effect Parameters ========== */
#define RGB_HUE_MAX              255    /* 色相范围 (映射 0-360°) */
#define RGB_SAT_MAX              255    /* 饱和度范围 */
#define RGB_VAL_MAX              255    /* 明度范围 */
#define RGB_SPEED_MIN            0
#define RGB_SPEED_MAX            255
#define RGB_SPEED_DEFAULT        128

/* ========== 逐键响应配置 / Per-key Reactive Config ========== */
#define REACTIVE_DECAY_MS        500    /* 按键灯效衰减时间 (ms) */
#define REACTIVE_TRIGGER_MS      50     /* 按键触发持续 (ms) */

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化灯效引擎 / Initialize effects engine
 */
void rgb_effect_init(void);

/**
 * @brief 灯效任务 (在主循环中每帧调用) / Effects task (call every frame)
 * @param delta_ms 距上次调用的时间差 (ms)
 */
void rgb_effect_task(uint16_t delta_ms);

/**
 * @brief 设置当前灯效模式 / Set current effect mode
 * @param effect 效果类型
 */
void rgb_effect_set(rgb_effect_type_t effect);

/**
 * @brief 获取当前灯效模式 / Get current effect mode
 */
rgb_effect_type_t rgb_effect_get(void);

/**
 * @brief 切换到下一个灯效 / Cycle to next effect
 */
void rgb_effect_next(void);

/**
 * @brief 切换到上一个灯效 / Cycle to previous effect
 */
void rgb_effect_prev(void);

/**
 * @brief 设置灯效色相 / Set effect hue
 * @param hue 色相 (0-255)
 */
void rgb_effect_set_hue(uint8_t hue);

/**
 * @brief 设置灯效饱和度 / Set effect saturation
 * @param sat 饱和度 (0-255)
 */
void rgb_effect_set_sat(uint8_t sat);

/**
 * @brief 设置灯效速度 / Set effect speed
 * @param speed 速度 (0-255)
 */
void rgb_effect_set_speed(uint8_t speed);

/**
 * @brief 增加色相 / Increase hue
 */
void rgb_effect_hue_up(void);

/**
 * @brief 减少色相 / Decrease hue
 */
void rgb_effect_hue_down(void);

/**
 * @brief 增加速度 / Increase speed
 */
void rgb_effect_speed_up(void);

/**
 * @brief 减少速度 / Decrease speed
 */
void rgb_effect_speed_down(void);

/**
 * @brief 触发逐键响应灯效 / Trigger per-key reactive effect
 * @param key_index 按键索引 (0-35)
 */
void rgb_effect_trigger_key(uint8_t key_index);

/**
 * @brief 设置灯效开关 / Toggle effects on/off
 */
void rgb_effect_toggle(void);

#endif /* __RGB_EFFECTS_H__ */
