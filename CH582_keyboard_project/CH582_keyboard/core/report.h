/**
 * @file report.h
 * @brief HID 报告分发模块 - HID Report Dispatcher
 *
 * 根据当前通信协议 (USB/BLE/2.4G) 将 HID 报告路由到对应的协议层
 * Routes HID reports to the corresponding protocol layer based on active communication mode
 */

#ifndef __REPORT_H__
#define __REPORT_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== 协议类型枚举 / Protocol Type Enum ========== */
typedef enum {
    PROTO_USB   = 0,    /* USB 有线模式 / USB wired mode */
    PROTO_BLE   = 1,    /* BLE 蓝牙模式 / Bluetooth Low Energy */
    PROTO_RF2G4 = 2,    /* 2.4G 无线模式 / 2.4GHz wireless mode */
    PROTO_COUNT = 3     /* 协议总数 / Total protocols */
} protocol_t;

/* ========== 报告发送状态 / Report Send Status ========== */
typedef enum {
    REPORT_OK       = 0,    /* 发送成功 / Send successful */
    REPORT_BUSY     = 1,    /* 总线忙 / Bus busy */
    REPORT_ERROR    = 2,    /* 发送错误 / Send error */
    REPORT_TIMEOUT  = 3,    /* 发送超时 / Send timeout */
} report_status_t;

/* ========== 公共接口 / Public API ========== */

/**
 * @brief 初始化报告分发模块 / Initialize report dispatcher
 */
void report_init(void);

/**
 * @brief 发送所有待发的 HID 报告 / Send all pending HID reports
 *
 * 根据当前活跃协议, 将键盘报告、消费者报告、系统报告发送到对应接口
 * Based on active protocol, sends keyboard, consumer, and system reports
 *
 * @return REPORT_OK 成功 / if successful
 */
report_status_t report_send(void);

/**
 * @brief 设置当前通信协议 / Set current communication protocol
 * @param proto 目标协议
 *
 * 切换协议时会发送一次空报告(释放所有按键), 防止"卡键"
 * Switching protocol sends an empty report first to prevent "stuck keys"
 */
void report_set_protocol(protocol_t proto);

/**
 * @brief 获取当前通信协议 / Get current communication protocol
 * @return 当前协议枚举值
 */
protocol_t report_get_protocol(void);

/**
 * @brief 获取上次报告发送状态 / Get last report send status
 */
report_status_t report_get_last_status(void);

/**
 * @brief 检查 USB 是否已连接 / Check if USB is connected
 * @return true USB 已枚举 / USB enumerated
 */
bool report_usb_connected(void);

/**
 * @brief 检查 BLE 是否已连接 / Check if BLE is connected
 * @return true BLE 已配对连接 / BLE paired and connected
 */
bool report_ble_connected(void);

/**
 * @brief 检查 2.4G 是否已连接 / Check if 2.4G is connected
 * @return true 2.4G 已配对 / 2.4G paired
 */
bool report_rf_connected(void);

#endif /* __REPORT_H__ */
