/**
 * @file keyboard.c
 * @brief 键盘主控实现 - Keyboard Main Controller Implementation
 *
 * QMK 风格: keyboard_init() + keyboard_task() 主循环
 * QMK-style: keyboard_init() + keyboard_task() main loop
 */

#include "keyboard.h"
#include "keymap_core.h"
#include "hid.h"
#include "report.h"
#include "../protocol/usb.h"
#include "../protocol/ble.h"
#include "../protocol/rf2g4.h"
#include "../led/ws2812.h"
#include "../driver/ssd1306.h"
#include "../driver/encoder.h"
#include "../driver/battery.h"
#include "../driver/board_config.h"

/* ========== CH582 SDK 头文件 / CH582 SDK Headers ========== */
#ifdef CH582_SDK
  #include "CH58xSFR.h"
  #include "CH58xGPIO.h"
#endif

/* ========== 系统时钟 / System Clock ========== */

/*
 * CH582 系统时钟配置
 * System clock configuration for CH582
 *
 * 使用内部 60MHz PLL 作为主时钟源
 * Using internal 60MHz PLL as main clock source
 */
static volatile uint32_t sys_tick_ms = 0;

/**
 * @brief SysTick 中断服务 / SysTick interrupt handler
 *        每 1ms 触发一次 / Triggered every 1ms
 *
 * 注: 实际的 SysTick 中断向量由启动代码注册
 * Note: Actual SysTick vector registered by startup code
 */
void SysTick_Handler(void)
#ifdef CH582_SDK
    __attribute__((interrupt("WCH-Interrupt-fast")))
#endif
;
void SysTick_Handler(void)
{
    sys_tick_ms++;
}

/**
 * @brief 初始化 SysTick 为 1ms 中断 / Init SysTick for 1ms interrupt
 *        CH582 @60MHz: SysTick reload = 60000 - 1
 */
static void systick_init(void)
{
#ifdef CH582_SDK
    /* 设置 SysTick 重载值 / Set SysTick reload value */
    /* CH582 使用 WCH 扩展的 SysTick, 参考 CH58x 数据手册 */
    SysTick->LOAD = 60000 - 1;  /* 60MHz / 60000 = 1kHz = 1ms */
    SysTick->VAL  = 0;
    SysTick->CTRL = 0x07;       /* ENABLE | TICKINT | CLKSOURCE */
#endif
}

uint32_t matrix_timer_read(void)
{
    return sys_tick_ms;
}

void keyboard_delay_ms(uint32_t ms)
{
    uint32_t start = sys_tick_ms;
    while ((sys_tick_ms - start) < ms) {
        /* 忙等待 / Busy wait */
        __asm volatile("wfi");  /* 低功耗等待中断 / Low-power wait for interrupt */
    }
}

/* ========== 层管理 / Layer Management ========== */

static layer_state_t layer_state = (1 << DEFAULT_LAYER);

uint8_t keyboard_get_layer(void)
{
    /* 返回最高有效层 / Return highest active layer */
    for (int8_t i = MAX_LAYERS - 1; i >= 0; i--) {
        if (layer_state & (1 << i)) {
            return (uint8_t)i;
        }
    }
    return DEFAULT_LAYER;
}

void keyboard_set_layer(uint8_t layer)
{
    if (layer < MAX_LAYERS) {
        layer_state = (1 << layer) | (1 << DEFAULT_LAYER);
    }
}

layer_state_t keyboard_get_layer_state(void)
{
    return layer_state;
}

/* ========== 按键处理 / Key Processing ========== */

/**
 * @brief 处理矩阵变化, 生成 HID 报告 / Process matrix changes, generate HID reports
 *
 * 流程: 遍历矩阵 -> 查 keymap -> 处理层键码 -> 填充 HID 报告
 * Flow: Iterate matrix -> lookup keymap -> process layer keycodes -> fill HID report
 */
static void process_keycodes(void)
{
    /* 清空当前 HID 报告 / Clear current HID report */
    hid_clear_keyboard();

    /* 遍历矩阵所有位置 / Iterate all matrix positions */
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            if (matrix_key_pressed(row, col)) {
                /* 键按下, 查找当前层的键码 / Key pressed, lookup keycode */
                uint16_t keycode = keymap_get_keycode(keyboard_get_layer(), row, col);

                /* 交给 keymap 处理器 / Pass to keymap processor */
                keyrecord_t record = {
                    .row = row,
                    .col = col,
                    .keycode = keycode,
                    .pressed = true,
                };
                process_record(&record);
            }
        }
    }
}

/* ========== 模式切换 / Mode Switching ========== */

/**
 * @brief 检测并切换通信模式 / Detect and switch communication mode
 *
 * 模式检测逻辑 (参考 board_config.h):
 * - PA2 低电平 = BLE 模式
 * - PA2 高电平 + USB 连接 = USB 模式
 * - PA2 高电平 + USB 断开 = 2.4G 模式
 *
 * Mode detection logic:
 * - PA2 LOW = BLE mode
 * - PA2 HIGH + USB connected = USB mode
 * - PA2 HIGH + USB disconnected = 2.4G mode
 */
static void check_mode_switch(void)
{
    bool usb_connected = usb_is_ready() != 0;
    bool ble_select = false;

#ifdef CH582_SDK
    ble_select = (R32_PA_IN & GPIO_Pin_2) == 0;  /* PA2 低 = BLE */
#endif

    if (usb_connected) {
        report_set_protocol(PROTO_USB);
    } else if (ble_select) {
        report_set_protocol(PROTO_BLE);
    } else {
        report_set_protocol(PROTO_RF2G4);
    }
}

/* ========== 公共接口 / Public API ========== */

void keyboard_init(void)
{
    /*
     * 初始化顺序 (依赖关系):
     * Initialization order (dependency chain):
     *
     * 1. 系统时钟 (一切依赖) / System clock
     * 2. GPIO (矩阵/旋钮/LED 依赖) / GPIO
     * 3. SysTick (去抖依赖) / SysTick timer
     * 4. 矩阵扫描 / Matrix scanning
     * 5. 协议层 (USB/BLE/2.4G) / Protocol layer
     * 6. LED (WS2812) / LED driver
     * 7. OLED (SSD1306) / OLED display
     * 8. 旋钮 (EC11) / Rotary encoder
     * 9. 电池检测 / Battery monitor
     */

    /* 1. 系统时钟: 60MHz PLL / System clock: 60MHz PLL */
#ifdef CH582_SDK
    SetSysClock(CLK_SOURCE_PLL_60MHz);
#endif

    /* 2. SysTick 定时器 / SysTick timer */
    systick_init();

    /* 3. PA2 模式选择引脚 (输入, 上拉) / PA2 mode select pin (input, pull-up) */
#ifdef CH582_SDK
    GPIOA_ModeCfg(GPIO_Pin_2, GPIO_ModeIN_PU);
#endif

    /* 4. 矩阵扫描 / Matrix scan */
    matrix_init();

    /* 5. 协议层初始化 / Protocol layer init */
    usb_init();
    ble_init();
    rf2g4_init();

    /* 6. HID 报告初始化 / HID report init */
    hid_init();
    report_init();

    /* 7. LED 灯带 / LED strip */
    ws2812_init();

    /* 8. OLED 屏幕 / OLED display */
    oled_init();

    /* 9. 旋钮 / Rotary encoder */
    encoder_init();

    /* 10. 电池检测 / Battery monitor */
    battery_init();

    /* 11. Keymap 初始化 / Keymap init */
    keymap_init();

    /* 初始模式检测 / Initial mode detection */
    check_mode_switch();
}

void keyboard_task(void)
{
    /*
     * 主任务流程 / Main task flow:
     *
     * 1. 扫描矩阵 (1ms 周期) / Scan matrix (1ms cycle)
     * 2. 如果有变化, 处理按键 / If changed, process keycodes
     * 3. 发送 HID 报告 / Send HID reports
     * 4. 更新灯光效果 / Update LED effects
     * 5. 更新 OLED 显示 / Update OLED display
     * 6. 读取旋钮 / Read encoder
     * 7. 检查电池 / Check battery
     * 8. 模式切换检测 / Mode switch detection
     */

    /* 1. 矩阵扫描 / Matrix scan */
    bool changed = matrix_scan();

    /* 2. 处理按键 (每次扫描都处理, 以支持层切换等持续状态)
     * Process keys every scan to support persistent states like layer hold */
    process_keycodes();

    /* 3. 发送 HID 报告 (仅在有变化或需要刷新时)
     * Send HID reports (only when changed or refresh needed) */
    if (changed || hid_keyboard_report_changed()) {
        report_send();
    }

    /* 4. 更新 WS2812 灯效 / Update WS2812 effects */
    ws2812_show();

    /* 5. OLED 刷新 (降频, 约 30fps) / OLED refresh (throttled ~30fps) */
    static uint32_t last_oled_update = 0;
    if ((sys_tick_ms - last_oled_update) >= 33) {
        oled_update();
        last_oled_update = sys_tick_ms;
    }

    /* 6. 旋钮读取 / Encoder read */
    encoder_scan();

    /* 7. 电池检测 (低频, 约 1Hz) / Battery check (low freq ~1Hz) */
    static uint32_t last_battery_check = 0;
    if ((sys_tick_ms - last_battery_check) >= 1000) {
        battery_update();
        last_battery_check = sys_tick_ms;
    }

    /* 8. 模式切换 / Mode switch */
    static uint32_t last_mode_check = 0;
    if ((sys_tick_ms - last_mode_check) >= 100) {
        check_mode_switch();
        last_mode_check = sys_tick_ms;
    }
}
