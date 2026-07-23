/**
 * @file keymap.c
 * @brief Keymap Lookup Implementation
 *
 * Maps (row, col) positions to HID keycodes using the keymap
 * tables defined in config/keymap.h.
 *
 * Supports multiple layers with transparency fallthrough.
 */

#include "keymap.h"
#include "../config/keymap.h"
#include "../driver/board_config.h"

/* ============================================================
 * Keymap Tables (instantiated from macros in config/keymap.h)
 * ============================================================ */

static const uint16_t keymap_base[MATRIX_ROWS][MATRIX_COLS] = KEYMAP_BASE;
static const uint16_t keymap_fn[MATRIX_ROWS][MATRIX_COLS] = KEYMAP_FN;
static const uint16_t keymap_media[MATRIX_ROWS][MATRIX_COLS] = KEYMAP_MEDIA;
static const uint16_t keymap_system[MATRIX_ROWS][MATRIX_COLS] = KEYMAP_SYSTEM;

/* Layer table pointer array */
static const uint16_t (* const keymaps[LAYER_COUNT])[MATRIX_COLS] = {
    [L_BASE]   = keymap_base,
    [L_FN]     = keymap_fn,
    [L_MEDIA]  = keymap_media,
    [L_SYSTEM] = keymap_system
};

/* ============================================================
 * Layer State
 * ============================================================ */

/* Active layer bitmask (supports simultaneous layers) */
static uint8_t active_layer_mask = (1 << L_BASE);

/* FN key hold state */
static uint8_t fn_held = 0;

/* ============================================================
 * keymap_key_to_keycode
 *
 * Walk layers from top to bottom, return first non-transparent key.
 * ============================================================ */
uint16_t keymap_key_to_keycode(uint8_t row, uint8_t col)
{
    if (row >= MATRIX_ROWS || col >= MATRIX_COLS) {
        return KC_NO;
    }

    /* Walk from highest active layer down to base */
    for (int layer = LAYER_COUNT - 1; layer >= 0; layer--) {
        if (active_layer_mask & (1 << layer)) {
            uint16_t keycode = keymaps[layer][row][col];
            if (keycode != KC_TRNS) {
                return keycode;
            }
        }
    }

    /* Fallback to base layer */
    return keymap_base[row][col];
}

/* ============================================================
 * Layer Control
 * ============================================================ */

void keymap_set_layer(uint8_t layer)
{
    if (layer < LAYER_COUNT) {
        active_layer_mask |= (1 << layer);
    }
}

void keymap_clear_layer(uint8_t layer)
{
    if (layer < LAYER_COUNT) {
        active_layer_mask &= ~(1 << layer);
    }
}

uint8_t keymap_get_layer(void)
{
    /* Return the highest active layer */
    for (int layer = LAYER_COUNT - 1; layer >= 0; layer--) {
        if (active_layer_mask & (1 << layer)) {
            return layer;
        }
    }
    return L_BASE;
}

uint8_t keymap_layer_active(uint8_t layer)
{
    if (layer < LAYER_COUNT) {
        return (active_layer_mask & (1 << layer)) ? 1 : 0;
    }
    return 0;
}

/**
 * @brief Process layer keys (MO, TO, TG)
 *
 * Called when a layer key press/release is detected.
 * MO(layer): activate while held
 * TO(layer): switch to layer
 * TG(layer): toggle layer
 */
void keymap_process_layer_key(uint16_t keycode, uint8_t pressed)
{
    uint8_t target_layer;

    if ((keycode & 0xF000) == QK_LAYER_TAP_BASE) {
        /* MO(layer) — momentary, active while held */
        target_layer = LAYER_FROM_KC(keycode);
        if (pressed) {
            keymap_set_layer(target_layer);
        } else {
            keymap_clear_layer(target_layer);
        }
    } else if ((keycode & 0xFF00) == 0x5200) {
        /* TO(layer) — switch to layer on press */
        if (pressed) {
            target_layer = LAYER_FROM_KC(keycode);
            active_layer_mask = (1 << target_layer);
            /* Always keep base layer */
            active_layer_mask |= (1 << L_BASE);
        }
    } else if ((keycode & 0xFF00) == 0x5300) {
        /* TG(layer) — toggle on press */
        if (pressed) {
            target_layer = LAYER_FROM_KC(keycode);
            if (active_layer_mask & (1 << target_layer)) {
                keymap_clear_layer(target_layer);
            } else {
                keymap_set_layer(target_layer);
            }
        }
    }
}

/* Legacy FN support */
void keymap_fn_update(uint8_t pressed)
{
    fn_held = pressed;
    if (pressed) {
        keymap_set_layer(L_FN);
    } else {
        keymap_clear_layer(L_FN);
    }
}

uint8_t keymap_fn_is_held(void)
{
    return fn_held;
}
