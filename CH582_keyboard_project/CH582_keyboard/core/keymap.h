/**
 * @file core/keymap.h
 * @brief Keymap lookup interface
 */

#ifndef __CORE_KEYMAP_H__
#define __CORE_KEYMAP_H__

#include <stdint.h>

/**
 * @brief Get the keycode for a matrix position
 *
 * Walks layers from top to bottom, returns first non-transparent key.
 *
 * @param row  Row index (0-5)
 * @param col  Column index (0-6)
 * @return 16-bit keycode (see config/keymap.h for encoding)
 */
uint16_t keymap_key_to_keycode(uint8_t row, uint8_t col);

/**
 * @brief Activate a layer
 */
void keymap_set_layer(uint8_t layer);

/**
 * @brief Deactivate a layer
 */
void keymap_clear_layer(uint8_t layer);

/**
 * @brief Get the highest active layer
 */
uint8_t keymap_get_layer(void);

/**
 * @brief Check if a specific layer is active
 */
uint8_t keymap_layer_active(uint8_t layer);

/**
 * @brief Process layer key (MO/TO/TG) press/release
 */
void keymap_process_layer_key(uint16_t keycode, uint8_t pressed);

/**
 * @brief Update FN key hold state (legacy API)
 */
void keymap_fn_update(uint8_t pressed);

/**
 * @brief Check if FN key is currently held (legacy API)
 */
uint8_t keymap_fn_is_held(void);

#endif /* __CORE_KEYMAP_H__ */
