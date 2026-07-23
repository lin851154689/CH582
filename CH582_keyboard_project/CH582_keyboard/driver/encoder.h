/**
 * @file encoder.h
 * @brief EC11 旋转编码器驱动 - EC11 Rotary Encoder Driver
 *
 * 2 个 EC11 编码器:
 * - Encoder 0: PB10 (A相), PB11 (B相), 功能: 音量控制
 * - Encoder 1: PB15 (A相), PB18 (B相), 功能: 曲目切换
 *
 * 2x EC11 encoders:
 * - Encoder 0: PB10 (Phase A), PB11 (Phase B), Function: Volume
 * - Encoder 1: PB15 (Phase A), PB18 (Phase B), Function: Track nav
 */

#ifndef __ENCODER_H__
#define __ENCODER_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== 编码器配置 / Encoder Configuration ========== */
#define ENCODER_COUNT           2
#define ENCODER_DEBOUNCE_MS     2    /* 编码器去抖 (ms) */

/* 编码器索引 / Encoder indices */
#define ENCODER_VOLUME          0    /* 音量旋钮 / Volume knob */
#define ENCODER_TRACK           1    /* 切歌旋钮 / Track navigation knob */

/* ========== HID Consumer Usage Codes / 多媒体键码 ========== */
#define CONSUMER_VOL_UP         0x00E9
#define CONSUMER_VOL_DOWN       0x00EA
#define CONSUMER_MUTE           0x00E2
#define CONSUMER_NEXT_TRACK     0x00B5
#define CONSUMER_PREV_TRACK     0x00B6
#define CONSUMER_PLAY_PAUSE     0x00CD
#define CONSUMER_STOP           0x00B7

/* ========== 编码器状态 / Encoder State ========== */
typedef struct {
    int8_t   delta;          /* 旋转增量 (正=CW, 负=CCW) */
    bool     pressed;        /* 按下状态 / Press state */
    bool     press_event;    /* 按下边沿事件 (单次读取) */
    uint8_t  last_state;     /* 上一状态 (用于解码) */
    uint16_t debounce_timer; /* 去抖计时 */
} encoder_state_t;

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化编码器 / Initialize encoders
 * 配置 GPIO (输入上拉), 注册中断
 * Configure GPIO (input pull-up), register interrupts
 */
void encoder_init(void);

/**
 * @brief 扫描编码器状态 (每 1ms 调用) / Scan encoders (call every 1ms)
 * 读取 GPIO, 解码正交信号, 去抖
 * Read GPIO, decode quadrature signal, debounce
 */
void encoder_scan(void);

/**
 * @brief 获取编码器旋转增量 / Get encoder rotation delta
 * @param index 编码器索引 (0 或 1)
 * @return 增量值 (正=CW, 负=CCW, 0=无旋转), 读取后自动清零
 */
int8_t encoder_get_delta(uint8_t index);

/**
 * @brief 检查编码器是否被按下 / Check if encoder button is pressed
 * @param index 编码器索引
 * @return true = 当前按下
 */
bool encoder_is_pressed(uint8_t index);

/**
 * @brief 获取按下边沿事件 (单次) / Get press edge event (one-shot)
 * @param index 编码器索引
 * @return true = 本次扫描周期内检测到按下边沿
 */
bool encoder_get_press_event(uint8_t index);

#endif /* __ENCODER_H__ */
