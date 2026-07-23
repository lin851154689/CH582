/**
 * @file ble.h
 * @brief 蓝牙低功耗 HID 协议层 - BLE HID Protocol Layer
 *
 * 基于 WCH BLE5.3 协议栈的 BLE HID Peripheral 实现
 * BLE HID Peripheral implementation based on WCH BLE5.3 stack
 *
 * 支持: 多设备配对(最多3个), 电池电量上报, 模式切换
 * Supports: multi-device pairing (up to 3), battery level reporting, mode switching
 */

#ifndef __BLE_HID_H__
#define __BLE_HID_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== BLE 配置 / BLE Configuration ========== */
#define BLE_MAX_PROFILE_COUNT       3     /* 最多保存 3 个配对设备 */
#define BLE_ADV_INTERVAL_MS         50    /* 广播间隔 (ms) */
#define BLE_CONN_INTERVAL_MS        7     /* 连接间隔 (ms) - 低延迟 */
#define BLE_DEVICE_NAME             "CH582 Keyboard"

/* ========== BLE HID Report ID / BLE HID 报告 ID ========== */
#define BLE_REPORT_ID_KEYBOARD      1
#define BLE_REPORT_ID_CONSUMER      2
#define BLE_REPORT_ID_MOUSE         3    /* 预留鼠标报告 */
#define BLE_REPORT_ID_SYSTEM        4

/* ========== BLE 状态枚举 / BLE State Enum ========== */
typedef enum {
    BLE_STATE_IDLE = 0,          /* 未初始化 / Not initialized */
    BLE_STATE_ADVERTISING,       /* 广播中 / Advertising */
    BLE_STATE_CONNECTED,         /* 已连接 / Connected */
    BLE_STATE_BONDED,            /* 已绑定 / Bonded */
    BLE_STATE_DISCONNECTING,     /* 断开中 / Disconnecting */
} ble_state_t;

/* ========== BLE 设备配置 / BLE Device Profile ========== */
typedef struct {
    uint8_t  addr[6];            /* 设备地址 / Device address */
    uint8_t  addr_type;          /* 地址类型 / Address type */
    bool     bonded;             /* 是否已绑定 / Is bonded */
    uint8_t  slot;               /* 配置槽位 (0-2) / Profile slot */
} ble_profile_t;

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化 BLE 外设 / Initialize BLE peripheral
 * 配置 BLE 协议栈, 注册 HID 服务, 启动广播
 * Configure BLE stack, register HID service, start advertising
 *
 * TODO: 需要集成 WCH 无线库 (libISP582.a)
 * TODO: Requires integration with WCH wireless library (libISP582.a)
 */
void ble_init(void);

/**
 * @brief BLE 任务处理 (在主循环中调用) / BLE task handler (call in main loop)
 * 处理 BLE 事件, 维护连接状态
 * Process BLE events, maintain connection state
 */
void ble_task(void);

/**
 * @brief 发送 BLE 键盘 HID 报告 / Send BLE keyboard HID report
 * @param modifier 修饰键位图 / Modifier bitmap
 * @param keys     按键数组 (6 bytes) / Key array
 * @return 0 = 成功, -1 = 未连接
 */
int ble_send_keyboard_report(uint8_t modifier, const uint8_t *keys);

/**
 * @brief 发送 BLE 多媒体 HID 报告 / Send BLE consumer control report
 * @param usage_code HID Consumer Usage Code
 * @return 0 = 成功, -1 = 未连接
 */
int ble_send_consumer_report(uint16_t usage_code);

/**
 * @brief 发送 BLE 系统控制报告 / Send BLE system control report
 * @param usage_code 系统控制代码 (如 Power/Sleep/Wake)
 * @return 0 = 成功, -1 = 未连接
 */
int ble_send_system_report(uint8_t usage_code);

/**
 * @brief 检查 BLE 是否已连接 / Check if BLE is connected
 */
bool ble_is_connected(void);

/**
 * @brief 获取 BLE 当前状态 / Get current BLE state
 */
ble_state_t ble_get_state(void);

/**
 * @brief 开始广播 / Start advertising
 * @param slot 配对槽位 (0-2), 0xFF = 新设备配对
 */
void ble_advertise_start(uint8_t slot);

/**
 * @brief 停止广播 / Stop advertising
 */
void ble_advertise_stop(void);

/**
 * @brief 断开当前 BLE 连接 / Disconnect current BLE connection
 */
void ble_disconnect(void);

/**
 * @brief 切换到指定配对设备 / Switch to specified paired device
 * @param slot 配对槽位 (0-2)
 */
void ble_switch_profile(uint8_t slot);

/**
 * @brief 删除指定配对信息 / Delete pairing info for slot
 * @param slot 配对槽位 (0-2)
 */
void ble_unpair(uint8_t slot);

/**
 * @brief 上报电池电量 / Report battery level
 * @param percentage 电池百分比 (0-100)
 */
void ble_report_battery_level(uint8_t percentage);

/**
 * @brief 获取当前活动的配对槽位 / Get active profile slot
 * @return 当前槽位 (0-2)
 */
uint8_t ble_get_active_profile(void);

#endif /* __BLE_HID_H__ */
