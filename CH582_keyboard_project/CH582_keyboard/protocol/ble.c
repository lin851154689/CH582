/**
 * @file ble.c
 * @brief 蓝牙低功耗 HID 协议层实现 - BLE HID Protocol Implementation
 *
 * 基于 WCH BLE5.3 协议栈的 BLE HID Peripheral 实现
 * BLE HID Peripheral based on WCH BLE5.3 stack
 *
 * ⚠ 注意: 此模块需要 WCH 私有无线库 (libISP582.a) 才能编译
 * ⚠ Note: This module requires WCH proprietary wireless library (libISP582.a)
 */

#include "ble.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * WCH BLE SDK 头文件占位 / WCH BLE SDK header placeholders
 * 以下头文件来自 WCH BLE 例程 / Headers from WCH BLE examples
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_common.h"
  /* #include "hal.h"          */
  /* #include "ll.h"           */
  /* #include "hci.h"          */
  /* #include "l2cap.h"        */
  /* #include "gatt.h"         */
  /* #include "gattservapp.h"  */
  /* #include "gapgattserver.h" */
  /* #include "gattservapp.h"  */
  /* #include "devinfoservice.h" */
  /* #include "battservice.h"  */
  /* #include "hidkbdservice.h" */
  /* #include "hiddev.h"       */
#endif

/* ==========================================================================
 * HID Service UUID / HID 服务 UUID
 * ========================================================================== */
/* TODO: 从 WCH SDK 导入以下 UUID 定义 / Import from WCH SDK */
#define HID_SERVICE_UUID          0x1812
#define HID_INFO_CHAR_UUID        0x2A4A
#define HID_REPORT_MAP_UUID       0x2A4B
#define HID_CONTROL_POINT_UUID    0x2A4C
#define HID_REPORT_UUID           0x2A4D
#define HID_PROTOCOL_MODE_UUID    0x2A4E
#define BATTERY_SERVICE_UUID      0x180F
#define BATTERY_LEVEL_UUID        0x2A19

/* ==========================================================================
 * BLE HID 报告描述符 / BLE HID Report Descriptor
 * (与 USB 共用相同的报告格式)
 * ========================================================================== */
static const uint8_t ble_hid_report_map[] = {
    /* 键盘 / Keyboard */
    0x05, 0x01,     /* Usage Page (Generic Desktop) */
    0x09, 0x06,     /* Usage (Keyboard) */
    0xA1, 0x01,     /* Collection (Application) */
    0x85, BLE_REPORT_ID_KEYBOARD,

    /* Modifier keys */
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08,
    0x81, 0x02,

    /* Reserved */
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01,

    /* LED output */
    0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05,
    0x91, 0x02,
    0x95, 0x01, 0x75, 0x03, 0x91, 0x01,

    /* Keys (6KRO) */
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0xE7,
    0x05, 0x07, 0x19, 0x00, 0x29, 0xE7,
    0x81, 0x00,
    0xC0,

    /* Consumer Control */
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01,
    0x85, BLE_REPORT_ID_CONSUMER,
    0x15, 0x00, 0x26, 0xFF, 0x03,
    0x19, 0x00, 0x2A, 0xFF, 0x03,
    0x75, 0x10, 0x95, 0x01,
    0x81, 0x00,
    0xC0,
};

/* ==========================================================================
 * 内部状态 / Internal State
 * ========================================================================== */
static ble_state_t g_ble_state = BLE_STATE_IDLE;
static uint8_t g_active_profile = 0;
static ble_profile_t g_profiles[BLE_MAX_PROFILE_COUNT];
static uint8_t g_battery_level = 100;

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void ble_init(void)
{
    memset(g_profiles, 0, sizeof(g_profiles));

#ifdef CH582_SDK
    /*
     * WCH BLE 协议栈初始化步骤 / WCH BLE stack initialization steps:
     *
     * 1. HAL 初始化 (时钟, 电源管理)
     *    HAL init (clock, power management)
     *    HAL_Init();
     *    tmos_mem_init();
     *
     * 2. LL 层初始化 (射频配置)
     *    LL layer init (RF configuration)
     *    LL_Init(PllCalibration, ...);
     *
     * 3. GAP 初始化 (广播参数, 配对策略)
     *    GAP init (advertising params, pairing policy)
     *    GAPRole_PeripheralInit();
     *
     * 4. GATT 服务注册 (HID, Battery, Device Info)
     *    GATT service registration
     *    GATT_AddService(HID_SERVICE_UUID, ...);
     *    GATT_AddService(BATTERY_SERVICE_UUID, ...);
     *
     * 5. HID 设备初始化
     *    HID device init
     *    HidDev_Init();
     *
     * 6. 加载已保存的配对信息
     *    Load saved pairing info from flash
     */

    /* TODO: 实现上述初始化步骤 */
    /* TODO: Implement above initialization steps */
#endif

    g_ble_state = BLE_STATE_IDLE;
    g_active_profile = 0;
}

void ble_task(void)
{
#ifdef CH582_SDK
    /*
     * BLE 协议栈事件处理 / BLE stack event processing
     *
     * WCH 的 BLE 使用 TMOS (任务管理操作系统) 事件循环:
     * WCH BLE uses TMOS (Task Management OS) event loop:
     *
     * TMOS_ProcessEventRegister(task_cb);
     * TMOS_SystemProcess();  // 在 main loop 中调用
     *
     * 回调中处理以下事件:
     * - GAP_LINK_ESTABLISHED: 连接建立
     * - GAP_LINK_TERMINATED: 连接断开
     * - GAP_LINK_PARAM_UPDATE: 连接参数更新
     * - ATT_MTU_UPDATE: MTU 协商
     * - HID 报告发送完成确认
     */

    /* TODO: TMOS_SystemProcess(); */
#endif
}

int ble_send_keyboard_report(uint8_t modifier, const uint8_t *keys)
{
    if (g_ble_state != BLE_STATE_CONNECTED && g_ble_state != BLE_STATE_BONDED) {
        return -1;
    }

#ifdef CH582_SDK
    /*
     * 构造 BLE HID 键盘报告并发送
     * Build BLE HID keyboard report and send
     *
     * uint8_t report[9] = {modifier, 0, keys[0..5]};
     * HidDev_Report(HID_REPORT_ID_KEYBOARD, HID_REPORT_TYPE_INPUT, 8, report);
     */

    /* TODO: 实现实际发送 / Implement actual send */
    (void)modifier;
    (void)keys;
#else
    (void)modifier;
    (void)keys;
#endif

    return 0;
}

int ble_send_consumer_report(uint16_t usage_code)
{
    if (g_ble_state != BLE_STATE_CONNECTED && g_ble_state != BLE_STATE_BONDED) {
        return -1;
    }

#ifdef CH582_SDK
    /*
     * 发送 BLE 多媒体报告
     * Send BLE consumer control report
     *
     * uint8_t report[2] = {usage_code & 0xFF, (usage_code >> 8) & 0xFF};
     * HidDev_Report(HID_REPORT_ID_CONSUMER, HID_REPORT_TYPE_INPUT, 2, report);
     */

    /* TODO: 实现 / Implement */
    (void)usage_code;
#else
    (void)usage_code;
#endif

    return 0;
}

int ble_send_system_report(uint8_t usage_code)
{
    if (g_ble_state != BLE_STATE_CONNECTED && g_ble_state != BLE_STATE_BONDED) {
        return -1;
    }

#ifdef CH582_SDK
    /* TODO: 发送系统控制报告 / Send system control report */
    (void)usage_code;
#else
    (void)usage_code;
#endif

    return 0;
}

bool ble_is_connected(void)
{
    return (g_ble_state == BLE_STATE_CONNECTED || g_ble_state == BLE_STATE_BONDED);
}

ble_state_t ble_get_state(void)
{
    return g_ble_state;
}

void ble_advertise_start(uint8_t slot)
{
    if (slot >= BLE_MAX_PROFILE_COUNT && slot != 0xFF) {
        return;
    }

#ifdef CH582_SDK
    /*
     * 开始 BLE 广播 / Start BLE advertising
     *
     * 配置广播参数:
     * Configure advertising parameters:
     *
     * uint8_t enable = TRUE;
     * GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &enable);
     *
     * 如果是新配对模式 (slot=0xFF):
     * If new pairing mode (slot=0xFF):
     * - 清除白名单 / Clear whitelist
     * - 设置可发现+可连接 / Set discoverable + connectable
     *
     * 如果是已配对设备:
     * If paired device:
     * - 定向广播到指定设备 / Directed advertising to device
     */

    /* TODO: 实现广播启动 / Implement advertising start */
    (void)slot;
#else
    (void)slot;
#endif

    g_ble_state = BLE_STATE_ADVERTISING;
}

void ble_advertise_stop(void)
{
#ifdef CH582_SDK
    /* uint8_t enable = FALSE; */
    /* GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &enable); */
#endif
    if (g_ble_state == BLE_STATE_ADVERTISING) {
        g_ble_state = BLE_STATE_IDLE;
    }
}

void ble_disconnect(void)
{
#ifdef CH582_SDK
    /* GAPRole_TerminateConnection(); */
#endif
    g_ble_state = BLE_STATE_IDLE;
}

void ble_switch_profile(uint8_t slot)
{
    if (slot >= BLE_MAX_PROFILE_COUNT) {
        return;
    }

    /* 断开当前连接 / Disconnect current */
    if (g_ble_state == BLE_STATE_CONNECTED || g_ble_state == BLE_STATE_BONDED) {
        ble_disconnect();
    }

    g_active_profile = slot;

    /* 如果目标槽位已配对, 尝试重连 / If slot is bonded, try reconnect */
    if (g_profiles[slot].bonded) {
        ble_advertise_start(slot);
    } else {
        /* 新设备, 进入配对模式 / New device, enter pairing mode */
        ble_advertise_start(0xFF);
    }
}

void ble_unpair(uint8_t slot)
{
    if (slot >= BLE_MAX_PROFILE_COUNT) {
        return;
    }

#ifdef CH582_SDK
    /*
     * 删除配对绑定信息 / Delete bonding info
     * GAPBondMgr_FindAddr(g_profiles[slot].addr);
     * GAPBondMgr_SetParameter(GAPBOND_ERASE_SINGLEBOND, ...);
     */
#endif

    memset(&g_profiles[slot], 0, sizeof(ble_profile_t));

    /* 如果删除的是当前活动配置, 断开连接 */
    /* If deleting active profile, disconnect */
    if (slot == g_active_profile) {
        ble_disconnect();
    }
}

void ble_report_battery_level(uint8_t percentage)
{
    g_battery_level = (percentage > 100) ? 100 : percentage;

#ifdef CH582_SDK
    /*
     * 通过 Battery Service 上报电量
     * Report battery level via Battery Service
     * Batt_SetParameter(BATT_PARAM_LEVEL, sizeof(uint8_t), &g_battery_level);
     */
#endif
}

uint8_t ble_get_active_profile(void)
{
    return g_active_profile;
}

/* ==========================================================================
 * BLE 事件回调 (SDK 回调注册) / BLE Event Callbacks (SDK Callback Registration)
 * ========================================================================== */
#ifdef CH582_SDK
/*
 * TODO: 实现以下回调函数 / Implement following callback functions:
 *
 * static void peripheralStateNotificationCB(gapRole_States_t newState, gapRoleEvent_t *pEvent) {
 *     switch (newState) {
 *         case GAPROLE_CONNECTED:
 *             g_ble_state = BLE_STATE_CONNECTED;
 *             break;
 *         case GAPROLE_DISCONNECTED:
 *             g_ble_state = BLE_STATE_IDLE;
 *             // 自动重新广播 / Auto re-advertise
 *             ble_advertise_start(g_active_profile);
 *             break;
 *         case GAPROLE_ADVERTISING:
 *             g_ble_state = BLE_STATE_ADVERTISING;
 *             break;
 *     }
 * }
 *
 * static void hidDevEvtCB(uint8_t event, void *pBuf) {
 *     switch (event) {
 *         case HID_DEV_EVT_CONNECTED:
 *             g_ble_state = BLE_STATE_BONDED;
 *             break;
 *         case HID_DEV_EVT_DISCONNECTED:
 *             g_ble_state = BLE_STATE_IDLE;
 *             break;
 *         case HID_DEV_EVT_REPORT:
 *             // 处理主机下发的报告 (LED 状态等)
 *             // Handle host reports (LED status, etc.)
 *             break;
 *     }
 * }
 */
#endif /* CH582_SDK */
