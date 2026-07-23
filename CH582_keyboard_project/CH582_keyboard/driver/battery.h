/**
 * @file battery.h
 * @brief 电池管理模块 - Battery Management Module
 *
 * 硬件:
 * - PA15: ADC 电池电压采样 (3M+3M 分压)
 * - PB7:  充电状态输入 (低=充电中)
 * - PA3:  外部供电检测
 *
 * Hardware:
 * - PA15: ADC battery voltage (3M+3M divider)
 * - PB7:  Charge status input (low = charging)
 * - PA3:  External power detection
 */

#ifndef __BATTERY_H__
#define __BATTERY_H__

#include <stdint.h>
#include <stdbool.h>

/* ========== 电池配置 / Battery Configuration ========== */
#define BATTERY_ADC_PIN           GPIO_Pin_15   /* PA15 */
#define BATTERY_CHARGE_PIN        GPIO_Pin_7    /* PB7 */
#define BATTERY_EXT_POWER_PIN     GPIO_Pin_3    /* PA3 */

/* 分压比: 3M+3M -> 实际电压 = ADC值 * 2 / 4096 * 3.3V */
/* Divider ratio: 3M+3M -> actual voltage = ADC * 2 / 4096 * 3.3V */
#define BATTERY_DIVIDER_RATIO     2.0f
#define BATTERY_ADC_REF_VOLTAGE   3.3f
#define BATTERY_ADC_RESOLUTION    4096

/* 电压阈值 / Voltage thresholds */
#define BATTERY_VOLTAGE_FULL      4.20f   /* 满电 / Full */
#define BATTERY_VOLTAGE_NOMINAL   3.70f   /* 标称 / Nominal */
#define BATTERY_VOLTAGE_LOW       3.30f   /* 低电量 / Low */
#define BATTERY_VOLTAGE_CRITICAL  3.10f   /* 临界 / Critical (需要立即充电) */
#define BATTERY_VOLTAGE_EMPTY     2.80f   /* 耗尽 / Empty */

/* 低电量告警 / Low battery warning */
#define BATTERY_LOW_PERCENTAGE    15      /* 低于 15% 告警 */
#define BATTERY_CRITICAL_PERCENTAGE 5     /* 低于 5% 严重告警 */

/* ADC 采样次数 (取平均) / ADC sample count (averaging) */
#define BATTERY_ADC_SAMPLES       16

/* ========== API 函数 / API Functions ========== */

/**
 * @brief 初始化电池管理 / Initialize battery management
 * 配置 ADC, GPIO, 读取初始值
 * Configure ADC, GPIO, read initial values
 */
void battery_init(void);

/**
 * @brief 读取电池电压 / Read battery voltage
 * @return 电池电压 (V), 范围 2.5-4.5V
 */
float battery_read_voltage(void);

/**
 * @brief 获取电池百分比 / Get battery percentage
 * @return 百分比 (0-100)
 */
uint8_t battery_get_percentage(void);

/**
 * @brief 检查是否正在充电 / Check if battery is charging
 * @return true = 充电中 (PB7 低电平)
 */
bool battery_is_charging(void);

/**
 * @brief 检查是否有外部供电 / Check if external power is connected
 * @return true = 外部供电已接入
 */
bool battery_is_external_power(void);

/**
 * @brief 检查是否低电量 / Check if battery is low
 * @return true = 低于告警阈值
 */
bool battery_is_low(void);

/**
 * @brief 检查是否严重低电量 / Check if battery is critically low
 * @return true = 低于严重告警阈值 (需要立即保存状态并关机)
 */
bool battery_is_critical(void);

/**
 * @brief 定期更新电池状态 (建议每 1s 调用一次)
 * Update battery status periodically (recommended every 1s)
 */
void battery_update(void);

/**
 * @brief 获取 ADC 原始值 (调试用) / Get raw ADC value (debug)
 * @return 12-bit ADC 值 (0-4095)
 */
uint16_t battery_get_raw_adc(void);

#endif /* __BATTERY_H__ */
