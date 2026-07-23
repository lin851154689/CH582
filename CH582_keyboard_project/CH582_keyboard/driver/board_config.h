/**
 * @file board_config.h
 * @brief CH582 Keyboard Board I/O Configuration
 *
 * Complete GPIO pin assignments for the custom keyboard PCB.
 * All pin definitions are centralized here — no hardcoded pins elsewhere.
 *
 * Matrix: 6 rows x 7 columns = 42 key positions (39 used + 3 spare)
 * USB: PA11=D+, PA12=D- (internal PHY)
 * WS2812: PB14 (SPI MOSI)
 * Rotary Encoder: 2x EC11
 * I2C OLED: PB12(SCL) / PB13(SDA)
 * Battery ADC: PA15
 * BLE Detection: PA2
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <stdint.h>
#include "ch58x_reg.h"

/* ============================================================
 * Board Identity
 * ============================================================ */
#define BOARD_NAME            "CH582 Keyboard v2"
#define BOARD_VERSION         "2.0"

/* ============================================================
 * Matrix Configuration
 * ============================================================ */
#define MATRIX_ROWS           6
#define MATRIX_COLS           7
#define MATRIX_TOTAL_KEYS     (MATRIX_ROWS * MATRIX_COLS)  /* 42 */
#define ACTIVE_KEYS           39    /* 3 positions unused */

/* ---- Row Pins (Active Low: drive LOW to scan) ---- */
/* All rows are on Port B */
/* Row 0: PB19, Row 1: PB20, Row 2: PB21 */
/* Row 3: PB5,  Row 4: PB6,  Row 5: PB18 */

#define ROW0_PIN              GPIO_Pin_19
#define ROW1_PIN              GPIO_Pin_20
#define ROW2_PIN              GPIO_Pin_21
#define ROW3_PIN              GPIO_Pin_5
#define ROW4_PIN              GPIO_Pin_6
#define ROW5_PIN              GPIO_Pin_18

/* Row pin bitmask array for iteration (all on PB) */
#define ROW_PINS  { GPIO_Pin_19, GPIO_Pin_20, GPIO_Pin_21, \
                    GPIO_Pin_5,  GPIO_Pin_6,  GPIO_Pin_18 }

#define ROW_PIN_MASK  (GPIO_Pin_19 | GPIO_Pin_20 | GPIO_Pin_21 | \
                       GPIO_Pin_5  | GPIO_Pin_6  | GPIO_Pin_18)

/* ---- Column Pins (Input with pull-up, read level) ---- */
/* Col 0: PB23, Col 1: PB0, Col 2: PB1, Col 3: PB2 */
/* Col 4: PB3,  Col 5: PB4, Col 6: PA6 */

/* Columns 0-5 on Port B */
#define COL_PIN_MASK_PB  (GPIO_Pin_23 | GPIO_Pin_0 | GPIO_Pin_1 | \
                          GPIO_Pin_2  | GPIO_Pin_3 | GPIO_Pin_4)

/* Column 6 on Port A */
#define COL6_PIN_MASK    GPIO_Pin_6
#define COL_PIN_MASK_PA  COL6_PIN_MASK

/* ============================================================
 * USB Configuration
 * ============================================================ */
/* CH582 internal USB PHY: PA11=DM, PA12=DP */
#define USB_DM_PIN            GPIO_Pin_11  /* PA11 = D- */
#define USB_DP_PIN            GPIO_Pin_12  /* PA12 = D+ */
#define USB_PIN_MASK          (USB_DM_PIN | USB_DP_PIN)

/* USB Device Descriptor IDs */
#define USB_VID               0x4348   /* WCH default Vendor ID */
#define USB_PID               0x5801   /* Custom Product ID: CH582 keyboard #1 */
#define USB_BCD_DEVICE        0x0100   /* Device release 1.0 */
#define USB_BCD_USB           0x0200   /* USB 2.0 */

/* ============================================================
 * WS2812 LED (Placeholder - to be implemented)
 * ============================================================ */
#define WS2812_DI_PIN         GPIO_Pin_14  /* PB14, SPI MOSI */
#define WS2812_LED_COUNT      36           /* 36 per-key LEDs */

/* ============================================================
 * Rotary Encoder x2 (Placeholder)
 * ============================================================ */
#define ENCODER_COUNT         2

/* Encoder 0: Left (volume) */
#define ENCODER0_PIN_A        GPIO_Pin_10  /* PB10 */
#define ENCODER0_PIN_B        GPIO_Pin_11  /* PB11 */

/* Encoder 1: Right (track) */
#define ENCODER1_PIN_A        GPIO_Pin_15  /* PB15 */
#define ENCODER1_PIN_B        GPIO_Pin_18  /* PB18 */

#define ENCODER_RESOLUTION    4

/* ============================================================
 * I2C OLED Display (Placeholder)
 * ============================================================ */
#define I2C_SCL_PIN           GPIO_Pin_12  /* PB12 */
#define I2C_SDA_PIN           GPIO_Pin_13  /* PB13 */
#define OLED_I2C_ADDR         0x3C         /* SSD1306 typical */

/* ============================================================
 * Battery ADC (Placeholder)
 * ============================================================ */
#define BATT_ADC_PIN          GPIO_Pin_15  /* PA15 */
#define BATT_ADC_CHANNEL      15
#define CHARGE_PIN            GPIO_Pin_7   /* PB7, active low */
#define CHARGE_ACTIVE_LOW     1

/* External power detect: PA3 */
#define EXT_POWER_PIN         GPIO_Pin_3   /* PA3 */

/* Voltage divider: 3M + 3M */
#define VOLTAGE_DIVIDER_RATIO 2.0f

/* ============================================================
 * BLE Detection
 * ============================================================ */
#define BLE_MODE_PIN          GPIO_Pin_2   /* PA2 */
/* PA2 LOW = BLE mode, HIGH = USB/2.4G */

/* ============================================================
 * Debounce Configuration
 * ============================================================ */
#define DEBOUNCE_MS           5
#define DEBOUNCE_TICKS        DEBOUNCE_MS

/* ============================================================
 * GPIO Helper Macros
 * ============================================================ */

/* Set/clear/read PB pins */
#define PB_SET(pin)           (R32_PB_OUT |= (pin))
#define PB_CLR(pin)           (R32_PB_CLR = (pin))
#define PB_READ(pin)          (R32_PB_PIN & (pin))
#define PB_OUTPUT(pin)        (R32_PB_DIR |= (pin))
#define PB_INPUT_PU(pin)      do { R32_PB_DIR &= ~(pin); R32_PB_PU |= (pin); } while(0)

/* Set/clear/read PA pins */
#define PA_SET(pin)           (R32_PA_OUT |= (pin))
#define PA_CLR(pin)           (R32_PA_CLR = (pin))
#define PA_READ(pin)          (R32_PA_PIN & (pin))
#define PA_OUTPUT(pin)        (R32_PA_DIR |= (pin))
#define PA_INPUT_PU(pin)      do { R32_PA_DIR &= ~(pin); R32_PA_PU |= (pin); } while(0)

#endif /* __BOARD_CONFIG_H__ */
