/**
 * @file hid.h
 * @brief HID Report Builder Interface
 *
 * Builds USB HID reports for keyboard and consumer controls.
 * Supports:
 *   - 6KRO Boot Keyboard report (8 bytes)
 *   - Consumer/Multimedia report (2 bytes)
 *   - NKRO report (placeholder for future)
 */

#ifndef __HID_H__
#define __HID_H__

#include <stdint.h>

/* ============================================================
 * Report Types
 * ============================================================ */
typedef enum {
    REPORT_KEYBOARD = 0,
    REPORT_CONSUMER,
    REPORT_NKRO,
    REPORT_TYPE_COUNT
} report_type_t;

/* ============================================================
 * HID Keyboard Report (Boot Protocol, 8 bytes)
 *
 * Byte 0: Modifier bitmap (Ctrl/Shift/Alt/GUI)
 * Byte 1: Reserved (0x00)
 * Byte 2-7: Up to 6 simultaneous keycodes
 * ============================================================ */
#define HID_KEYBOARD_REPORT_SIZE   8
#define HID_KEYBOARD_MAX_KEYS      6

typedef struct {
    uint8_t modifier;
    uint8_t reserved;
    uint8_t keycodes[HID_KEYBOARD_MAX_KEYS];
} hid_keyboard_report_t;

/* ============================================================
 * HID Consumer Report (2 bytes + Report ID)
 * ============================================================ */
#define HID_CONSUMER_REPORT_SIZE   2

typedef struct {
    uint16_t usage;
} hid_consumer_report_t;

/* ============================================================
 * Report ID Definitions
 * ============================================================ */
#define REPORT_ID_KEYBOARD    0x01
#define REPORT_ID_CONSUMER    0x02

/* ============================================================
 * Interface Functions
 * ============================================================ */

/**
 * @brief Initialize HID report state (all keys released)
 */
void hid_init(void);

/**
 * @brief Clear all keys from the keyboard report
 */
void hid_clear_keyboard(void);

/**
 * @brief Add a keyboard keycode to the current report
 *
 * Handles both regular keys (0x04-0xFF) and modifiers (0xE0-0xE7).
 *
 * @param keycode  HID usage code from Keyboard/Keypad page
 * @return 0 on success, -1 if report is full (6KRO limit)
 */
int hid_add_key(uint16_t keycode);

/**
 * @brief Build and send the keyboard HID report
 *
 * @return 0 on success, -1 on USB send failure
 */
int hid_send_keyboard_report(void);

/**
 * @brief Send a consumer/multimedia control report
 *
 * @param usage  Consumer usage code (e.g., 0xE2=Mute, 0xE9=Vol+)
 * @return 0 on success, -1 on USB send failure
 */
int hid_send_consumer(uint16_t usage);

/**
 * @brief Release the consumer key (send empty report)
 *
 * @return 0 on success, -1 on USB send failure
 */
int hid_release_consumer(void);

/**
 * @brief Get the current keyboard report (for USB layer)
 */
const hid_keyboard_report_t* hid_get_keyboard_report(void);

/**
 * @brief Get the current consumer report (for USB layer)
 */
const hid_consumer_report_t* hid_get_consumer_report(void);

/**
 * @brief Check if the keyboard report has changed since last send
 */
uint8_t hid_keyboard_report_changed(void);

/**
 * @brief Get the last sent consumer usage code
 */
uint16_t hid_get_last_consumer_usage(void);

#endif /* __HID_H__ */
