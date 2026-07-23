/**
 * @file report.c
 * @brief HID 报告分发实现 - HID Report Dispatcher Implementation
 *
 * 将 HID 报告路由到 USB/BLE/2.4G 对应的发送函数
 * Routes HID reports to USB/BLE/2.4G sending functions
 *
 * 注意: 本文件与 hid.h / usb.h / ble.h / rf2g4.h 的实际 API 严格对齐
 * Note: This file strictly aligns with actual APIs in hid.h / usb.h / ble.h / rf2g4.h
 */

#include "report.h"
#include "hid.h"
#include "../protocol/usb.h"
#include "../protocol/ble.h"
#include "../protocol/rf2g4.h"

#include <string.h>  /* memcpy */

/* ========== 内部状态 / Internal State ========== */

static protocol_t active_protocol = PROTO_USB;
static report_status_t last_status = REPORT_OK;

/* ========== 初始化 / Initialization ========== */

void report_init(void)
{
    active_protocol = PROTO_USB;
    last_status = REPORT_OK;
}

/* ========== 报告发送 / Report Sending ========== */

/**
 * @brief 通过 USB 发送 HID 报告 / Send HID reports via USB
 *
 * USB 使用通用报告接口 usb_send_report(report_id, data, len)
 * USB uses generic report interface usb_send_report(report_id, data, len)
 */
static report_status_t send_via_usb(void)
{
    if (!usb_is_ready()) {
        return REPORT_ERROR;
    }

    /* 发送键盘报告 (Boot Protocol, 8 字节) / Send keyboard report (Boot, 8 bytes) */
    const hid_keyboard_report_t *kb = hid_get_keyboard_report();
    if (kb) {
        int ret = usb_send_report(
            REPORT_ID_KEYBOARD,
            (const uint8_t *)kb,
            HID_KEYBOARD_REPORT_SIZE
        );
        if (ret != 0) {
            return REPORT_ERROR;
        }
    }

    /* 发送消费者控制报告 (2 字节) / Send consumer control report (2 bytes) */
    const hid_consumer_report_t *con = hid_get_consumer_report();
    if (con) {
        usb_send_report(
            REPORT_ID_CONSUMER,
            (const uint8_t *)con,
            HID_CONSUMER_REPORT_SIZE
        );
    }

    return REPORT_OK;
}

/**
 * @brief 通过 BLE 发送 HID 报告 / Send HID reports via BLE
 *
 * BLE 使用 Boot 协议 (6KRO), 不支持 NKRO
 * BLE uses Boot protocol (6KRO), NKRO not supported over BLE
 *
 * BLE API: ble_send_keyboard_report(modifier, keys)
 */
static report_status_t send_via_ble(void)
{
    if (!ble_is_connected()) {
        return REPORT_ERROR;
    }

    const hid_keyboard_report_t *kb = hid_get_keyboard_report();
    if (kb) {
        int ret = ble_send_keyboard_report(
            kb->modifier,
            kb->keycodes  /* uint8_t[6] */
        );
        if (ret != 0) {
            return REPORT_ERROR;
        }
    }

    /* 消费者控制 / Consumer control */
    const hid_consumer_report_t *con = hid_get_consumer_report();
    if (con && con->usage != 0) {
        ble_send_consumer_report(con->usage);
    }

    return REPORT_OK;
}

/**
 * @brief 通过 2.4G 发送 HID 报告 / Send HID reports via 2.4G
 *
 * 2.4G API: rf2g4_send_keyboard_report(modifier, keys)
 */
static report_status_t send_via_rf(void)
{
    if (!rf2g4_is_connected()) {
        return REPORT_ERROR;
    }

    const hid_keyboard_report_t *kb = hid_get_keyboard_report();
    if (kb) {
        int ret = rf2g4_send_keyboard_report(
            kb->modifier,
            kb->keycodes  /* uint8_t[6] */
        );
        if (ret != 0) {
            return REPORT_ERROR;
        }
    }

    /* 消费者控制 / Consumer control */
    const hid_consumer_report_t *con = hid_get_consumer_report();
    if (con && con->usage != 0) {
        rf2g4_send_consumer_report(con->usage);
    }

    return REPORT_OK;
}

/* ========== 公共发送接口 / Public Send Interface ========== */

report_status_t report_send(void)
{
    switch (active_protocol) {
        case PROTO_USB:
            last_status = send_via_usb();
            break;

        case PROTO_BLE:
            last_status = send_via_ble();
            break;

        case PROTO_RF2G4:
            last_status = send_via_rf();
            break;

        default:
            last_status = REPORT_ERROR;
            break;
    }

    return last_status;
}

/* ========== 协议切换 / Protocol Switching ========== */

void report_set_protocol(protocol_t proto)
{
    if (proto >= PROTO_COUNT) {
        return;
    }

    if (proto == active_protocol) {
        return;  /* 无变化 / No change */
    }

    /*
     * 切换前发送空报告, 释放所有按键, 防止"卡键"
     * Send empty report before switching to release all keys, prevent "stuck keys"
     */
    hid_clear_keyboard();

    /* 通过旧协议发送空报告 / Send empty report via old protocol */
    switch (active_protocol) {
        case PROTO_USB:
            send_via_usb();
            break;
        case PROTO_BLE:
            if (ble_is_connected()) {
                send_via_ble();
            }
            break;
        case PROTO_RF2G4:
            if (rf2g4_is_connected()) {
                send_via_rf();
            }
            break;
        default:
            break;
    }

    /* 切换协议 / Switch protocol */
    active_protocol = proto;
}

protocol_t report_get_protocol(void)
{
    return active_protocol;
}

report_status_t report_get_last_status(void)
{
    return last_status;
}

/* ========== 连接状态查询 / Connection Status Queries ========== */

bool report_usb_connected(void)
{
    return usb_is_ready() != 0;
}

bool report_ble_connected(void)
{
    return ble_is_connected();
}

bool report_rf_connected(void)
{
    return rf2g4_is_connected();
}
