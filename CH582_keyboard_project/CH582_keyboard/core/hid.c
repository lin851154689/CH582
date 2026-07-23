/**
 * @file hid.c
 * @brief HID Report Builder Implementation
 *
 * Constructs HID keyboard and consumer reports from keycodes.
 * Interfaces with the USB protocol layer for actual transmission.
 */

#include "hid.h"
#include "../config/keymap.h"
#include "../protocol/usb.h"
#include <string.h>

/* ============================================================
 * Internal State
 * ============================================================ */

/* Current keyboard report */
static hid_keyboard_report_t kb_report;
/* Previous report (for change detection) */
static hid_keyboard_report_t kb_report_prev;

/* Current consumer report */
static hid_consumer_report_t consumer_report;
static hid_consumer_report_t consumer_report_prev;

/* ============================================================
 * hid_init
 * ============================================================ */
void hid_init(void)
{
    hid_clear_keyboard();
    memset(&kb_report_prev, 0, sizeof(kb_report_prev));
    consumer_report.usage = 0;
    consumer_report_prev.usage = 0;
}

/* ============================================================
 * hid_clear_keyboard
 * ============================================================ */
void hid_clear_keyboard(void)
{
    kb_report.modifier = 0;
    kb_report.reserved = 0;
    memset(kb_report.keycodes, 0, sizeof(kb_report.keycodes));
}

/* ============================================================
 * hid_add_key
 * ============================================================ */
int hid_add_key(uint16_t keycode)
{
    if (keycode == KC_NO) {
        return 0; /* No-op for unused positions */
    }

    /* Check if it's a modifier key (0xE0-0xE7) */
    if (IS_MODIFIER(keycode)) {
        kb_report.modifier |= MODIFIER_BIT(keycode);
        return 0;
    }

    /* Regular key: find an empty slot in the 6KRO array */
    uint8_t usage = (uint8_t)(keycode & 0xFF);
    for (int i = 0; i < HID_KEYBOARD_MAX_KEYS; i++) {
        if (kb_report.keycodes[i] == 0x00) {
            kb_report.keycodes[i] = usage;
            return 0;
        }
        /* Avoid duplicate entries */
        if (kb_report.keycodes[i] == usage) {
            return 0;
        }
    }

    /* Report is full (6KRO limit reached) */
    /* Fill all slots with 0x01 (ErrorRollOver) per HID spec */
    memset(kb_report.keycodes, 0x01, HID_KEYBOARD_MAX_KEYS);
    return -1;
}

/* ============================================================
 * hid_send_keyboard_report
 * ============================================================ */
int hid_send_keyboard_report(void)
{
    /* Save previous for change detection */
    memcpy(&kb_report_prev, &kb_report, sizeof(hid_keyboard_report_t));

    /* Send via USB EP1 */
    return usb_send_report(REPORT_ID_KEYBOARD,
                           (uint8_t *)&kb_report,
                           HID_KEYBOARD_REPORT_SIZE);
}

/* ============================================================
 * hid_send_consumer
 * ============================================================ */
int hid_send_consumer(uint16_t usage)
{
    consumer_report.usage = usage;

    /* Send via USB EP2 */
    int ret = usb_send_report(REPORT_ID_CONSUMER,
                              (uint8_t *)&consumer_report,
                              HID_CONSUMER_REPORT_SIZE);

    memcpy(&consumer_report_prev, &consumer_report, sizeof(hid_consumer_report_t));
    return ret;
}

/* ============================================================
 * hid_release_consumer
 * ============================================================ */
int hid_release_consumer(void)
{
    consumer_report.usage = 0;

    int ret = usb_send_report(REPORT_ID_CONSUMER,
                              (uint8_t *)&consumer_report,
                              HID_CONSUMER_REPORT_SIZE);

    memcpy(&consumer_report_prev, &consumer_report, sizeof(hid_consumer_report_t));
    return ret;
}

/* ============================================================
 * Accessors
 * ============================================================ */

const hid_keyboard_report_t* hid_get_keyboard_report(void)
{
    return &kb_report;
}

const hid_consumer_report_t* hid_get_consumer_report(void)
{
    return &consumer_report;
}

uint8_t hid_keyboard_report_changed(void)
{
    return (memcmp(&kb_report, &kb_report_prev, sizeof(hid_keyboard_report_t)) != 0);
}

uint16_t hid_get_last_consumer_usage(void)
{
    return consumer_report_prev.usage;
}
