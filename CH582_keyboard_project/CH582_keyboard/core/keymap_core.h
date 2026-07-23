/**
 * @file keymap_core.h
 * @brief QMK 风格键位映射核心 - QMK-style Keymap Processing Core
 *
 * 实现 QMK 兼容的键码系统: 层管理、透明键、修饰键、功能键
 * QMK-compatible keycode system: layers, transparent keys, modifiers, function keys
 */

#ifndef __KEYMAP_CORE_H__
#define __KEYMAP_CORE_H__

#include <stdint.h>
#include <stdbool.h>
#include "matrix.h"

/* ========== QMK 键码定义 / QMK Keycode Definitions ========== */

/*
 * 键码空间: 16-bit uint16_t
 * Keycode space: 16-bit uint16_t
 *
 * 0x0000 - 0x00FF : 基本键码 (Basic keycodes, USB HID Usage ID)
 * 0x0100 - 0x0FFF : 修饰键组合 (Modifier combos)
 * 0x1000 - 0x3FFF : 修饰键 + 基本键 (Modifier + basic key)
 * 0x4000 - 0x4FFF : 层操作 (Layer operations: MO, TG, TO, LT, OSL)
 * 0x5000 - 0x5FFF : 一键层 (One-shot keys)
 * 0x6000 - 0x6FFF : 保留 (Reserved)
 * 0x7000 - 0x7FFF : 特殊功能 (Special functions: FN0-FN31)
 */

/* ---- 基本键码 (USB HID Usage IDs) / Basic Keycodes ---- */
#define KC_NO           0x0000  /* 无键 / No key */
#define KC_TRNS         0x0001  /* 透明, 透传下层 / Transparent, pass to lower layer */
#define KC_TRANSPARENT  KC_TRNS

/* 字母键 / Letter keys */
#define KC_A            0x0004
#define KC_B            0x0005
#define KC_C            0x0006
#define KC_D            0x0007
#define KC_E            0x0008
#define KC_F            0x0009
#define KC_G            0x000A
#define KC_H            0x000B
#define KC_I            0x000C
#define KC_J            0x000D
#define KC_K            0x000E
#define KC_L            0x000F
#define KC_M            0x0010
#define KC_N            0x0011
#define KC_O            0x0012
#define KC_P            0x0013
#define KC_Q            0x0014
#define KC_R            0x0015
#define KC_S            0x0016
#define KC_T            0x0017
#define KC_U            0x0018
#define KC_V            0x0019
#define KC_W            0x001A
#define KC_X            0x001B
#define KC_Y            0x001C
#define KC_Z            0x001D

/* 数字键 / Number keys */
#define KC_1            0x001E
#define KC_2            0x001F
#define KC_3            0x0020
#define KC_4            0x0021
#define KC_5            0x0022
#define KC_6            0x0023
#define KC_7            0x0024
#define KC_8            0x0025
#define KC_9            0x0026
#define KC_0            0x0027

/* 功能键 / Function keys */
#define KC_F1           0x003A
#define KC_F2           0x003B
#define KC_F3           0x003C
#define KC_F4           0x003D
#define KC_F5           0x003E
#define KC_F6           0x003F
#define KC_F7           0x0040
#define KC_F8           0x0041
#define KC_F9           0x0042
#define KC_F10          0x0043
#define KC_F11          0x0044
#define KC_F12          0x0045

/* 控制键 / Control keys */
#define KC_ENT          0x0028  /* Enter / 回车 */
#define KC_ENTER        KC_ENT
#define KC_ESC          0x0029  /* Escape */
#define KC_ESCAPE       KC_ESC
#define KC_BSPC         0x002A  /* Backspace / 退格 */
#define KC_BACKSPACE    KC_BSPC
#define KC_TAB          0x002B  /* Tab */
#define KC_SPC          0x002C  /* Space / 空格 */
#define KC_SPACE        KC_SPC
#define KC_MINS         0x002D  /* - */
#define KC_MINUS        KC_MINS
#define KC_EQL          0x002E  /* = */
#define KC_EQUAL        KC_EQL
#define KC_LBRC         0x002F  /* [ */
#define KC_LEFT_BRACKET KC_LBRC
#define KC_RBRC         0x0030  /* ] */
#define KC_RIGHT_BRACKET KC_RBRC
#define KC_BSLS         0x0031  /* \ */
#define KC_BACKSLASH    KC_BSLS
#define KC_SCLN         0x0033  /* ; */
#define KC_SEMICOLON    KC_SCLN
#define KC_QUOT         0x0034  /* ' */
#define KC_QUOTE        KC_QUOT
#define KC_GRV          0x0035  /* ` */
#define KC_GRAVE        KC_GRV
#define KC_COMM         0x0036  /* , */
#define KC_COMMA        KC_COMM
#define KC_DOT          0x0037  /* . */
#define KC_PERIOD       KC_DOT
#define KC_SLSH         0x0038  /* / */
#define KC_SLASH        KC_SLSH
#define KC_CAPS         0x0039  /* Caps Lock */
#define KC_CAPS_LOCK    KC_CAPS

/* 修饰键 / Modifier keys */
#define KC_LCTL         0x00E0  /* Left Ctrl / 左 Ctrl */
#define KC_LEFT_CTRL    KC_LCTL
#define KC_LSFT         0x00E1  /* Left Shift / 左 Shift */
#define KC_LEFT_SHIFT   KC_LSFT
#define KC_LALT         0x00E2  /* Left Alt / 左 Alt */
#define KC_LEFT_ALT     KC_LALT
#define KC_LGUI         0x00E3  /* Left GUI (Win/Cmd) / 左 GUI */
#define KC_LEFT_GUI     KC_LGUI
#define KC_RCTL         0x00E4  /* Right Ctrl */
#define KC_RIGHT_CTRL   KC_RCTL
#define KC_RSFT         0x00E5  /* Right Shift */
#define KC_RIGHT_SHIFT  KC_RSFT
#define KC_RALT         0x00E6  /* Right Alt */
#define KC_RIGHT_ALT    KC_RALT
#define KC_RGUI         0x00E7  /* Right GUI */
#define KC_RIGHT_GUI    KC_RGUI

/* 导航键 / Navigation keys */
#define KC_PSCR         0x0046  /* Print Screen */
#define KC_SCRL         0x0047  /* Scroll Lock */
#define KC_PAUS         0x0048  /* Pause */
#define KC_INS          0x0049  /* Insert */
#define KC_INSERT       KC_INS
#define KC_HOME         0x004A
#define KC_PGUP         0x004B  /* Page Up */
#define KC_PAGE_UP      KC_PGUP
#define KC_DEL          0x004C  /* Delete */
#define KC_DELETE       KC_DEL
#define KC_END          0x004D
#define KC_PGDN         0x004E  /* Page Down */
#define KC_PAGE_DOWN    KC_PGDN
#define KC_RGHT         0x004F  /* Right Arrow */
#define KC_RIGHT        KC_RGHT
#define KC_LEFT         0x0050
#define KC_DOWN         0x0051
#define KC_UP           0x0052

/* ---- 修饰键组合码 / Modifier Combos ---- */
/*
 * 编码方式: 0x0100 | (modifier_bits << 8) | basic_keycode
 * Encoding: 0x0100 | (modifier_bits << 8) | basic_keycode
 *
 * modifier_bits: bit0=LCtrl, bit1=LShift, bit2=LAlt, bit3=LGUI,
 *                bit4=RCtrl, bit5=RShift, bit6=RAlt, bit7=RGUI
 */
#define MOD_LCTL        (1 << 0)
#define MOD_LSFT        (1 << 1)
#define MOD_LALT        (1 << 2)
#define MOD_LGUI        (1 << 3)
#define MOD_RCTL        (1 << 4)
#define MOD_RSFT        (1 << 5)
#define MOD_RALT        (1 << 6)
#define MOD_RGUI        (1 << 7)

/* 常用组合键 / Common combos */
#define LCTL(kc)        (0x0100 | ((MOD_LCTL) << 8) | ((kc) & 0xFF))
#define LSFT(kc)        (0x0100 | ((MOD_LSFT) << 8) | ((kc) & 0xFF))
#define LALT(kc)        (0x0100 | ((MOD_LALT) << 8) | ((kc) & 0xFF))
#define LGUI(kc)        (0x0100 | ((MOD_LGUI) << 8) | ((kc) & 0xFF))
#define RCTL(kc)        (0x0100 | ((MOD_RCTL) << 8) | ((kc) & 0xFF))
#define RSFT(kc)        (0x0100 | ((MOD_RSFT) << 8) | ((kc) & 0xFF))
#define RALT(kc)        (0x0100 | ((MOD_RALT) << 8) | ((kc) & 0xFF))
#define RGUI(kc)        (0x0100 | ((MOD_RGUI) << 8) | ((kc) & 0xFF))

/* ---- 层操作键码 / Layer Operation Keycodes ---- */
/*
 * 0x4000 | (layer << 8) | op_type
 *
 * op_type:
 *   0x00 = MO(layer)    - 按住激活层 / Hold to activate layer
 *   0x01 = TG(layer)    - 切换层 / Toggle layer
 *   0x02 = TO(layer)    - 跳转到层 / Jump to layer
 *   0x03 = LT(layer,kc) - 按住=层, 轻按=键码 / Hold=layer, tap=keycode
 *   0x04 = OSL(layer)   - 单次激活层 / One-shot layer
 *
 * 注意: LT() 需要额外存储键码, 此处简化为 layer 编码
 * Note: LT() needs extra keycode storage, simplified here to layer encoding
 */
#define LAYER_OP_MO     0x00
#define LAYER_OP_TG     0x01
#define LAYER_OP_TO     0x02
#define LAYER_OP_LT     0x03
#define LAYER_OP_OSL    0x04

#define MO(layer)       (0x4000 | (((layer) & 0x0F) << 8) | LAYER_OP_MO)
#define TG(layer)       (0x4000 | (((layer) & 0x0F) << 8) | LAYER_OP_TG)
#define TO(layer)       (0x4000 | (((layer) & 0x0F) << 8) | LAYER_OP_TO)
#define OSL(layer)      (0x4000 | (((layer) & 0x0F) << 8) | LAYER_OP_OSL)

/* LT(layer, keycode) - 使用特殊编码, 键码存在 keymap 中
 * LT(layer, keycode) - special encoding, keycode stored in keymap */
#define LT(layer, kc)   (0x4100 | (((layer) & 0x0F) << 8) | ((kc) & 0xFF))

/* ---- 多媒体/消费者控制键码 / Consumer Control Keycodes ---- */
/*
 * 0x7E00 | consumer_usage_id
 * 映射到 HID Consumer Page (0x0C) 的 Usage ID
 */
#define KC_MUTE         (0x7E00 | 0x00E2)  /* Mute / 静音 */
#define KC_VOL_UP       (0x7E00 | 0x00E9)  /* Volume Up / 音量+ */
#define KC_VOLU         KC_VOL_UP
#define KC_VOL_DOWN     (0x7E00 | 0x00EA)  /* Volume Down / 音量- */
#define KC_VOLD         KC_VOL_DOWN
#define KC_MPLY         (0x7E00 | 0x00CD)  /* Play/Pause / 播放暂停 */
#define KC_MEDIA_PLAY_PAUSE KC_MPLY
#define KC_MNXT         (0x7E00 | 0x00B5)  /* Next Track / 下一曲 */
#define KC_MEDIA_NEXT_TRACK KC_MNXT
#define KC_MPRV         (0x7E00 | 0x00B6)  /* Previous Track / 上一曲 */
#define KC_MEDIA_PREV_TRACK KC_MPRV
#define KC_MSTP         (0x7E00 | 0x00B7)  /* Stop / 停止 */

/* ---- 系统控制键码 / System Control Keycodes ---- */
#define KC_PWR          0x7F00 | 0x0081  /* Power / 电源 */
#define KC_SLEP         0x7F00 | 0x0082  /* Sleep / 睡眠 */
#define KC_WAKE         0x7F00 | 0x0083  /* Wake / 唤醒 */

/* ---- FN 功能键 / FN Keys ---- */
#define FN0             0x7000
#define FN1             0x7001
/* ... FN2-FN31 类似定义 / FN2-FN31 defined similarly */
#define FN_MAX          32

/* ========== 键码分类宏 / Keycode Classification Macros ========== */

#define IS_BASIC_KEYCODE(kc)    ((kc) >= 0x0004 && (kc) <= 0x00A4)
#define IS_MODIFIER(kc)         ((kc) >= 0x00E0 && (kc) <= 0x00E7)
#define IS_MOD_COMBO(kc)        (((kc) & 0xF000) == 0x0000 && ((kc) & 0x0100))
#define IS_LAYER_OP(kc)         (((kc) & 0xF000) == 0x4000)
#define IS_CONSUMER(kc)         (((kc) & 0xFF00) == 0x7E00)
#define IS_SYSTEM(kc)           (((kc) & 0xFF00) == 0x7F00)
#define IS_FN_KEY(kc)           (((kc) & 0xFFF0) == 0x7000)

/* 提取层操作参数 / Extract layer operation parameters */
#define LAYER_OP_GET_LAYER(kc)  (((kc) >> 8) & 0x0F)
#define LAYER_OP_GET_TYPE(kc)   ((kc) & 0xFF)
#define LT_GET_KEYCODE(kc)     ((kc) & 0xFF)

/* 提取修饰键位 / Extract modifier bits from combo keycode */
#define MOD_COMBO_GET_MODS(kc)  (((kc) >> 8) & 0xFF)
#define MOD_COMBO_GET_KC(kc)   ((kc) & 0xFF)

/* ========== 按键记录结构 / Key Record Structure ========== */
typedef struct {
    uint8_t  row;       /* 矩阵行号 / Matrix row */
    uint8_t  col;       /* 矩阵列号 / Matrix col */
    uint16_t keycode;   /* 键码 / Keycode */
    bool     pressed;   /* 按下状态 / Pressed state */
} keyrecord_t;

/* ========== 公共接口 / Public API ========== */

/**
 * @brief 初始化键位映射 / Initialize keymap
 */
void keymap_init(void);

/**
 * @brief 获取指定层、行、列的键码 / Get keycode for layer, row, col
 * @param layer 当前层
 * @param row 行号
 * @param col 列号
 * @return 16-bit 键码
 *
 * 如果当前层为 KC_TRNS, 自动回退到下层
 * If current layer is KC_TRNS, fall through to lower layer
 */
uint16_t keymap_get_keycode(uint8_t layer, uint8_t row, uint8_t col);

/**
 * @brief 处理单个按键事件 / Process a single key event
 * @param record 按键记录 (包含行/列/键码/按下状态)
 */
void process_record(keyrecord_t *record);

/* ========== 层操作接口 / Layer Operation API ========== */

/**
 * @brief 激活指定层 / Activate a layer
 */
void layer_on(uint8_t layer);

/**
 * @brief 关闭指定层 / Deactivate a layer
 */
void layer_off(uint8_t layer);

/**
 * @brief 跳转到指定层(关闭其他层) / Move to layer (deactivate others)
 */
void layer_move(uint8_t layer);

/**
 * @brief 检查层是否激活 / Check if layer is active
 */
bool layer_state_is(uint8_t layer);

/**
 * @brief 设置层状态 (供外部模块调用) / Set layer state (for external modules)
 */
void layer_state_set(uint8_t state);

/**
 * @brief 用户自定义按键处理回调 / User callback for custom key processing
 *        返回 true 表示已处理, 不再继续默认处理
 *        Return true if handled, skip default processing
 */
bool process_record_user(keyrecord_t *record);

#endif /* __KEYMAP_CORE_H__ */
