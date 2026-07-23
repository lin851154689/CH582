/**
 * @file encoder.c
 * @brief EC11 旋转编码器驱动实现 - EC11 Rotary Encoder Driver Implementation
 *
 * 正交解码原理:
 * Quadrature decoding principle:
 *
 * 状态转换表 (A,B 两位):
 * State transition table (A, B bits):
 *
 *   00 -> 01 -> 11 -> 10 -> 00  (顺时针 CW)
 *   00 -> 10 -> 11 -> 01 -> 00  (逆时针 CCW)
 *
 * 每 4 步为一个完整脉冲, 通常在每个边沿计数
 * Each 4 steps = 1 full pulse, typically count on each edge
 */

#include "encoder.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * CH582 SDK 头文件占位 / CH582 SDK header placeholders
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_gpio.h"
#endif

/* ==========================================================================
 * 编码器引脚定义 / Encoder Pin Definitions
 * (来自 board_config.h, 此处做后备定义)
 * ========================================================================== */
#ifndef ENC0_A_PIN
  #define ENC0_A_PIN    GPIO_Pin_10   /* PB10 */
  #define ENC0_B_PIN    GPIO_Pin_11   /* PB11 */
  #define ENC1_A_PIN    GPIO_Pin_15   /* PB15 */
  #define ENC1_B_PIN    GPIO_Pin_18   /* PB18 */
#endif

/* ==========================================================================
 * 内部状态 / Internal State
 * ========================================================================== */
static encoder_state_t g_encoders[ENCODER_COUNT];

/* 正交解码查找表 / Quadrature decode lookup table */
/*
 * 状态转换方向判定:
 * Direction determination from state transition:
 *
 * prev_state (2 bits) | curr_state (2 bits) | direction
 *   00 -> 01: +1 (CW)
 *   01 -> 11: +1 (CW)
 *   11 -> 10: +1 (CW)
 *   10 -> 00: +1 (CW)
 *   00 -> 10: -1 (CCW)
 *   10 -> 11: -1 (CCW)
 *   11 -> 01: -1 (CCW)
 *   01 -> 00: -1 (CCW)
 *   Others: 0 (noise or invalid)
 */
static const int8_t decode_table[4][4] = {
    /* curr: 00   01   11   10 */
    {  0,  +1,   0,  -1 },  /* prev = 00 */
    { -1,   0,  +1,   0 },  /* prev = 01 */
    {  0,  -1,   0,  +1 },  /* prev = 11 */
    { +1,   0,  -1,   0 },  /* prev = 10 */
};

/* ==========================================================================
 * GPIO 读取辅助 / GPIO Read Helper
 * ========================================================================== */

/**
 * @brief 读取编码器当前状态 (A,B 两位) / Read encoder current state (A, B bits)
 * @param index 编码器索引
 * @return 2-bit state: bit1=B, bit0=A
 */
static uint8_t encoder_read_state(uint8_t index)
{
    uint8_t state = 0;

#ifdef CH582_SDK
    if (index == 0) {
        /* Encoder 0: PB10(A), PB11(B) */
        if (GPIOB_ReadITPortByte(ENC0_A_PIN)) state |= 0x01;
        if (GPIOB_ReadITPortByte(ENC0_B_PIN)) state |= 0x02;
    } else if (index == 1) {
        /* Encoder 1: PB15(A), PB18(B) */
        if (GPIOB_ReadITPortByte(ENC1_A_PIN)) state |= 0x01;
        if (GPIOB_ReadITPortByte(ENC1_B_PIN)) state |= 0x02;
    }
#else
    /* 模拟器模式: 返回默认状态 / Simulator mode: return default state */
    (void)index;
    state = 0x00;
#endif

    return state;
}

/**
 * @brief 读取编码器按下状态 / Read encoder press state
 * @param index 编码器索引
 * @return true = 按下 (低电平有效)
 */
static bool encoder_read_button(uint8_t index)
{
#ifdef CH582_SDK
    if (index == 0) {
        /* TODO: 定义 encoder 0 的按下引脚 (通常是第三个引脚) */
        /* TODO: Define encoder 0 press pin (usually the third pin) */
        /* return !GPIOB_ReadITPortByte(ENC0_SW_PIN); */
    } else if (index == 1) {
        /* TODO: 定义 encoder 1 的按下引脚 */
        /* return !GPIOB_ReadITPortByte(ENC1_SW_PIN); */
    }
#endif
    (void)index;
    return false;
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void encoder_init(void)
{
    memset(g_encoders, 0, sizeof(g_encoders));

#ifdef CH582_SDK
    /*
     * 配置编码器 GPIO (输入上拉)
     * Configure encoder GPIO (input pull-up)
     *
     * Encoder 0: PB10, PB11 上拉输入
     * GPIOB_ModeCfg(ENC0_A_PIN | ENC0_B_PIN, GPIO_ModeIN_PU);
     *
     * Encoder 1: PB15, PB18 上拉输入
     * GPIOB_ModeCfg(ENC1_A_PIN | ENC1_B_PIN, GPIO_ModeIN_PU);
     *
     * 按下引脚也配置为上拉输入
     * Press pins also configured as input pull-up
     * GPIOB_ModeCfg(ENC0_SW_PIN | ENC1_SW_PIN, GPIO_ModeIN_PU);
     *
     * 可选: 启用边沿中断以实现零延迟响应
     * Optional: Enable edge interrupt for zero-latency response
     * GPIOB_ITModeCfg(ENC0_A_PIN | ENC0_B_PIN, GPIO_ITMode_RiseEdge);
     * GPIOB_ITModeCfg(ENC1_A_PIN | ENC1_B_PIN, GPIO_ITMode_RiseEdge);
     * PFIC_EnableIRQ(GPIO_B_IRQn);
     */
#endif

    /* 读取初始状态 / Read initial state */
    for (uint8_t i = 0; i < ENCODER_COUNT; i++) {
        g_encoders[i].last_state = encoder_read_state(i);
        g_encoders[i].delta = 0;
        g_encoders[i].pressed = false;
        g_encoders[i].press_event = false;
        g_encoders[i].debounce_timer = 0;
    }
}

void encoder_scan(void)
{
    for (uint8_t i = 0; i < ENCODER_COUNT; i++) {
        encoder_state_t *enc = &g_encoders[i];

        /* ---- 旋转解码 / Rotation decoding ---- */
        uint8_t curr_state = encoder_read_state(i);

        if (curr_state != enc->last_state) {
            /* 查找方向 / Look up direction */
            int8_t dir = decode_table[enc->last_state][curr_state];

            if (dir != 0) {
                /* 去抖: 累加到 delta / Debounce: accumulate to delta */
                enc->delta += dir;
            }

            enc->last_state = curr_state;
            enc->debounce_timer = ENCODER_DEBOUNCE_MS;
        }

        /* ---- 按下检测 / Press detection ---- */
        bool curr_press = encoder_read_button(i);

        /* 边沿检测: 从未按到按 / Edge detection: from not-pressed to pressed */
        enc->press_event = (curr_press && !enc->pressed);
        enc->pressed = curr_press;
    }
}

int8_t encoder_get_delta(uint8_t index)
{
    if (index >= ENCODER_COUNT) return 0;

    int8_t delta = g_encoders[index].delta;
    g_encoders[index].delta = 0;  /* 读取后清零 / Clear after read */
    return delta;
}

bool encoder_is_pressed(uint8_t index)
{
    if (index >= ENCODER_COUNT) return false;
    return g_encoders[index].pressed;
}

bool encoder_get_press_event(uint8_t index)
{
    if (index >= ENCODER_COUNT) return false;

    bool event = g_encoders[index].press_event;
    g_encoders[index].press_event = false;  /* 单次读取 / One-shot read */
    return event;
}
