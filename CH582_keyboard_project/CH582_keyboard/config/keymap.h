/**
 * @file config/keymap.h
 * @brief QMK-style Keymap Definitions for CH582 Keyboard
 *
 * 6x7 matrix, 42 positions, 39 active keys + 3 spare.
 * 4 layers: Base / Fn / Media / System
 *
 * Keycode encoding (16-bit):
 *   0x0000           = KC_NO (no key / unused)
 *   0x0001           = KC_TRNS (transparent, fall through to lower layer)
 *   0x0004 - 0x00E7  = Keyboard/Keypad Usage Page (0x07)
 *   0x01xx           = Consumer Usage Page (0x0C), xx = usage code
 *   0x4xxx           = Layer tap / momentary (QK_LAYER_TAP_BASE)
 *   0x52xx           = Layer toggle TO(xx)
 *   0x53xx           = Layer toggle TG(xx)
 *   0x70xx           = RGB control
 *   0x71xx           = Output mode switching
 *   0x72xx           = BLE pairing
 */

#ifndef __CONFIG_KEYMAP_H__
#define __CONFIG_KEYMAP_H__

#include <stdint.h>
#include "../driver/board_config.h"   /* MATRIX_ROWS, MATRIX_COLS */

/* ============================================================
 * Keyboard/Keypad Usage Page (0x07)
 * ============================================================ */
#define KC_NO           0x0000
#define KC_TRNS         0x0001    /* Transparent - fall through to lower layer */
#define _______         KC_TRNS
#define XXXXXXX         KC_NO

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

#define KC_ENT          0x0028
#define KC_ESC          0x0029
#define KC_BSPC         0x002A
#define KC_TAB          0x002B
#define KC_SPC          0x002C
#define KC_MINS         0x002D
#define KC_EQL          0x002E
#define KC_LBRC         0x002F
#define KC_RBRC         0x0030
#define KC_BSLS         0x0031
#define KC_SCLN         0x0033
#define KC_QUOT         0x0034
#define KC_GRV          0x0035
#define KC_COMM         0x0036
#define KC_DOT          0x0037
#define KC_SLSH         0x0038
#define KC_CAPS         0x0039

/* Function keys F1-F12 */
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

/* Navigation */
#define KC_PSCR         0x0046
#define KC_SLCK         0x0047
#define KC_PAUS         0x0048
#define KC_INS          0x0049
#define KC_HOME         0x004A
#define KC_PGUP         0x004B
#define KC_DEL          0x004C
#define KC_END          0x004D
#define KC_PGDN         0x004E
#define KC_RGHT         0x004F
#define KC_LEFT         0x0050
#define KC_DOWN         0x0051
#define KC_UP           0x0052

/* Modifier keys (0xE0-0xE7, maps directly to HID modifier bitmap) */
#define KC_LCTL         0x00E0
#define KC_LSFT         0x00E1
#define KC_LALT         0x00E2
#define KC_LGUI         0x00E3
#define KC_RCTL         0x00E4
#define KC_RSFT         0x00E5
#define KC_RALT         0x00E6
#define KC_RGUI         0x00E7

/* ============================================================
 * Consumer Usage Page (0x0C)
 * 与 keymap_core.h 保持一致: 前缀 0x7E00
 * Consistent with keymap_core.h: prefix 0x7E00
 * ============================================================ */
#ifndef KC_MUTE  /* 防止与 keymap_core.h 重复定义 */
#define CONSUMER_PREFIX     0x7E00
#define KC_MUTE             (CONSUMER_PREFIX | 0x00E2)
#define KC_VOLU             (CONSUMER_PREFIX | 0x00E9)
#define KC_VOLD             (CONSUMER_PREFIX | 0x00EA)
#define KC_MPLY             (CONSUMER_PREFIX | 0x00CD)
#define KC_MNXT             (CONSUMER_PREFIX | 0x00B5)
#define KC_MPRV             (CONSUMER_PREFIX | 0x00B6)
#define KC_MSTP             (CONSUMER_PREFIX | 0x00B7)
#endif

/* ============================================================
 * Layer Switching Keycodes
 * 与 keymap_core.h 保持一致, 避免重定义
 * Consistent with keymap_core.h to avoid redefinition
 * ============================================================ */
#ifndef MO  /* 如果 keymap_core.h 已定义则跳过 */
#define QK_LAYER_TAP_BASE   0x4000
#define MO(layer)           (QK_LAYER_TAP_BASE | ((layer) << 8))
#define TO(layer)           (0x5200 | ((layer) << 8))
#define TG(layer)           (0x5300 | ((layer) << 8))
#endif

#define MO_FN               MO(1)
#define MO_MEDIA            MO(2)
#define TO_SYS              TO(3)

/* ============================================================
 * RGB Control (placeholder)
 * ============================================================ */
#define RGB_TOG         0x7001
#define RGB_MOD         0x7002
#define RGB_HUI         0x7003
#define RGB_HUD         0x7004
#define RGB_SAI         0x7005
#define RGB_SAD         0x7006
#define RGB_VAI         0x7007
#define RGB_VAD         0x7008

/* ============================================================
 * Output Mode Switching (placeholder)
 * ============================================================ */
#define OUT_USB         0x7101
#define OUT_BLE         0x7102
#define OUT_RF          0x7103
#define OUT_AUTO        0x7100

/* ============================================================
 * BLE Pairing (placeholder)
 * ============================================================ */
#define BT_PRF1         0x7201
#define BT_PRF2         0x7202
#define BT_PRF3         0x7203
#define BT_CLR          0x7204

/* ============================================================
 * Utility Macros for Keycode Classification
 * ============================================================ */
#define IS_CONSUMER(kc)     (((kc) & 0xFF00) == 0x7E00)
#define IS_MODIFIER(kc)     ((kc) >= 0x00E0 && (kc) <= 0x00E7)
#define IS_LAYER_KEY(kc)    (((kc) & 0xF000) == QK_LAYER_TAP_BASE || \
                             ((kc) & 0xFF00) == 0x5200 || \
                             ((kc) & 0xFF00) == 0x5300)
#define IS_RGB_KEY(kc)      (((kc) & 0xFF00) == 0x7000)
#define IS_OUTPUT_KEY(kc)   (((kc) & 0xFF00) == 0x7100)
#define CONSUMER_USAGE(kc)  ((uint8_t)((kc) & 0x00FF))
#define MODIFIER_BIT(kc)    (1 << ((kc) - 0x00E0))
#define LAYER_FROM_KC(kc)   (((kc) >> 8) & 0x0F)

/* ============================================================
 * Layer Definitions
 * ============================================================ */
enum layers {
    L_BASE = 0,
    L_FN,
    L_MEDIA,
    L_SYSTEM
};
#define LAYER_COUNT     4

/* ============================================================
 * Keymap Tables (6 rows x 7 columns)
 *
 * Physical layout (39 active + 3 spare):
 * Row0:  ESC   1    2    3    4    5    6
 * Row1:  TAB   Q    W    E    R    T    Y
 * Row2:  CAPS  A    S    D    F    G    H
 * Row3:  LSFT  Z    X    C    V    B    N
 * Row4:  LCTL  LGUI LALT  SPC  SPC ENT  BSPC
 * Row5:  FN1   --   --  MEDIA COMM DOT  SLSH
 *
 * Note: Row4C3+R4C4 share Space (dual column)
 *       Row5C1+C2 are KC_NO (spare positions)
 * ============================================================ */

/* Layer 0: Base QWERTY */
#define KEYMAP_BASE { \
    /*         C0      C1      C2      C3      C4      C5      C6    */ \
    /* R0 */ { KC_Q,    KC_W,   KC_E,   KC_R,   KC_T,   KC_Y,   KC_MUTE}, \
    /* R1 */ { KC_A,    KC_S,   KC_D,   KC_F,   KC_G,   KC_H,   KC_ENT }, \
    /* R2 */ { KC_Z,    KC_X,   KC_C,   KC_V,   KC_B,   KC_N,   KC_BSPC}, \
    /* R3 */ { KC_LSFT, KC_LCTL,KC_LGUI,KC_LALT,KC_SPC, KC_RALT,KC_RSFT}, \
    /* R4 */ { KC_ESC,  KC_TAB, KC_CAPS,MO_FN,  KC_DEL, KC_RCTL,KC_NO  }, \
    /* R5 */ { KC_I,    KC_O,   KC_P,   KC_J,   KC_K,   KC_NO,  KC_NO  }  \
}

/* Layer 1: Fn */
#define KEYMAP_FN { \
    /*         C0      C1      C2      C3      C4      C5      C6    */ \
    /* R0 */ { KC_GRV,  KC_F1,  KC_F2,  KC_F3,  KC_F4,  KC_F5,  KC_F6  }, \
    /* R1 */ { _______, KC_7,   KC_8,   KC_9,   KC_0,   KC_MINS,KC_EQL }, \
    /* R2 */ { _______, KC_F7,  KC_F8,  KC_F9,  KC_F10, KC_F11, KC_F12 }, \
    /* R3 */ { _______, KC_INS, KC_HOME,KC_PGUP,KC_END, KC_DEL, KC_PGDN}, \
    /* R4 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R5 */ { _______, KC_NO,  KC_NO,  _______,KC_LEFT,KC_UP,  KC_RGHT}  \
}

/* Layer 2: Media */
#define KEYMAP_MEDIA { \
    /*         C0      C1      C2      C3      C4      C5      C6    */ \
    /* R0 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R1 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R2 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R3 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R4 */ { _______, _______,_______,KC_MPLY,KC_MPLY,KC_MUTE,_______}, \
    /* R5 */ { _______, KC_NO,  KC_NO,  _______,KC_MPRV,KC_VOLD,KC_MNXT}  \
}

/* Layer 3: System (RGB + Output) */
#define KEYMAP_SYSTEM { \
    /*         C0      C1      C2      C3      C4      C5      C6    */ \
    /* R0 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R1 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R2 */ { _______, _______,_______,_______,_______,_______,_______}, \
    /* R3 */ { _______, RGB_TOG,RGB_MOD,RGB_HUI,RGB_SAI,RGB_VAI,_______}, \
    /* R4 */ { _______, OUT_USB,OUT_BLE,OUT_RF, _______,_______,_______}, \
    /* R5 */ { _______, KC_NO,  KC_NO,  _______,RGB_HUD,RGB_SAD,RGB_VAD}  \
}

/* ============================================================
 * Per-Key LED Position Map (36 LEDs)
 *
 * Maps physical key index (row*7+col) to LED index (0-35).
 * -1 = no LED for that position.
 * 42 positions total: 39 active keys + 3 KC_NO
 *   - 36 have LEDs
 *   - 6 positions without LEDs (3 KC_NO + 3 active keys without LED)
 * ============================================================ */
#define LED_MAP { \
    /* R0: ESC  1    2    3    4    5    6   */ \
     0,  1,  2,  3,  4,  5,  6, \
    /* R1: TAB  Q    W    E    R    T    Y   */ \
     7,  8,  9, 10, 11, 12, 13, \
    /* R2: CAPS A    S    D    F    G    H   */ \
    14, 15, 16, 17, 18, 19, 20, \
    /* R3: LSFT Z    X    C    V    B    N   */ \
    21, 22, 23, 24, 25, 26, 27, \
    /* R4: LCTL LGUI LALT SPC  SPC  ENT  BSPC */ \
    28, 29, 30, 31, 31, 32, 33, \
    /* R5: FN1  --   --  MEDIA COMM DOT SLSH */ \
    34, -1, -1, 35, -1, -1, -1  \
}

#define LED_COUNT           36
#define NO_LED              (-1)

#endif /* __CONFIG_KEYMAP_H__ */
