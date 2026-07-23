/**
 * @file battery.c
 * @brief 电池管理模块实现 - Battery Management Module Implementation
 *
 * 硬件连接:
 * Hardware connections:
 * - PA15: ADC 输入, 3M+3M 分压 -> 满电 4.2V 对应 ADC 输入 2.1V
 * - PB7:  充电 IC 状态输出 (低电平=充电中, 高电平=充满或未接)
 * - PA3:  外部供电检测 (USB VBUS 分压, 高电平=已接入)
 *
 * ADC 采样策略: 16 次采样取平均, 降低噪声
 * ADC sampling: 16 samples averaged to reduce noise
 */

#include "battery.h"
#include "board_config.h"
#include <string.h>

/* ==========================================================================
 * CH582 SDK 头文件占位 / CH582 SDK header placeholders
 * ========================================================================== */
#ifdef CH582_SDK
  #include "CH58x_adc.h"
  #include "CH58x_gpio.h"
#endif

/* ==========================================================================
 * 内部状态 / Internal State
 * ========================================================================== */
static float    g_voltage = 0.0f;
static uint8_t  g_percentage = 100;
static bool     g_charging = false;
static bool     g_external_power = false;
static uint16_t g_raw_adc = 0;

/* 电池电压-百分比查找表 / Battery voltage-percentage lookup table */
/* 基于典型锂电池放电曲线 / Based on typical Li-ion discharge curve */
typedef struct {
    float voltage;
    uint8_t percentage;
} voltage_map_t;

static const voltage_map_t voltage_table[] = {
    {4.20f, 100},
    {4.10f,  95},
    {4.00f,  85},
    {3.90f,  75},
    {3.85f,  65},
    {3.80f,  55},
    {3.75f,  45},
    {3.70f,  35},
    {3.65f,  25},
    {3.60f,  18},
    {3.50f,  10},
    {3.40f,   5},
    {3.30f,   2},
    {3.10f,   0},
};
#define VOLTAGE_TABLE_SIZE (sizeof(voltage_table) / sizeof(voltage_table[0]))

/* ==========================================================================
 * ADC 读取 / ADC Reading
 * ========================================================================== */

/**
 * @brief 读取 ADC 原始值 (多次采样平均) / Read raw ADC (multi-sample average)
 * @return 12-bit ADC 值 (0-4095)
 */
static uint16_t adc_read_average(void)
{
    uint32_t sum = 0;

#ifdef CH582_SDK
    /*
     * CH582 ADC 配置:
     * CH582 ADC configuration:
     *
     * 1. 选择 ADC 通道 (PA15 = ADC channel 4)
     *    ADC_ExChannelConfig(ADC_Channel_4, ...);
     *
     * 2. 设置采样时间
     *    ADC_SampClkCfg(15);  // 采样周期
     *
     * 3. 读取 16 次取平均
     *    for (int i = 0; i < BATTERY_ADC_SAMPLES; i++) {
     *        sum += ADC_ExConvertSingle();
     *    }
     *    return sum / BATTERY_ADC_SAMPLES;
     *
     * 注意: CH582 的 ADC 为 12-bit (0-4095), 参考电压 3.3V
     * Note: CH582 ADC is 12-bit (0-4095), reference voltage 3.3V
     */

    for (int i = 0; i < BATTERY_ADC_SAMPLES; i++) {
        /* TODO: sum += ADC_ExConvertSingle(); */
        (void)sum;
    }
    return 0;  /* TODO: 替换为实际值 */
#else
    /* 模拟模式: 返回 3.7V 对应的 ADC 值 */
    /* Simulator mode: return ADC value for 3.7V */
    /*
     * 3.7V / 2 (divider) = 1.85V at ADC input
     * 1.85 / 3.3 * 4096 = 2294
     */
    return 2294;
#endif
}

/* ==========================================================================
 * 电压-百分比转换 / Voltage to Percentage Conversion
 * ========================================================================== */

/**
 * @brief 根据电压查表计算百分比 / Calculate percentage from voltage via lookup table
 * @param voltage 电池电压 (V)
 * @return 百分比 (0-100)
 */
static uint8_t voltage_to_percentage(float voltage)
{
    /* 超出范围处理 / Handle out-of-range */
    if (voltage >= voltage_table[0].voltage) return 100;
    if (voltage <= voltage_table[VOLTAGE_TABLE_SIZE - 1].voltage) return 0;

    /* 线性插值 / Linear interpolation */
    for (uint8_t i = 0; i < VOLTAGE_TABLE_SIZE - 1; i++) {
        if (voltage >= voltage_table[i + 1].voltage) {
            float v_hi = voltage_table[i].voltage;
            float v_lo = voltage_table[i + 1].voltage;
            uint8_t p_hi = voltage_table[i].percentage;
            uint8_t p_lo = voltage_table[i + 1].percentage;

            /* 线性插值: p = p_lo + (voltage - v_lo) * (p_hi - p_lo) / (v_hi - v_lo) */
            float ratio = (voltage - v_lo) / (v_hi - v_lo);
            return (uint8_t)(p_lo + ratio * (p_hi - p_lo));
        }
    }

    return 0;
}

/* ==========================================================================
 * API 实现 / API Implementation
 * ========================================================================== */

void battery_init(void)
{
#ifdef CH582_SDK
    /*
     * ADC 初始化 / ADC initialization
     *
     * 1. 配置 PA15 为 ADC 输入 / Configure PA15 as ADC input
     *    GPIOA_ModeCfg(GPIO_Pin_15, GPIO_ModeIN_Floating);
     *
     * 2. ADC 外设初始化 / ADC peripheral init
     *    ADC_ExtSingleChSampleConfig(ADC_Channel_4, SampleFreq_4, 15);
     *
     * 3. 配置 PB7 为输入 (充电状态) / Configure PB7 as input (charge status)
     *    GPIOB_ModeCfg(GPIO_Pin_7, GPIO_ModeIN_PU);
     *
     * 4. 配置 PA3 为输入 (外部供电) / Configure PA3 as input (external power)
     *    GPIOA_ModeCfg(GPIO_Pin_3, GPIO_ModeIN_PU);
     */
#endif

    /* 读取初始值 / Read initial values */
    battery_update();
}

float battery_read_voltage(void)
{
    return g_voltage;
}

uint8_t battery_get_percentage(void)
{
    return g_percentage;
}

bool battery_is_charging(void)
{
    return g_charging;
}

bool battery_is_external_power(void)
{
    return g_external_power;
}

bool battery_is_low(void)
{
    return (g_percentage <= BATTERY_LOW_PERCENTAGE) && !g_charging;
}

bool battery_is_critical(void)
{
    return (g_percentage <= BATTERY_CRITICAL_PERCENTAGE) && !g_charging;
}

void battery_update(void)
{
    /* 读取 ADC / Read ADC */
    g_raw_adc = adc_read_average();

    /* 转换为电压 / Convert to voltage */
    /*
     * ADC 输入电压 = raw / 4096 * 3.3V
     * 电池实际电压 = ADC 输入 * 2 (3M+3M 分压比)
     *
     * ADC input voltage = raw / 4096 * 3.3V
     * Battery actual voltage = ADC input * 2 (3M+3M divider)
     */
    g_voltage = ((float)g_raw_adc / BATTERY_ADC_RESOLUTION)
                * BATTERY_ADC_REF_VOLTAGE * BATTERY_DIVIDER_RATIO;

    /* 计算百分比 / Calculate percentage */
    g_percentage = voltage_to_percentage(g_voltage);

    /* 读取充电状态 / Read charge status */
#ifdef CH582_SDK
    /* PB7 低电平 = 充电中 / PB7 low = charging */
    g_charging = !GPIOB_ReadITPortByte(BATTERY_CHARGE_PIN);

    /* PA3 高电平 = 外部供电 / PA3 high = external power */
    g_external_power = GPIOA_ReadITPortByte(BATTERY_EXT_POWER_PIN);
#else
    /* 模拟模式 / Simulator mode */
    g_charging = false;
    g_external_power = true;
#endif
}

uint16_t battery_get_raw_adc(void)
{
    return g_raw_adc;
}
