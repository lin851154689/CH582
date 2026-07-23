/**
 * @file usb.h
 * @brief USB HID Device Protocol Interface
 *
 * USB HID keyboard + consumer device implementation
 * for CH582 internal USB PHY (PA11=D+, PA12=D-).
 */

#ifndef __USB_H__
#define __USB_H__

#include <stdint.h>

/* ============================================================
 * USB Device State
 * ============================================================ */
typedef enum {
    USB_STATE_DEFAULT = 0,
    USB_STATE_ADDRESS,
    USB_STATE_CONFIGURED,
    USB_STATE_SUSPEND
} usb_state_t;

/* ============================================================
 * Interface Functions
 * ============================================================ */

/**
 * @brief Initialize USB device hardware and protocol stack
 *
 * Configures PA11/PA12 for USB function, sets up endpoints,
 * and enables USB interrupt.
 */
void usb_init(void);

/**
 * @brief USB interrupt handler
 *
 * Must be called from the USB ISR. Handles:
 *   - Bus reset
 *   - Setup packets (enumeration)
 *   - IN/OUT transfers
 *   - Suspend/resume
 */
void usb_isr(void);

/**
 * @brief Get current USB device state
 */
usb_state_t usb_get_state(void);

/**
 * @brief Check if USB is configured and ready to send reports
 */
uint8_t usb_is_ready(void);

/**
 * @brief Send a HID report via the appropriate endpoint
 *
 * @param report_id  Report ID (REPORT_ID_KEYBOARD or REPORT_ID_CONSUMER)
 * @param data       Pointer to report data
 * @param len        Report length in bytes
 * @return 0 on success, -1 if not configured or busy
 */
int usb_send_report(uint8_t report_id, const uint8_t *data, uint8_t len);

/**
 * @brief Check if a HID report request from host is pending
 */
uint8_t usb_hid_get_report_pending(void);

#endif /* __USB_H__ */
