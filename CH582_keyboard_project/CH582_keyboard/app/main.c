/**
 * @file main.c
 * @brief CH582 USB HID Keyboard - Main Application
 *
 * Main loop architecture:
 *   1. System initialization (clock, GPIO, USB)
 *   2. Main loop:
 *      - Scan keyboard matrix
 *      - Detect key press/release edges
 *      - Map to HID Usage via keymap (with layer support)
 *      - Build and send HID reports
 *      - Enter WFI (sleep) when idle
 *   3. 1ms SysTick interrupt for timing
 *
 * Architecture is modular — future modules (BLE, 2.4G, RGB,
 * OLED, rotary encoder, battery) hook into the main loop
 * without modifying existing code.
 */

#include <stdint.h>
#include <string.h>

#include "../driver/board_config.h"
#include "../driver/ch58x_reg.h"
#include "../config/keymap.h"
#include "../core/matrix.h"
#include "../core/keymap.h"
#include "../core/hid.h"
#include "../protocol/usb.h"

/* ============================================================
 * WCH Interrupt Attribute Compatibility
 *
 * WCH's custom GCC supports: __attribute__((interrupt("WCH-Interrupt-fast")))
 * Standard RISC-V GCC supports: __attribute__((interrupt("machine")))
 * When compiling with WCH's toolchain, define WCH_TOOLCHAIN=1
 * ============================================================ */
#ifdef WCH_TOOLCHAIN
  #define WCH_ISR_ATTR  __attribute__((interrupt("WCH-Interrupt-fast")))
#elif defined(__riscv)
  #define WCH_ISR_ATTR  __attribute__((interrupt("machine")))
#else
  /* Host compiler (x86/arm) — no interrupt attribute needed for syntax check */
  #define WCH_ISR_ATTR
#endif

/* ============================================================
 * Global Millisecond Counter (driven by SysTick ISR)
 * ============================================================ */
static volatile uint32_t g_ms_ticks = 0;

/* ============================================================
 * Timer0 ISR - 1ms SysTick
 * ============================================================ */
void TIMER0_IRQHandler(void) WCH_ISR_ATTR;
void TIMER0_IRQHandler(void)
{
    g_ms_ticks++;

    /*
     * Clear timer interrupt flag.
     * On CH582: reading COUNT register clears the interrupt condition,
     * then re-enable the interrupt.
     */
    volatile uint16_t dummy = R16_TMR0_COUNT;
    (void)dummy;
    R8_TMR0_INTER_EN |= TMR0_IE;
}

/* ============================================================
 * USB ISR
 * ============================================================ */
void USB_IRQHandler(void) WCH_ISR_ATTR;
void USB_IRQHandler(void)
{
    usb_isr();
}

/* ============================================================
 * System Initialization
 * ============================================================ */

static void system_init(void)
{
    /*
     * 1. Configure system clock to 60 MHz PLL
     *
     * The WCH HAL function SetSysClock(CLK_SOURCE_PLL_60MHz) handles this.
     * Below is the register-level equivalent for standalone compilation.
     * When using MounRiver Studio with the WCH SDK, replace with:
     *   SetSysClock(CLK_SOURCE_PLL_60MHz);
     */
    R8_SAFE_ACCESS_SIG = 0x57;
    R8_SAFE_ACCESS_SIG = 0xA8;
    R16_CLK_SYS_CFG = (CLK_SOURCE_PLL_60MHz << 8) | CLK_SYS_DIV_1;

    /*
     * 2. Configure GPIO for keyboard matrix
     * (matrix_init also does this, but we set it up here for clarity)
     */

    /* 3. Configure Timer0 for 1ms SysTick */
    R16_TMR0_CTRL_DMA = TMR0_PRESCALER_NONE;  /* No prescaler */
    R16_TMR0_CNT_END  = 60000 - 1;            /* 60MHz / 60000 = 1kHz */
    R8_TMR0_INTER_EN  = TMR0_IE;              /* Enable timer interrupt */
    R16_TMR0_CTRL_DMA |= TMR0_ENABLE;         /* Start timer */

    /* 4. Enable global interrupts */
    __enable_irq();

    /* 5. Initialize subsystems */
    matrix_init();
    hid_init();
    usb_init();
}

/* ============================================================
 * Key Event Processing
 * ============================================================ */

/* Previous key states for edge detection */
static uint8_t prev_pressed[MATRIX_ROWS][MATRIX_COLS];

/**
 * Process all key events: detect edges, handle layers, build HID report
 */
static void process_keys(void)
{
    /* Phase 1: Process layer keys first (MO/TO/TG) */
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t pressed = matrix_key_pressed(row, col);
            uint8_t was_pressed = prev_pressed[row][col];

            if (pressed != was_pressed) {
                uint16_t keycode = keymap_key_to_keycode(row, col);
                if (IS_LAYER_KEY(keycode)) {
                    keymap_process_layer_key(keycode, pressed);
                }
            }
        }
    }

    /* Phase 2: Build HID report from currently pressed keys */
    hid_clear_keyboard();
    uint8_t any_consumer_active = 0;

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t pressed = matrix_key_pressed(row, col);

            if (!pressed) continue;

            uint16_t keycode = keymap_key_to_keycode(row, col);

            if (keycode == KC_NO) continue;
            if (keycode == KC_TRNS) continue;
            if (IS_LAYER_KEY(keycode)) continue;  /* Already handled */
            if (IS_RGB_KEY(keycode)) continue;    /* Placeholder */
            if (IS_OUTPUT_KEY(keycode)) continue;  /* Placeholder */

            if (IS_CONSUMER(keycode)) {
                /* Consumer control: send on press edge */
                if (!prev_pressed[row][col]) {
                    hid_send_consumer(CONSUMER_USAGE(keycode));
                }
                any_consumer_active = 1;
                continue;
            }

            /* Standard keyboard key: add to report */
            hid_add_key(keycode);
        }
    }

    /* Release consumer if no consumer key is pressed */
    if (!any_consumer_active && hid_get_last_consumer_usage() != 0) {
        hid_release_consumer();
    }

    /* Phase 3: Update edge detection state */
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            prev_pressed[row][col] = matrix_key_pressed(row, col);
        }
    }

    /* Phase 4: Send keyboard report if USB is ready */
    if (usb_is_ready()) {
        hid_send_keyboard_report();
    }
}

/* ============================================================
 * Main Entry Point
 * ============================================================ */
int main(void)
{
    system_init();

    /* Initialize edge detection state */
    memset(prev_pressed, 0, sizeof(prev_pressed));

    /*
     * Main loop — runs forever.
     *
     * Flow:
     *   1. Scan matrix (returns 1 if state changed)
     *   2. If changed, process keys and send reports
     *   3. If idle, enter WFI to save power
     *
     * Future modules hook in here:
     *   - rgb_update()     — call every N ms
     *   - oled_update()    — call on key change
     *   - encoder_read()   — poll encoder state
     *   - battery_check()  — periodic ADC read
     *   - ble_process()    — BLE state machine tick
     *   - rf24g_process()  — 2.4G wireless tick
     */
    while (1) {
        /* 1. Matrix scan */
        uint8_t changed = matrix_scan();

        /* 2. Process key events */
        if (changed) {
            process_keys();
        }

        /* 3. Placeholder hooks for future modules */
        /* ble_process();    */
        /* rf24g_process();  */
        /* rgb_update();     */
        /* oled_update();    */
        /* encoder_read();   */
        /* battery_check();  */

        /* 4. Sleep when idle — wake on interrupt (timer or USB) */
        __wfi();
    }

    return 0;  /* Never reached */
}
