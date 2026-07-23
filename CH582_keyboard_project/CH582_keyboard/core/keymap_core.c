/**
 * @file keymap_core.c
 * @brief QMK 风格键位映射实现 - QMK-style Keymap Processing Implementation
 *
 * 实现键码查找、层管理、修饰键处理、功能键分发
 * Implements keycode lookup, layer management, modifier handling, function key dispatch
 */

#include "keymap_core.h"
#include "hid.h"
#include "keyboard.h"
#include "../config/keymap.h"

/* ========== 层状态管理 / Layer State Management ========== */

/* 层状态位图 (bit0 = layer0, ...) / Layer state bitmap */
static uint8_t active_layers = 0x01;  /* 默认层0激活 / Default layer 0 active */

/* MO() 按住层追踪 / MO() hold layer tracking */
static uint8_t mo_layer_hold[8] = {0};  /* 每层引用计数 / Ref count per layer */

/* LT() 状态追踪 / LT() state tracking */
typedef struct {
    uint8_t  layer;
    uint8_t  keycode;
    bool     active;
    uint32_t press_time;
} lt_state_t;

#define MAX_LT_KEYS  16
static lt_state_t lt_states[MAX_LT_KEYS];
static uint8_t lt_count = 0;

/* ========== 层操作实现 / Layer Operations ========== */

void layer_on(uint8_t layer)
{
    if (layer < 8) {
        active_layers |= (1 << layer);
    }
}

void layer_off(uint8_t layer)
{
    if (layer < 8 && layer != 0) {  /* 不关闭默认层 / Don't turn off default layer */
        active_layers &= ~(1 << layer);
    }
}

void layer_move(uint8_t layer)
{
    active_layers = (1 << layer);  /* 只激活目标层 / Only activate target layer */
    if (layer != 0) {
        active_layers |= 0x01;     /* 保留默认层 / Keep default layer */
    }
}

bool layer_state_is(uint8_t layer)
{
    return (active_layers >> layer) & 1;
}

void layer_state_set(uint8_t state)
{
    active_layers = state | 0x01;  /* 始终保留层0 / Always keep layer 0 */
}

/* ========== 键码查找 / Keycode Lookup ========== */

uint16_t keymap_get_keycode(uint8_t layer, uint8_t row, uint8_t col)
{
    /*
     * 层回退机制: 从当前层往下查找, 遇到 KC_TRNS 则回退到下一层
     * Layer fallback: Search from current layer downward, fall back on KC_TRNS
     */
    for (int8_t l = (int8_t)layer; l >= 0; l--) {
        if (!layer_state_is((uint8_t)l)) {
            continue;
        }

        uint16_t kc = keymap_lookup((uint8_t)l, row, col);

        if (kc != KC_TRNS && kc != KC_NO) {
            return kc;
        }
        /* KC_TRNS 或 KC_NO, 继续往下一层查找
         * Transparent or no key, continue to next lower layer */
    }

    /* 所有层都是透明, 返回默认层键码
     * All layers transparent, return default layer keycode */
    return keymap_lookup(0, row, col);
}

/* ========== 按键处理 / Key Processing ========== */

/**
 * @brief 处理基本键码 (USB HID 键码) / Process basic keycode
 */
static void process_basic_keycode(uint16_t keycode, bool pressed)
{
    uint8_t hid_usage = (uint8_t)(keycode & 0xFF);

    if (IS_MODIFIER(keycode)) {
        /* 修饰键: 设置/清除修饰位 / Modifier: set/clear modifier bits */
        uint8_t mod_bit = 1 << (hid_usage - 0xE0);
        if (pressed) {
            hid_add_modifier(mod_bit);
        } else {
            hid_remove_modifier(mod_bit);
        }
    } else if (IS_BASIC_KEYCODE(keycode)) {
        /* 普通键: 添加到 HID 报告 / Normal key: add to HID report */
        if (pressed) {
            hid_add_key(hid_usage);
        } else {
            hid_remove_key(hid_usage);
        }
    }
}

/**
 * @brief 处理修饰键组合 (如 LCTL(KC_A)) / Process modifier combo
 */
static void process_mod_combo(uint16_t keycode, bool pressed)
{
    uint8_t mods = MOD_COMBO_GET_MODS(keycode);
    uint8_t kc   = MOD_COMBO_GET_KC(keycode);

    if (pressed) {
        hid_add_modifier(mods);
        hid_add_key(kc);
    } else {
        hid_remove_key(kc);
        hid_remove_modifier(mods);
    }
}

/**
 * @brief 处理层操作键码 / Process layer operation keycode
 */
static void process_layer_op(uint16_t keycode, bool pressed)
{
    uint8_t layer = LAYER_OP_GET_LAYER(keycode);
    uint8_t op_type;

    /* 判断是 LT 还是普通层操作 / Check if LT or regular layer op */
    if ((keycode & 0xFF00) == 0x4100) {
        /* LT(layer, keycode) / LT 特殊编码 */
        op_type = LAYER_OP_LT;
    } else {
        op_type = LAYER_OP_GET_TYPE(keycode);
    }

    switch (op_type) {
        case LAYER_OP_MO:
            /* MO(layer): 按住激活, 松开关闭 / Hold to activate, release to deactivate */
            if (pressed) {
                layer_on(layer);
                mo_layer_hold[layer]++;
            } else {
                if (mo_layer_hold[layer] > 0) {
                    mo_layer_hold[layer]--;
                }
                if (mo_layer_hold[layer] == 0) {
                    layer_off(layer);
                }
            }
            break;

        case LAYER_OP_TG:
            /* TG(layer): 按下切换 / Press to toggle */
            if (pressed) {
                if (layer_state_is(layer)) {
                    layer_off(layer);
                } else {
                    layer_on(layer);
                }
            }
            break;

        case LAYER_OP_TO:
            /* TO(layer): 按下跳转 / Press to jump */
            if (pressed) {
                layer_move(layer);
            }
            break;

        case LAYER_OP_LT: {
            /* LT(layer, keycode): 短按=键码, 长按=层切换
             * Short tap = keycode, long hold = layer switch */
            uint8_t tap_kc = LT_GET_KEYCODE(keycode);

            if (pressed) {
                /* 记录按下时间 / Record press time */
                if (lt_count < MAX_LT_KEYS) {
                    lt_states[lt_count].layer = layer;
                    lt_states[lt_count].keycode = tap_kc;
                    lt_states[lt_count].active = true;
                    lt_states[lt_count].press_time = matrix_timer_read();
                    lt_count++;
                }
                /* 先激活层 / Activate layer first */
                layer_on(layer);
            } else {
                /* 释放: 检查按住时长 / Release: check hold duration */
                for (uint8_t i = 0; i < lt_count; i++) {
                    if (lt_states[i].layer == layer && lt_states[i].active) {
                        uint32_t hold_time = matrix_timer_read() - lt_states[i].press_time;

                        if (hold_time < 200) {
                            /* 短按: 发送键码 / Short tap: send keycode */
                            hid_add_key(lt_states[i].keycode);
                            hid_send_report_now();
                            hid_remove_key(lt_states[i].keycode);
                        }

                        lt_states[i].active = false;
                        layer_off(layer);

                        /* 压缩数组 / Compact array */
                        lt_states[i] = lt_states[lt_count - 1];
                        lt_count--;
                        break;
                    }
                }
            }
            break;
        }

        case LAYER_OP_OSL:
            /* OSL(layer): 单次激活 / One-shot layer */
            if (pressed) {
                layer_on(layer);
                /* 注: 完整实现需要在下一个按键释放后自动关闭层
                 * Note: Full implementation should auto-deactivate after next key release */
            }
            break;
    }
}

/**
 * @brief 处理多媒体/消费者键码 / Process consumer control keycode
 */
static void process_consumer_keycode(uint16_t keycode, bool pressed)
{
    uint16_t usage_id = keycode & 0x00FF;

    if (pressed) {
        hid_report_consumer(usage_id);
    } else {
        hid_report_consumer(0);  /* 释放: 发送空报告 / Release: send empty report */
    }
}

/**
 * @brief 处理系统控制键码 / Process system control keycode
 */
static void process_system_keycode(uint16_t keycode, bool pressed)
{
    uint8_t usage_id = (uint8_t)(keycode & 0x00FF);

    if (pressed) {
        hid_report_system(usage_id);
    } else {
        hid_report_system(0);
    }
}

/* ========== 公共接口 / Public API ========== */

void keymap_init(void)
{
    active_layers = 0x01;
    lt_count = 0;

    for (uint8_t i = 0; i < 8; i++) {
        mo_layer_hold[i] = 0;
    }
}

void process_record(keyrecord_t *record)
{
    if (!record) return;

    /* 1. 用户自定义处理回调 / User callback first */
    if (process_record_user(record)) {
        return;  /* 用户已处理 / User handled it */
    }

    uint16_t kc = record->keycode;
    bool pressed = record->pressed;

    /* 2. 根据键码类型分发处理 / Dispatch by keycode type */
    if (kc == KC_NO || kc == KC_TRNS) {
        /* 空键或透明键, 不处理 / No-op or transparent */
        return;
    }

    if (IS_LAYER_OP(kc)) {
        process_layer_op(kc, pressed);
        return;
    }

    if (IS_MOD_COMBO(kc)) {
        process_mod_combo(kc, pressed);
        return;
    }

    if (IS_CONSUMER(kc)) {
        process_consumer_keycode(kc, pressed);
        return;
    }

    if (IS_SYSTEM(kc)) {
        process_system_keycode(kc, pressed);
        return;
    }

    /* 默认为基本键码 (含修饰键) / Default: basic keycode (including modifiers) */
    process_basic_keycode(kc, pressed);
}

/* ========== 默认用户回调 (弱符号, 可被用户覆盖) ========== */
/* Default user callback (weak symbol, can be overridden by user) */
__attribute__((weak))
bool process_record_user(keyrecord_t *record)
{
    (void)record;
    return false;  /* 未处理, 继续默认流程 / Not handled, continue default flow */
}
