/**
 * @file matrix.h
 * @brief Keyboard Matrix Scanning Interface
 *
 * Provides matrix scanning for the 6x7 key matrix.
 * Uses row-drive / column-read method with software debounce.
 */

#ifndef __MATRIX_H__
#define __MATRIX_H__

#include <stdint.h>

/* Maximum number of simultaneously pressed keys for report */
#define MAX_KEY_REPORT    6

/**
 * @brief Initialize matrix GPIO pins
 *
 * Configures row pins as outputs (default HIGH)
 * and column pins as inputs with pull-up.
 */
void matrix_init(void);

/**
 * @brief Scan the key matrix (call periodically, e.g., every 1ms)
 *
 * Drives each row LOW in sequence, reads all column inputs,
 * applies debounce filtering, and stores the result.
 *
 * @return 1 if key state changed since last scan, 0 otherwise
 */
uint8_t matrix_scan(void);

/**
 * @brief Check if a specific key is currently pressed
 *
 * @param row  Row index (0-5)
 * @param col  Column index (0-6)
 * @return 1 if pressed, 0 if released
 */
uint8_t matrix_key_pressed(uint8_t row, uint8_t col);

/**
 * @brief Get the full matrix state as a bitmask
 *
 * Returns a 42-bit bitmask where bit N = row*7+col.
 * Bit = 1 means key pressed.
 *
 * @return 64-bit bitmask of all key states
 */
uint64_t matrix_get_state(void);

/**
 * @brief Get the previous matrix state (before last scan)
 *
 * Useful for edge detection (press/release events).
 *
 * @return 64-bit bitmask of previous key states
 */
uint64_t matrix_get_prev_state(void);

/**
 * @brief Update debounce timer (call from SysTick ISR every 1ms)
 */
void matrix_timer_tick(void);

#endif /* __MATRIX_H__ */
