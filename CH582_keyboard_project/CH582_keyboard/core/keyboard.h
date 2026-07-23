/**
 * @file keyboard.h
 * @brief 键盘主控模块 - Keyboard Main Controller
 *
 * QMK 风格的主控循环: 初始化所有子系统, 周期性执行键盘任务
 * QMK-style main loop: init all subsystems, periodic keyboard task execution
 */

#ifndef __KEYBOARD_H__
#define __KEYBOARD_H__

#include <stdint.h>
#include <stdbool.h>
#include "matrix.h"

/* ========== 键盘配置 / Keyboard Configuration ========== */
#define KEYBOARD_NAME       "CH582-39K"
#define KEYBOARD_MANUFACTURER "NiufiTech"
#define KEYBOARD_VID        0xFEED
#define KEYBOARD_PID        0x0039

/* ========== 层定义 / Layer Definitions ========== */
#define MAX_LAYERS          8

/* 默认层编号 / Default layer number */
#define DEFAULT_LAYER       0

/* ========== 层状态 / Layer State ========== */
typedef uint8_t layer_state_t;   /* 最多支持 8 层, 用位图表示 */

/* ========== 公共接口 / Public API ========== */

/**
 * @brief 键盘初始化 / Keyboard initialization
 *        依次初始化: 系统时钟 -> GPIO -> 矩阵 -> 协议层 -> LED -> OLED -> 旋钮 -> 电池
 *        Sequential init: clock -> GPIO -> matrix -> protocol -> LED -> OLED -> encoder -> battery
 */
void keyboard_init(void);

/**
 * @brief 键盘主任务 (在主循环中调用) / Main keyboard task (call in main loop)
 *        执行顺序:
 *        1. 矩阵扫描 matrix_scan()
 *        2. 按键处理 process_keycodes()
 *        3. 发送 HID 报告 send HID reports
 *        4. 更新 RGB 灯光 update RGB
 *        5. 更新 OLED 显示 update OLED
 *        6. 读取旋钮状态 read encoder
 *        7. 检查电池状态 check battery
 */
void keyboard_task(void);

/**
 * @brief 获取当前活动层 / Get current active layer number
 * @return 当前层编号 (0-based)
 */
uint8_t keyboard_get_layer(void);

/**
 * @brief 设置活动层 / Set active layer
 * @param layer 层编号
 */
void keyboard_set_layer(uint8_t layer);

/**
 * @brief 获取层状态位图 / Get layer state bitmap
 * @return layer_state_t 位图
 */
layer_state_t keyboard_get_layer_state(void);

/**
 * @brief 系统 tick 获取 (供 matrix 模块使用) / System tick getter (for matrix module)
 * @return 当前毫秒 tick
 */
uint32_t matrix_timer_read(void);

/**
 * @brief 系统延时 / System delay in ms
 * @param ms 毫秒数
 */
void keyboard_delay_ms(uint32_t ms);

#endif /* __KEYBOARD_H__ */
