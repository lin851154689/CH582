/**
 * @file rf2g4.c
 * @brief 2.4G 私有无线协议实现 - 2.4G Proprietary Protocol Implementation
 *
 * 基于 CH582 内置 2.4G RF 收发器的私有 HID 传输
 * Proprietary HID transport based on CH582 built-in 2.4G RF transceiver
 *
 * ⚠ 注意: 此模块需要 WCH RF 库支持
 * ⚠ Note: This module requires WCH RF library support
 */

#include "rf2g4.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * WCH RF SDK 头文件占位 / WCH RF SDK header placeholders
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_common.h"
  /* #include "rf_2g4.h"  -- WCH 2.4G RF 驱动 */
#endif

/* ==========================================================================
 * 内部配置 / Internal Configuration
 * ========================================================================== */

/* 设备地址 (用于配对) / Device address (for pairing) */
static const uint8_t pair_address[5] = RF2G4_PAIR_ADDR;

/* 信道表 (MHz offset) / Channel table (MHz offset) */
static const uint8_t channel_table[RF2G4_CHANNEL_COUNT] = {
    2, 10, 18, 26, 34, 42, 50, 58,
    66, 74, 80, 62, 46, 30, 14, 78
};

/* ==========================================================================
 * 内部状态 / Internal State
 * ========================================================================== */
static rf2g4_state_t g_rf_state = RF2G4_STATE_IDLE;
static uint8_t g_current_channel = 0;
static uint8_t g_seq_number = 0;
static uint8_t g_paired_addr[5] = {0};
static uint32_t g_last_tx_time = 0;
static uint32_t g_last_rx_time = 0;
static uint16_t g_hop_counter = 0;

/* 发送缓冲区 / TX buffer */
static rf2g4_packet_t g_tx_packet;

/* 接收缓冲区 / RX buffer */
static rf2g4_packet_t g_rx_packet;

/* ==========================================================================
 * 内部辅助函数 / Internal Helper Functions
 * ========================================================================== */

/**
 * @brief 切换信道 / Switch channel (channel hopping)
 * 使用预设的信道表循环切换, 避免干扰
 * Cycle through preset channel table to avoid interference
 */
static void rf2g4_hop_channel(void)
{
    g_hop_counter++;
    /* 每 10 次发送切换一次信道 / Hop every 10 transmissions */
    if (g_hop_counter >= 10) {
        g_hop_counter = 0;
        g_current_channel = (g_current_channel + 1) % RF2G4_CHANNEL_COUNT;
    }
}

/**
 * @brief 填充键盘报告数据包 / Fill keyboard report packet
 */
static void rf2g4_build_keyboard_packet(uint8_t modifier, const uint8_t *keys)
{
    g_tx_packet.type = RF2G4_PKT_KEYBOARD;
    g_tx_packet.seq = g_seq_number++;
    g_tx_packet.payload[0] = modifier;
    memcpy(&g_tx_packet.payload[1], keys, 6);
    /* 清空剩余字节 / Clear remaining bytes */
    memset(&g_tx_packet.payload[7], 0, sizeof(g_tx_packet.payload) - 7);
}

/**
 * @brief 填充多媒体报告数据包 / Fill consumer report packet
 */
static void rf2g4_build_consumer_packet(uint16_t usage_code)
{
    g_tx_packet.type = RF2G4_PKT_CONSUMER;
    g_tx_packet.seq = g_seq_number++;
    g_tx_packet.payload[0] = usage_code & 0xFF;
    g_tx_packet.payload[1] = (usage_code >> 8) & 0xFF;
    memset(&g_tx_packet.payload[2], 0, sizeof(g_tx_packet.payload) - 2);
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void rf2g4_init(void)
{
    g_rf_state = RF2G4_STATE_IDLE;
    g_current_channel = 0;
    g_seq_number = 0;
    g_hop_counter = 0;
    memset(g_paired_addr, 0, sizeof(g_paired_addr));

#ifdef CH582_SDK
    /*
     * WCH 2.4G RF 初始化步骤 / WCH 2.4G RF initialization steps:
     *
     * 1. 使能 RF 电源 / Enable RF power
     *    TMOS_SetX32MOSC(LC_VALUE);
     *
     * 2. 配置 RF 参数 / Configure RF parameters
     *    - 调制方式: GFSK / Modulation: GFSK
     *    - 数据速率: 2Mbps / Data rate: 2Mbps
     *    - 发射功率: 0 dBm / TX power: 0 dBm
     *    - 信道: channel_table[0] / Channel
     *
     * 3. 设置接收地址 / Set RX address
     *    RF2G4_SetAddress(pair_address, sizeof(pair_address));
     *
     * 4. 配置 DMA 传输 / Configure DMA transfer
     *    (或使用 FIFO 模式 / Or use FIFO mode)
     *
     * 5. 使能 RF 中断 / Enable RF interrupts
     *    NVIC_EnableIRQ(BB_IRQn);
     *    NVIC_EnableIRQ(LLE_IRQn);
     *
     * 6. 加载已保存的配对地址 / Load saved paired address from flash
     */

    /* TODO: 实现上述初始化 */
    /* TODO: Implement above initialization */
#endif

    /* 检查 flash 中是否有已保存的配对信息 */
    /* Check if saved pairing info exists in flash */
    /* TODO: 从 flash 读取配对地址 / Read paired address from flash */
}

void rf2g4_task(void)
{
    switch (g_rf_state) {
    case RF2G4_STATE_PAIRED:
        /*
         * 已配对但无活动: 定期发送心跳包保持连接
         * Paired but idle: send heartbeat periodically to maintain connection
         *
         * 每 500ms 发送一次空报告
         * Send empty report every 500ms
         */
        break;

    case RF2G4_STATE_CONNECTED:
        /*
         * 已连接: 检查接收超时
         * Connected: check for RX timeout
         *
         * 如果超过 3 秒没有收到 ACK, 认为接收器断开
         * If no ACK received for 3 seconds, assume dongle disconnected
         */
        /* TODO: 超时检测 / Timeout detection */
        rf2g4_hop_channel();
        break;

    case RF2G4_STATE_PAIRING:
        /*
         * 配对模式: 定期广播配对请求
         * Pairing mode: broadcast pairing request periodically
         *
         * 每 100ms 发送一次配对请求
         * Send pairing request every 100ms
         */
        break;

    case RF2G4_STATE_IDLE:
    default:
        break;
    }

#ifdef CH582_SDK
    /*
     * 处理 RF 中断标志 / Process RF interrupt flags
     *
     * 检查 TX 完成 / Check TX complete
     * 检查 RX 数据 / Check RX data available
     * 检查 CRC 错误 / Check CRC errors
     */
#endif
}

int rf2g4_send_keyboard_report(uint8_t modifier, const uint8_t *keys)
{
    if (g_rf_state != RF2G4_STATE_CONNECTED && g_rf_state != RF2G4_STATE_PAIRED) {
        return -1;
    }

    rf2g4_build_keyboard_packet(modifier, keys);

#ifdef CH582_SDK
    /*
     * 发送数据包 / Transmit packet
     *
     * 1. 设置信道 / Set channel
     *    RF2G4_SetChannel(RF2G4_BASE_FREQ_MHZ + channel_table[g_current_channel]);
     *
     * 2. 写入 TX FIFO / Write to TX FIFO
     *    RF2G4_WriteTXPayload((uint8_t *)&g_tx_packet, sizeof(g_tx_packet));
     *
     * 3. 触发发送 / Trigger transmission
     *    RF2G4_Transmit();
     *
     * 4. 等待 TX 完成 (或中断回调) / Wait for TX complete (or IRQ callback)
     */

    /* TODO: 实现实际发送 / Implement actual transmission */
#endif

    return 0;
}

int rf2g4_send_consumer_report(uint16_t usage_code)
{
    if (g_rf_state != RF2G4_STATE_CONNECTED && g_rf_state != RF2G4_STATE_PAIRED) {
        return -1;
    }

    rf2g4_build_consumer_packet(usage_code);

#ifdef CH582_SDK
    /* TODO: 同键盘报告发送流程 / Same as keyboard report TX flow */
#endif

    return 0;
}

bool rf2g4_is_connected(void)
{
    return (g_rf_state == RF2G4_STATE_CONNECTED);
}

rf2g4_state_t rf2g4_get_state(void)
{
    return g_rf_state;
}

void rf2g4_start_pairing(void)
{
    g_rf_state = RF2G4_STATE_PAIRING;

#ifdef CH582_SDK
    /*
     * 进入配对模式 / Enter pairing mode
     *
     * 1. 设置配对地址 (公共地址) / Set pairing address (public)
     *    RF2G4_SetAddress(pair_address, sizeof(pair_address));
     *
     * 2. 使用固定配对信道 / Use fixed pairing channel
     *    RF2G4_SetChannel(RF2G4_BASE_FREQ_MHZ + 40);  // 2440MHz
     *
     * 3. 开始广播配对请求 / Start broadcasting pairing request
     *    g_tx_packet.type = RF2G4_PKT_PAIR_REQ;
     *    g_tx_packet.payload[0..4] = device_unique_id;
     */
#endif
}

void rf2g4_stop_pairing(void)
{
    if (g_rf_state == RF2G4_STATE_PAIRING) {
        g_rf_state = RF2G4_STATE_IDLE;
    }
}

void rf2g4_report_battery(uint8_t percentage)
{
    if (g_rf_state != RF2G4_STATE_CONNECTED && g_rf_state != RF2G4_STATE_PAIRED) {
        return;
    }

    g_tx_packet.type = RF2G4_PKT_BATTERY;
    g_tx_packet.seq = g_seq_number++;
    g_tx_packet.payload[0] = (percentage > 100) ? 100 : percentage;

#ifdef CH582_SDK
    /* TODO: 发送电池电量包 / Send battery level packet */
#endif
}

/* ==========================================================================
 * RF 中断处理 / RF Interrupt Handler
 * ========================================================================== */
#ifdef CH582_SDK
/**
 * @brief 2.4G RF 中断服务函数 / 2.4G RF ISR
 *
 * 处理:
 * - TX 完成 (确认或重发) / TX complete (ACK or retransmit)
 * - RX 接收 (ACK 或配对响应) / RX received (ACK or pairing response)
 * - CRC 错误 / CRC errors
 */
void BB_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void BB_IRQHandler(void)
{
    /*
     * TODO: 实现中断处理 / Implement interrupt handling
     *
     * if (RF2G4_GetIRQStatus() == RF2G4_IRQ_TX_COMPLETE) {
     *     g_last_tx_time = get_tick();
     * }
     *
     * if (RF2G4_GetIRQStatus() == RF2G4_IRQ_RX_READY) {
     *     RF2G4_ReadRXPayload((uint8_t *)&g_rx_packet, sizeof(g_rx_packet));
     *     g_last_rx_time = get_tick();
     *
     *     if (g_rx_packet.type == RF2G4_PKT_ACK) {
     *         // ACK 收到, 通信正常 / ACK received, communication OK
     *     }
     *     else if (g_rx_packet.type == RF2G4_PKT_PAIR_ACK && g_rf_state == RF2G4_STATE_PAIRING) {
     *         // 配对成功 / Pairing success
     *         memcpy(g_paired_addr, g_rx_packet.payload, 5);
     *         // 保存配对地址到 flash / Save paired address to flash
     *         g_rf_state = RF2G4_STATE_PAIRED;
     *     }
     * }
     *
     * RF2G4_ClearIRQ();
     */
}
#endif /* CH582_SDK */
