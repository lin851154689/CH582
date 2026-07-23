/**
 * @file rf2g4.h
 * @brief 2.4G 私有无线协议层 - 2.4G Proprietary Protocol Layer
 *
 * 基于 WCH CH582 内置 2.4G RF 模块的私有 HID 传输协议
 * Proprietary HID transport protocol based on CH582 built-in 2.4G RF module
 *
 * 需要配合 USB 接收器 (Dongle) 使用, 接收器端也需要对应固件
 * Requires a USB dongle receiver with matching firmware
 */

#ifndef __RF2G4_H__
#define __RF2G4_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== 2.4G 配置 / 2.4G Configuration ========== */
#define RF2G4_CHANNEL_COUNT          16    /* 可用信道数 */
#define RF2G4_BASE_FREQ_MHZ          2400  /* 基频 (MHz) */
#define RF2G4_TX_POWER_DBM           0     /* 发射功率 (dBm) */
#define RF2G4_PAYLOAD_SIZE           32    /* 数据包载荷大小 (bytes) */
#define RF2G4_PAIR_ADDR              {0x52, 0x46, 0x2E, 0x47, 0x00}  /* 配对地址 */

/* ========== 数据包类型 / Packet Types ========== */
#define RF2G4_PKT_KEYBOARD           0x01  /* 键盘数据 */
#define RF2G4_PKT_CONSUMER           0x02  /* 多媒体数据 */
#define RF2G4_PKT_ACK                0x10  /* 确认应答 */
#define RF2G4_PKT_PAIR_REQ           0x20  /* 配对请求 */
#define RF2G4_PKT_PAIR_ACK           0x21  /* 配对应答 */
#define RF2G4_PKT_BATTERY            0x30  /* 电池电量 */

/* ========== 2.4G 状态枚举 / 2.4G State Enum ========== */
typedef enum {
    RF2G4_STATE_IDLE = 0,       /* 未初始化 */
    RF2G4_STATE_PAIRED,         /* 已配对, 待机 */
    RF2G4_STATE_CONNECTED,      /* 已连接, 通信中 */
    RF2G4_STATE_PAIRING,        /* 配对中 */
} rf2g4_state_t;

/* ========== 数据包结构 / Packet Structure ========== */
typedef struct __attribute__((packed)) {
    uint8_t  type;              /* 数据包类型 */
    uint8_t  seq;               /* 序列号 */
    uint8_t  payload[RF2G4_PAYLOAD_SIZE - 2]; /* 载荷 */
} rf2g4_packet_t;

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化 2.4G RF 模块 / Initialize 2.4G RF module
 * 配置 RF 收发器, 设置信道, 初始化地址
 * Configure RF transceiver, set channel, initialize address
 *
 * TODO: 需要集成 WCH RF 库函数
 * TODO: Requires integration with WCH RF library functions
 */
void rf2g4_init(void);

/**
 * @brief 2.4G 任务处理 (在主循环中调用) / 2.4G task handler
 * 处理收发事件, 信道切换, 超时检测
 * Process TX/RX events, channel hopping, timeout detection
 */
void rf2g4_task(void);

/**
 * @brief 发送键盘 HID 报告 / Send keyboard HID report
 * @param modifier 修饰键位图
 * @param keys     按键数组 (6 bytes)
 * @return 0 = 成功, -1 = 未连接或发送失败
 */
int rf2g4_send_keyboard_report(uint8_t modifier, const uint8_t *keys);

/**
 * @brief 发送多媒体 HID 报告 / Send consumer control report
 * @param usage_code HID Consumer Usage Code
 * @return 0 = 成功, -1 = 未连接或发送失败
 */
int rf2g4_send_consumer_report(uint16_t usage_code);

/**
 * @brief 检查 2.4G 是否已连接 / Check if 2.4G is connected
 */
bool rf2g4_is_connected(void);

/**
 * @brief 获取 2.4G 当前状态 / Get current 2.4G state
 */
rf2g4_state_t rf2g4_get_state(void);

/**
 * @brief 开始配对模式 / Enter pairing mode
 * 广播配对请求, 等待接收器应答
 * Broadcast pairing request, wait for dongle ACK
 */
void rf2g4_start_pairing(void);

/**
 * @brief 退出配对模式 / Exit pairing mode
 */
void rf2g4_stop_pairing(void);

/**
 * @brief 上报电池电量 / Report battery level
 * @param percentage 电池百分比 (0-100)
 */
void rf2g4_report_battery(uint8_t percentage);

#endif /* __RF2G4_H__ */
